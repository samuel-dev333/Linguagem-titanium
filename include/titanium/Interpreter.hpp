#pragma once

#include "titanium/AST.hpp"

#include <iosfwd>

namespace titanium {

class Interpreter {
public:
    void run(const Program& program, std::ostream& output) const;
};

} // namespace titanium
