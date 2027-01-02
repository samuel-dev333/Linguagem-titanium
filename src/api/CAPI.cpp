#include "titanium/CAPI.h"
#include "titanium/Lexer.hpp"
#include "titanium/Parser.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <exception>
#include <limits>
#include <string>

#ifndef TITANIUM_VERSION
#define TITANIUM_VERSION "unknown"
#endif

namespace {
void writeDiagnostic(TITANIUM_ABI_MutableBytes buffer,
                     uint64_t* required,
                     const char* message) noexcept {
    const char* text = message == nullptr ? "Unknown Titanium ABI error" : message;
    const size_t length = std::strlen(text);
    const uint64_t needed = static_cast<uint64_t>(length) + 1u;
    if (required != nullptr) *required = needed;
    if (buffer.data == nullptr || buffer.capacity == 0) return;
    const uint64_t writable = std::min(buffer.capacity - 1u,
                                       static_cast<uint64_t>(length));
    std::memcpy(buffer.data, text, static_cast<size_t>(writable));
    buffer.data[writable] = 0;
}

TITANIUM_ABI_Status validateBytes(TITANIUM_ABI_BytesView source,
                                  TITANIUM_ABI_MutableBytes errorBuffer,
                                  uint64_t* errorRequired) noexcept {
    if (errorRequired != nullptr) *errorRequired = 0;
    if (errorBuffer.data != nullptr && errorBuffer.capacity != 0) errorBuffer.data[0] = 0;
    if ((source.data == nullptr && source.size != 0) ||
        (errorBuffer.data == nullptr && errorBuffer.capacity != 0) ||
        source.size > static_cast<uint64_t>(std::numeric_limits<size_t>::max())) {
        writeDiagnostic(errorBuffer, errorRequired, "Invalid pointer or source length");
        return TITANIUM_ABI_INVALID_ARGUMENT;
    }

    try {
        std::string text;
        if (source.size != 0) {
            text.assign(reinterpret_cast<const char*>(source.data),
                        static_cast<size_t>(source.size));
        }
        if (text.find('\0') != std::string::npos) {
            writeDiagnostic(errorBuffer, errorRequired,
                            "Titanium source must not contain embedded NUL bytes");
            return TITANIUM_ABI_INVALID_ARGUMENT;
        }
        titanium::Lexer lexer(text.c_str());
        const auto tokens = lexer.scanTokens();
        titanium::Parser parser(tokens);
        (void)parser.parseProgram();
        return TITANIUM_ABI_OK;
    } catch (const std::exception& error) {
        writeDiagnostic(errorBuffer, errorRequired, error.what());
        return TITANIUM_ABI_COMPILE_ERROR;
    } catch (...) {
        writeDiagnostic(errorBuffer, errorRequired,
                        "Unknown exception while validating Titanium source");
        return TITANIUM_ABI_INTERNAL_ERROR;
    }
}
} // namespace

extern "C" TITANIUM_ABI_Status TITANIUM_ABI_CALL
titanium_abi_get_version(TITANIUM_ABI_VersionInfo* info) {
    if (info == nullptr) return TITANIUM_ABI_INVALID_ARGUMENT;
    const uint32_t callerSize = info->struct_size;
    constexpr uint32_t minimumSize =
        static_cast<uint32_t>(offsetof(TITANIUM_ABI_VersionInfo, abi_major) +
                              sizeof(uint32_t));
    if (callerSize < minimumSize) return TITANIUM_ABI_BUFFER_TOO_SMALL;

    TITANIUM_ABI_VersionInfo current{};
    current.struct_size = sizeof(TITANIUM_ABI_VersionInfo);
    current.abi_major = TITANIUM_ABI_VERSION_MAJOR;
    current.abi_minor = TITANIUM_ABI_VERSION_MINOR;
    current.abi_patch = TITANIUM_ABI_VERSION_PATCH;
    current.compiler_version = TITANIUM_VERSION;
    std::memcpy(info, &current,
                std::min(static_cast<size_t>(callerSize), sizeof(current)));
    return TITANIUM_ABI_OK;
}

extern "C" TITANIUM_ABI_Status TITANIUM_ABI_CALL
titanium_abi_validate_source(TITANIUM_ABI_BytesView source,
                             TITANIUM_ABI_MutableBytes errorBuffer,
                             uint64_t* errorRequired) {
    return validateBytes(source, errorBuffer, errorRequired);
}

extern "C" const char* TITANIUM_ABI_CALL titanium_compiler_version(void) {
    return TITANIUM_VERSION;
}

extern "C" titanium_capi_status TITANIUM_ABI_CALL titanium_validate_source(
    const char* source, char* error_buffer, size_t error_buffer_size) {
    if (source == nullptr) {
        if (error_buffer != nullptr && error_buffer_size != 0)
            error_buffer[0] = '\0';
        return TITANIUM_CAPI_INVALID_ARGUMENT;
    }
    TITANIUM_ABI_BytesView input{
        reinterpret_cast<const uint8_t*>(source),
        static_cast<uint64_t>(std::strlen(source))
    };
    TITANIUM_ABI_MutableBytes output{
        reinterpret_cast<uint8_t*>(error_buffer),
        static_cast<uint64_t>(error_buffer_size)
    };
    return static_cast<titanium_capi_status>(
        validateBytes(input, output, nullptr));
}
