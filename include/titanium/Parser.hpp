#pragma once
#include "titanium/AST.hpp"
#include "titanium/Token.hpp"
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
namespace titanium {
class Parser {
public:
 explicit Parser(const std::vector<Token>& tokens);
 Program parseProgram();
private:
 const std::vector<Token>& tokens_; std::size_t current_ = 0;
 std::unordered_set<std::string> declaredVariables_;
 const Token& peek() const; const Token& advance(); bool check(TokenType type) const; bool match(TokenType type);
 const Token& consume(TokenType type, const std::string& message);
 std::unique_ptr<Statement> parseStatement(); std::unique_ptr<Statement> parseImport(); std::unique_ptr<Statement> parsePrint();
 std::unique_ptr<Statement> parseVariableDeclaration(bool isConstant);
 std::unique_ptr<Expression> parseExpression(); std::unique_ptr<Expression> parseTerm();
 std::unique_ptr<Expression> parseUnary(); std::unique_ptr<Expression> parsePrimary();
 std::string expressionText(const Expression& expression) const;
 [[noreturn]] void error(const Token& token, const std::string& message) const;
};
} // namespace titanium
