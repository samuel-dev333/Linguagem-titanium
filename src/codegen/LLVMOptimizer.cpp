#include "titanium/LLVMOptimizer.hpp"

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>

#include <llvm/Analysis/CGSCCPassManager.h>
#include <llvm/Analysis/LoopAnalysisManager.h>
#include <llvm/IR/Attributes.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/PassManager.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Passes/OptimizationLevel.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/PGOOptions.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>

namespace titanium {
namespace {

using namespace llvm;

std::optional<PGOOptions> makePGOOptions(const LLVMOptimizerConfig& config) {
    switch (config.profileMode) {
    case PGOProfileMode::Disabled:
        return std::nullopt;
    case PGOProfileMode::Generate:
        return PGOOptions("", "", "", "", PGOOptions::IRInstr,
                          PGOOptions::NoCSAction,
                          PGOOptions::ColdFuncOpt::Default);
    case PGOProfileMode::Use:
        if (config.profilePath.empty() ||
            std::filesystem::path(config.profilePath).extension() != ".profdata" ||
            !std::filesystem::is_regular_file(config.profilePath)) {
            throw std::invalid_argument(
                "PGO Use exige um arquivo .profdata existente em profilePath.");
        }
        return PGOOptions(config.profilePath, "", "", "", PGOOptions::IRUse,
                          PGOOptions::NoCSAction,
                          PGOOptions::ColdFuncOpt::Default);
    }
    throw std::invalid_argument("Modo PGO desconhecido.");
}

void verifyOrThrow(const Module& module, const char* phase) {
    std::string diagnostics;
    raw_string_ostream output(diagnostics);
    if (verifyModule(module, &output)) {
        output.flush();
        throw std::runtime_error(
            std::string("LLVM IR inválido ") + phase + ":\n" + diagnostics);
    }
}

void runPipeline(Module& module, TargetMachine* targetMachine,
                 const LLVMOptimizerConfig& config, bool postLinkLTO,
                 ModuleSummaryIndex* exportSummary) {
    verifyOrThrow(module, "antes da otimização");

    PipelineTuningOptions tuning;
    tuning.LoopInterleaving = config.loopInterleaving;
    tuning.LoopVectorization = config.loopVectorization;
    tuning.SLPVectorization = config.slpVectorization;
    tuning.LoopUnrolling = config.loopUnrolling;
    tuning.MergeFunctions = config.mergeFunctions;

    PassBuilder builder(targetMachine, tuning, makePGOOptions(config));

    LoopAnalysisManager loopAM;
    FunctionAnalysisManager functionAM;
    CGSCCAnalysisManager cgsccAM;
    ModuleAnalysisManager moduleAM;

    builder.registerModuleAnalyses(moduleAM);
    builder.registerCGSCCAnalyses(cgsccAM);
    builder.registerFunctionAnalyses(functionAM);
    builder.registerLoopAnalyses(loopAM);
    builder.crossRegisterProxies(loopAM, functionAM, cgsccAM, moduleAM);

    ModulePassManager pipeline;
    if (postLinkLTO) {
        pipeline = builder.buildLTODefaultPipeline(
            OptimizationLevel::O3, exportSummary);
    } else if (config.prepareForLTO) {
        pipeline = builder.buildLTOPreLinkDefaultPipeline(
            OptimizationLevel::O3);
    } else {
        pipeline = builder.buildPerModuleDefaultPipeline(
            OptimizationLevel::O3);
    }

    pipeline.run(module, moduleAM);
    verifyOrThrow(module, "após a otimização");
}

} // namespace

void LLVMOptimizer::optimizeModule(
    llvm::Module& module, llvm::TargetMachine* targetMachine,
    const LLVMOptimizerConfig& config) {
    runPipeline(module, targetMachine, config, false, nullptr);
}

void LLVMOptimizer::optimizePostLinkLTO(
    llvm::Module& combinedModule, llvm::TargetMachine* targetMachine,
    llvm::ModuleSummaryIndex* exportSummary,
    const LLVMOptimizerConfig& config) {
    runPipeline(combinedModule, targetMachine, config, true, exportSummary);
}

void LLVMOptimizer::configureIRBuilder(
    llvm::IRBuilderBase& builder, bool allowUnsafeFloatingPoint) {
    llvm::FastMathFlags flags;
    if (allowUnsafeFloatingPoint) flags.setFast();
    builder.setFastMathFlags(flags);
}

void LLVMOptimizer::markFunctionHot(llvm::Function& function) {
    function.addFnAttr(llvm::Attribute::Hot);
}

void LLVMOptimizer::markFunctionCold(llvm::Function& function) {
    function.addFnAttr(llvm::Attribute::Cold);
}

bool LLVMOptimizer::markPointerParameterNoAlias(
    llvm::Function& function, unsigned parameterIndex) {
    if (parameterIndex >= function.arg_size() ||
        !function.getFunctionType()->getParamType(parameterIndex)->isPointerTy()) {
        return false;
    }
    function.addParamAttr(parameterIndex, llvm::Attribute::NoAlias);
    return true;
}

llvm::Value* LLVMOptimizer::createLikely(
    llvm::IRBuilder<>& builder, llvm::Value* condition) {
    if (!condition || !condition->getType()->isIntegerTy(1)) return condition;
    auto* block = builder.GetInsertBlock();
    if (!block || !block->getModule())
        throw std::logic_error("createLikely exige um IRBuilder posicionado.");
    auto* expect = llvm::Intrinsic::getOrInsertDeclaration(
        block->getModule(), llvm::Intrinsic::expect, condition->getType(),
        {condition->getType(), condition->getType()});
    return builder.CreateCall(
        expect->getFunctionType(), expect,
        {condition, llvm::ConstantInt::getTrue(condition->getContext())},
        "titanium.likely");
}

llvm::Value* LLVMOptimizer::createUnlikely(
    llvm::IRBuilder<>& builder, llvm::Value* condition) {
    if (!condition || !condition->getType()->isIntegerTy(1)) return condition;
    auto* block = builder.GetInsertBlock();
    if (!block || !block->getModule())
        throw std::logic_error("createUnlikely exige um IRBuilder posicionado.");
    auto* expect = llvm::Intrinsic::getOrInsertDeclaration(
        block->getModule(), llvm::Intrinsic::expect, condition->getType(),
        {condition->getType(), condition->getType()});
    return builder.CreateCall(
        expect->getFunctionType(), expect,
        {condition, llvm::ConstantInt::getFalse(condition->getContext())},
        "titanium.unlikely");
}

} // namespace titanium
