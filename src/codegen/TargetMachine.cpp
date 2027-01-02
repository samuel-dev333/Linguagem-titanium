#include "titanium/TargetMachine.hpp"

#include <llvm/ADT/StringMap.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <algorithm>
#include <map>
#include <vector>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

namespace titanium {
namespace {

const std::map<std::string, std::string>& targetAliases() {
    static const std::map<std::string, std::string> aliases = {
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
    return aliases;
}

void initializeTargets() {
    static std::once_flag initialized;
    std::call_once(initialized, [] {
#ifdef TITANIUM_LLVM_ALL_TARGETS
        llvm::InitializeAllTargetInfos();
        llvm::InitializeAllTargets();
        llvm::InitializeAllTargetMCs();
        llvm::InitializeAllAsmPrinters();
        llvm::InitializeAllAsmParsers();
#else
        // Backends exigidos pela matriz multi-arquitetura Titanium.
        LLVMInitializeX86TargetInfo();
        LLVMInitializeX86Target();
        LLVMInitializeX86TargetMC();
        LLVMInitializeX86AsmPrinter();
        LLVMInitializeX86AsmParser();

        LLVMInitializeARMTargetInfo();
        LLVMInitializeARMTarget();
        LLVMInitializeARMTargetMC();
        LLVMInitializeARMAsmPrinter();
        LLVMInitializeARMAsmParser();

        LLVMInitializeAArch64TargetInfo();
        LLVMInitializeAArch64Target();
        LLVMInitializeAArch64TargetMC();
        LLVMInitializeAArch64AsmPrinter();
        LLVMInitializeAArch64AsmParser();

        LLVMInitializeRISCVTargetInfo();
        LLVMInitializeRISCVTarget();
        LLVMInitializeRISCVTargetMC();
        LLVMInitializeRISCVAsmPrinter();
        LLVMInitializeRISCVAsmParser();

        LLVMInitializeWebAssemblyTargetInfo();
        LLVMInitializeWebAssemblyTarget();
        LLVMInitializeWebAssemblyTargetMC();
        LLVMInitializeWebAssemblyAsmPrinter();
        LLVMInitializeWebAssemblyAsmParser();
#endif
    });
}

std::unique_ptr<llvm::TargetMachine> createTargetMachine(
    llvm::Module& module, const TargetConfig& config) {
    initializeTargets();

    const std::string tripleText = config.triple.empty()
        ? llvm::sys::getDefaultTargetTriple()
        : TargetMachine::resolveTriple(config.triple);
    const llvm::Triple triple(tripleText);

    std::string error;
    const llvm::Target* target = llvm::TargetRegistry::lookupTarget(triple, error);
    if (target == nullptr) {
        throw std::runtime_error(
            "LLVM: target '" + tripleText + "' indisponível nesta instalação: " + error);
    }

    llvm::TargetOptions options;
    std::string cpu = config.cpu.empty() ? "generic" : config.cpu;
    std::string features = config.features;
    const bool nativeHostBuild = config.triple.empty() &&
        (config.cpu.empty() || config.cpu == "generic");
    if (nativeHostBuild) {
        const llvm::StringRef hostCPU = llvm::sys::getHostCPUName();
        if (!hostCPU.empty()) cpu = hostCPU.str();
        if (features.empty()) {
            const auto hostFeatures = llvm::sys::getHostCPUFeatures();
            std::vector<std::string> detected;
            detected.reserve(hostFeatures.size());
            for (const auto& feature : hostFeatures) {
                detected.push_back(std::string(feature.getValue() ? "+" : "-") +
                                   feature.getKey().str());
            }
            std::sort(detected.begin(), detected.end());
            for (const auto& feature : detected) {
                if (!features.empty()) features += ",";
                features += feature;
            }
        }
    }
    // Android e Linux exigem código independente de posição para executáveis PIE.
    // Além do modelo de relocação da TargetMachine, grave os níveis PIC/PIE no IR:
    // passes LLVM posteriores também consultam esses module flags.
    const bool isAndroidTarget =
        tripleText.find("android") != std::string::npos ||
        tripleText.find("androideabi") != std::string::npos;
    std::optional<llvm::Reloc::Model> relocationModel;
    if (triple.isOSLinux() || isAndroidTarget) {
        relocationModel = llvm::Reloc::PIC_;
        module.setPICLevel(llvm::PICLevel::SmallPIC);
        if (isAndroidTarget) {
            module.setPIELevel(llvm::PIELevel::Small);
        }
    }

    auto machine = std::unique_ptr<llvm::TargetMachine>(target->createTargetMachine(
        triple, cpu, features, options, relocationModel,
        std::nullopt, llvm::CodeGenOptLevel::Aggressive));

    if (!machine) {
        throw std::runtime_error(
            "LLVM: não foi possível criar TargetMachine para '" + tripleText + "'");
    }

    module.setTargetTriple(triple);
    module.setDataLayout(machine->createDataLayout());
    return machine;
}

void emitFile(llvm::Module& module, const std::string& path,
              llvm::CodeGenFileType type, const char* kind,
              const TargetConfig& config) {
    auto machine = createTargetMachine(module, config);

    std::error_code error;
    llvm::raw_fd_ostream output(path, error, llvm::sys::fs::OF_None);
    if (error) {
        throw std::runtime_error(std::string("Não foi possível criar ") + kind +
                                 " '" + path + "': " + error.message());
    }

    llvm::legacy::PassManager passes;
    if (machine->addPassesToEmitFile(passes, output, nullptr, type)) {
        throw std::runtime_error(std::string("LLVM: target não oferece emissão de ") + kind);
    }

    passes.run(module);
    output.flush();
    if (output.has_error()) {
        throw std::runtime_error(std::string("LLVM: falha ao gravar ") + kind +
                                 " '" + path + "'");
    }
}

} // namespace

std::vector<std::string> TargetMachine::supportedTargets() {
    std::vector<std::string> result;
    result.reserve(targetAliases().size());
    for (const auto& entry : targetAliases()) result.push_back(entry.first);
    return result;
}

std::string TargetMachine::resolveTriple(const std::string& target) {
    const auto found = targetAliases().find(target);
    return found == targetAliases().end() ? target : found->second;
}

void TargetMachine::emitObject(llvm::Module& module,
                               const std::string& outputPath,
                               const TargetConfig& config) {
    emitFile(module, outputPath, llvm::CodeGenFileType::ObjectFile,
             "objeto", config);
}

void TargetMachine::emitAssembly(llvm::Module& module,
                                 const std::string& outputPath,
                                 const TargetConfig& config) {
    emitFile(module, outputPath, llvm::CodeGenFileType::AssemblyFile,
             "Assembly", config);
}

} // namespace titanium
