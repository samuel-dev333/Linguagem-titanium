#pragma once

#include <string>
#include <vector>

namespace titanium {

struct LinkerConfig {
    std::string targetTriple;
    std::string sysroot;
    std::string linker;
    std::vector<std::string> arguments;
};

class Linker {
public:
    // Invoca o driver diretamente, sem shell, preservando argumentos separados.
    static void linkExecutable(const std::string& objectPath,
                               const std::string& outputPath,
                               const LinkerConfig& config = {});
};

} // namespace titanium
