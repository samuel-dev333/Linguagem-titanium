#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"
#include "titanium/Optimizer.hpp"

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <exception>
#include <iostream>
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

int fail(int code) {
    std::cerr << "frontend_tests: falha na asserção " << code << '\n';
    return code;
}

} // namespace

int main() {
    try {
        const auto literal = parse("print(\"oi\");");
        if (literal.statements.size() != 1) return fail(1);

        titanium::Codegen codegen;

        // Exercise the same O3 pipeline used by native executable builds.
        {
            llvm::LLVMContext context;
            auto optimizedModule =
                codegen.generateModule(literal, "titanium.optimized", context);
            titanium::Optimizer::optimizeForSpeed(*optimizedModule);
            if (optimizedModule->getFunction("main") == nullptr) return fail(27);
            if (optimizedModule->getFunction("puts") == nullptr) return fail(28);
        }
        const std::string literalIr = codegen.generate(literal, "titanium.literal");
        if (literalIr.find("@puts") == std::string::npos) return fail(2);
        if (literalIr.find("oi") == std::string::npos) return fail(3);

        const auto multiple = parse(
            "print(\"um\");\nprint(\"dois\");\n");
        if (multiple.statements.size() != 2) return fail(4);
        const std::string multipleIr =
            codegen.generate(multiple, "titanium.multiple");
        if (multipleIr.find("um") == std::string::npos) return fail(5);
        if (multipleIr.find("dois") == std::string::npos) return fail(6);

        const auto sameLine = parse("print(\"um\");print(\"dois\");");
        if (sameLine.statements.size() != 2) return fail(7);

        const auto comments = parse(
            "# comentário\nprint(\"texto com espaços\"); # fim\n");
        if (comments.statements.size() != 1) return fail(8);
        const std::string commentsIr =
            codegen.generate(comments, "titanium.comments");
        if (commentsIr.find("texto com espa") == std::string::npos) return fail(9);
        if (commentsIr.find("\\C3\\A7") == std::string::npos) return fail(26);

        const auto empty = parse("print(\"\");");
        if (codegen.generate(empty, "titanium.empty").empty()) return fail(10);

        const auto addition = parse("print{\"8+7=\"};");
        if (addition.statements.size() != 1) return fail(11);
        const std::string additionIr =
            codegen.generate(addition, "titanium.addition");
        if (additionIr.find("add i64") == std::string::npos) return fail(12);
        if (additionIr.find("8+7") == std::string::npos) return fail(29);

        // Quoted interpolation is additive: the legacy expression form remains valid.
        const auto quotedAddition = parse("print{\"8+7=\"};");
        if (quotedAddition.statements.size() != 1) return fail(40);
        const std::string quotedAdditionIr =
            codegen.generate(quotedAddition, "titanium.quoted.addition");
        if (quotedAdditionIr.find("add i64") == std::string::npos) return fail(41);
        if (quotedAdditionIr.find("8+7") == std::string::npos) return fail(42);

        const auto literalMathText = parse("print(\"8+7=\");");
        const std::string literalMathTextIr =
            codegen.generate(literalMathText, "titanium.literal.math.text");
        if (literalMathTextIr.find("8+7=") == std::string::npos) return fail(43);
        if (literalMathTextIr.find("add i64") != std::string::npos) return fail(44);

        const auto quotedVariable = parse(
            "let base: i64 = 8; print{\"base+7=\"};");
        const std::string quotedVariableIr =
            codegen.generate(quotedVariable, "titanium.quoted.variable");
        if (quotedVariableIr.find("load i64") == std::string::npos) return fail(45);
        if (quotedVariableIr.find("base+7") == std::string::npos) return fail(46);

        const auto precedence = parse("print{\"2+3*4=\"};");
        const std::string precedenceIr =
            codegen.generate(precedence, "titanium.precedence");
        if (precedenceIr.find("mul i64") == std::string::npos) return fail(13);
        if (precedenceIr.find("add i64") == std::string::npos) return fail(30);

        const auto parentheses = parse("print{\"(2+3)*4=\"};");
        const std::string parenthesesIr =
            codegen.generate(parentheses, "titanium.parentheses");
        if (parenthesesIr.find("mul i64") == std::string::npos) return fail(14);

        const auto division = parse("print{\"9/2=\"};");
        const std::string divisionIr =
            codegen.generate(division, "titanium.division");
        if (divisionIr.find("sdiv i64") == std::string::npos) return fail(15);

        const auto compact = parse("print{ 8 + 7 = };");
        const std::string compactIr =
            codegen.generate(compact, "titanium.compact");
        if (compactIr.find("8+7") == std::string::npos) return fail(16);

        if (!rejects("print(\"oi\")")) return fail(17);
        if (!rejects("print(\"oi\")\nprint(\"dois\");")) return fail(18);
        if (!rejects("print{\"8+7\"=};")) return fail(19);
        if (!rejects("print{8+7};")) return fail(20);
        if (!rejects("print{\"8/0=\"};")) return fail(21);
        if (!rejects("print{8+};")) return fail(22);
        if (!rejects("print{\"8+7\"};")) return fail(47);
        if (!rejects("print{\"8+\"};")) return fail(48);
        if (!rejects("print{8+7=};")) return fail(49);
        if (!rejects("print;")) return fail(23);
        if (!rejects("print(\"texto sem fim);")) return fail(24);
        const auto variables = parse(
            "let idade: i64 = 11;\nconst limite: i64 = 100;\nprint{\"idade+limite=\"};");
        const std::string variablesIr = codegen.generate(variables, "titanium.variables");
        if (variables.statements.size() != 3) return fail(31);
        if (variablesIr.find("store i64 11") == std::string::npos) return fail(32);
        if (variablesIr.find("store i64 100") == std::string::npos) return fail(33);
        if (variablesIr.find("load i64") == std::string::npos) return fail(34);
        if (variablesIr.find("add i64") == std::string::npos) return fail(35);
        if (!rejects("print{\"desconhecida=\"};")) return fail(36);
        if (!rejects("let x: i64 = 1; let x: i64 = 2;")) return fail(37);
        if (!rejects("let x: f64 = 1;")) return fail(38);
        if (!rejects("let x: i64 = y;")) return fail(39);

    } catch (const std::exception& exception) {
        std::cerr << "frontend_tests: exceção inesperada: " << exception.what() << '\n';
        return fail(25);
    }

    return 0;
}
