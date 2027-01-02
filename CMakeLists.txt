cmake_minimum_required(VERSION 3.31...4.5)
project(Titanium VERSION 1.27.18.13 LANGUAGES C CXX ASM)

include(GNUInstallDirs)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Using LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "LLVMConfig.cmake: ${LLVM_DIR}")
message(STATUS "LLVM targets built: ${LLVM_TARGETS_TO_BUILD}")

add_definitions(${LLVM_DEFINITIONS})

# Matriz multi-arquitetura: X86, ARM, AArch64, RISCV e WebAssembly.
# Uma instalação LLVM configurada com "all" também é suportada.
if("${LLVM_TARGETS_TO_BUILD}" STREQUAL "all")
    set(TITANIUM_LLVM_TARGET_INITIALIZERS_ALL ON)
    llvm_map_components_to_libnames(TITANIUM_LLVM_LIBS all)
else()
    foreach(REQUIRED_TARGET IN ITEMS X86 ARM AArch64 RISCV WebAssembly)
        list(FIND LLVM_TARGETS_TO_BUILD "${REQUIRED_TARGET}" REQUIRED_TARGET_INDEX)
        if(REQUIRED_TARGET_INDEX EQUAL -1)
            message(FATAL_ERROR
                "LLVM precisa incluir os backends X86, ARM, AArch64, RISCV e WebAssembly. "
                "Ausente: ${REQUIRED_TARGET}. Reconfigure LLVM com "
                "Defina LLVM_TARGETS_TO_BUILD para incluir X86, ARM, AArch64, RISCV e WebAssembly (ou all).")
        endif()
    endforeach()

    llvm_map_components_to_libnames(TITANIUM_LLVM_LIBS
        Core
        Support
        Analysis
        TransformUtils
        ScalarOpts
        InstCombine
        IPO
        Vectorize
        Passes
        Target
        MC
        MCParser
        CodeGen
        AsmPrinter
        AsmParser
        X86
        ARM
        AArch64
        RISCV
        WebAssembly
    )
endif()

add_library(titanium_frontend
    src/lexer/Lexer.cpp
    src/parser/Parser.cpp
    src/modules/ModuleLoader.cpp
    src/codegen/Codegen.cpp
    src/codegen/TargetMachine.cpp
    src/codegen/Optimizer.cpp
    src/codegen/LLVMOptimizer.cpp
    src/linker/Linker.cpp
    src/package/PackageBuilder.cpp
    src/semantic/MemoryChecker.cpp
)

target_include_directories(titanium_frontend
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${LLVM_INCLUDE_DIRS}
)

set_target_properties(titanium_frontend PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(titanium_frontend PUBLIC ${TITANIUM_LLVM_LIBS})
if(TITANIUM_LLVM_TARGET_INITIALIZERS_ALL)
    target_compile_definitions(titanium_frontend PRIVATE TITANIUM_LLVM_ALL_TARGETS)
endif()
target_compile_definitions(titanium_frontend PRIVATE
    TITANIUM_VERSION="${PROJECT_VERSION}"
    TITANIUM_STDLIB_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/std"
    TITANIUM_STDLIB_INSTALL_DIR="${CMAKE_INSTALL_FULL_DATADIR}/titanium/std"
)

add_library(titanium_ffi SHARED src/api/CAPI.cpp)
target_link_libraries(titanium_ffi PRIVATE titanium_frontend)
target_include_directories(titanium_ffi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(titanium_ffi PRIVATE TITANIUM_VERSION="${PROJECT_VERSION}" TITANIUM_ABI_BUILD=1)
set_target_properties(titanium_ffi PROPERTIES
    OUTPUT_NAME titanium
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    VERSION 27.0.0
    SOVERSION 27
)

if(ANDROID)
    add_library(titanium_jni SHARED src/ffi/JniBridge.cpp)
    target_link_libraries(titanium_jni PRIVATE titanium_ffi)
elseif(DEFINED ENV{JAVA_HOME})
    find_package(JNI QUIET)
    if(JNI_FOUND)
        add_library(titanium_jni SHARED src/ffi/JniBridge.cpp)
        target_include_directories(titanium_jni PRIVATE ${JNI_INCLUDE_DIRS})
        target_link_libraries(titanium_jni PRIVATE titanium_ffi ${JNI_LIBRARIES})
    endif()
endif()

add_executable(titc src/main.cpp)
target_link_libraries(titc PRIVATE titanium_frontend)
target_compile_definitions(titc PRIVATE TITANIUM_VERSION="${PROJECT_VERSION}")

install(TARGETS titc RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS titanium_ffi LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES include/titanium/CAPI.h include/titanium/Titanium.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/titanium)
add_library(Titanium::ABI ALIAS titanium_ffi)
install(FILES std/biblioteca.ti DESTINATION ${CMAKE_INSTALL_DATADIR}/titanium/std)

include(CTest)
if(BUILD_TESTING)
    add_executable(titanium_frontend_tests tests/frontend_tests.cpp)
    target_link_libraries(titanium_frontend_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_frontend_tests COMMAND titanium_frontend_tests)

    add_executable(titanium_memory_checker_tests tests/memory_checker_tests.cpp)
    target_link_libraries(titanium_memory_checker_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_memory_checker_tests COMMAND titanium_memory_checker_tests)

    add_executable(titanium_cpp_abi_tests tests/abi/cpp_wrapper_tests.cpp)
    target_link_libraries(titanium_cpp_abi_tests PRIVATE titanium_ffi)
    add_test(NAME titanium_cpp_abi_tests COMMAND titanium_cpp_abi_tests)

    add_executable(titanium_c_api_tests tests/c_api_tests.c)
    set_target_properties(titanium_c_api_tests PROPERTIES LINKER_LANGUAGE CXX)
    target_link_libraries(titanium_c_api_tests PRIVATE titanium_ffi)
    add_test(NAME titanium_c_api_tests COMMAND titanium_c_api_tests)

    add_executable(titanium_module_loader_tests tests/module_loader_tests.cpp)
    target_link_libraries(titanium_module_loader_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_module_loader_tests COMMAND titanium_module_loader_tests)

    add_test(NAME titanium_stdlib_check
        COMMAND titc check ${CMAKE_CURRENT_SOURCE_DIR}/std/biblioteca.ti)
    add_test(NAME titanium_stdlib_import_check
        COMMAND titc check ${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib_import.ti)

    add_executable(titanium_optimizer_tests tests/optimizer_tests.cpp)
    target_link_libraries(titanium_optimizer_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_optimizer_tests COMMAND titanium_optimizer_tests)

    add_executable(titanium_target_tests tests/target_tests.cpp)
    target_link_libraries(titanium_target_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_target_tests COMMAND titanium_target_tests)
endif()
