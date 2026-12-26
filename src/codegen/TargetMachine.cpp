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

namespace {

std::unique_ptr<llvm::TargetMachine> createNativeTargetMachine() {
    if (llvm::InitializeNativeTarget()) {
        throw std::runtime_error("LLVM: não foi possível inicializar o target nativo");
    }
    if (llvm::InitializeNativeTargetAsmPrinter()) {
        throw std::runtime_error("LLVM: não foi possível inicializar o assembler printer nativo");
    }
    const llvm::Triple triple(llvm::sys::getDefaultTargetTriple());
    std::string error;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(triple, error);
    if (target == nullptr) throw std::runtime_error("LLVM: target nativo indisponível: " + error);
    llvm::TargetOptions options;
    auto machine = std::unique_ptr<llvm::TargetMachine>(target->createTargetMachine(
        triple, "generic", "", options,
        std::optional<llvm::Reloc::Model>{llvm::Reloc::PIC_},
        std::nullopt, llvm::CodeGenOptLevel::Aggressive));
    if (!machine) throw std::runtime_error("LLVM: não foi possível criar a máquina de destino");
    return machine;
}

void emitNativeFile(llvm::Module& module, const std::string& path,
                    llvm::CodeGenFileType type, const char* kind) {
    auto machine = createNativeTargetMachine();
    const llvm::Triple triple(llvm::sys::getDefaultTargetTriple());
    module.setTargetTriple(triple);
    module.setDataLayout(machine->createDataLayout());
    std::error_code error;
    llvm::raw_fd_ostream output(path, error, llvm::sys::fs::OF_None);
    if (error) throw std::runtime_error(std::string("Não foi possível criar ") + kind +
                                        " '" + path + "': " + error.message());
    llvm::legacy::PassManager passes;
    if (machine->addPassesToEmitFile(passes, output, nullptr, type))
        throw std::runtime_error(std::string("LLVM: target não oferece emissão de ") + kind);
    passes.run(module);
    output.flush();
    if (output.has_error())
        throw std::runtime_error(std::string("LLVM: falha ao gravar ") + kind + " '" + path + "'");
}

} // namespace

void TargetMachine::emitObject(llvm::Module& module, const std::string& outputPath) {
    emitNativeFile(module, outputPath, llvm::CodeGenFileType::ObjectFile, "objeto");
}

void TargetMachine::emitAssembly(llvm::Module& module, const std::string& outputPath) {
    emitNativeFile(module, outputPath, llvm::CodeGenFileType::AssemblyFile, "Assembly");
}

} // namespace titanium
