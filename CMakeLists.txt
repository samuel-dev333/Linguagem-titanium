cmake_minimum_required(VERSION 3.20)
project(Titanium VERSION 1.26.3.1 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Using LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "LLVMConfig.cmake: ${LLVM_DIR}")

# LLVM_DEFINITIONS already contains compiler -D flags.
add_definitions(${LLVM_DEFINITIONS})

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
    native
)

add_library(titanium_frontend
    src/api/CAPI.cpp
    src/lexer/Lexer.cpp
    src/parser/Parser.cpp
    src/codegen/Codegen.cpp
    src/codegen/TargetMachine.cpp
    src/codegen/Optimizer.cpp
    src/linker/Linker.cpp
    src/semantic/MemoryChecker.cpp
)

target_include_directories(titanium_frontend
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${LLVM_INCLUDE_DIRS}
)

target_link_libraries(titanium_frontend PUBLIC ${TITANIUM_LLVM_LIBS})
target_compile_definitions(titanium_frontend PRIVATE TITANIUM_VERSION="${PROJECT_VERSION}")

add_executable(titc src/main.cpp)
target_link_libraries(titc PRIVATE titanium_frontend)
target_compile_definitions(titc PRIVATE TITANIUM_VERSION="${PROJECT_VERSION}")

include(CTest)
if(BUILD_TESTING)
    add_executable(titanium_frontend_tests tests/frontend_tests.cpp)
    target_link_libraries(titanium_frontend_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_frontend_tests COMMAND titanium_frontend_tests)

    add_executable(titanium_memory_checker_tests tests/memory_checker_tests.cpp)
    target_link_libraries(titanium_memory_checker_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_memory_checker_tests COMMAND titanium_memory_checker_tests)

    add_executable(titanium_c_api_tests tests/c_api_tests.c)
    set_target_properties(titanium_c_api_tests PROPERTIES LINKER_LANGUAGE CXX)
    target_link_libraries(titanium_c_api_tests PRIVATE titanium_frontend)
    add_test(NAME titanium_c_api_tests COMMAND titanium_c_api_tests)
endif()
