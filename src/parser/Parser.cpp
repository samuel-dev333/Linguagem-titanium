#include "titanium/Parser.hpp"
#include "titanium/Lexer.hpp"
#include <filesystem>
#include <stdexcept>
#include <utility>
namespace titanium {
Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {
 if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile) throw std::invalid_argument("Parser requer token EndOfFile no final");
}
Program Parser::parseProgram() {
 Program p;
 bool sawNonImportStatement = false;
 while (!check(TokenType::EndOfFile)) {
  while (match(TokenType::Newline)) {}
  if (check(TokenType::EndOfFile)) break;
  if (check(TokenType::Import) && sawNonImportStatement)
   error(peek(), "As instruções import devem aparecer antes das demais instruções");
  const bool isImport = check(TokenType::Import);
  p.statements.push_back(parseStatement());
  consume(TokenType::Semicolon, "Esperado ';' no final da instrução");
  if (!isImport) sawNonImportStatement = true;
  while (match(TokenType::Newline)) {}
 }
 return p;
}
const Token& Parser::peek() const { return tokens_[current_]; }
const Token& Parser::advance() { if (!check(TokenType::EndOfFile)) ++current_; return tokens_[current_-1]; }
bool Parser::check(TokenType t) const { return peek().type==t; }
bool Parser::match(TokenType t) { if (!check(t)) return false; advance(); return true; }
const Token& Parser::consume(TokenType t,const std::string& m) { if(check(t)) return advance(); error(peek(),m); }
std::unique_ptr<Statement> Parser::parseStatement() {
 if(match(TokenType::Import)) return parseImport();
 if(match(TokenType::Print)) return parsePrint();
 if(match(TokenType::Let)) return parseVariableDeclaration(false);
 if(match(TokenType::Const)) return parseVariableDeclaration(true);
 error(peek(),"Instrução desconhecida; esperado 'import', 'print', 'let' ou 'const'");
}
std::unique_ptr<Statement> Parser::parseImport() {
 const Token& path=consume(TokenType::String,"Esperado o caminho entre aspas depois de import");
 if(path.lexeme.empty()) error(path,"O caminho do módulo não pode estar vazio");
 if(std::filesystem::path(path.lexeme).extension() != ".ti") error(path,"Módulos Titanium devem usar a extensão .ti");
 return std::make_unique<ImportStatement>(path.lexeme);
}
std::unique_ptr<Statement> Parser::parseVariableDeclaration(bool constant) {
 const Token& name=consume(TokenType::Identifier,"Esperado o nome da variável");
 if(declaredVariables_.count(name.lexeme)) error(name,"Variável '"+name.lexeme+"' já foi declarada");
 consume(TokenType::Colon,"Esperado ':' antes do tipo");
 const Token& type=consume(TokenType::Identifier,"Esperado o tipo da variável");
 if(type.lexeme!="i64") error(type,"Tipo '"+type.lexeme+"' ainda não é suportado; use i64 nesta etapa");
 consume(TokenType::Equal,"Esperado '=' antes do valor inicial");
 auto value=parseExpression();
 declaredVariables_.insert(name.lexeme);
 return std::make_unique<VariableDeclarationStatement>(name.lexeme,type.lexeme,constant,std::move(value));
}
std::unique_ptr<Statement> Parser::parsePrint() {
 if(match(TokenType::LeftParen)) {
  const Token& t=consume(TokenType::String,"Esperada uma string dentro de print(...)");
  std::string value=t.lexeme; consume(TokenType::RightParen,"Esperado ')' depois da string");
  return std::make_unique<PrintStatement>(value);
 }
 if(match(TokenType::LeftBrace)) {
  if (check(TokenType::String)) {
   const Token& textTemplate = advance();
   if (textTemplate.lexeme.empty() || textTemplate.lexeme.back() != '=') {
    error(textTemplate, "A string de cálculo dentro de print{...} deve terminar com '='");
   }

   const std::string expressionSource =
       textTemplate.lexeme.substr(0, textTemplate.lexeme.size() - 1);
   if (expressionSource.empty()) {
    error(textTemplate, "A expressão interpolada não pode estar vazia");
   }

   Lexer expressionLexer(expressionSource);
   const auto expressionTokens = expressionLexer.scanTokens();
   Parser expressionParser(expressionTokens);
   expressionParser.declaredVariables_ = declaredVariables_;
   auto expression = expressionParser.parseExpression();
   if (!expressionParser.check(TokenType::EndOfFile)) {
    expressionParser.error(expressionParser.peek(),
                           "Conteúdo inesperado depois da expressão interpolada");
   }

   const auto source = expressionParser.expressionText(*expression);
   consume(TokenType::RightBrace,
           "Esperado '}' depois da string de cálculo");
   return std::make_unique<MathPrintStatement>(
       source, std::move(expression));
  }

 }
 error(peek(),"Cálculos em print{...} exigem uma string entre aspas duplas terminada em '='");
}
std::unique_ptr<Expression> Parser::parseExpression() {
 auto left=parseTerm();
 while(check(TokenType::Plus)||check(TokenType::Minus)) {
  auto op=advance().type; auto right=parseTerm();
  left=std::make_unique<BinaryExpression>(op==TokenType::Plus?BinaryOperator::Add:BinaryOperator::Subtract,std::move(left),std::move(right));
 }
 return left;
}
std::unique_ptr<Expression> Parser::parseTerm() {
 auto left=parseUnary();
 while(check(TokenType::Star)||check(TokenType::Slash)) {
  auto op=advance().type; auto right=parseUnary();
  if(op==TokenType::Slash) {
   const Expression* candidate=right.get();
   if(auto* u=dynamic_cast<const UnaryExpression*>(candidate)) if(u->operation==UnaryOperator::Minus) candidate=u->operand.get();
   if(auto* n=dynamic_cast<const IntegerLiteral*>(candidate)) if(n->value==0) error(peek(),"Divisão por zero");
  }
  left=std::make_unique<BinaryExpression>(op==TokenType::Star?BinaryOperator::Multiply:BinaryOperator::Divide,std::move(left),std::move(right));
 }
 return left;
}
std::unique_ptr<Expression> Parser::parseUnary() {
 if(match(TokenType::Plus)) return std::make_unique<UnaryExpression>(UnaryOperator::Plus,parseUnary());
 if(match(TokenType::Minus)) return std::make_unique<UnaryExpression>(UnaryOperator::Minus,parseUnary());
 return parsePrimary();
}
std::unique_ptr<Expression> Parser::parsePrimary() {
 if(match(TokenType::Number)) {
  const Token& n=tokens_[current_-1];
  try { std::size_t used=0; auto value=std::stoll(n.lexeme,&used); if(used!=n.lexeme.size()) error(n,"Número inteiro inválido"); return std::make_unique<IntegerLiteral>(static_cast<std::int64_t>(value)); }
  catch(const std::exception&) { error(n,"Número inteiro fora do limite de 64 bits"); }
 }
 if(match(TokenType::Identifier)) {
  const Token& id=tokens_[current_-1];
  if(!declaredVariables_.count(id.lexeme)) error(id,"Variável '"+id.lexeme+"' não foi declarada antes do uso");
  return std::make_unique<VariableExpression>(id.lexeme);
 }
 if(match(TokenType::LeftParen)) { auto e=parseExpression(); consume(TokenType::RightParen,"Esperado ')' na expressão matemática"); return std::make_unique<GroupingExpression>(std::move(e)); }
 error(peek(),"Esperado número, variável ou '(' na expressão matemática");
}
std::string Parser::expressionText(const Expression& e) const {
 if(auto* n=dynamic_cast<const IntegerLiteral*>(&e)) return std::to_string(n->value);
 if(auto* v=dynamic_cast<const VariableExpression*>(&e)) return v->name;
 if(auto* g=dynamic_cast<const GroupingExpression*>(&e)) return "("+expressionText(*g->expression)+")";
 if(auto* u=dynamic_cast<const UnaryExpression*>(&e)) return std::string(u->operation==UnaryOperator::Minus?"-":"+")+expressionText(*u->operand);
 if(auto* b=dynamic_cast<const BinaryExpression*>(&e)) {
  std::string op; switch(b->operation) { case BinaryOperator::Add:op="+";break; case BinaryOperator::Subtract:op="-";break; case BinaryOperator::Multiply:op="*";break; case BinaryOperator::Divide:op="/";break; }
  return expressionText(*b->left)+op+expressionText(*b->right);
 }
 throw std::runtime_error("Parser: nó de expressão desconhecido");
}
[[noreturn]] void Parser::error(const Token& t,const std::string& m) const {
 throw std::runtime_error("Parser: "+m+" (linha "+std::to_string(t.line)+", coluna "+std::to_string(t.column)+")");
}
} // namespace titanium
