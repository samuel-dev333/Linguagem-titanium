#pragma once

#include "titanium/AST.hpp"
#include "titanium/Token.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace titanium {

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);
    Program parseProgram();

private:
    struct ParsedExpression {
        std::string text;
        std::int64_t value;
    };

    const std::vector<Token>& tokens_;
    std::size_t current_ = 0;

    const Token& peek() const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    const Token& consume(TokenType type, const std::string& message);
    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Statement> parsePrint();
    ParsedExpression parseExpression();
    ParsedExpression parseTerm();
    ParsedExpression parseUnary();
    ParsedExpression parsePrimary();
    [[noreturn]] void error(const Token& token, const std::string& message) const;
};

} // namespace titanium
