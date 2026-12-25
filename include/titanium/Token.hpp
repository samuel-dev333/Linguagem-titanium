#pragma once

#include <cstddef>
#include <string>

namespace titanium {

enum class TokenType {
    Identifier,
    Print,
    String,
    LeftParen,
    RightParen,
    Semicolon,
    EndOfFile
};

struct Token {
    TokenType type;
    std::string lexeme;
    std::size_t line;
    std::size_t column;
};

} // namespace titanium
