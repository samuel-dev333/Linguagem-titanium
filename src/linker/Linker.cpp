#include "titanium/Linker.hpp"

#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Program.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace titanium {
namespace {

std::string environmentValue(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string(value);
}

std::string resolveExecutable(const std::string& requested) {
    if (requested.empty()) return {};

    if (llvm::sys::fs::exists(requested)) return requested;

    auto found = llvm::sys::findProgramByName(requested);
    return found ? *found : std::string{};
}

std::string chooseLinker(const LinkerConfig& config) {
    if (!config.linker.empty()) {
        const std::string explicitPath = resolveExecutable(config.linker);
        if (explicitPath.empty()) {
            throw std::runtime_error(
                "Linker: executável informado não foi encontrado: '" +
                config.linker + "'");
        }
        return explicitPath;
    }

    // Uma variável deve conter somente o caminho/nome do executável, sem flags.
    for (const char* variable : {"TITANIUM_LINKER", "CC", "CXX"}) {
        const std::string requested = environmentValue(variable);
        if (!requested.empty()) {
            const std::string resolved = resolveExecutable(requested);
            if (!resolved.empty()) return resolved;
        }
    }

    for (const char* candidate : {"clang", "cc", "gcc"}) {
        const std::string resolved = resolveExecutable(candidate);
        if (!resolved.empty()) return resolved;
    }
    return {};
}

} // namespace

void Linker::linkExecutable(const std::string& objectPath,
                            const std::string& outputPath,
                            const LinkerConfig& config) {
    const std::string linkerPath = chooseLinker(config);
    if (linkerPath.empty()) {
        throw std::runtime_error(
            "Linker: nenhum driver foi encontrado. Informe --linker ou configure "
            "TITANIUM_LINKER, CC, CXX ou PATH.");
    }

    std::string sysroot = config.sysroot;
    if (sysroot.empty()) sysroot = environmentValue("TITANIUM_SYSROOT");
    if (sysroot.empty()) sysroot = environmentValue("SYSROOT");

    std::vector<std::string> storage;
    storage.reserve(8 + config.arguments.size());
    storage.push_back(linkerPath);
    const std::string linkerName = std::filesystem::path(linkerPath).filename().string();
    const bool isClangDriver = linkerName.find("clang") != std::string::npos;
    const bool rawBinary = std::find(config.arguments.begin(), config.arguments.end(), "--oformat=binary") != config.arguments.end();
    if (rawBinary && !isClangDriver && linkerName.find("ld.lld") == std::string::npos) {
        throw std::runtime_error("Linker: --oformat=binary requer Clang/LLD ou ld.lld.");
    }
    if (rawBinary && isClangDriver) storage.push_back("-fuse-ld=lld");
    if (isClangDriver && !config.targetTriple.empty()) {
        storage.push_back("--target=" + config.targetTriple);
    }
    if (!sysroot.empty()) {
        storage.push_back("--sysroot=" + sysroot);
    }
    for (const auto& argument : config.arguments) {
        if (argument == "--oformat=binary" && isClangDriver) {
            storage.push_back("-Wl,--oformat=binary");
        } else {
            storage.push_back(argument);
        }
    }
    storage.push_back(objectPath);
    storage.push_back("-o");
    storage.push_back(outputPath);

    llvm::SmallVector<llvm::StringRef, 16> arguments;
    for (const auto& argument : storage) arguments.emplace_back(argument);

    std::string errorMessage;
    bool executionFailed = false;
    const int result = llvm::sys::ExecuteAndWait(
        linkerPath, arguments, std::nullopt, {}, 0, 0,
        &errorMessage, &executionFailed);

    if (executionFailed || result != 0) {
        const std::string details = errorMessage.empty()
            ? "código de saída " + std::to_string(result)
            : errorMessage;
        throw std::runtime_error(
            "Linker: falha ao criar '" + outputPath + "': " + details);
    }
}

} // namespace titanium
