#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Linker.hpp"
#include "titanium/Optimizer.hpp"
#include "titanium/Parser.hpp"
#include "titanium/TargetMachine.hpp"

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#ifndef TITANIUM_VERSION
#define TITANIUM_VERSION "unknown"
#endif

namespace {

enum class Command {
    LegacyIR,
    Check,
    EmitIR,
    EmitAssembly,
    Build
};

void printUsage() {
    std::cerr
        << "Uso:\n"
        << "  titc <arquivo.ti> [-o arquivo.ll]\n"
        << "  titc check <arquivo.ti>\n"
        << "  titc emit-ir <arquivo.ti> [-o arquivo.ll]\n"
        << "  titc emit-asm <arquivo.ti> [-o arquivo.s]\n"
        << "  titc build <arquivo.ti> [-o executavel>]\n"
        << "  titc --version\n";
}

bool parseProgram(const std::filesystem::path& inputPath,
                  titanium::Program& program) {
    std::ifstream input(inputPath);
    if (!input) {
        std::cerr << "Erro: não foi possível abrir '"
                  << inputPath.string() << "'\n";
        return false;
    }

    const std::string source((std::istreambuf_iterator<char>(input)),
                             std::istreambuf_iterator<char>());
    titanium::Lexer lexer(source);
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    program = parser.parseProgram();
    return true;
}

bool prepareOutputDirectory(const std::filesystem::path& outputPath) {
    const auto parent = outputPath.parent_path();
    if (parent.empty()) return true;

    std::error_code error;
    std::filesystem::create_directories(parent, error);
    if (error) {
        std::cerr << "Erro: não foi possível criar o diretório '"
                  << parent.string() << "': " << error.message() << '\n';
        return false;
    }
    return true;
}

int writeIR(const titanium::Program& program,
            const std::string& moduleName,
            const std::filesystem::path& outputPath) {
    titanium::Codegen codegen;
    const std::string ir = codegen.generate(program, moduleName);

    if (!prepareOutputDirectory(outputPath)) return 2;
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
    return 0;
}

int writeAssembly(const titanium::Program& program,
                  const std::string& moduleName,
                  const std::filesystem::path& outputPath) {
    if (!prepareOutputDirectory(outputPath)) return 2;
    try {
        llvm::LLVMContext context;
        titanium::Codegen codegen;
        auto module = codegen.generateModule(program, moduleName, context);
        titanium::Optimizer::optimizeForSpeed(*module);
        titanium::TargetMachine::emitAssembly(*module, outputPath.string());
        std::cout << "Assembly gerado: " << outputPath.string() << '\\n';
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\\n';
        return 1;
    }
}

int buildNative(const titanium::Program& program,
                const std::string& moduleName,
                const std::filesystem::path& outputPath) {
    if (!prepareOutputDirectory(outputPath)) return 2;

    std::filesystem::path objectPath = outputPath;
#ifdef _WIN32
    objectPath += ".obj";
#else
    objectPath += ".o";
#endif

    try {
        llvm::LLVMContext context;
        titanium::Codegen codegen;
        auto module = codegen.generateModule(program, moduleName, context);
        titanium::Optimizer::optimizeForSpeed(*module);

        titanium::TargetMachine::emitObject(*module, objectPath.string());
        titanium::Linker::linkExecutable(
            objectPath.string(), outputPath.string());

        std::error_code removeError;
        std::filesystem::remove(objectPath, removeError);
        if (removeError) {
            std::cerr << "Aviso: não foi possível remover o objeto temporário '"
                      << objectPath.string() << "': "
                      << removeError.message() << '\n';
        }

        std::cout << "Executável gerado: " << outputPath.string() << '\n';
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "Titanium " << TITANIUM_VERSION << '\n';
        return 0;
    }

    if (argc < 2) {
        printUsage();
        return 2;
    }

    Command command = Command::LegacyIR;
    int inputIndex = 1;
    int outputIndex = -1;

    const std::string firstArgument = argv[1];
    if (firstArgument == "check" ||
        firstArgument == "emit-ir" ||
        firstArgument == "emit-asm" ||
        firstArgument == "build") {
        if (firstArgument == "check") command = Command::Check;
        if (firstArgument == "emit-ir") command = Command::EmitIR;
        if (firstArgument == "emit-asm") command = Command::EmitAssembly;
        if (firstArgument == "build") command = Command::Build;
        inputIndex = 2;
    }

    const int expectedWithoutOutput =
        command == Command::LegacyIR ? 2 :
        command == Command::Check ? 3 : 3;
    const int expectedWithOutput =
        command == Command::LegacyIR ? 4 : 5;

    if (argc != expectedWithoutOutput &&
        !(command != Command::Check && argc == expectedWithOutput)) {
        printUsage();
        return 2;
    }

    if (argc == expectedWithOutput) {
        if (std::string(argv[expectedWithOutput - 2]) != "-o") {
            printUsage();
            return 2;
        }
        outputIndex = expectedWithOutput - 1;
    }

    const std::filesystem::path inputPath(argv[inputIndex]);
    if (inputPath.extension() != ".ti") {
        std::cerr << "Erro: o arquivo de entrada deve usar a extensão .ti\n";
        return 2;
    }

    try {
        titanium::Program program;
        if (!parseProgram(inputPath, program)) return 2;

        if (command == Command::Check) {
            std::cout << "Sintaxe válida: " << inputPath.string() << '\n';
            return 0;
        }

        if (command == Command::Build) {
            std::filesystem::path outputPath = inputPath;
            outputPath.replace_extension();
#ifdef _WIN32
            if (outputIndex < 0) outputPath += ".exe";
#endif
            if (outputIndex >= 0) outputPath = argv[outputIndex];
            return buildNative(program, inputPath.stem().string(), outputPath);
        }

        std::filesystem::path outputPath = inputPath;
        if (command == Command::EmitAssembly) {
            outputPath.replace_extension(".s");
            if (outputIndex >= 0) outputPath = argv[outputIndex];
            if (outputPath.extension() != ".s") {
                std::cerr << "Erro: a saída Assembly deve usar a extensão .s\\n";
                return 2;
            }
            return writeAssembly(program, inputPath.stem().string(), outputPath);
        }
        outputPath.replace_extension(".ll");
        if (outputIndex >= 0) outputPath = argv[outputIndex];
        if (outputPath.extension() != ".ll") {
            std::cerr << "Erro: a saída LLVM IR deve usar a extensão .ll\\n";
            return 2;
        }
        return writeIR(program, inputPath.stem().string(), outputPath);
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}
