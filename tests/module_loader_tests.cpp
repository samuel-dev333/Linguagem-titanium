#include "titanium/Codegen.hpp"
#include "titanium/Lexer.hpp"
#include "titanium/ModuleLoader.hpp"
#include "titanium/Parser.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {
void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path);
    if (!output) throw std::runtime_error("não foi possível criar arquivo de teste");
    output << content;
}

titanium::Program parse(const std::string& source) {
    titanium::Lexer lexer(source);
    const auto tokens = lexer.scanTokens();
    titanium::Parser parser(tokens);
    return parser.parseProgram();
}

bool rejects(const std::filesystem::path& file) {
    try { (void)titanium::ModuleLoader::loadSource(file); }
    catch (const std::exception&) { return true; }
    return false;
}
}

int main() {
    const auto root = std::filesystem::temp_directory_path() / "titanium-module-loader-tests";
    std::filesystem::remove_all(root);
    try {
        writeFile(root / "std" / "biblioteca.ti",
                  "# Biblioteca padrão de teste\nconst TIME_SECONDS_PER_MINUTE: i64 = 60;\n");
        writeFile(root / "project" / "math.ti", "const BASE_VALUE: i64 = 40;\n");
        writeFile(root / "project" / "main.ti",
                  "import \"math.ti\";\nimport \"biblioteca.ti\";\n"
                  "print{\"BASE_VALUE+TIME_SECONDS_PER_MINUTE=\"};\n");
#ifdef _WIN32
        _putenv_s("TITANIUM_STDLIB_DIR", (root / "std").string().c_str());
#else
        setenv("TITANIUM_STDLIB_DIR", (root / "std").string().c_str(), 1);
#endif
        const auto combined = titanium::ModuleLoader::loadSource(root / "project" / "main.ti");
        const auto program = parse(combined);
        if (program.statements.size() != 3) return 1;
        titanium::Codegen codegen;
        const auto ir = codegen.generate(program, "titanium.module.imports");
        if (ir.find("add i64") == std::string::npos) return 2;

        writeFile(root / "project" / "duplicate.ti",
                  "import \"math.ti\";\nimport \"math.ti\";\nprint(\"ok\");\n");
        const auto duplicate = parse(titanium::ModuleLoader::loadSource(root / "project" / "duplicate.ti"));
        if (duplicate.statements.size() != 2) return 3;

        writeFile(root / "project" / "cycle-a.ti", "import \"cycle-b.ti\";\n");
        writeFile(root / "project" / "cycle-b.ti", "import \"cycle-a.ti\";\n");
        if (!rejects(root / "project" / "cycle-a.ti")) return 4;
        writeFile(root / "project" / "missing.ti", "import \"absent.ti\";\n");
        if (!rejects(root / "project" / "missing.ti")) return 5;
        writeFile(root / "project" / "late-import.ti",
                  "print(\"first\");\nimport \"math.ti\";\n");
        if (!rejects(root / "project" / "late-import.ti")) return 6;

        const auto importSyntax = parse("import \"module.ti\";\nprint(\"ok\");");
        if (importSyntax.statements.size() != 2 ||
            dynamic_cast<const titanium::ImportStatement*>(importSyntax.statements[0].get()) == nullptr)
            return 7;
    } catch (const std::exception& exception) {
        std::cerr << "module_loader_tests: " << exception.what() << '\n';
        std::filesystem::remove_all(root);
        return 8;
    }
    std::filesystem::remove_all(root);
    return 0;
}
