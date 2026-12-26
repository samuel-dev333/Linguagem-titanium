#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum titanium_capi_status {
    TITANIUM_CAPI_OK = 0,
    TITANIUM_CAPI_INVALID_ARGUMENT = 1,
    TITANIUM_CAPI_COMPILE_ERROR = 2
} titanium_capi_status;

const char* titanium_compiler_version(void);
titanium_capi_status titanium_validate_source(
    const char* source, char* error_buffer, size_t error_buffer_size);

#ifdef __cplusplus
}
#endif
