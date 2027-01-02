# Titanium

Titanium é uma linguagem de programação de sistemas em desenvolvimento. Seu compilador, `titc`, tem núcleo em C++26 (base atual; C++27 pendente de suporte estável do toolchain), oferece uma interface pública C ABI e usa LLVM para gerar código de máquina nativo por meio de LLVM IR.

<!-- TITANIUM-DASHBOARD:START -->
## 📊 Project Dashboard

| Information | Status |
|---|---|
| Version | 1.27.18.13 |
| Compiler implementation | C++26 (base atual; C++27 pendente de suporte estável do toolchain) |
| Backend | LLVM 23.1.8 |
| Build | CMake + Ninja |
| CI | [![Titanium CI](https://github.com/samuel-dev333/Linguagem-titanium/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/samuel-dev333/Linguagem-titanium/actions/workflows/build.yml) |
| Default branch | main |
| Latest commit | [18e2ee5](https://github.com/samuel-dev333/Linguagem-titanium/commit/18e2ee5) — docs: update project dashboard (2027-01-01) |
| Dashboard date (Brasília) | 2027-01-01 |
| Horário de Brasília (24 horas) | `22:34:19 (BRT)` |
| Horário de Brasília (12 horas) | `10:34:19 PM (BRT)` |

[Workflow run that updated this dashboard](https://github.com/samuel-dev333/Linguagem-titanium/actions/runs/53230179200).
<!-- TITANIUM-DASHBOARD:END -->

## Sintaxe inicial

> **Catálogo completo:** consulte [Catálogo de Sintaxe da Titanium](docs/SYNTAX-CATALOG.md) para a gramática, tokens, operadores, precedência, tipos, exemplos e recursos ainda não implementados.

A sintaxe da Titanium usa instruções terminadas obrigatoriamente por ponto e vírgula. Espaços e tabulações fora de strings são ignorados pelo lexer; espaços dentro de strings são preservados.

### Exibir texto literal

Use parênteses e uma string. O conteúdo é exibido sem avaliação matemática:

```ti
print("8+7=");
print("Olá, Titanium!");
```

Exit:

```text
8+7=
Olá, Titanium!
```

### Calcular e exibir uma expressão inteira

Use chaves com uma string entre aspas duplas. A string deve terminar em `=`; o conteúdo anterior é analisado como expressão, calculado e exibido junto do resultado:

```ti
print{"8+7="};
print{"2+3*4="};
print{"(2+3)*4="};
```

Exit:

```text
8+7=15
2+3*4=14
(2+3)*4=20
```

**A forma com aspas duplas é obrigatória para cálculos.** `print{"8+7="};` calcula, enquanto `print("8+7=");` imprime literalmente. A forma sem aspas dentro das chaves foi removida.

```ti
print{"8+7="};
print("8+7=");
```

Saída:

```text
8+7=15
8+7=
```

A precedência matemática é respeitada: multiplicação e divisão antes de adição e subtração; parênteses podem alterar a ordem. Nesta etapa, as expressões usam inteiros com sinal de 64 bits e divisão inteira. Literais fora do intervalo de `i64` e divisões por zero com divisor literal direto são rejeitados. Verificações de overflow aritmético e divisão por zero em tempo de execução ainda não estão implementadas.

### Variáveis e constantes (i64)

Declare variáveis com `let` e constantes com `const`. Nesta etapa, ambas exigem tipo explícito `i64` e inicialização:

```ti
let idade: i64 = 11;
const limite: i64 = 100;
print{"idade+limite="};
```

Saída: `idade+limite=111`. O compilador rejeita nomes não declarados, declarações duplicadas e tipos ainda não suportados. A atribuição após a declaração ainda não está implementada.

### comment

Comentários começam com `#`:

```ti
# Comentário
print("Olá!");
```
Exit 

```ti
Olá!
```
## implementation status 

- **Lexer (C++):** reconhece strings, identificadores, números inteiros, operadores aritméticos, delimitadores, comentários, quebras de linha e a palavra reservada `import`.
- **Parser (C++):** reconhece importações de módulos, `print("texto");` para texto literal e `print{"expressão="};` para cálculos; exige ponto e vírgula em todas as instruções.
- **ModuleLoader (C++):** resolve módulos relativos e a biblioteca padrão, remove imports antes da geração de código, deduplica módulos e rejeita ciclos.
- **Expressões matemáticas:** constrói uma árvore de expressões para operações inteiras `+`, `-`, `*`, `/`, sinais unários, parênteses e referências a variáveis; as operações são emitidas para LLVM IR.
- **AST (C++):** representa importações, instruções de texto, cálculos e declarações `let`/`const`, além dos nós de expressões literais, variáveis, unárias e binárias.
- **Codegen (C++/LLVM):** constrói módulos LLVM, gera armazenamento e leituras de variáveis `i64` e emite chamadas de saída para texto e resultados matemáticos.
- **Optimizer (C++/LLVM):** executa o pipeline padrão `default<O3>` do LLVM nos módulos usados para gerar executáveis nativos.
- **Backend de máquina:** usa `CodeGenOptLevel::Aggressive` ao emitir objetos nativos.
- **TargetMachine (C++/LLVM):** seleciona triples LLVM, CPU e recursos e emite objetos/Assembly para targets disponíveis na distribuição LLVM.
- **Linker (C++):** aceita driver explícito, sysroot e argumentos separados; descobre executáveis por configuração e PATH sem invocar shell. Para targets Android, exige executáveis PIE.
- **ELF Linux/Android:** o backend gera ELF para Linux x86, x86_64, ARMv7 e ARM64 e Android `armeabi-v7a`, `arm64-v8a`, `x86` e `x86_64`; o CI faz linkedição e valida cabeçalhos, ABI e interpretadores Android.
- **Windows:** os destinos x86 e x86_64 geram executáveis PE/COFF com MinGW-w64. Windows ARM64 tem alias LLVM, mas requer uma toolchain de linkedição ARM64 dedicada.
- **titc:** oferece `check`, `emit-ir`, `emit-asm`, `build`, `targets`, `--target`, `--cpu`, `--features`, `--sysroot` e `--linker`, além da resolução automática de imports `.ti`.

O LLVM IR gerado contém uma função nativa `main` que chama a função C `puts`. A sintaxe Titanium não exige declarar `main`. No comando `build`, o módulo passa pelo pipeline LLVM `default<O3>` antes da emissão do objeto; o backend também recebe nível de otimização agressivo.

### Limites desta etapa

- Sem `--target`, a compilação usa o target nativo. Com `--target`, o LLVM emite objetos/Assembly para o triple escolhido, desde que o backend correspondente esteja incluído na instalação LLVM.
- A linkedição cruzada exige um driver, sysroot, bibliotecas de sistema e runtime compatíveis com o destino. A presença de um alias ou a emissão de Assembly não certifica, por si só, um executável funcional.
- Os onze aliases e exemplos de configuração estão em [Cross-compilation](docs/CROSS-COMPILATION.md). Cada ABI só deve ser declarada validada depois de compilar, linkar e executar/testar o artefato em ambiente compatível.
- Atribuição após declaração, tipos além de i64, funções, controle de fluxo e blocos por indentação ainda não estão implementados.
- A AST e o Codegen já representam operações matemáticas como instruções LLVM. O pipeline O3 pode otimizar essas operações no caminho de geração de executáveis nativos; a saída `emit-ir` mostra o IR gerado antes da otimização.
- LTO/ThinLTO não está habilitado; será integrado quando o linker e a configuração de targets oferecerem uma interface segura para isso.
- SIMD/vectorization depende de loops e operações vetoriais representados no IR; a linguagem ainda não possui esses constructos.
- Os cálculos atuais usam inteiros de 64 bits; números decimais ainda não estão implementados.
- O núcleo `MemoryChecker` implementa e testa regras básicas de ownership, move e empréstimos, mas ainda não analisa programas `.ti`.
- A C ABI inicial expõe a versão do compilador e a validação sintática; FFI completa e bindings ainda não estão implementados.

## Arquitetura e tecnologias

- **C++26 (base atual; C++27 pendente de suporte estável do toolchain):** implementação principal do compilador.
- **C23:** runtime nativa e interface pública C ABI para consumidores escritos em C.
- **CMake:** configuração e build.
- **Shell:** automação de build, testes e empacotamento.
- **Assembly:** saída nativa emitida pelo backend LLVM; rotinas escritas manualmente serão usadas apenas quando justificadas por uma otimização específica.
- **LLVM:** representação intermediária, otimização e geração de código nativo para X86, ARM, AArch64, RISC-V e WebAssembly.

A interoperabilidade com outras linguagens será construída por interfaces documentadas, começando por C ABI/FFI e bindings específicos. A compatibilidade depende da ABI, runtime e plataforma de cada linguagem; não é automática nem universal.

## Requisitos

- CMake 3.31 ou superior (CI fixado em 4.5.2)
- Compilador C++26 (base atual; C++27 pendente de suporte estável do toolchain)
- LLVM 23.1.8 (configuração usada no CI)
- Clang ou driver C compatível disponível no PATH para linkedição
- Ninja (para usar o mesmo gerador do CI)

## Ferramentas verificadas no CI

O workflow principal executa em Ubuntu 26.04 e usa:

- LLVM/Clang 23.1.8 (última versão estável confirmada no release oficial)
- CMake e Ninja instalados a partir do runner Ubuntu 26.04
- GitHub Actions com versões fixadas por SHA; versões atuais e scanners estão documentados em `docs/SECURITY-TOOLCHAIN.md`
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


### Android com Termux (ELF nativo)

O script `scripts/build-android-termux.sh` configura e compila o `titc` dentro do próprio Termux. O resultado é um executável ELF PIE nativo para a arquitetura/ABI do Termux em execução, vinculado à Bionic — não é um APK. O script confere a classe ELF, a máquina, o interpretador dinâmico `/system/bin/linker` ou `/system/bin/linker64` e executa o programa gerado.

Instale as dependências no Termux:

```sh
pkg install clang cmake ninja llvm binutils git
```

Depois, na raiz do repositório:

```sh
chmod +x scripts/build-android-termux.sh
./scripts/build-android-termux.sh
```

O script configura o CMake com o LLVM fornecido pelo Termux, compila, executa os testes e tenta compilar e executar um pequeno programa Titanium. A compatibilidade só deve ser considerada confirmada depois que esse processo terminar com sucesso no dispositivo/ABI de destino.

## Comandos do compilador

Validar a sintaxe:

```sh
./build/titc check tests/teste.ti
```

Gerar LLVM IR:

```sh
./build/titc emit-ir tests/teste.ti -o build/teste.ll
```

Gerar Assembly nativo:

```sh
./build/titc emit-asm tests/teste.ti -o build/teste.s
```

Gerar um executável nativo:

```sh
./build/titc build tests/teste.ti -o build/titanium-hello
./build/titanium-hello
```

Saída esperada:

```text
oi
8+7=15
```

Mostrar a versão:

```sh
./build/titc --version
```

## Biblioteca padrão e módulos

A biblioteca padrão inicial está em `std/biblioteca.ti`. Ela fornece constantes oficiais para unidades de tempo, tamanhos binários, escalas matemáticas e códigos de saída.

Importe a biblioteca no início de um arquivo:

```ti
import "biblioteca.ti";

print{"TITANIUM_VERSION_MAJOR="};
print{"TIME_SECONDS_PER_MINUTE="};
print{"SIZE_BYTES_PER_KIB="};
```

O `titc` procura primeiro o arquivo relativo ao módulo importador e, depois, nos diretórios da biblioteca padrão. A variável de ambiente `TITANIUM_STDLIB_DIR` permite configurar um diretório alternativo. Imports devem ficar no início do arquivo, usar caminhos relativos e terminar em `.ti`. Os módulos são processados antes do arquivo principal; importações repetidas são carregadas uma vez e ciclos são rejeitados.

**Limite atual:** a Titanium ainda não possui funções, tipos compostos ou aliases de módulos. Portanto, esta primeira versão da biblioteca oferece constantes `i64` utilizáveis diretamente. Funções da biblioteca padrão dependem da implementação completa de funções e chamadas na linguagem.

## Próximas etapas

1. Implementar indentação e blocos no estilo Python.
2. Implementar atribuição mutável, inferência de tipos e tipos nativos adicionais (f64, bool e string).
3. Integrar o `MemoryChecker` à AST, ao parser e ao comando `check`.
4. Implementar funções, controle de fluxo, estruturas e módulos.
5. Desenvolver a API C ABI/FFI e bindings para interoperabilidade.
6. Expandir a AST tipada e a geração LLVM para f64, bool e string.
7. Implementar variáveis locais em SSA, `alloca` no entry block e promoção `mem2reg`.
8. Adicionar LTO/ThinLTO configurável e benchmarks comparativos com Clang `-O3`.
9. Completar e certificar a matriz de dez destinos com toolchains, sysroots, linkedição e testes independentes.

## Artefatos por arquitetura

O CI publica **arquivos binários individuais, sem compactação**: oito arquivos `.EFL` para Android/Linux, dois arquivos `.PE` para Windows e dez manifestos auxiliares `.AG`.

- **Android (ELF):** `Android-EFL-armeabi-v7a.EFL`, `Android-EFL-arm64-v8a.EFL`, `Android-EFL-x86.EFL` e `Android-EFL-x86_64.EFL`.
- **Linux (ELF):** `Linux-EFL-armv7.EFL`, `Linux-EFL-arm64.EFL`, `Linux-EFL-x86.EFL` e `Linux-EFL-x86_64.EFL`.
- **Windows (PE/COFF):** `Windows-x86.PE` e `Windows-x86_64.PE`.

Cada arquivo `.AG` é um manifesto JSON separado com plataforma, arquitetura, formato binário, nome do artefato, tamanho e SHA-256. O CI valida os cabeçalhos e confere os hashes. Os binários não são colocados dentro de ZIP, TAR ou outro pacote compactado; cada `.EFL` e `.PE` permanece disponível individualmente como artefato do GitHub Actions.

## License

Apache License 2.0. Consulte `LICENSE` ou acesse http://www.apache.org/licenses/


## Interoperabilidade planejada

A matriz de integração da Titanium contempla Shell (CLI e automação), C e C++ (ABI/headers), C# (.NET P/Invoke), Assembly (backend LLVM), Python (ctypes), Kotlin (JNI/FFI), Lua (C API), Ruby (Fiddle/FFI) e Rust (extern C). A ABI C é a fronteira comum; bindings específicos serão considerados concluídos somente após implementação e testes automatizados por linguagem. A lista representa o escopo oficial de compatibilidade, não declara bindings completos já disponíveis.
