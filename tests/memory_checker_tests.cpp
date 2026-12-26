#include "titanium/MemoryChecker.hpp"

#include <exception>
#include <string>

namespace {

template <typename Operation>
bool rejects(const Operation& operation) {
    try {
        operation();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    using titanium::BorrowKind;
    using titanium::MemoryChecker;

    MemoryChecker checker;
    checker.enterScope();

    checker.declareVariable("count", true, true);
    checker.readVariable("count");
    checker.moveVariable("count"); // Copy types are copied, not invalidated.
    checker.readVariable("count");
    checker.assignVariable("count");

    checker.declareVariable("data", true, false);
    checker.moveVariable("data");
    if (!rejects([&] { checker.readVariable("data"); })) return 1;

    checker.declareVariable("text", true, false);
    checker.borrowVariable("text", "first", BorrowKind::Immutable);
    checker.borrowVariable("text", "second", BorrowKind::Immutable);
    checker.readVariable("text");
    if (!rejects([&] { checker.moveVariable("text"); })) return 2;
    if (!rejects([&] {
            checker.borrowVariable("text", "exclusive", BorrowKind::Mutable);
        })) return 3;
    checker.endBorrow("first");
    checker.endBorrow("second");

    checker.borrowVariable("text", "exclusive", BorrowKind::Mutable);
    if (!rejects([&] { checker.readVariable("text"); })) return 4;
    if (!rejects([&] { checker.assignVariable("text"); })) return 5;
    if (!rejects([&] {
            checker.borrowVariable("text", "shared", BorrowKind::Immutable);
        })) return 6;
    checker.useReference("exclusive");
    checker.endBorrow("exclusive");
    checker.assignVariable("text");

    checker.enterScope();
    checker.borrowVariable("text", "short_lived", BorrowKind::Immutable);
    checker.useReference("short_lived");
    checker.leaveScope();
    if (!rejects([&] { checker.useReference("short_lived"); })) return 7;
    checker.moveVariable("text");

    checker.leaveScope();
    if (checker.scopeDepth() != 0) return 8;
    if (!rejects([&] { checker.leaveScope(); })) return 9;

    MemoryChecker shadowChecker;
    shadowChecker.enterScope();
    shadowChecker.declareVariable("item", true, false);
    shadowChecker.enterScope();
    shadowChecker.borrowVariable("item", "outer_item_ref", BorrowKind::Immutable);
    shadowChecker.declareVariable("item", true, false);
    shadowChecker.leaveScope();
    shadowChecker.moveVariable("item");
    shadowChecker.leaveScope();

    MemoryChecker explicitEndChecker;
    explicitEndChecker.enterScope();
    explicitEndChecker.declareVariable("item", true, false);
    explicitEndChecker.enterScope();
    explicitEndChecker.borrowVariable("item", "outer_item_ref", BorrowKind::Immutable);
    explicitEndChecker.declareVariable("item", true, false);
    explicitEndChecker.endBorrow("outer_item_ref");
    explicitEndChecker.leaveScope();
    explicitEndChecker.moveVariable("item");
    explicitEndChecker.leaveScope();

    return 0;
}
