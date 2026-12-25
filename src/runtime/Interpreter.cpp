#include "titanium/Interpreter.hpp"

#include <ostream>

namespace titanium {

void Interpreter::run(const Program& program, std::ostream& output) const {
    for (const auto& statement : program.statements) {
        if (const auto* print = dynamic_cast<const PrintStatement*>(statement.get())) {
            output << print->value << '\n';
        }
    }
}

} // namespace titanium
