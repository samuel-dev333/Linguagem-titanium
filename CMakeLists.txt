cmake_minimum_required(VERSION 3.20)
project(Titanium VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(titc
    src/main.cpp
    src/lexer/Lexer.cpp
    src/parser/Parser.cpp
    src/runtime/Interpreter.cpp
)
target_include_directories(titc PRIVATE include)

include(CTest)
if(BUILD_TESTING)
    add_executable(titanium_frontend_tests
        tests/frontend_tests.cpp
        src/lexer/Lexer.cpp
        src/parser/Parser.cpp
        src/runtime/Interpreter.cpp
    )
    target_include_directories(titanium_frontend_tests PRIVATE include)
    add_test(NAME titanium_frontend_tests COMMAND titanium_frontend_tests)
endif()
