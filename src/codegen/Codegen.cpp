#include "titanium/Codegen.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <stdexcept>
#include <string>

namespace titanium {

std::unique_ptr<llvm::Module> Codegen::generateModule(
    const Program& program,
    const std::string& moduleName,
    llvm::LLVMContext& context) const {
    auto module = std::make_unique<llvm::Module>(moduleName, context);
    module->setTargetTriple(
        llvm::Triple(llvm::sys::getDefaultTargetTriple()));

    auto* int32Type = llvm::Type::getInt32Ty(context);
    auto* bytePointerType = llvm::PointerType::getUnqual(context);
    llvm::Type* putsParameters[] = {bytePointerType};

    auto* putsType = llvm::FunctionType::get(
        int32Type, putsParameters, false);
    auto putsFunction = module->getOrInsertFunction("puts", putsType);

    auto* mainType = llvm::FunctionType::get(int32Type, false);
    auto* mainFunction = llvm::Function::Create(
        mainType,
        llvm::Function::ExternalLinkage,
        "main",
        module.get());

    auto* entry = llvm::BasicBlock::Create(context, "entry", mainFunction);
    llvm::IRBuilder<> builder(entry);

    for (const auto& statement : program.statements) {
        std::string output;
        if (const auto* print =
                dynamic_cast<const PrintStatement*>(statement.get())) {
            output = print->value;
        } else if (const auto* math =
                       dynamic_cast<const MathPrintStatement*>(statement.get())) {
            output = math->expression + "=" + std::to_string(math->result);
        } else {
            throw std::runtime_error(
                "Codegen: tipo de instrução ainda não suportado");
        }

        auto* text = builder.CreateGlobalString(
            output, "titanium.string", 0, module.get());
        builder.CreateCall(putsFunction, {text});
    }

    builder.CreateRet(llvm::ConstantInt::get(int32Type, 0));

    if (llvm::verifyModule(*module, &llvm::errs())) {
        throw std::runtime_error(
            "Codegen: o LLVM rejeitou o módulo gerado");
    }

    return module;
}

std::string Codegen::generate(const Program& program,
                              const std::string& moduleName) const {
    llvm::LLVMContext context;
    auto module = generateModule(program, moduleName, context);

    std::string ir;
    llvm::raw_string_ostream output(ir);
    module->print(output, nullptr);
    output.flush();
    return ir;
}

} // namespace titanium
