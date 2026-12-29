#include "titanium/Optimizer.hpp"
#include "titanium/LLVMOptimizer.hpp"

namespace titanium {
void Optimizer::optimizeForSpeed(llvm::Module& module) {
    LLVMOptimizerConfig config;
    LLVMOptimizer::optimizeModule(module, nullptr, config);
}
} // namespace titanium
