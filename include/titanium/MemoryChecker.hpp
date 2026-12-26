#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace titanium {

enum class BorrowKind {
    Immutable,
    Mutable
};

// Semantic ownership/borrowing state for the Titanium compiler.
// The parser/AST integration is intentionally a separate compiler milestone.
class MemoryChecker {
public:
    void enterScope();
    void leaveScope();

    void declareVariable(const std::string& name, bool mutableBinding,
                         bool copyType = false);
    void readVariable(const std::string& name);
    void moveVariable(const std::string& name);
    void assignVariable(const std::string& name);

    void borrowVariable(const std::string& variable,
                        const std::string& reference,
                        BorrowKind kind);
    void useReference(const std::string& reference) const;
    void endBorrow(const std::string& reference);

    std::size_t scopeDepth() const noexcept;

private:
    struct Variable {
        bool mutableBinding = false;
        bool copyType = false;
        bool moved = false;
        std::size_t scope = 0;
        std::size_t immutableBorrows = 0;
        bool mutableBorrow = false;
    };

    struct Reference {
        std::string variable;
        BorrowKind kind = BorrowKind::Immutable;
        std::size_t scope = 0;
        std::size_t ownerScope = 0;
    };

    std::vector<std::unordered_map<std::string, Variable>> scopes_;
    std::unordered_map<std::string, Reference> references_;

    Variable& requireVariable(const std::string& name);
    const Variable& requireVariable(const std::string& name) const;
    [[noreturn]] static void fail(const std::string& message);
};

} // namespace titanium
