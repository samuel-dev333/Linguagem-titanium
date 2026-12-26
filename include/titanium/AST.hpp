#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace titanium {

struct ASTNode { virtual ~ASTNode() = default; };
struct Expression : ASTNode { virtual ~Expression() = default; };

struct IntegerLiteral final : Expression {
    std::int64_t value;
    explicit IntegerLiteral(std::int64_t number) : value(number) {}
};

struct GroupingExpression final : Expression {
    std::unique_ptr<Expression> expression;
    explicit GroupingExpression(std::unique_ptr<Expression> value)
        : expression(std::move(value)) {}
};

enum class UnaryOperator { Plus, Minus };
struct UnaryExpression final : Expression {
    UnaryOperator operation;
    std::unique_ptr<Expression> operand;
    UnaryExpression(UnaryOperator op, std::unique_ptr<Expression> value)
        : operation(op), operand(std::move(value)) {}
};

enum class BinaryOperator { Add, Subtract, Multiply, Divide };
struct BinaryExpression final : Expression {
    BinaryOperator operation;
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    BinaryExpression(BinaryOperator op, std::unique_ptr<Expression> lhs,
                     std::unique_ptr<Expression> rhs)
        : operation(op), left(std::move(lhs)), right(std::move(rhs)) {}
};

struct Statement : ASTNode { virtual ~Statement() = default; };
struct PrintStatement final : Statement {
    std::string value;
    explicit PrintStatement(std::string text) : value(std::move(text)) {}
};
struct MathPrintStatement final : Statement {
    std::string expressionText;
    std::unique_ptr<Expression> expression;
    MathPrintStatement(std::string source, std::unique_ptr<Expression> value)
        : expressionText(std::move(source)), expression(std::move(value)) {}
};
struct Program final : ASTNode {
    std::vector<std::unique_ptr<Statement>> statements;
};

} // namespace titanium
