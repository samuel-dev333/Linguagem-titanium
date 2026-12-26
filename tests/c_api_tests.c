#include "titanium/CAPI.h"
#include <stdio.h>

int main(void) {
    char error[256] = {0};
    const char* version = titanium_compiler_version();
    if (version == NULL || version[0] == '\0') return 1;
    if (titanium_validate_source("print(\"C ABI\");", error, sizeof(error)) != TITANIUM_CAPI_OK) return 2;
    if (titanium_validate_source("print(\"sem fim);", error, sizeof(error)) != TITANIUM_CAPI_COMPILE_ERROR) return 3;
    if (error[0] == '\0') return 4;
    if (titanium_validate_source(NULL, error, sizeof(error)) != TITANIUM_CAPI_INVALID_ARGUMENT) return 5;
    return 0;
}
