#include "titanium/Interpreter.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <sstream>
#include <stdexcept>
#include <string>

namespace {

bool parses(const std::string& source) {
    titanium::Lexer lexer(source);
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    const auto program = parser.parseProgram();
    return program.statements.size() == 1;
}

bool rejects(const std::string& source) {
    try {
        titanium::Lexer lexer(source);
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        (void)parser.parseProgram();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    if (!parses("print(\"oi\");")) return 1;
    if (!parses("print(\"\");")) return 2;
    if (!rejects("print(\"oi\")")) return 3;
    if (!rejects("print(\"texto sem fim);")) return 4;
    if (!rejects("print(\"oi\"); print;")) return 5;

    titanium::Lexer lexer("print(\"oi\");");
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    const auto program = parser.parseProgram();

    std::ostringstream output;
    titanium::Interpreter interpreter;
    interpreter.run(program, output);
    if (output.str() != "oi\n") return 6;

    return 0;
}
