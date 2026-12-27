#pragma once
#include <cstddef>
#include <string>
namespace titanium {
enum class TokenType { Identifier, Print, Let, Const, Import, String, Number, LeftParen, RightParen, LeftBrace, RightBrace, Colon, Plus, Minus, Star, Slash, Equal, Semicolon, Newline, EndOfFile };
struct Token { TokenType type; std::string lexeme; std::size_t line; std::size_t column; };
} // namespace titanium
