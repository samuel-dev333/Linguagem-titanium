#pragma once

#include <string>

namespace llvm {
class Module;
}

namespace titanium {

class TargetMachine {
public:
    // Emite um objeto nativo para a arquitetura da máquina atual.
    static void emitObject(llvm::Module& module,
                           const std::string& outputPath);
    static void emitAssembly(llvm::Module& module,
                             const std::string& outputPath);
};

} // namespace titanium
