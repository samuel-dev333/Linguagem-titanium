#pragma once

#include "titanium/AST.hpp"

#include <memory>
#include <string>

namespace llvm {
class LLVMContext;
class Module;
}

namespace titanium {

class Codegen {
public:
    // Cria um módulo LLVM validado a partir da AST.
    std::unique_ptr<llvm::Module> generateModule(
        const Program& program,
        const std::string& moduleName,
        llvm::LLVMContext& context) const;

    // Compila a AST para LLVM IR textual.
    std::string generate(const Program& program,
                         const std::string& moduleName) const;
};

} // namespace titanium
