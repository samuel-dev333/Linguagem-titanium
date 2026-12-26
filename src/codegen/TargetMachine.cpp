#include "titanium/TargetMachine.hpp"

#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Triple.h>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace titanium {

void TargetMachine::emitObject(llvm::Module& module,
                               const std::string& outputPath) {
    if (llvm::InitializeNativeTarget()) {
        throw std::runtime_error(
            "LLVM: não foi possível inicializar o target nativo");
    }
    if (llvm::InitializeNativeTargetAsmPrinter()) {
        throw std::runtime_error(
            "LLVM: não foi possível inicializar o assembler printer nativo");
    }

    const llvm::Triple targetTriple(
        llvm::sys::getDefaultTargetTriple());
    std::string targetError;
    const llvm::Target* target =
        llvm::TargetRegistry::lookupTarget(targetTriple, targetError);
    if (target == nullptr) {
        throw std::runtime_error(
            "LLVM: target nativo indisponível: " + targetError);
    }

    llvm::TargetOptions options;
    std::unique_ptr<llvm::TargetMachine> machine(
        target->createTargetMachine(
            targetTriple,
            "generic",
            "",
            options,
            std::optional<llvm::Reloc::Model>{llvm::Reloc::PIC_},
            std::nullopt,
            llvm::CodeGenOptLevel::Aggressive));

    if (!machine) {
        throw std::runtime_error(
            "LLVM: não foi possível criar a máquina de destino");
    }

    module.setTargetTriple(targetTriple);
    module.setDataLayout(machine->createDataLayout());

    std::error_code fileError;
    llvm::raw_fd_ostream output(
        outputPath, fileError, llvm::sys::fs::OF_None);
    if (fileError) {
        throw std::runtime_error(
            "Não foi possível criar o objeto '" + outputPath +
            "': " + fileError.message());
    }

    llvm::legacy::PassManager passes;
    if (machine->addPassesToEmitFile(
            passes, output, nullptr, llvm::CodeGenFileType::ObjectFile)) {
        throw std::runtime_error(
            "LLVM: o target atual não oferece emissão de arquivos objeto");
    }

    passes.run(module);
    output.flush();
    if (output.has_error()) {
        throw std::runtime_error(
            "LLVM: falha ao gravar o arquivo objeto '" + outputPath + "'");
    }
}

} // namespace titanium
