#include "titanium/TargetMachine.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
    const std::vector<std::pair<std::string, std::string>> expected = {
        {"linux-x86", "i386-unknown-linux-gnu"},
        {"linux-x86_64", "x86_64-unknown-linux-gnu"},
        {"linux-arm64", "aarch64-unknown-linux-gnu"},
        {"windows-x86", "i686-w64-windows-gnu"},
        {"windows-x86_64", "x86_64-w64-windows-gnu"},
        {"windows-arm64", "aarch64-w64-windows-gnu"},
        {"android-arm64", "aarch64-linux-android21"},
        {"android-armv7", "armv7a-linux-androideabi21"},
        {"android-x86", "i686-linux-android21"},
        {"android-x86_64", "x86_64-linux-android21"}
    };

    if (titanium::TargetMachine::supportedTargets().size() != expected.size()) {
        std::cerr << "target_tests: quantidade incorreta de aliases\n";
        return 1;
    }

    for (const auto& item : expected) {
        if (titanium::TargetMachine::resolveTriple(item.first) != item.second) {
            std::cerr << "target_tests: triple incorreto para " << item.first << '\n';
            return 2;
        }
    }

    const std::string customTriple = "riscv64-unknown-linux-gnu";
    if (titanium::TargetMachine::resolveTriple(customTriple) != customTriple) {
        std::cerr << "target_tests: triple LLVM explícito foi alterado\n";
        return 3;
    }

    return 0;
}
