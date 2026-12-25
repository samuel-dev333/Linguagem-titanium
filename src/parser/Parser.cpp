#include "titanium/Parser.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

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
        consume(TokenType::Semicolon,
                "Esperado ';' no final da instrução");

        while (match(TokenType::Newline)) {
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
    if (match(TokenType::LeftParen)) {
        const Token& text = consume(TokenType::String,
                                    "Esperada uma string dentro de print(...)");
        const std::string value = text.lexeme;
        consume(TokenType::RightParen, "Esperado ')' depois da string");
        return std::make_unique<PrintStatement>(value);
    }

    if (match(TokenType::LeftBrace)) {
        ParsedExpression expression = parseExpression();
        consume(TokenType::Equal,
                "Esperado '=' depois da expressão matemática");
        consume(TokenType::RightBrace,
                "Esperado '}' depois do sinal '='");
        return std::make_unique<MathPrintStatement>(
            std::move(expression.text), expression.value);
    }

    error(peek(), "Esperado '(' para texto ou '{' para cálculo depois de print");
}

Parser::ParsedExpression Parser::parseExpression() {
    ParsedExpression left = parseTerm();

    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        const TokenType operation = advance().type;
        ParsedExpression right = parseTerm();
        std::int64_t result = 0;

        const bool overflow = operation == TokenType::Plus
            ? __builtin_add_overflow(left.value, right.value, &result)
            : __builtin_sub_overflow(left.value, right.value, &result);
        if (overflow) error(peek(), "Resultado matemático excede o limite de inteiro de 64 bits");

        left.text += operation == TokenType::Plus ? "+" : "-";
        left.text += right.text;
        left.value = result;
    }

    return left;
}

Parser::ParsedExpression Parser::parseTerm() {
    ParsedExpression left = parseUnary();

    while (check(TokenType::Star) || check(TokenType::Slash)) {
        const TokenType operation = advance().type;
        ParsedExpression right = parseUnary();
        std::int64_t result = 0;

        if (operation == TokenType::Star) {
            if (__builtin_mul_overflow(left.value, right.value, &result)) {
                error(peek(), "Resultado matemático excede o limite de inteiro de 64 bits");
            }
            left.text += "*";
        } else {
            if (right.value == 0) error(peek(), "Divisão por zero");
            if (left.value == std::numeric_limits<std::int64_t>::min() &&
                right.value == -1) {
                error(peek(), "Resultado matemático excede o limite de inteiro de 64 bits");
            }
            result = left.value / right.value;
            left.text += "/";
        }

        left.text += right.text;
        left.value = result;
    }

    return left;
}

Parser::ParsedExpression Parser::parseUnary() {
    if (match(TokenType::Plus)) {
        ParsedExpression value = parseUnary();
        value.text = "+" + value.text;
        return value;
    }

    if (match(TokenType::Minus)) {
        ParsedExpression value = parseUnary();
        if (value.value == std::numeric_limits<std::int64_t>::min()) {
            error(peek(), "Resultado matemático excede o limite de inteiro de 64 bits");
        }
        value.value = -value.value;
        value.text = "-" + value.text;
        return value;
    }

    return parsePrimary();
}

Parser::ParsedExpression Parser::parsePrimary() {
    if (match(TokenType::Number)) {
        const Token& number = tokens_[current_ - 1];
        try {
            return {number.lexeme, std::stoll(number.lexeme)};
        } catch (const std::exception&) {
            error(number, "Número inteiro fora do limite de 64 bits");
        }
    }

    if (match(TokenType::LeftParen)) {
        ParsedExpression expression = parseExpression();
        consume(TokenType::RightParen, "Esperado ')' na expressão matemática");
        expression.text = "(" + expression.text + ")";
        return expression;
    }

    error(peek(), "Esperado um número ou '(' na expressão matemática");
}

[[noreturn]] void Parser::error(const Token& token, const std::string& message) const {
    throw std::runtime_error("Parser: " + message + " (linha " +
                             std::to_string(token.line) + ", coluna " +
                             std::to_string(token.column) + ")");
}

} // namespace titanium
