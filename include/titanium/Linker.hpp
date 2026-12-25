#pragma once

#include <string>

namespace titanium {

class Linker {
public:
    // Liga um objeto nativo usando Clang ou um linker driver compatível.
    static void linkExecutable(const std::string& objectPath,
                               const std::string& outputPath);
};

} // namespace titanium
