#include "titanium/ModuleLoader.hpp"

#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace titanium {
namespace {

std::string trimLeft(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r");
    return first == std::string::npos ? std::string{} : value.substr(first);
}

bool ignorableLine(const std::string& line) {
    const auto trimmed = trimLeft(line);
    return trimmed.empty() || trimmed.front() == '#';
}

bool parseImportLine(const std::string& line, std::string& importPath) {
    const std::string trimmed = trimLeft(line);
    if (trimmed.compare(0, 6, "import") != 0) return false;
    if (trimmed.size() > 6 && trimmed[6] != ' ' &&
        trimmed[6] != '\t' && trimmed[6] != '"') return false;

    std::size_t pos = 6;
    while (pos < trimmed.size() && (trimmed[pos] == ' ' || trimmed[pos] == '\t')) ++pos;
    if (pos >= trimmed.size() || trimmed[pos] != '"')
        throw std::runtime_error("diretiva import inválida: esperado caminho entre aspas");
    const auto endQuote = trimmed.find('"', pos + 1);
    if (endQuote == std::string::npos)
        throw std::runtime_error("diretiva import inválida: aspas não terminadas");
    importPath = trimmed.substr(pos + 1, endQuote - pos - 1);
    if (importPath.empty()) throw std::runtime_error("diretiva import inválida: caminho vazio");

    pos = endQuote + 1;
    while (pos < trimmed.size() && (trimmed[pos] == ' ' || trimmed[pos] == '\t')) ++pos;
    if (pos >= trimmed.size() || trimmed[pos] != ';')
        throw std::runtime_error("diretiva import inválida: esperado ';'");
    ++pos;
    while (pos < trimmed.size() && (trimmed[pos] == ' ' || trimmed[pos] == '\t' ||
                                    trimmed[pos] == '\r')) ++pos;
    if (pos < trimmed.size() && trimmed[pos] != '#')
        throw std::runtime_error("diretiva import inválida: conteúdo inesperado depois de ';'");
    if (std::filesystem::path(importPath).extension() != ".ti")
        throw std::runtime_error("módulos Titanium devem usar a extensão .ti");
    return true;
}

std::filesystem::path standardLibraryDirectory() {
    if (const char* overridePath = std::getenv("TITANIUM_STDLIB_DIR")) {
        if (*overridePath != '\0') return std::filesystem::path(overridePath);
    }
#ifdef TITANIUM_STDLIB_INSTALL_DIR
    const std::filesystem::path installed(TITANIUM_STDLIB_INSTALL_DIR);
    if (std::filesystem::exists(installed)) return installed;
#endif
#ifdef TITANIUM_STDLIB_SOURCE_DIR
    return std::filesystem::path(TITANIUM_STDLIB_SOURCE_DIR);
#else
    return {};
#endif
}

std::filesystem::path resolveImport(const std::filesystem::path& importer,
                                    const std::string& requested) {
    const std::filesystem::path relative(requested);
    if (relative.is_absolute())
        throw std::runtime_error("caminhos absolutos não são permitidos em import: " + requested);

    std::error_code error;
    const auto local = (importer.parent_path() / relative).lexically_normal();
    if (std::filesystem::is_regular_file(local, error)) return std::filesystem::canonical(local);

    const auto stdlib = standardLibraryDirectory();
    if (!stdlib.empty()) {
        auto candidate = (stdlib / relative).lexically_normal();
        error.clear();
        if (std::filesystem::is_regular_file(candidate, error))
            return std::filesystem::canonical(candidate);
        const auto generic = relative.generic_string();
        if (generic.rfind("std/", 0) == 0) {
            candidate = (stdlib / generic.substr(4)).lexically_normal();
            error.clear();
            if (std::filesystem::is_regular_file(candidate, error))
                return std::filesystem::canonical(candidate);
        }
    }
    throw std::runtime_error("módulo não encontrado: " + requested +
                             " (importado por " + importer.string() + ")");
}

std::string loadRecursive(const std::filesystem::path& file,
                          std::vector<std::filesystem::path>& active,
                          std::unordered_set<std::string>& loaded) {
    std::error_code error;
    const auto canonical = std::filesystem::canonical(file, error);
    if (error) throw std::runtime_error("não foi possível abrir módulo: " + file.string());
    for (const auto& activeFile : active)
        if (activeFile == canonical)
            throw std::runtime_error("ciclo de importação detectado em: " + canonical.string());

    const auto key = canonical.generic_string();
    if (loaded.count(key) != 0) return {};

    std::ifstream input(canonical);
    if (!input) throw std::runtime_error("não foi possível ler módulo: " + canonical.string());
    active.push_back(canonical);

    std::string imports;
    std::string body;
    bool bodyStarted = false;
    std::string line;
    std::size_t lineNumber = 0;
    try {
        while (std::getline(input, line)) {
            ++lineNumber;
            std::string requested;
            bool isImport = false;
            try {
                isImport = parseImportLine(line, requested);
            } catch (const std::exception& exception) {
                throw std::runtime_error(canonical.string() + ":" +
                    std::to_string(lineNumber) + ": " + exception.what());
            }
            if (isImport) {
                if (bodyStarted)
                    throw std::runtime_error(canonical.string() + ":" +
                        std::to_string(lineNumber) +
                        ": imports devem aparecer antes das demais instruções");
                imports += loadRecursive(resolveImport(canonical, requested), active, loaded);
            } else {
                if (!ignorableLine(line)) bodyStarted = true;
                body += line;
                body.push_back('\n');
            }
        }
    } catch (...) {
        active.pop_back();
        throw;
    }

    active.pop_back();
    loaded.insert(key);
    return imports + body;
}

} // namespace

std::string ModuleLoader::loadSource(const std::filesystem::path& entryFile) {
    std::error_code error;
    const auto absolute = std::filesystem::absolute(entryFile, error);
    if (error) throw std::runtime_error("caminho de entrada inválido: " + entryFile.string());
    std::vector<std::filesystem::path> active;
    std::unordered_set<std::string> loaded;
    return loadRecursive(absolute, active, loaded);
}

} // namespace titanium
