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
#include <unordered_map>
namespace titanium {
namespace {
using VariableStorage = std::unordered_map<std::string, llvm::AllocaInst*>;
llvm::Value* emitExpression(const Expression& e, llvm::IRBuilder<llvm::NoFolder>& b,
                            llvm::LLVMContext& c, const VariableStorage& vars) {
 auto* i64=llvm::Type::getInt64Ty(c);
 if(auto* n=dynamic_cast<const IntegerLiteral*>(&e)) return llvm::ConstantInt::getSigned(i64,n->value);
 if(auto* v=dynamic_cast<const VariableExpression*>(&e)) {
  auto it=vars.find(v->name); if(it==vars.end()) throw std::runtime_error("Codegen: variável não encontrada: "+v->name);
  return b.CreateLoad(i64,it->second,v->name+".value");
 }
 if(auto* g=dynamic_cast<const GroupingExpression*>(&e)) return emitExpression(*g->expression,b,c,vars);
 if(auto* u=dynamic_cast<const UnaryExpression*>(&e)) {
  auto* value=emitExpression(*u->operand,b,c,vars);
  return u->operation==UnaryOperator::Plus?value:b.CreateNeg(value,"titanium.negtmp");
 }
 if(auto* x=dynamic_cast<const BinaryExpression*>(&e)) {
  auto* l=emitExpression(*x->left,b,c,vars); auto* r=emitExpression(*x->right,b,c,vars);
  switch(x->operation) {
   case BinaryOperator::Add:return b.CreateAdd(l,r,"titanium.addtmp");
   case BinaryOperator::Subtract:return b.CreateSub(l,r,"titanium.subtmp");
   case BinaryOperator::Multiply:return b.CreateMul(l,r,"titanium.multmp");
   case BinaryOperator::Divide:return b.CreateSDiv(l,r,"titanium.divtmp");
  }
 }
 throw std::runtime_error("Codegen: nó de expressão não suportado");
}
}
std::unique_ptr<llvm::Module> Codegen::generateModule(const Program& p,const std::string& name,llvm::LLVMContext& c) const {
 auto m=std::make_unique<llvm::Module>(name,c); m->setTargetTriple(llvm::Triple(llvm::sys::getDefaultTargetTriple()));
 auto* i32=llvm::Type::getInt32Ty(c); auto* i64=llvm::Type::getInt64Ty(c); auto* ptr=llvm::PointerType::getUnqual(c);
 llvm::Type* putsArgs[]={ptr}; auto puts=m->getOrInsertFunction("puts",llvm::FunctionType::get(i32,putsArgs,false));
 llvm::Type* printfArgs[]={ptr}; auto printf=m->getOrInsertFunction("printf",llvm::FunctionType::get(i32,printfArgs,true));
 auto* fn=llvm::Function::Create(llvm::FunctionType::get(i32,false),llvm::Function::ExternalLinkage,"main",m.get());
 auto* entry=llvm::BasicBlock::Create(c,"entry",fn); llvm::IRBuilder<llvm::NoFolder> b(entry); VariableStorage vars;
 for(const auto& s:p.statements) {
  if (dynamic_cast<const ImportStatement*>(s.get()))
   throw std::runtime_error("Codegen: import não resolvido; use o carregador de módulos do titc");
  if(auto* d=dynamic_cast<const VariableDeclarationStatement*>(s.get())) {
   auto* initial=emitExpression(*d->initializer,b,c,vars);
   auto* slot=b.CreateAlloca(i64,nullptr,d->name); b.CreateStore(initial,slot); vars.emplace(d->name,slot); continue;
  }
  if(auto* text=dynamic_cast<const PrintStatement*>(s.get())) {
   auto* str=b.CreateGlobalString(text->value,"titanium.string",0,m.get()); b.CreateCall(puts,{str}); continue;
  }
  if(auto* math=dynamic_cast<const MathPrintStatement*>(s.get())) {
   auto* format=b.CreateGlobalString("%s=%lld\n","titanium.math.format",0,m.get());
   auto* source=b.CreateGlobalString(math->expressionText,"titanium.math.source",0,m.get());
   auto* value=emitExpression(*math->expression,b,c,vars); b.CreateCall(printf,{format,source,value}); continue;
  }
  throw std::runtime_error("Codegen: tipo de instrução ainda não suportado");
 }
 b.CreateRet(llvm::ConstantInt::get(i32,0));
 if(llvm::verifyModule(*m,&llvm::errs())) throw std::runtime_error("Codegen: o LLVM rejeitou o módulo gerado");
 return m;
}
std::string Codegen::generate(const Program& p,const std::string& name) const {
 llvm::LLVMContext c; auto m=generateModule(p,name,c); std::string ir; llvm::raw_string_ostream out(ir); m->print(out,nullptr); out.flush(); return ir;
}
} // namespace titanium
