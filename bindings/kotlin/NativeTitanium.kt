package org.titanium

object NativeTitanium {
    init {
        System.loadLibrary("titanium_jni")
    }

    @JvmStatic external fun version(): String

    // Returns null when valid; otherwise returns the parser/validation error.
    @JvmStatic external fun validateSource(source: String): String?
}
