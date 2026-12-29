#pragma once

#include <string>
#include <llvm/IR/IRBuilder.h>

namespace llvm {
class Function;
class Module;
class ModuleSummaryIndex;
class TargetMachine;
class Value;
}

namespace titanium {

enum class PGOProfileMode { Disabled, Generate, Use };

struct LLVMOptimizerConfig final {
    bool prepareForLTO = false;
    bool loopInterleaving = true;
    bool loopVectorization = true;
    bool slpVectorization = true;
    bool loopUnrolling = true;
    bool mergeFunctions = true;
    bool unsafeFloatingPoint = false;
    PGOProfileMode profileMode = PGOProfileMode::Disabled;
    std::string profilePath;
};

class LLVMOptimizer final {
public:
    static void optimizeModule(
        llvm::Module& module,
        llvm::TargetMachine* targetMachine = nullptr,
        const LLVMOptimizerConfig& config = {});

    // Must be called on the combined module during a real Full-LTO link.
    static void optimizePostLinkLTO(
        llvm::Module& combinedModule,
        llvm::TargetMachine* targetMachine,
        llvm::ModuleSummaryIndex* exportSummary,
        const LLVMOptimizerConfig& config = {});

    // Affects only floating-point instructions emitted after this call.
    static void configureIRBuilder(
        llvm::IRBuilderBase& builder,
        bool allowUnsafeFloatingPoint);

    static void markFunctionHot(llvm::Function& function);
    static void markFunctionCold(llvm::Function& function);
    static bool markPointerParameterNoAlias(
        llvm::Function& function, unsigned parameterIndex);

    static llvm::Value* createLikely(
        llvm::IRBuilder<>& builder, llvm::Value* condition);
    static llvm::Value* createUnlikely(
        llvm::IRBuilder<>& builder, llvm::Value* condition);
};

} // namespace titanium
