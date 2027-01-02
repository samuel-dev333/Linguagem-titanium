#include <jni.h>
#include "titanium/CAPI.h"

#include <array>
#include <cstdint>
#include <cstdio>

extern "C" JNIEXPORT jstring JNICALL
Java_org_titanium_NativeTitanium_version(JNIEnv* env, jclass) {
    TITANIUM_ABI_VersionInfo info{};
    info.struct_size = sizeof(info);
    if (titanium_abi_get_version(&info) != TITANIUM_ABI_OK)
        return env->NewStringUTF("TABI version unavailable");
    char version[64]{};
    std::snprintf(version, sizeof(version), "%u.%u.%u",
                  info.abi_major, info.abi_minor, info.abi_patch);
    return env->NewStringUTF(version);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_titanium_NativeTitanium_validateSource(JNIEnv* env, jclass, jstring source) {
    if (source == nullptr) return env->NewStringUTF("Source must not be null");
    const char* utf = env->GetStringUTFChars(source, nullptr);
    if (utf == nullptr) return nullptr;
    const jsize length = env->GetStringUTFLength(source);
    std::array<std::uint8_t, 2048> error{};
    std::uint64_t required = 0;
    const TITANIUM_ABI_BytesView input{
        reinterpret_cast<const std::uint8_t*>(utf), static_cast<std::uint64_t>(length)};
    const TITANIUM_ABI_MutableBytes output{error.data(), error.size()};
    const auto status = titanium_abi_validate_source(input, output, &required);
    env->ReleaseStringUTFChars(source, utf);
    return status == TITANIUM_ABI_OK
        ? nullptr : env->NewStringUTF(reinterpret_cast<const char*>(error.data()));
}
