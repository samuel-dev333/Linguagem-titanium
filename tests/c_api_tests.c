#include "titanium/CAPI.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char error[256] = {0};
    uint64_t required = 0;

    TITANIUM_ABI_VersionInfo version_info = {0};
    version_info.struct_size = (uint32_t)sizeof(version_info);
    if (titanium_abi_get_version(&version_info) != TITANIUM_ABI_OK) return 1;
    if (version_info.abi_major != 27u || version_info.abi_minor != 0u ||
        version_info.abi_patch != 0u) return 2;
    if (version_info.compiler_version == NULL ||
        version_info.compiler_version[0] == '\0') return 3;

    if (titanium_abi_get_version(NULL) != TITANIUM_ABI_INVALID_ARGUMENT) return 4;
    {
        TITANIUM_ABI_VersionInfo short_info = {0};
        short_info.struct_size = (uint32_t)offsetof(TITANIUM_ABI_VersionInfo, abi_major);
        if (titanium_abi_get_version(&short_info) != TITANIUM_ABI_BUFFER_TOO_SMALL)
            return 5;
    }

    {
        static const uint8_t source[] = "print(\"TABI 27\");";
        TITANIUM_ABI_BytesView input = {source, sizeof(source) - 1u};
        TITANIUM_ABI_MutableBytes output = {(uint8_t*)error, sizeof(error)};
        if (titanium_abi_validate_source(input, output, &required) != TITANIUM_ABI_OK)
            return 6;
        if (required != 0u) return 7;
    }

    {
        static const uint8_t invalid[] = "print(\"unterminated);";
        TITANIUM_ABI_BytesView input = {invalid, sizeof(invalid) - 1u};
        TITANIUM_ABI_MutableBytes output = {(uint8_t*)error, sizeof(error)};
        if (titanium_abi_validate_source(input, output, &required) != TITANIUM_ABI_COMPILE_ERROR)
            return 8;
        if (error[0] == '\0' || required <= 1u) return 9;
    }

    {
        static const uint8_t embedded_nul[] = {'p', 'r', 'i', 'n', 't', 0, 'x'};
        TITANIUM_ABI_BytesView input = {embedded_nul, sizeof(embedded_nul)};
        TITANIUM_ABI_MutableBytes output = {(uint8_t*)error, sizeof(error)};
        if (titanium_abi_validate_source(input, output, &required) !=
            TITANIUM_ABI_INVALID_ARGUMENT) return 10;
    }

    {
        TITANIUM_ABI_BytesView invalid = {NULL, 1u};
        TITANIUM_ABI_MutableBytes output = {(uint8_t*)error, sizeof(error)};
        if (titanium_abi_validate_source(invalid, output, &required) !=
            TITANIUM_ABI_INVALID_ARGUMENT) return 11;
    }

    if (titanium_compiler_version() == NULL ||
        titanium_compiler_version()[0] == '\0') return 12;
    if (titanium_validate_source("print(\"legacy\");", error, sizeof(error)) !=
        TITANIUM_CAPI_OK) return 13;
    if (titanium_validate_source("print(\"legacy);", error, sizeof(error)) !=
        TITANIUM_CAPI_COMPILE_ERROR) return 14;
    if (error[0] == '\0') return 15;
    if (titanium_validate_source(NULL, error, sizeof(error)) !=
        TITANIUM_CAPI_INVALID_ARGUMENT) return 16;

    return 0;
}
