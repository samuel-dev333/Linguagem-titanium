#include "titanium/Codegen.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/NoFolder.h>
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
namespace {

llvm::Value* emitExpression(const Expression& expression,
                            llvm::IRBuilder<llvm::NoFolder>& builder,
                            llvm::LLVMContext& context) {
    auto* integerType = llvm::Type::getInt64Ty(context);
    if (const auto* literal = dynamic_cast<const IntegerLiteral*>(&expression))
        return llvm::ConstantInt::getSigned(integerType, literal->value);
    if (const auto* grouping = dynamic_cast<const GroupingExpression*>(&expression))
        return emitExpression(*grouping->expression, builder, context);
    if (const auto* unary = dynamic_cast<const UnaryExpression*>(&expression)) {
        llvm::Value* operand = emitExpression(*unary->operand, builder, context);
        if (unary->operation == UnaryOperator::Plus) return operand;
        return builder.CreateNeg(operand, "titanium.negtmp");
    }
    if (const auto* binary = dynamic_cast<const BinaryExpression*>(&expression)) {
        llvm::Value* left = emitExpression(*binary->left, builder, context);
        llvm::Value* right = emitExpression(*binary->right, builder, context);
        switch (binary->operation) {
            case BinaryOperator::Add: return builder.CreateAdd(left, right, "titanium.addtmp");
            case BinaryOperator::Subtract: return builder.CreateSub(left, right, "titanium.subtmp");
            case BinaryOperator::Multiply: return builder.CreateMul(left, right, "titanium.multmp");
            case BinaryOperator::Divide: return builder.CreateSDiv(left, right, "titanium.divtmp");
        }
    }
    throw std::runtime_error("Codegen: nó de expressão não suportado");
}

} // namespace

std::unique_ptr<llvm::Module> Codegen::generateModule(
    const Program& program, const std::string& moduleName,
    llvm::LLVMContext& context) const {
    auto module = std::make_unique<llvm::Module>(moduleName, context);
    module->setTargetTriple(llvm::Triple(llvm::sys::getDefaultTargetTriple()));

    auto* int32Type = llvm::Type::getInt32Ty(context);
    auto* bytePointerType = llvm::PointerType::getUnqual(context);
    llvm::Type* putsParameters[] = {bytePointerType};
    auto putsFunction = module->getOrInsertFunction(
        "puts", llvm::FunctionType::get(int32Type, putsParameters, false));
    llvm::Type* printfParameters[] = {bytePointerType};
    auto printfFunction = module->getOrInsertFunction(
        "printf", llvm::FunctionType::get(int32Type, printfParameters, true));

    auto* mainFunction = llvm::Function::Create(
        llvm::FunctionType::get(int32Type, false),
        llvm::Function::ExternalLinkage, "main", module.get());
    auto* entry = llvm::BasicBlock::Create(context, "entry", mainFunction);
    llvm::IRBuilder<llvm::NoFolder> builder(entry);

    for (const auto& statement : program.statements) {
        if (const auto* print = dynamic_cast<const PrintStatement*>(statement.get())) {
            auto* text = builder.CreateGlobalString(print->value, "titanium.string", 0, module.get());
            builder.CreateCall(putsFunction, {text});
            continue;
        }
        if (const auto* math = dynamic_cast<const MathPrintStatement*>(statement.get())) {
            auto* format = builder.CreateGlobalString("%s=%lld\n", "titanium.math.format", 0, module.get());
            auto* source = builder.CreateGlobalString(math->expressionText, "titanium.math.source", 0, module.get());
            llvm::Value* value = emitExpression(*math->expression, builder, context);
            builder.CreateCall(printfFunction, {format, source, value});
            continue;
        }
        throw std::runtime_error("Codegen: tipo de instrução ainda não suportado");
    }

    builder.CreateRet(llvm::ConstantInt::get(int32Type, 0));
    if (llvm::verifyModule(*module, &llvm::errs()))
        throw std::runtime_error("Codegen: o LLVM rejeitou o módulo gerado");
    return module;
}

std::string Codegen::generate(const Program& program, const std::string& moduleName) const {
    llvm::LLVMContext context;
    auto module = generateModule(program, moduleName, context);
    std::string ir;
    llvm::raw_string_ostream output(ir);
    module->print(output, nullptr);
    output.flush();
    return ir;
}

} // namespace titanium
