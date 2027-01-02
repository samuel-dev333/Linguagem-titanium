#include "titanium/Titanium.hpp"

int main() {
    const auto version = titanium::abi::version();
    if (version.major != 27u || version.compiler.empty()) return 1;
    titanium::abi::validate("print(\"C++26 TABI wrapper\");");
    try {
        titanium::abi::validate("print(\"invalid);");
    } catch (const std::runtime_error&) {
        return 0;
    }
    return 2;
}
