#pragma once

#include <string>
#include <vector>

namespace llvm {
class Module;
}

namespace titanium {

struct TargetConfig {
    // Aceita um alias Titanium (ex.: linux-arm64) ou um LLVM target triple.
    std::string triple;
    std::string cpu = "generic";
    std::string features;
};

class TargetMachine {
public:
    // Aliases oficiais para os onze destinos planejados.
    static std::vector<std::string> supportedTargets();
    static std::string resolveTriple(const std::string& target);

    // Emite objetos e Assembly para o target escolhido. Sem triple, usa o host.
    static void emitObject(llvm::Module& module,
                           const std::string& outputPath,
                           const TargetConfig& config = {});
    static void emitAssembly(llvm::Module& module,
                             const std::string& outputPath,
                             const TargetConfig& config = {});
};

} // namespace titanium
