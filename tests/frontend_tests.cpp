#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <cassert>
#include <stdexcept>
#include <string>

int main() {
    {
        const std::string source = "print(\"oi\");";
        titanium::Lexer lexer(source);
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        const auto program = parser.parseProgram();
        assert(program.statements.size() == 1);
    }

    {
        const std::string source = "print(\"oi\")";
        bool rejected = false;
        try {
            titanium::Lexer lexer(source);
            const auto tokens = lexer.scanTokens();
            titanium::Parser parser(tokens);
            (void)parser.parseProgram();
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        assert(rejected && "Parser deve rejeitar instrução sem ponto e vírgula");
    }

    {
        const std::string source = "print(\"texto sem fim);";
        bool rejected = false;
        try {
            titanium::Lexer lexer(source);
            (void)lexer.scanTokens();
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        assert(rejected && "Lexer deve rejeitar string não terminada");
    }
}
