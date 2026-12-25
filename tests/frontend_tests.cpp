#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <exception>
#include <string>

namespace {

titanium::Program parse(const std::string& source) {
    titanium::Lexer lexer(source);
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    return parser.parseProgram();
}

bool rejects(const std::string& source) {
    try {
        (void)parse(source);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    try {
        const auto literal = parse("print(\"oi\");");
        if (literal.statements.size() != 1) return 1;

        titanium::Codegen codegen;
        const std::string literalIr = codegen.generate(literal, "titanium.literal");
        if (literalIr.find("@puts") == std::string::npos) return 2;
        if (literalIr.find("oi") == std::string::npos) return 3;

        const auto multiple = parse(
            "print(\"um\");\nprint(\"dois\");\n");
        if (multiple.statements.size() != 2) return 4;
        const std::string multipleIr =
            codegen.generate(multiple, "titanium.multiple");
        if (multipleIr.find("um") == std::string::npos) return 5;
        if (multipleIr.find("dois") == std::string::npos) return 6;

        const auto sameLine = parse("print(\"um\");print(\"dois\");");
        if (sameLine.statements.size() != 2) return 7;

        const auto comments = parse(
            "# comentário\nprint(\"texto com espaços\"); # fim\n");
        if (comments.statements.size() != 1) return 8;
        const std::string commentsIr =
            codegen.generate(comments, "titanium.comments");
        if (commentsIr.find("texto com espaços") == std::string::npos) return 9;

        const auto empty = parse("print(\"\");");
        if (codegen.generate(empty, "titanium.empty").empty()) return 10;

        const auto addition = parse("print{8+7=};");
        if (addition.statements.size() != 1) return 11;
        const std::string additionIr =
            codegen.generate(addition, "titanium.addition");
        if (additionIr.find("8+7=15") == std::string::npos) return 12;

        const auto precedence = parse("print{2+3*4=};");
        const std::string precedenceIr =
            codegen.generate(precedence, "titanium.precedence");
        if (precedenceIr.find("2+3*4=14") == std::string::npos) return 13;

        const auto parentheses = parse("print{(2+3)*4=};");
        const std::string parenthesesIr =
            codegen.generate(parentheses, "titanium.parentheses");
        if (parenthesesIr.find("(2+3)*4=20") == std::string::npos) return 14;

        const auto division = parse("print{9/2=};");
        const std::string divisionIr =
            codegen.generate(division, "titanium.division");
        if (divisionIr.find("9/2=4") == std::string::npos) return 15;

        const auto compact = parse("print{ 8 + 7 = };");
        const std::string compactIr =
            codegen.generate(compact, "titanium.compact");
        if (compactIr.find("8+7=15") == std::string::npos) return 16;

        if (!rejects("print(\"oi\")")) return 17;
        if (!rejects("print(\"oi\")\nprint(\"dois\");")) return 18;
        if (!rejects("print{\"8+7\"=};")) return 19;
        if (!rejects("print{8+7};")) return 20;
        if (!rejects("print{8/0=};")) return 21;
        if (!rejects("print{8+};")) return 22;
        if (!rejects("print;")) return 23;
        if (!rejects("print(\"texto sem fim);")) return 24;
    } catch (const std::exception&) {
        return 25;
    }

    return 0;
}
