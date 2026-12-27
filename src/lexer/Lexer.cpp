#include "titanium/Lexer.hpp"

#include <cctype>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace titanium {

Lexer::Lexer(const std::string& source) : source_(source) {}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        start_ = current_;
        startLine_ = line_;
        startColumn_ = column_;
        scanToken();
    }
    tokens_.push_back({TokenType::EndOfFile, "", line_, column_});
    return tokens_;
}

bool Lexer::isAtEnd() const { return current_ >= source_.size(); }

char Lexer::advance() {
    const char c = source_[current_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return c;
}

char Lexer::peek() const {
    return isAtEnd() ? '\0' : source_[current_];
}

void Lexer::addToken(TokenType type, std::string lexeme) {
    if (lexeme.empty()) lexeme = source_.substr(start_, current_ - start_);
    tokens_.push_back({type, std::move(lexeme), startLine_, startColumn_});
}

void Lexer::scanToken() {
    const char c = advance();
    switch (c) {
        case '(':
            addToken(TokenType::LeftParen);
            return;
        case ')':
            addToken(TokenType::RightParen);
            return;
        case '{':
            addToken(TokenType::LeftBrace);
            return;
        case '}':
            addToken(TokenType::RightBrace);
            return;
        case '+':
            addToken(TokenType::Plus);
            return;
        case '-':
            addToken(TokenType::Minus);
            return;
        case '*':
            addToken(TokenType::Star);
            return;
        case '/':
            addToken(TokenType::Slash);
            return;
        case '=':
            addToken(TokenType::Equal);
            return;
        case ':':
            addToken(TokenType::Colon);
            return;
        case ';':
            addToken(TokenType::Semicolon);
            return;
        case '\n':
            addToken(TokenType::Newline);
            return;
        case ' ':
        case '\r':
        case '\t':
            return;
        case '#':
            while (!isAtEnd() && peek() != '\n') advance();
            return;
        case '"':
            scanString();
            return;
        default:
            break;
    }

    if (std::isdigit(static_cast<unsigned char>(c))) {
        while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
        addToken(TokenType::Number);
        return;
    }

    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
        while (true) {
            const char p = peek();
            if (!((p >= 'a' && p <= 'z') || (p >= 'A' && p <= 'Z') ||
                  (p >= '0' && p <= '9') || p == '_')) break;
            advance();
        }
        const std::string identifier = source_.substr(start_, current_ - start_);
        TokenType type = TokenType::Identifier;
        if (identifier == "print") type = TokenType::Print;
        else if (identifier == "let") type = TokenType::Let;
        else if (identifier == "const") type = TokenType::Const;
        else if (identifier == "import") type = TokenType::Import;
        addToken(type, identifier);
        return;
    }

    std::ostringstream out;
    out << "Caractere inesperado '" << c << "'";
    error(out.str());
}

void Lexer::scanString() {
    std::string value;
    while (!isAtEnd() && peek() != '"') {
        const char c = advance();
        if (c == '\n') error("String não pode atravessar uma linha nesta versão");
        if (c == '\\') {
            if (isAtEnd()) error("Escape incompleto na string");
            const char escaped = advance();
            switch (escaped) {
                case 'n': value.push_back('\n'); break;
                case 't': value.push_back('\t'); break;
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                default: error("Sequência de escape não suportada");
            }
        } else {
            value.push_back(c);
        }
    }
    if (isAtEnd()) error("String não terminada");
    advance();
    tokens_.push_back({TokenType::String, std::move(value), startLine_, startColumn_});
}

[[noreturn]] void Lexer::error(const std::string& message) const {
    throw std::runtime_error("Lexer: " + message + " (linha " +
                             std::to_string(startLine_) + ", coluna " +
                             std::to_string(startColumn_) + ")");
}

} // namespace titanium
