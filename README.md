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
| CI | [![Titanium CI](https://github.com/\samuel-dev333/Linguagem-titanium/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/\samuel-dev333/Linguagem-titanium/actions/workflows/ci.yml) |
| Branch principal | main |
| Último commit | [55c77d4](https://github.com/\samuel-dev333/Linguagem-titanium/commit/55c77d4) — fix(ci): correct GitHub Actions dashboard expressions (2026-12-25) |
| Dashboard atualizado | 2026-12-25 17:49 UTC |

[Execução que atualizou este painel](\https://github.com/\samuel-dev333/Linguagem-titanium/actions/runs/\51824511268).
<!-- TITANIUM-DASHBOARD:END -->

## Sintaxe inicial

Programas Titanium são escritos diretamente no arquivo `.ti`. Não é necessário declarar `fn main()` nem usar chaves:

```ti
print("oi");
```

O ponto e vírgula é obrigatório.

## Arquitetura atual

- **Lexer:** transforma o código-fonte em tokens.
- **Parser:** valida a sintaxe e constrói a AST.
- **AST:** representa o programa.
- **Codegen:** converte a AST em LLVM IR.
- **titc:** executável de linha de comando que coordena o frontend e grava o LLVM IR.

O backend atual implementa a instrução `print("texto");`, gerando uma função `main` LLVM que chama a função C `puts`. A função `main` existe no LLVM IR gerado para o ponto de entrada nativo; ela **não** é exigida na sintaxe Titanium.

**Limite desta etapa:** o compilador gera LLVM IR textual (`.ll`). Ainda não gera executáveis nativos, bibliotecas compartilhadas, nem implementa o linker. Tipos, variáveis, expressões, módulos e importações ainda não fazem parte do frontend.

## Requisitos

- CMake 3.20 ou superior
- Compilador C++17
- LLVM com arquivos de desenvolvimento e pacote CMake
- Ninja (para usar o mesmo gerador do CI)

## Ferramentas verificadas no CI

O workflow principal executa em Ubuntu 26.04 e usa:

- LLVM/Clang 23.1.8 (distribuição oficial estável)
- CMake e Ninja disponíveis no runner
- GitHub Actions `actions/checkout@v7`
- Padrão da linguagem de implementação: C++17

O CI baixa o pacote oficial LLVM 23.1.8 da página de releases do projeto LLVM, valida a versão e os headers necessários, compila o compilador e executa os testes.

## Compilação local

É necessário informar ao CMake onde está o pacote LLVM. Em sistemas com `llvm-config`:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Compilar um arquivo Titanium para LLVM IR

```sh
./build/titc tests/teste.ti
```

O comando cria `tests/teste.ll`. Para escolher outro destino:

```sh
./build/titc tests/teste.ti -o build/teste.ll
```

O arquivo `.ll` pode ser inspecionado com ferramentas LLVM, como `llvm-as` e `opt`, quando instaladas.

## Biblioteca padrão

`std/biblioteca.ti` é o ponto inicial reservado para a biblioteca padrão oficial. Está vazio intencionalmente: o Titanium ainda não possui sintaxe de módulos ou importação, portanto não há declarações de biblioteca que possam ser carregadas corretamente nesta etapa.

## Licença

Apache License 2.0. Consulte `LICENSE`.
