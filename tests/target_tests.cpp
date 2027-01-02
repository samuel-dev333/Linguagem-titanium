#include "titanium/TargetMachine.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

int validateElfObject(const std::string& alias,
                             unsigned char expectedClass,
                             std::uint16_t expectedMachine) {
    const auto outputPath = std::filesystem::temp_directory_path() /
        ("titanium-" + alias + ".o");
    std::error_code removeError;
    std::filesystem::remove(outputPath, removeError);

    llvm::LLVMContext context;
    llvm::Module module(alias, context);
    auto* returnType = llvm::Type::getInt32Ty(context);
    auto* functionType = llvm::FunctionType::get(returnType, false);
    auto* function = llvm::Function::Create(
        functionType, llvm::GlobalValue::ExternalLinkage, "main", module);
    auto* entry = llvm::BasicBlock::Create(context, "entry", function);
    llvm::IRBuilder<> builder(entry);
    builder.CreateRet(llvm::ConstantInt::get(returnType, 0));

    titanium::TargetConfig config;
    config.triple = alias;
    try {
        titanium::TargetMachine::emitObject(module, outputPath.string(), config);
    } catch (const std::exception& error) {
        std::cerr << "target_tests: falha ao emitir ELF para " << alias
                  << ": " << error.what() << '\n';
        return 1;
    }

    unsigned char header[20] = {};
    std::ifstream object(outputPath, std::ios::binary);
    object.read(reinterpret_cast<char*>(header), sizeof(header));
    const auto bytesRead = object.gcount();
    object.close();
    std::filesystem::remove(outputPath, removeError);

    const std::uint16_t machine = static_cast<std::uint16_t>(header[18]) |
        (static_cast<std::uint16_t>(header[19]) << 8);
    const bool valid = bytesRead == static_cast<std::streamsize>(sizeof(header)) &&
        header[0] == 0x7f && header[1] == 'E' &&
        header[2] == 'L' && header[3] == 'F' &&
        header[4] == expectedClass && header[5] == 1 &&
        machine == expectedMachine;

    if (!valid) {
        std::cerr << "target_tests: cabeçalho ELF inválido para " << alias
                  << " (class=" << static_cast<unsigned int>(header[4])
                  << ", machine=" << machine << ")\n";
        return 2;
    }
    const int riscvResult = validateElfObject("linux-riscv64", 2, 243);\n    if (riscvResult != 0) return 20 + riscvResult;\n    const int wasmResult = validateWasmObject();\n    if (wasmResult != 0) return 30 + wasmResult;\n    return 0;\n}


int validateWasmObject() {
    const auto outputPath = std::filesystem::temp_directory_path() / "titanium-wasm32.o";
    std::error_code removeError;
    std::filesystem::remove(outputPath, removeError);
    llvm::LLVMContext context;
    llvm::Module module("wasm32-wasi", context);
    auto* type = llvm::FunctionType::get(llvm::Type::getInt32Ty(context), false);
    auto* fn = llvm::Function::Create(type, llvm::GlobalValue::ExternalLinkage, "main", module);
    auto* block = llvm::BasicBlock::Create(context, "entry", fn);
    llvm::IRBuilder<> builder(block);
    builder.CreateRet(llvm::ConstantInt::get(llvm::Type::getInt32Ty(context), 0));
    titanium::TargetConfig config;
    config.triple = "wasm32-wasi";
    try {
        titanium::TargetMachine::emitObject(module, outputPath.string(), config);
    } catch (const std::exception& error) {
        std::cerr << "target_tests: falha WebAssembly: " << error.what() << '\\n';
        return 1;
    }
    unsigned char magic[4] = {};
    std::ifstream input(outputPath, std::ios::binary);
    input.read(reinterpret_cast<char*>(magic), sizeof(magic));
    const bool valid = input.gcount() == 4 && magic[0] == 0x00 &&
        magic[1] == 0x61 && magic[2] == 0x73 && magic[3] == 0x6d;
    input.close();
    std::filesystem::remove(outputPath, removeError);
    if (!valid) {
        std::cerr << "target_tests: cabeçalho WebAssembly inválido\\n";
        return 2;
    }
    return 0;
}

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::string>> expected = {
        {"linux-x86", "i386-unknown-linux-gnu"},
        {"linux-x86_64", "x86_64-unknown-linux-gnu"},
        {"linux-arm64", "aarch64-unknown-linux-gnu"},
        {"linux-armv7", "armv7-unknown-linux-gnueabihf"},
        {"linux-riscv64", "riscv64-unknown-linux-gnu"},
        {"wasm32-wasi", "wasm32-unknown-wasi"},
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

    const std::string customTriple = "powerpc64le-unknown-linux-gnu";
    if (titanium::TargetMachine::resolveTriple(customTriple) != customTriple) {
        std::cerr << "target_tests: triple LLVM explícito foi alterado\n";
        return 3;
    }

    struct ElfExpectation {
        const char* alias;
        unsigned char elfClass;
        std::uint16_t machine;
    };
    const std::vector<ElfExpectation> androidObjects = {
        {"android-arm64", 2, 183}, // ELF64 / EM_AARCH64
        {"android-armv7", 1, 40},  // ELF32 / EM_ARM
        {"android-x86", 1, 3},     // ELF32 / EM_386
        {"android-x86_64", 2, 62}  // ELF64 / EM_X86_64
    };

    for (const auto& item : androidObjects) {
        const int result = validateElfObject(
            item.alias, item.elfClass, item.machine);
        if (result != 0) return 3 + result;
    }

    const int linuxArmv7Result = validateElfObject("linux-armv7", 1, 40);
    if (linuxArmv7Result != 0) return 6 + linuxArmv7Result;

    return 0;
}
