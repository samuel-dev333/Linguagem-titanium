#pragma once

namespace llvm {
class Module;
}

namespace titanium {

// Applies LLVM's standard, semantics-preserving speed optimization pipeline.
class Optimizer {
public:
    static void optimizeForSpeed(llvm::Module& module);
};

} // namespace titanium
