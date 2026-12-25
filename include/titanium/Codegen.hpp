#pragma once

#include "titanium/AST.hpp"

#include <string>

namespace titanium {

class Codegen {
public:
    // Compila a AST para LLVM IR textual. O resultado ainda não é um executável.
    std::string generate(const Program& program,
                         const std::string& moduleName) const;
};

} // namespace titanium
