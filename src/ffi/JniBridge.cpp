#include <jni.h>
#include "titanium/CAPI.h"

#include <array>

extern "C" JNIEXPORT jstring JNICALL
Java_org_titanium_NativeTitanium_version(JNIEnv* env, jclass) {
    return env->NewStringUTF(titanium_compiler_version());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_titanium_NativeTitanium_validateSource(JNIEnv* env, jclass, jstring source) {
    if (source == nullptr) return env->NewStringUTF("Source must not be null");
    const char* utf = env->GetStringUTFChars(source, nullptr);
    if (utf == nullptr) return nullptr;
    std::array<char, 2048> error{};
    const auto status = titanium_validate_source(utf, error.data(), error.size());
    env->ReleaseStringUTFChars(source, utf);
    return status == TITANIUM_CAPI_OK ? nullptr : env->NewStringUTF(error.data());
}
