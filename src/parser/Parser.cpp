#include "titanium/Parser.hpp"

#include <stdexcept>

namespace titanium {

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {
    if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile) {
        throw std::invalid_argument("Parser requer token EndOfFile no final");
    }
}

Program Parser::parseProgram() {
    Program program;
    while (!check(TokenType::EndOfFile)) {
        while (match(TokenType::Newline)) {
        }
        if (check(TokenType::EndOfFile)) break;

        program.statements.push_back(parseStatement());

        if (match(TokenType::Semicolon)) {
            while (match(TokenType::Newline)) {
            }
            continue;
        }

        if (match(TokenType::Newline)) {
            while (match(TokenType::Newline)) {
            }
            continue;
        }

        if (!check(TokenType::EndOfFile)) {
            error(peek(), "Esperada uma quebra de linha ou ';' entre instruções");
        }
    }
    return program;
}

const Token& Parser::peek() const { return tokens_[current_]; }

const Token& Parser::advance() {
    if (!check(TokenType::EndOfFile)) ++current_;
    return tokens_[current_ - 1];
}

bool Parser::check(TokenType type) const { return peek().type == type; }

bool Parser::match(TokenType type) {
    if (!check(type)) return false;
    advance();
    return true;
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    error(peek(), message);
}

std::unique_ptr<Statement> Parser::parseStatement() {
    if (match(TokenType::Print)) return parsePrint();
    error(peek(), "Instrução desconhecida; esperado 'print'");
}

std::unique_ptr<Statement> Parser::parsePrint() {
    consume(TokenType::LeftParen, "Esperado '(' depois de print");
    const Token& text = consume(TokenType::String, "Esperada uma string dentro de print");
    const std::string value = text.lexeme;
    consume(TokenType::RightParen, "Esperado ')' depois da string");
    return std::make_unique<PrintStatement>(value);
}

[[noreturn]] void Parser::error(const Token& token, const std::string& message) const {
    throw std::runtime_error("Parser: " + message + " (linha " +
                             std::to_string(token.line) + ", coluna " +
                             std::to_string(token.column) + ")");
}

} // namespace titanium
