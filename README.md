# Titanium

Titanium é uma linguagem de programação de sistemas em desenvolvimento. Seu compilador, `titc`, tem núcleo em C++ e usa LLVM para gerar código de máquina nativo por meio de LLVM IR.

<!-- TITANIUM-DASHBOARD:START -->
## 📊 Dashboard do projeto

| Informação | Estado |
|---|---|
| Versão | 1.26.2.1 |
| Implementação do compilador | C++17 |
| Backend | LLVM 23.1.8 |
| Build | CMake + Ninja |
| CI | [![Titanium CI](https://github.com/samuel-dev333/Linguagem-titanium/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/samuel-dev333/Linguagem-titanium/actions/workflows/ci.yml) |
| Branch principal | main |
| Último commit | [ee4defc](https://github.com/samuel-dev333/Linguagem-titanium/commit/ee4defc) — test(frontend): cover real newline-separated Titanium statements (2026-12-25) |
| Dashboard atualizado | 2026-12-25 19:00 UTC |

[Execução que atualizou este painel](https://github.com/samuel-dev333/Linguagem-titanium/actions/runs/51833072303).
<!-- TITANIUM-DASHBOARD:END -->

## Sintaxe inicial

A sintaxe da Titanium está evoluindo para um estilo legível inspirado em Python. Quebras de linha separam instruções e o ponto e vírgula é opcional:

```ti
print("oi")

print("segunda linha")
```

Comentários começam com `#`:

```ti
# Isto é um comentário
print("Olá, Titanium")
```

O formato antigo com ponto e vírgula continua aceito:

```ti
print("oi");
```

## Estado da implementação

- **Lexer (C++):** reconhece strings, identificadores, parênteses, comentários e quebras de linha.
- **Parser (C++):** reconhece a instrução `print`, com separação por newline ou ponto e vírgula.
- **AST (C++):** representa o programa.
- **Codegen (C++/LLVM):** constrói módulos LLVM.
- **TargetMachine (C++/LLVM):** emite arquivos objeto para o target nativo da máquina hospedeira.
- **Linker (C++):** invoca Clang ou um driver C compatível para produzir o executável.
- **titc:** oferece `check`, `emit-ir`, `build` e `--version`.

O LLVM IR gerado contém uma função nativa `main` que chama a função C `puts`. A sintaxe Titanium não exige declarar `main`.

### Limites desta etapa

- A geração de objetos e executáveis é para o **target nativo da máquina hospedeira**.
- Targets cruzados ainda não estão implementados.
- O linker externo precisa estar disponível no `PATH` (Clang, `cc` ou `gcc`).
- Variáveis, tipos, expressões, funções, controle de fluxo e blocos por indentação ainda não estão implementados.
- O núcleo `MemoryChecker` implementa e testa regras básicas de ownership, move e empréstimos, mas ainda não analisa programas `.ti`.
- A API de interoperabilidade multilíngue ainda não está implementada.

## Arquitetura e tecnologias

- **C++17 ou superior:** implementação principal do compilador.
- **C:** ABI, runtime e interoperabilidade nativa planejada.
- **CMake:** configuração e build.
- **Shell:** automação de build, testes e empacotamento.
- **Assembly:** componentes e testes específicos de arquitetura quando necessários.
- **LLVM:** representação intermediária, otimização e geração de código nativo.

A interoperabilidade com outras linguagens será construída por interfaces documentadas, começando por C ABI/FFI e bindings específicos. A compatibilidade depende da ABI, runtime e plataforma de cada linguagem; não é automática nem universal.

## Requisitos

- CMake 3.20 ou superior
- Compilador C++17
- LLVM 23.1.8 (configuração usada no CI)
- Clang ou driver C compatível disponível no PATH para linkedição
- Ninja (para usar o mesmo gerador do CI)

## Ferramentas verificadas no CI

O workflow principal executa em Ubuntu 26.04 e usa:

- LLVM/Clang 23.1.8 (distribuição oficial estável)
- CMake e Ninja disponíveis no runner
- GitHub Actions `actions/checkout@v7`
- Padrão da implementação: C++17

O CI baixa o pacote oficial LLVM 23.1.8, valida a versão e os headers necessários, compila o compilador, executa os testes e verifica a criação e execução de um programa nativo.

## Compilação local

É necessário informar ao CMake onde está o pacote LLVM. Em sistemas com `llvm-config`:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Comandos do compilador

Validar a sintaxe:

```sh
./build/titc check tests/teste.ti
```

Gerar LLVM IR:

```sh
./build/titc emit-ir tests/teste.ti -o build/teste.ll
```

Gerar um executável nativo:

```sh
./build/titc build tests/teste.ti -o build/titanium-hello
./build/titanium-hello
```

Saída esperada:

```text
oi
```

Mostrar a versão:

```sh
./build/titc --version
```

## Biblioteca padrão

`std/biblioteca.ti` é o ponto inicial reservado para a biblioteca padrão oficial. Está vazio intencionalmente: a Titanium ainda não possui sintaxe de módulos ou importação.

## Próximas etapas

1. Implementar indentação e blocos no estilo Python.
2. Implementar variáveis, tipos, inferência e expressões.
3. Integrar o `MemoryChecker` à AST, ao parser e ao comando `check`.
4. Implementar funções, controle de fluxo, estruturas e módulos.
5. Desenvolver a API C ABI/FFI e bindings para interoperabilidade.
6. Expandir targets e validar builds nativos em diferentes arquiteturas.

## Licença

Apache License 2.0. Consulte `LICENSE`.
