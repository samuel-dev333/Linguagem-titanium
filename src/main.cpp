#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {

void printUsage() {
    std::cerr << "Uso: titc <arquivo.ti> [-o arquivo.ll]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2 && argc != 4) {
        printUsage();
        return 2;
    }

    const std::filesystem::path inputPath(argv[1]);
    if (inputPath.extension() != ".ti") {
        std::cerr << "Erro: o arquivo de entrada deve usar a extensão .ti\n";
        return 2;
    }

    std::filesystem::path outputPath = inputPath;
    outputPath.replace_extension(".ll");

    if (argc == 4) {
        if (std::string(argv[2]) != "-o") {
            printUsage();
            return 2;
        }
        outputPath = argv[3];
        if (outputPath.extension() != ".ll") {
            std::cerr << "Erro: o arquivo de saída deve usar a extensão .ll\n";
            return 2;
        }
    }

    std::ifstream input(inputPath);
    if (!input) {
        std::cerr << "Erro: não foi possível abrir '" << inputPath.string()
                  << "'\n";
        return 2;
    }

    const std::string source((std::istreambuf_iterator<char>(input)),
                             std::istreambuf_iterator<char>());

    try {
        titanium::Lexer lexer(source);
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        const auto program = parser.parseProgram();

        titanium::Codegen codegen;
        const std::string ir = codegen.generate(
            program, inputPath.stem().string());

        std::ofstream output(outputPath);
        if (!output) {
            std::cerr << "Erro: não foi possível criar '"
                      << outputPath.string() << "'\n";
            return 2;
        }
        output << ir;
        if (!output) {
            std::cerr << "Erro: falha ao gravar LLVM IR em '"
                      << outputPath.string() << "'\n";
            return 2;
        }

        std::cout << "LLVM IR gerado: " << outputPath.string() << '\n';
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }

    return 0;
}
