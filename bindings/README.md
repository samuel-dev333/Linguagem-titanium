# Titanium language interoperability

The supported integration boundary is the stable C ABI in `include/titanium/CAPI.h`.
The shared library is built as `libtitanium.so` (or the platform-equivalent DLL/dylib)
and installed with the public header.

| Language | Integration path | Example |
|---|---|---|
| Shell | `titc` command-line interface | `shell/titanium.sh` |
| C | Public C ABI header | `include/titanium/CAPI.h` |
| C++ | C ABI or direct C++ frontend headers | CMake target `titanium_frontend` |
| C# | P/Invoke | `csharp/Titanium.cs` |
| Assembly | Call exported C ABI symbols using the platform ABI | native linker |
| Python | `ctypes` | `python/titanium.py` |
| Kotlin/JVM | JNI or JNA over the C ABI | platform integration layer |
| Lua | LuaJIT FFI | `luajit/titanium.lua` |
| Ruby | Fiddle | `ruby/titanium.rb` |
| Rust | `extern "C"` | `rust/titanium.rs` |

The examples cover version lookup and source validation. They do not claim a complete
compiler frontend, runtime, or language-to-language object ABI. Kotlin/JVM applications
can use JNI/JNA; an Android-specific JNI bridge and automated per-language integration
tests remain follow-up work. Lua support in this directory uses LuaJIT FFI; standard
PUC-Lua requires a native module built against its C API.
