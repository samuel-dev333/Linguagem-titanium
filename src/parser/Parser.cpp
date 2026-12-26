#include "titanium/Parser.hpp"

#include <stdexcept>
#include <utility>

namespace titanium {

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens) {
    if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile)
        throw std::invalid_argument("Parser requer token EndOfFile no final");
}

Program Parser::parseProgram() {
    Program program;
    while (!check(TokenType::EndOfFile)) {
        while (match(TokenType::Newline)) {}
        if (check(TokenType::EndOfFile)) break;
        program.statements.push_back(parseStatement());
        consume(TokenType::Semicolon, "Esperado ';' no final da instrução");
        while (match(TokenType::Newline)) {}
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
        auto expression = parseExpression();
        consume(TokenType::Equal, "Esperado '=' depois da expressão matemática");
        consume(TokenType::RightBrace, "Esperado '}' depois do sinal '='");
        const std::string source = expressionText(*expression);
        return std::make_unique<MathPrintStatement>(source, std::move(expression));
    }
    error(peek(), "Esperado '(' para texto ou '{' para cálculo depois de print");
}

std::unique_ptr<Expression> Parser::parseExpression() {
    auto left = parseTerm();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        const TokenType operation = advance().type;
        auto right = parseTerm();
        left = std::make_unique<BinaryExpression>(
            operation == TokenType::Plus ? BinaryOperator::Add : BinaryOperator::Subtract,
            std::move(left), std::move(right));
    }
    return left;
}

std::unique_ptr<Expression> Parser::parseTerm() {
    auto left = parseUnary();
    while (check(TokenType::Star) || check(TokenType::Slash)) {
        const TokenType operation = advance().type;
        auto right = parseUnary();
        if (operation == TokenType::Slash) {
            const Expression* candidate = right.get();
            if (const auto* unary = dynamic_cast<const UnaryExpression*>(candidate)) {
                if (unary->operation == UnaryOperator::Minus) candidate = unary->operand.get();
            }
            const auto* literal = dynamic_cast<const IntegerLiteral*>(candidate);
            if (literal && literal->value == 0) error(peek(), "Divisão por zero");
        }
        left = std::make_unique<BinaryExpression>(
            operation == TokenType::Star ? BinaryOperator::Multiply : BinaryOperator::Divide,
            std::move(left), std::move(right));
    }
    return left;
}

std::unique_ptr<Expression> Parser::parseUnary() {
    if (match(TokenType::Plus))
        return std::make_unique<UnaryExpression>(UnaryOperator::Plus, parseUnary());
    if (match(TokenType::Minus))
        return std::make_unique<UnaryExpression>(UnaryOperator::Minus, parseUnary());
    return parsePrimary();
}

std::unique_ptr<Expression> Parser::parsePrimary() {
    if (match(TokenType::Number)) {
        const Token& number = tokens_[current_ - 1];
        try {
            std::size_t parsed = 0;
            const long long value = std::stoll(number.lexeme, &parsed);
            if (parsed != number.lexeme.size()) error(number, "Número inteiro inválido");
            return std::make_unique<IntegerLiteral>(static_cast<std::int64_t>(value));
        } catch (const std::exception&) {
            error(number, "Número inteiro fora do limite de 64 bits");
        }
    }
    if (match(TokenType::LeftParen)) {
        auto expression = parseExpression();
        consume(TokenType::RightParen, "Esperado ')' na expressão matemática");
        return std::make_unique<GroupingExpression>(std::move(expression));
    }
    error(peek(), "Esperado um número ou '(' na expressão matemática");
}

std::string Parser::expressionText(const Expression& expression) const {
    if (const auto* literal = dynamic_cast<const IntegerLiteral*>(&expression))
        return std::to_string(literal->value);
    if (const auto* grouping = dynamic_cast<const GroupingExpression*>(&expression))
        return "(" + expressionText(*grouping->expression) + ")";
    if (const auto* unary = dynamic_cast<const UnaryExpression*>(&expression))
        return std::string(unary->operation == UnaryOperator::Minus ? "-" : "+") +
               expressionText(*unary->operand);
    if (const auto* binary = dynamic_cast<const BinaryExpression*>(&expression)) {
        std::string operation;
        switch (binary->operation) {
            case BinaryOperator::Add: operation = "+"; break;
            case BinaryOperator::Subtract: operation = "-"; break;
            case BinaryOperator::Multiply: operation = "*"; break;
            case BinaryOperator::Divide: operation = "/"; break;
        }
        return expressionText(*binary->left) + operation + expressionText(*binary->right);
    }
    throw std::runtime_error("Parser: nó de expressão desconhecido");
}

[[noreturn]] void Parser::error(const Token& token, const std::string& message) const {
    throw std::runtime_error("Parser: " + message + " (linha " +
        std::to_string(token.line) + ", coluna " + std::to_string(token.column) + ")");
}

} // namespace titanium
