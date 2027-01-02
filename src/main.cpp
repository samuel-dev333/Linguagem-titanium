#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Linker.hpp"
#include "titanium/ModuleLoader.hpp"
#include "titanium/Optimizer.hpp"
#include "titanium/PackageBuilder.hpp"
#include "titanium/Parser.hpp"
#include "titanium/TargetMachine.hpp"

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#ifndef TITANIUM_VERSION
#define TITANIUM_VERSION "unknown"
#endif

namespace {

enum class Command { LegacyIR, Targets, Check, EmitIR, EmitAssembly, Build };

struct CliOptions {
    Command command = Command::LegacyIR;
    std::filesystem::path input;
    std::filesystem::path output;
    bool hasOutput = false;
    bool hasCpu = false;
    bool hasFeatures = false;
    std::string format = "auto";
    titanium::TargetConfig target;
    titanium::LinkerConfig linker;
};

void printUsage() {
    std::cerr
        << "Uso:\n"
        << "  titc <arquivo.ti> [-o arquivo.ll] [opções]\n"
        << "  titc check <arquivo.ti>\n"
        << "  titc emit-ir <arquivo.ti> [-o arquivo.ll] [--target destino]\n"
        << "  titc emit-asm <arquivo.ti> [-o arquivo.s] [opções]\n"
        << "  titc build <arquivo.ti> [-o executavel] [opções]\n"
        << "  titc targets\n"
        << "  titc --version\n\n"
        << "Opções de destino:\n"
        << "  --target <alias-ou-triple>  Destino LLVM (ex.: linux-arm64)\n"
        << "  --cpu <nome>                CPU para o backend LLVM\n"
        << "  --features <lista>          Recursos LLVM (ex.: +neon)\n"
        << "  --sysroot <diretório>       Sysroot para a linkedição cruzada\n"
        << "  --linker <executável>       Driver/linker explícito\n"
        << "  --linker-arg <argumento>    Argumento adicional (pode repetir)\n"
        << "  --format <elf|pe|bin|deb|appimage> Formato final do build\n";
}

bool parseProgram(const std::filesystem::path& inputPath,
                  titanium::Program& program) {
    std::string source;
    try {
        source = titanium::ModuleLoader::loadSource(inputPath);
    } catch (const std::exception& error) {
        std::cerr << "Erro ao carregar módulos: " << error.what() << '\n';
        return false;
    }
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
        std::cerr << "Erro: não foi possível criar o diretório '" << parent.string()
                  << "': " << error.message() << '\n';
        return false;
    }
    return true;
}

int writeIR(const titanium::Program& program, const std::string& moduleName,
            const std::filesystem::path& outputPath,
            const titanium::TargetConfig& target) {
    llvm::LLVMContext context;
    titanium::Codegen codegen;
    auto module = codegen.generateModule(program, moduleName, context);
    if (!target.triple.empty()) {
        module->setTargetTriple(llvm::Triple(titanium::TargetMachine::resolveTriple(target.triple)));
    }
    if (!prepareOutputDirectory(outputPath)) return 2;
    std::error_code error;
    llvm::raw_fd_ostream output(outputPath.string(), error, llvm::sys::fs::OF_None);
    if (error) {
        std::cerr << "Erro: não foi possível criar '" << outputPath.string()
                  << "': " << error.message() << '\n';
        return 2;
    }
    module->print(output, nullptr);
    output.flush();
    if (output.has_error()) {
        std::cerr << "Erro: falha ao gravar LLVM IR em '" << outputPath.string() << "'\n";
        return 2;
    }
    std::cout << "LLVM IR gerado: " << outputPath.string() << '\n';
    return 0;
}

int writeAssembly(const titanium::Program& program, const std::string& moduleName,
                  const std::filesystem::path& outputPath,
                  const titanium::TargetConfig& target) {
    if (!prepareOutputDirectory(outputPath)) return 2;
    try {
        llvm::LLVMContext context;
        titanium::Codegen codegen;
        auto module = codegen.generateModule(program, moduleName, context);
        titanium::Optimizer::optimizeForSpeed(*module);
        titanium::TargetMachine::emitAssembly(*module, outputPath.string(), target);
        std::cout << "Assembly gerado: " << outputPath.string() << '\n';
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}

bool isWindowsTarget(const std::string& triple) {
    return triple.find("windows") != std::string::npos ||
           triple.find("mingw") != std::string::npos;
}

bool isAndroidTarget(const std::string& triple) {
    return triple.find("android") != std::string::npos ||
           triple.find("androideabi") != std::string::npos;
}

int buildTarget(const titanium::Program& program, const std::string& moduleName,
                const std::filesystem::path& outputPath,
                const titanium::TargetConfig& target,
                titanium::LinkerConfig linker, const std::string& format) {
    if (!prepareOutputDirectory(outputPath)) return 2;
    const std::string resolvedTriple = target.triple.empty()
        ? std::string{} : titanium::TargetMachine::resolveTriple(target.triple);
    const std::string effectiveTriple = resolvedTriple.empty()
        ? llvm::sys::getDefaultTargetTriple() : resolvedTriple;
    const llvm::Triple effectiveTarget(effectiveTriple);
    const std::string effectiveFormat = format == "auto"
        ? (isWindowsTarget(effectiveTriple) ? "pe" : "elf") : format;
    std::filesystem::path binaryPath = outputPath;
    if (effectiveFormat == "deb" || effectiveFormat == "appimage") binaryPath += ".payload";
    if (effectiveFormat == "bin") linker.arguments.push_back("--oformat=binary");
    if (effectiveFormat == "pe" && !isWindowsTarget(effectiveTriple)) {
        std::cerr << "Erro: --format=pe exige um target Windows.\\n";
        return 2;
    }
    if ((effectiveFormat == "elf" || effectiveFormat == "deb" || effectiveFormat == "appimage") &&
        isWindowsTarget(effectiveTriple)) {
        std::cerr << "Erro: formato selecionado exige um target ELF, não Windows.\\n";
        return 2;
    }
    if (linker.targetTriple.empty()) linker.targetTriple = resolvedTriple;

    // Android executables must be position-independent (PIE), including
    // native builds inside Termux where the host triple is selected implicitly.
    if (effectiveTarget.isAndroid() || isAndroidTarget(effectiveTriple)) {
        const auto noPie = std::find(
            linker.arguments.begin(), linker.arguments.end(), "-no-pie");
        if (noPie != linker.arguments.end()) {
            std::cerr << "Erro: executáveis Android precisam ser PIE; "
                         "--linker-arg -no-pie não é permitido.\n";
            return 2;
        }
        const auto pie = std::find(
            linker.arguments.begin(), linker.arguments.end(), "-pie");
        if (pie == linker.arguments.end()) linker.arguments.push_back("-pie");
    }

    std::filesystem::path objectPath = binaryPath;
    bool windowsObject = isWindowsTarget(resolvedTriple);
#ifdef _WIN32
    if (resolvedTriple.empty()) windowsObject = true;
#endif
    objectPath += windowsObject ? ".obj" : ".o";

    try {
        llvm::LLVMContext context;
        titanium::Codegen codegen;
        auto module = codegen.generateModule(program, moduleName, context);
        titanium::Optimizer::optimizeForSpeed(*module);
        titanium::TargetMachine::emitObject(*module, objectPath.string(), target);
        titanium::Linker::linkExecutable(objectPath.string(), binaryPath.string(), linker);

        std::error_code removeError;
        std::filesystem::remove(objectPath, removeError);
        if (removeError) {
            std::cerr << "Aviso: não foi possível remover o objeto temporário '"
                      << objectPath.string() << "': " << removeError.message() << '\n';
        }
        if (effectiveFormat == "deb") {
            std::string arch = "amd64";
            if (effectiveTriple.find("aarch64") != std::string::npos) arch = "arm64";
            else if (effectiveTriple.find("armv7") != std::string::npos) arch = "armhf";
            else if (effectiveTriple.find("i386") != std::string::npos ||
                     effectiveTriple.find("i686") != std::string::npos) arch = "i386";
            else if (effectiveTriple.find("riscv64") != std::string::npos) arch = "riscv64";
            titanium::PackageBuilder::createDeb(binaryPath.string(), outputPath.string(),
                "titanium", TITANIUM_VERSION, arch);
            std::filesystem::remove(binaryPath);
        } else if (effectiveFormat == "appimage") {
            titanium::PackageBuilder::createAppImage(binaryPath.string(),
                outputPath.string(), "titanium");
            std::filesystem::remove(binaryPath);
        }
        std::cout << "Artefato gerado (" << effectiveFormat << "): " << outputPath.string() << '\n';
        return 0;
    } catch (const std::exception& exception) {
        std::error_code removeError;
        std::filesystem::remove(objectPath, removeError);
        std::cerr << exception.what() << '\n';
        return 1;
    }
}

bool readOptionValue(int& index, int argc, char* argv[],
                     const std::string& option, std::string& value) {
    if (index + 1 >= argc) {
        std::cerr << "Erro: falta o valor de " << option << '\n';
        return false;
    }
    value = argv[++index];
    if (value.empty()) {
        std::cerr << "Erro: valor vazio para " << option << '\n';
        return false;
    }
    return true;
}

bool parseArguments(int argc, char* argv[], CliOptions& options) {
    int index = 1;
    if (argc < 2) return false;

    const std::string first = argv[index];
    if (first == "targets") {
        options.command = Command::Targets;
        return argc == 2;
    }
    if (first == "check" || first == "emit-ir" ||
        first == "emit-asm" || first == "build") {
        if (first == "check") options.command = Command::Check;
        else if (first == "emit-ir") options.command = Command::EmitIR;
        else if (first == "emit-asm") options.command = Command::EmitAssembly;
        else options.command = Command::Build;
        ++index;
    }

    for (; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument.empty()) {
            std::cerr << "Erro: argumento vazio.\n";
            return false;
        }
        std::string value;
        if (argument == "-o") {
            if (options.hasOutput || !readOptionValue(index, argc, argv, argument, value))
                return false;
            options.output = value;
            options.hasOutput = true;
        } else if (argument == "--target") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.target.triple = value;
        } else if (argument == "--cpu") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.target.cpu = value;
            options.hasCpu = true;
        } else if (argument == "--features") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.target.features = value;
            options.hasFeatures = true;
        } else if (argument == "--sysroot") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.linker.sysroot = value;
        } else if (argument == "--linker") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.linker.linker = value;
        } else if (argument == "--linker-arg") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.linker.arguments.push_back(value);
        } else if (argument == "--format") {
            if (!readOptionValue(index, argc, argv, argument, value)) return false;
            options.format = value;
        } else if (argument.rfind("--format=", 0) == 0) {
            options.format = argument.substr(9);
        } else if (argument == "--oformat=binary") {
            options.linker.arguments.push_back(argument);
        } else if (argument.rfind("--target=", 0) == 0) {
            options.target.triple = argument.substr(9);
        } else if (argument.rfind("--cpu=", 0) == 0) {
            options.target.cpu = argument.substr(6);
            options.hasCpu = true;
        } else if (argument.rfind("--features=", 0) == 0) {
            options.target.features = argument.substr(11);
            options.hasFeatures = true;
        } else if (argument.rfind("--sysroot=", 0) == 0) {
            options.linker.sysroot = argument.substr(10);
        } else if (argument.rfind("--linker=", 0) == 0) {
            options.linker.linker = argument.substr(9);
        } else if (argument[0] == '-') {
            std::cerr << "Erro: opção desconhecida: " << argument << '\n';
            return false;
        } else if (options.input.empty()) {
            options.input = argument;
        } else {
            std::cerr << "Erro: argumento inesperado: " << argument << '\n';
            return false;
        }
    }

    if (options.input.empty()) return false;
    if (options.format != "auto" && options.format != "elf" && options.format != "pe" &&
        options.format != "bin" && options.format != "deb" &&
        options.format != "appimage") {
        std::cerr << "Erro: formato deve ser elf, pe, bin, deb ou appimage.\n";
        return false;
    }
    if (options.command != Command::Build && options.format != "auto") {
        std::cerr << "Erro: --format só pode ser usado com build.\n";
        return false;
    }
    if (options.command == Command::Check &&
        (options.hasOutput || !options.target.triple.empty() ||
         !options.linker.sysroot.empty() || !options.linker.linker.empty() ||
         !options.linker.arguments.empty() || options.hasCpu ||
         options.hasFeatures)) {
        std::cerr << "Erro: check não aceita opções de geração/linkedição.\n";
        return false;
    }
    if (options.command != Command::EmitAssembly && options.command != Command::Build &&
        (options.hasCpu || options.hasFeatures)) {
        std::cerr << "Erro: --cpu e --features só podem ser usados com emit-asm ou build.\n";
        return false;
    }
    if (options.command != Command::Build &&
        (!options.linker.sysroot.empty() || !options.linker.linker.empty() ||
         !options.linker.arguments.empty())) {
        std::cerr << "Erro: opções de linker/sysroot só podem ser usadas com build.\n";
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && (std::string(argv[1]) == "--version" ||
                      std::string(argv[1]) == "-V")) {
        std::cout << "Titanium " << TITANIUM_VERSION << '\n';
        return 0;
    }
    if (argc == 2 && (std::string(argv[1]) == "--help" ||
                      std::string(argv[1]) == "-h")) {
        printUsage();
        return 0;
    }

    CliOptions options;
    if (!parseArguments(argc, argv, options)) {
        printUsage();
        return 2;
    }

    if (options.command == Command::Targets) {
        std::cout << "Targets configurados (a disponibilidade depende dos backends LLVM instalados):\n";
        for (const auto& target : titanium::TargetMachine::supportedTargets()) {
            std::cout << "  " << target << " -> "
                      << titanium::TargetMachine::resolveTriple(target) << '\n';
        }
        return 0;
    }

    if (options.input.extension() != ".ti") {
        std::cerr << "Erro: o arquivo de entrada deve usar a extensão .ti\n";
        return 2;
    }

    try {
        titanium::Program program;
        if (!parseProgram(options.input, program)) return 2;
        if (options.command == Command::Check) {
            std::cout << "Sintaxe válida: " << options.input.string() << '\n';
            return 0;
        }

        if (options.command == Command::Build) {
            std::filesystem::path outputPath = options.output;
            if (!options.hasOutput) {
                outputPath = options.input;
                outputPath.replace_extension();
                const std::string triple = options.target.triple.empty()
                    ? std::string{} : titanium::TargetMachine::resolveTriple(options.target.triple);
#ifdef _WIN32
                if (triple.empty() || isWindowsTarget(triple)) outputPath += ".exe";
#else
                if (isWindowsTarget(triple)) outputPath += ".exe";
#endif
            }
            if (!options.hasOutput) {
                if (options.format == "deb") outputPath += ".deb";
                else if (options.format == "appimage") outputPath += ".AppImage";
                else if (options.format == "bin") outputPath += ".bin";
                else if (options.format == "pe" && outputPath.extension() != ".exe") outputPath += ".exe";
            }
            return buildTarget(program, options.input.stem().string(), outputPath,
                               options.target, options.linker, options.format);
        }

        std::filesystem::path outputPath = options.output;
        if (!options.hasOutput) {
            outputPath = options.input;
            outputPath.replace_extension(
                options.command == Command::EmitAssembly ? ".s" : ".ll");
        }

        if (options.command == Command::EmitAssembly) {
            if (outputPath.extension() != ".s") {
                std::cerr << "Erro: a saída Assembly deve usar a extensão .s\n";
                return 2;
            }
            return writeAssembly(program, options.input.stem().string(),
                                 outputPath, options.target);
        }

        if (outputPath.extension() != ".ll") {
            std::cerr << "Erro: a saída LLVM IR deve usar a extensão .ll\n";
            return 2;
        }
        return writeIR(program, options.input.stem().string(),
                       outputPath, options.target);
    } catch (const std::exception& exception) {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}
