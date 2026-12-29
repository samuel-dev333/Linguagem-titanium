#include "titanium/LLVMOptimizer.hpp"
#include "titanium/Optimizer.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>

#include <iostream>

int main() {
    llvm::LLVMContext context;
    llvm::Module module("titanium.optimizer.test", context);
    auto* voidType = llvm::Type::getVoidTy(context);
    auto* pointerType = llvm::PointerType::getUnqual(context);
    auto* functionType = llvm::FunctionType::get(voidType, {pointerType}, false);
    auto* function = llvm::Function::Create(
        functionType, llvm::Function::ExternalLinkage,
        "optimizer_contract_test", module);

    auto* entry = llvm::BasicBlock::Create(context, "entry", function);
    llvm::IRBuilder<> builder(entry);
    builder.CreateRetVoid();

    titanium::LLVMOptimizer::markFunctionHot(*function);
    if (!function->hasFnAttribute(llvm::Attribute::Hot)) return 1;
    if (!titanium::LLVMOptimizer::markPointerParameterNoAlias(*function, 0)) return 2;
    if (!function->hasParamAttribute(0, llvm::Attribute::NoAlias)) return 3;
    if (titanium::LLVMOptimizer::markPointerParameterNoAlias(*function, 1)) return 4;
    auto* coldType = llvm::FunctionType::get(voidType, false);
    auto* coldFunction = llvm::Function::Create(
        coldType, llvm::Function::ExternalLinkage, "cold_contract_test", module);
    auto* coldEntry = llvm::BasicBlock::Create(context, "entry", coldFunction);
    llvm::IRBuilder<> coldBuilder(coldEntry);
    coldBuilder.CreateRetVoid();
    titanium::LLVMOptimizer::markFunctionCold(*coldFunction);
    if (!coldFunction->hasFnAttribute(llvm::Attribute::Cold)) return 5;

    titanium::Optimizer::optimizeForSpeed(module);
    if (llvm::verifyModule(module, &llvm::errs())) return 6;
    if (!module.getFunction("optimizer_contract_test") ||
        !module.getFunction("cold_contract_test")) return 7;

    std::cout << "LLVM optimizer tests passed\n";
    return 0;
}
