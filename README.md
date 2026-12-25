# Titanium

Titanium é uma linguagem de programação de sistemas em desenvolvimento. Seu compilador, `titc`, é implementado em C++ e usa LLVM para gerar LLVM IR.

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
| Último commit | [25ad34f](https://github.com/samuel-dev333/Linguagem-titanium/commit/25ad34f) — docs: document initial ownership and borrowing checker (2026-12-25) |
| Dashboard atualizado | 2026-12-25 18:38 UTC |

[Execução que atualizou este painel](https://github.com/samuel-dev333/Linguagem-titanium/actions/runs/51830462693).
<!-- TITANIUM-DASHBOARD:END -->

## Sintaxe inicial

Programas Titanium são escritos diretamente no arquivo `.ti`. Não é necessário declarar `fn main()` nem usar chaves:

```ti
print("oi");
```

O ponto e vírgula é obrigatório.

## Estado da implementação

- **Lexer:** transforma o código-fonte em tokens.
- **Parser:** valida a sintaxe e constrói a AST.
- **AST:** representa o programa.
- **Codegen:** constrói módulos LLVM validados.
- **TargetMachine:** emite arquivos objeto para a arquitetura nativa do computador.
- **Linker:** invoca Clang ou um driver C compatível para produzir o executável.
- **titc:** oferece os comandos `check`, `emit-ir`, `build` e `--version`.

A implementação atual reconhece a instrução `print("texto");`. O LLVM IR gerado contém uma função nativa `main` que chama a função C `puts`. A função `main` não é exigida na sintaxe Titanium.

### Limites desta etapa

- A geração de objetos e executáveis é para o **target nativo da máquina hospedeira**.
- Targets cruzados (por exemplo, compilar para Android a partir do Linux) ainda não estão implementados.
- O linker externo precisa estar disponível no `PATH` (Clang, `cc` ou `gcc`).
- A sintaxe de variáveis, tipos e expressões ainda não está implementada; portanto, as regras de memória ainda não estão conectadas ao parser nem ao comando `check`.
- O `MemoryChecker` já implementa e testa a base semântica de ownership, move, empréstimos `&T`/`&mut T` e escopos, mas ainda não analisa programas `.ti`.
- Funções, módulos, bibliotecas compartilhadas e JIT ainda não fazem parte da linguagem implementada.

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

O CI baixa o pacote oficial LLVM 23.1.8 da página de releases do projeto LLVM, valida a versão e os headers necessários, compila o compilador, executa os testes e verifica a criação e execução de um programa nativo.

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

O comando antigo continua disponível:

```sh
./build/titc tests/teste.ti -o build/teste.ll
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

1. Completar o pipeline de compilação nativa e suporte a targets configuráveis.
2. Integrar o `MemoryChecker` à AST, ao parser e ao comando `check` quando a sintaxe de variáveis e tipos for adicionada.
3. Implementar sistema de tipos, inferência e análise semântica.
4. Adicionar funções, controle de fluxo, estruturas e módulos.
5. Expandir targets e interoperabilidade multiplataforma.

## Licença

Apache License 2.0. Consulte `LICENSE`.
