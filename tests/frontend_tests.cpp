#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <exception>
#include <string>

namespace {

titanium::Program parse(const std::string& source) {
    titanium::Lexer lexer(source);
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    return parser.parseProgram();
}

bool rejects(const std::string& source) {
    try {
        (void)parse(source);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    try {
        const auto program = parse("print(\"oi\")");
        if (program.statements.size() != 1) return 1;

        titanium::Codegen codegen;
        const std::string ir = codegen.generate(program, "titanium.test");
        if (ir.find("define i32 @main") == std::string::npos) return 2;
        if (ir.find("@puts") == std::string::npos) return 3;
        if (ir.find("oi") == std::string::npos) return 4;

        const auto multiple = parse("print(\"um\")\\nprint(\"dois\")\\n");
        if (multiple.statements.size() != 2) return 5;
        const std::string multipleIr =
            codegen.generate(multiple, "titanium.multiple");
        if (multipleIr.find("um") == std::string::npos) return 6;
        if (multipleIr.find("dois") == std::string::npos) return 7;

        const auto semicolon = parse("print(\"um\"); print(\"dois\");");
        if (semicolon.statements.size() != 2) return 8;

        const auto comments = parse("# comentário\\nprint(\"comentário\") # fim\\n");
        if (comments.statements.size() != 1) return 9;

        const auto empty = parse("print(\"\")");
        if (codegen.generate(empty, "titanium.empty").empty()) return 10;

        if (!rejects("print(\"oi\") print(\"sem separador\")")) return 11;
        if (!rejects("print(\"oi\"")) return 12;
        if (!rejects("print(\"texto sem fim)")) return 13;
        if (!rejects("print;")) return 14;
    } catch (const std::exception&) {
        return 15;
    }

    return 0;
}
