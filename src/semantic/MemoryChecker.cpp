#include "titanium/MemoryChecker.hpp"

#include <stdexcept>
#include <utility>

namespace titanium {

void MemoryChecker::enterScope() {
    scopes_.emplace_back();
}

void MemoryChecker::leaveScope() {
    if (scopes_.empty()) {
        fail("não há escopo aberto para encerrar");
    }

    const std::size_t leaving = scopes_.size() - 1;
    for (auto it = references_.begin(); it != references_.end();) {
        if (it->second.scope != leaving) {
            ++it;
            continue;
        }

        const Reference& reference = it->second;
        if (reference.ownerScope >= scopes_.size()) {
            fail("escopo proprietário inválido para a referência '" +
                 it->first + "'");
        }

        auto ownerIt = scopes_[reference.ownerScope].find(reference.variable);
        if (ownerIt == scopes_[reference.ownerScope].end()) {
            fail("variável proprietária '" + reference.variable +
                 "' não existe mais");
        }

        Variable& owner = ownerIt->second;
        if (reference.kind == BorrowKind::Mutable) {
            owner.mutableBorrow = false;
        } else if (owner.immutableBorrows > 0) {
            --owner.immutableBorrows;
        }

        it = references_.erase(it);
    }

    scopes_.pop_back();
}

void MemoryChecker::declareVariable(const std::string& name,
                                    bool mutableBinding,
                                    bool copyType) {
    if (scopes_.empty()) {
        fail("variável '" + name + "' declarada fora de um escopo");
    }
    auto& current = scopes_.back();
    if (current.find(name) != current.end()) {
        fail("variável '" + name + "' já foi declarada neste escopo");
    }
    current.emplace(name, Variable{mutableBinding, copyType, false,
                                   scopes_.size() - 1, 0, false});
}

void MemoryChecker::readVariable(const std::string& name) {
    Variable& variable = requireVariable(name);
    if (variable.moved) {
        fail("uso de '" + name + "' após move");
    }
    if (variable.mutableBorrow) {
        fail("não é possível acessar '" + name +
             "' enquanto existe um empréstimo mutável ativo");
    }
}

void MemoryChecker::moveVariable(const std::string& name) {
    Variable& variable = requireVariable(name);
    if (variable.moved) {
        fail("valor '" + name + "' já foi movido");
    }
    if (variable.copyType) {
        readVariable(name);
        return;
    }
    if (variable.mutableBorrow || variable.immutableBorrows != 0) {
        fail("não é possível mover '" + name +
             "' enquanto existem empréstimos ativos");
    }
    variable.moved = true;
}

void MemoryChecker::assignVariable(const std::string& name) {
    Variable& variable = requireVariable(name);
    if (!variable.mutableBinding) {
        fail("não é possível modificar '" + name +
             "': a variável não foi declarada como mutável");
    }
    if (variable.mutableBorrow || variable.immutableBorrows != 0) {
        fail("não é possível modificar '" + name +
             "' enquanto existem empréstimos ativos");
    }
    variable.moved = false;
}

void MemoryChecker::borrowVariable(const std::string& variableName,
                                   const std::string& referenceName,
                                   BorrowKind kind) {
    Variable& variable = requireVariable(variableName);
    if (variable.moved) {
        fail("não é possível emprestar '" + variableName +
             "': o valor já foi movido");
    }
    if (scopes_.empty()) {
        fail("empréstimo criado fora de um escopo");
    }
    if (references_.find(referenceName) != references_.end()) {
        fail("referência '" + referenceName + "' já está ativa");
    }
    if (scopes_.back().find(referenceName) != scopes_.back().end()) {
        fail("referência '" + referenceName +
             "' conflita com uma variável deste escopo");
    }

    if (kind == BorrowKind::Mutable) {
        if (!variable.mutableBinding) {
            fail("empréstimo mutável de '" + variableName +
                 "' exige uma variável mutável");
        }
        if (variable.mutableBorrow || variable.immutableBorrows != 0) {
            fail("empréstimo mutável de '" + variableName +
                 "' conflita com outro empréstimo ativo");
        }
        variable.mutableBorrow = true;
    } else {
        if (variable.mutableBorrow) {
            fail("empréstimo imutável de '" + variableName +
                 "' conflita com um empréstimo mutável ativo");
        }
        ++variable.immutableBorrows;
    }

    references_.emplace(referenceName,
                        Reference{variableName, kind, scopes_.size() - 1,
                                  variable.scope});
}

void MemoryChecker::useReference(const std::string& reference) const {
    if (references_.find(reference) == references_.end()) {
        fail("referência '" + reference + "' inexistente ou fora do tempo de vida");
    }
}

void MemoryChecker::endBorrow(const std::string& reference) {
    const auto found = references_.find(reference);
    if (found == references_.end()) {
        fail("referência '" + reference + "' inexistente ou já encerrada");
    }

    const Reference& borrowInfo = found->second;
    if (borrowInfo.ownerScope >= scopes_.size()) {
        fail("escopo proprietário inválido para a referência '" + found->first + "'");
    }
    auto ownerIt = scopes_[borrowInfo.ownerScope].find(borrowInfo.variable);
    if (ownerIt == scopes_[borrowInfo.ownerScope].end()) {
        fail("variável proprietária '" + borrowInfo.variable + "' não existe mais");
    }

    Variable& owner = ownerIt->second;
    if (borrowInfo.kind == BorrowKind::Mutable) {
        owner.mutableBorrow = false;
    } else if (owner.immutableBorrows > 0) {
        --owner.immutableBorrows;
    }
    references_.erase(found);
}

std::size_t MemoryChecker::scopeDepth() const noexcept {
    return scopes_.size();
}

MemoryChecker::Variable& MemoryChecker::requireVariable(const std::string& name) {
    for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
        const auto found = scope->find(name);
        if (found != scope->end()) return found->second;
    }
    fail("variável '" + name + "' não está no escopo");
}

const MemoryChecker::Variable&
MemoryChecker::requireVariable(const std::string& name) const {
    for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
        const auto found = scope->find(name);
        if (found != scope->end()) return found->second;
    }
    fail("variável '" + name + "' não está no escopo");
}

[[noreturn]] void MemoryChecker::fail(const std::string& message) {
    throw std::runtime_error("MemoryChecker: " + message);
}

} // namespace titanium
