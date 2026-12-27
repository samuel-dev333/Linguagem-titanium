#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
namespace titanium {
struct ASTNode { virtual ~ASTNode() = default; };
struct Expression : ASTNode { virtual ~Expression() = default; };
struct IntegerLiteral final : Expression { std::int64_t value; explicit IntegerLiteral(std::int64_t n) : value(n) {} };
struct VariableExpression final : Expression { std::string name; explicit VariableExpression(std::string n) : name(std::move(n)) {} };
struct GroupingExpression final : Expression { std::unique_ptr<Expression> expression; explicit GroupingExpression(std::unique_ptr<Expression> v) : expression(std::move(v)) {} };
enum class UnaryOperator { Plus, Minus };
struct UnaryExpression final : Expression { UnaryOperator operation; std::unique_ptr<Expression> operand; UnaryExpression(UnaryOperator o, std::unique_ptr<Expression> v) : operation(o), operand(std::move(v)) {} };
enum class BinaryOperator { Add, Subtract, Multiply, Divide };
struct BinaryExpression final : Expression { BinaryOperator operation; std::unique_ptr<Expression> left, right; BinaryExpression(BinaryOperator o, std::unique_ptr<Expression> l, std::unique_ptr<Expression> r) : operation(o), left(std::move(l)), right(std::move(r)) {} };
struct Statement : ASTNode { virtual ~Statement() = default; };
struct ImportStatement final : Statement { std::string path; explicit ImportStatement(std::string p) : path(std::move(p)) {} };
struct VariableDeclarationStatement final : Statement {
 std::string name, typeName; bool isConstant; std::unique_ptr<Expression> initializer;
 VariableDeclarationStatement(std::string n, std::string t, bool c, std::unique_ptr<Expression> v) : name(std::move(n)), typeName(std::move(t)), isConstant(c), initializer(std::move(v)) {}
};
struct PrintStatement final : Statement { std::string value; explicit PrintStatement(std::string v) : value(std::move(v)) {} };
struct MathPrintStatement final : Statement { std::string expressionText; std::unique_ptr<Expression> expression; MathPrintStatement(std::string s, std::unique_ptr<Expression> e) : expressionText(std::move(s)), expression(std::move(e)) {} };
struct Program final : ASTNode { std::vector<std::unique_ptr<Statement>> statements; };
} // namespace titanium
