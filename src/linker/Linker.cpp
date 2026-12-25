#include "titanium/Linker.hpp"

#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/Program.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace titanium {

void Linker::linkExecutable(const std::string& objectPath,
                            const std::string& outputPath) {
    llvm::ErrorOr<std::string> linker =
        llvm::sys::findProgramByName("clang");
    if (!linker) {
        linker = llvm::sys::findProgramByName("cc");
    }
    if (!linker) {
        linker = llvm::sys::findProgramByName("gcc");
    }
    if (!linker) {
        throw std::runtime_error(
            "Linker: Clang, cc ou gcc não foi encontrado no PATH. "
            "Instale um linker compatível para gerar executáveis.");
    }

    // Argumentos separados evitam interpretação pelo shell e injeção de comandos.
    const std::vector<std::string> storage = {
        *linker, objectPath, "-o", outputPath
    };
    llvm::SmallVector<llvm::StringRef, 4> arguments;
    for (const auto& argument : storage) {
        arguments.emplace_back(argument);
    }

    std::string errorMessage;
    bool executionFailed = false;
    const int result = llvm::sys::ExecuteAndWait(
        *linker,
        arguments,
        std::nullopt,
        {},
        0,
        0,
        &errorMessage,
        &executionFailed);

    if (executionFailed || result != 0) {
        std::string details = errorMessage.empty()
            ? "código de saída " + std::to_string(result)
            : errorMessage;
        throw std::runtime_error(
            "Linker: falha ao criar '" + outputPath + "': " + details);
    }
}

} // namespace titanium
