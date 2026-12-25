#pragma once

#include "titanium/Token.hpp"

#include <string>
#include <vector>

namespace titanium {

class Lexer {
public:
    explicit Lexer(const std::string& source);
    std::vector<Token> scanTokens();

private:
    const std::string& source_;
    std::vector<Token> tokens_;
    std::size_t start_ = 0;
    std::size_t current_ = 0;
    std::size_t line_ = 1;
    std::size_t column_ = 1;
    std::size_t startLine_ = 1;
    std::size_t startColumn_ = 1;

    bool isAtEnd() const;
    char advance();
    char peek() const;
    void addToken(TokenType type, std::string lexeme = {});
    void scanToken();
    void scanString();
    [[noreturn]] void error(const std::string& message) const;
};

} // namespace titanium
