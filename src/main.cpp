#include "titanium/Interpreter.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: titc <arquivo.ti>\n";
        return 2;
    }

    const std::string path = argv[1];
    if (path.size() < 3 || path.substr(path.size() - 3) != ".ti") {
        std::cerr << "Erro: o arquivo de entrada deve usar a extensão .ti\n";
        return 2;
    }

    std::ifstream input(path);
    if (!input) {
        std::cerr << "Erro: não foi possível abrir '" << path << "'\n";
        return 2;
    }

    const std::string source((std::istreambuf_iterator<char>(input)),
                             std::istreambuf_iterator<char>());

    try {
        titanium::Lexer lexer(source);
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        const auto program = parser.parseProgram();
        titanium::Interpreter interpreter;
        interpreter.run(program, std::cout);
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }

    return 0;
}
