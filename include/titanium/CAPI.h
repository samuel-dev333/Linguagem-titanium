#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(TITANIUM_ABI_BUILD)
    #define TITANIUM_ABI_API __declspec(dllexport)
  #else
    #define TITANIUM_ABI_API __declspec(dllimport)
  #endif
  #if defined(_M_IX86) || defined(__i386__)
    #define TITANIUM_ABI_CALL __cdecl
  #else
    #define TITANIUM_ABI_CALL
  #endif
#elif defined(__GNUC__) || defined(__clang__)
  #define TITANIUM_ABI_API __attribute__((visibility("default")))
  #define TITANIUM_ABI_CALL
#else
  #define TITANIUM_ABI_API
  #define TITANIUM_ABI_CALL
#endif

#define TITANIUM_ABI_VERSION_MAJOR 27u
#define TITANIUM_ABI_VERSION_MINOR 0u
#define TITANIUM_ABI_VERSION_PATCH 0u

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TITANIUM_ABI_Status {
    TITANIUM_ABI_OK = 0,
    TITANIUM_ABI_INVALID_ARGUMENT = 1,
    TITANIUM_ABI_COMPILE_ERROR = 2,
    TITANIUM_ABI_BUFFER_TOO_SMALL = 3,
    TITANIUM_ABI_ABI_MISMATCH = 4,
    TITANIUM_ABI_INTERNAL_ERROR = 5
} TITANIUM_ABI_Status;

typedef struct TITANIUM_ABI_BytesView {
    const uint8_t* data;
    uint64_t size;
} TITANIUM_ABI_BytesView;

typedef struct TITANIUM_ABI_MutableBytes {
    uint8_t* data;
    uint64_t capacity;
} TITANIUM_ABI_MutableBytes;

typedef struct TITANIUM_ABI_VersionInfo {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t abi_patch;
    uint32_t reserved[4];
    const char* compiler_version;
} TITANIUM_ABI_VersionInfo;

/* The caller sets struct_size to the writable size of its VersionInfo.
 * The library writes no more than that many bytes. */
TITANIUM_ABI_API TITANIUM_ABI_Status TITANIUM_ABI_CALL
titanium_abi_get_version(TITANIUM_ABI_VersionInfo* info);

/* Input bytes are borrowed for the duration of the call.
 * Diagnostics are written into caller-owned memory and NUL-terminated when
 * capacity is non-zero. error_required, when non-NULL, receives bytes
 * required including the trailing NUL. */
TITANIUM_ABI_API TITANIUM_ABI_Status TITANIUM_ABI_CALL
titanium_abi_validate_source(
    TITANIUM_ABI_BytesView source,
    TITANIUM_ABI_MutableBytes error_buffer,
    uint64_t* error_required);

/* Legacy compiler API retained for source and binary compatibility. */
typedef enum titanium_capi_status {
    TITANIUM_CAPI_OK = TITANIUM_ABI_OK,
    TITANIUM_CAPI_INVALID_ARGUMENT = TITANIUM_ABI_INVALID_ARGUMENT,
    TITANIUM_CAPI_COMPILE_ERROR = TITANIUM_ABI_COMPILE_ERROR
} titanium_capi_status;

TITANIUM_ABI_API const char* TITANIUM_ABI_CALL titanium_compiler_version(void);
TITANIUM_ABI_API titanium_capi_status TITANIUM_ABI_CALL titanium_validate_source(
    const char* source, char* error_buffer, size_t error_buffer_size);

#ifdef __cplusplus
}
#endif
