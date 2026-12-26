#include "titanium/CAPI.h"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"
#include <cstdio>
#include <exception>

#ifndef TITANIUM_VERSION
#define TITANIUM_VERSION "unknown"
#endif

namespace {
void writeError(char* buffer, size_t size, const char* message) {
    if (buffer != nullptr && size > 0)
        std::snprintf(buffer, size, "%s", message == nullptr ? "Erro desconhecido" : message);
}
}

extern "C" const char* titanium_compiler_version(void) {
    return TITANIUM_VERSION;
}

extern "C" titanium_capi_status titanium_validate_source(
    const char* source, char* error_buffer, size_t error_buffer_size) {
    if (error_buffer != nullptr && error_buffer_size > 0) error_buffer[0] = '\0';
    if (source == nullptr) {
        writeError(error_buffer, error_buffer_size, "A origem Titanium não pode ser nula");
        return TITANIUM_CAPI_INVALID_ARGUMENT;
    }
    try {
        titanium::Lexer lexer(source);
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        (void)parser.parseProgram();
        return TITANIUM_CAPI_OK;
    } catch (const std::exception& error) {
        writeError(error_buffer, error_buffer_size, error.what());
        return TITANIUM_CAPI_COMPILE_ERROR;
    } catch (...) {
        writeError(error_buffer, error_buffer_size, "Falha desconhecida ao validar Titanium");
        return TITANIUM_CAPI_COMPILE_ERROR;
    }
}
