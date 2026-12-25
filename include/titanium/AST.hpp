#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace titanium {

struct ASTNode {
    virtual ~ASTNode() = default;
};

struct Statement : ASTNode {
    virtual ~Statement() = default;
};

struct PrintStatement final : Statement {
    std::string value;
    explicit PrintStatement(std::string text) : value(std::move(text)) {}
};

struct Program final : ASTNode {
    std::vector<std::unique_ptr<Statement>> statements;
};

} // namespace titanium
