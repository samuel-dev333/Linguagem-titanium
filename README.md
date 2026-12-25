# Titanium

Titanium é uma linguagem de programação de sistemas em desenvolvimento. Seu compilador oficial será o `titc`, implementado em C++ e planejado para usar LLVM como backend.

## Sintaxe inicial

Um programa Titanium simples é escrito diretamente no arquivo `.ti`, sem exigir `fn main()` ou chaves:

```ti
print("oi");
```

## Estado atual

A versão inicial implementa um frontend mínimo em C++: Lexer, AST, Parser e um interpretador temporário para validar a sintaxe `print("texto");`. **Esta versão ainda não gera código nativo nem LLVM IR.**

## Compilar

Requisitos: CMake 3.20 ou superior e compilador C++ com suporte a C++17.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## Executar

```sh
./build/titc tests/hello.ti
```

Saída esperada:

```text
oi
```

No Windows, o executável será `build/Release/titc.exe` em geradores multi-config, como Visual Studio.

## Licença

Apache License 2.0. Consulte `LICENSE`.
