# Ecossistema Titanium — arquitetura e sequência

Este documento registra o escopo completo do ecossistema Titanium e distingue recursos implementados de componentes que ainda dependem de capacidades ausentes na linguagem. Componentes planejados não devem ser tratados como implementados.

## Implementado nesta etapa

- [x] Emissão de objetos ELF Android para ARM64, ARMv7, x86 e x86_64 pelo backend LLVM.
- [x] Modelo de relocação PIC para targets Android e geração de executáveis PIE.
- [x] Testes CTest que verificam magic, classe ELF, endianness e máquina dos objetos Android.
- [x] Script de build nativo Termux que valida o interpretador Bionic e executa o ELF gerado.

- [x] Importação de módulos `.ti` no início dos arquivos.
- [x] Resolução relativa ao arquivo importador.
- [x] Resolução da biblioteca padrão instalada, do diretório de origem ou de `TITANIUM_STDLIB_DIR`.
- [x] Deduplicação de imports, detecção de ciclos e rejeição de imports fora do cabeçalho.
- [x] Biblioteca inicial `std/biblioteca.ti` com constantes `i64`.
- [x] Instalação do arquivo da biblioteca padrão pelo CMake.
- [x] Testes de importação, deduplicação, resolução, ciclo e erros.

## Arquitetura planejada

| Componente | Responsabilidade | Estado |
|---|---|---|
| `tirt` — Titanium Runtime | Inicialização, recursos de execução, alocação e suporte às operações da linguagem | Planejado; depende de funções, strings e modelo de memória |
| `tstd` — Titanium Standard Library | APIs portáveis de strings, coleções, matemática, arquivos, tempo e I/O | Inicial; constantes em `biblioteca.ti` já podem ser importadas |
| Titanium ABI | Convenção de chamadas, layout de tipos, símbolos e compatibilidade binária | Especificação pendente |
| Titanium FFI | Chamadas seguras a APIs C e bibliotecas nativas | C ABI do compilador existe; FFI na linguagem pendente |
| Toolchain Manager | Descoberta e validação de LLVM, linker, SDK, NDK e sysroot | Parcial; `targets` e opções de linker existem, `doctor` pendente |
| Package Manager | Dependências, lockfile, resolução e cache | Pendente; depende de módulos e metadados de pacote |
| `titanium-lsp` | Diagnósticos, autocomplete, símbolos e navegação via LSP | Pendente; depende de análise semântica incremental |
| Debugger Integration | Informações de depuração e integração LLDB | Pendente; depende de símbolos e mapeamento de fontes |
| Formatter | Formatação determinística da sintaxe Titanium | Pendente |
| Test Runner | Descoberta, execução e relatórios de testes `.ti` | Pendente |
| Sanitizers | Verificações de memória e comportamento indefinido | Pendente; integrar com runtime e LLVM |
| Build Cache | Cache por hash de fonte, flags, toolchain e dependências | Pendente |
| Reproducible Builds | Builds repetíveis e proveniência dos artefatos | Pendente |
| JIT / REPL | Execução interativa com LLVM ORC | Pendente; depende de funções, escopos e semântica de execução |
| Kernel / TitaniumOS | Sistema operacional experimental independente | Não faz parte do compilador; não priorizar |

## Sequência de implementação

1. Estabilizar parser, AST, semântica, módulos e testes.
2. Definir tipos fundamentais (`bool`, inteiros de largura fixa, `f64`, strings), funções, escopos e controle de fluxo.
3. Especificar ABI, convenções de chamada, layout e modelo de ownership/memória.
4. Construir `tirt` e expandir `tstd` com funções reais, testes e documentação.
5. Completar FFI C e bindings por plataforma, com validação de ABI.
6. Implementar `titc doctor`, perfis de toolchain e diagnósticos acionáveis.
7. Implementar formatter, test runner, LSP e integração de depuração.
8. Adicionar package manager, lockfile, cache e builds reproduzíveis.
9. Avaliar JIT/REPL depois que a semântica da linguagem estiver estável.

## Critérios de qualidade

- Cada recurso deve ter testes positivos, negativos e de regressão.
- Não declarar suporte a uma ABI sem compilar, linkar e executar em ambiente compatível.
- Não expor funções na biblioteca padrão antes de existirem tipos e chamadas de função na linguagem.
- Não tratar a C ABI do compilador como se fosse uma FFI completa da linguagem.
- Não adicionar um kernel ao compilador: TitaniumOS, se desejado, deve ser um projeto separado.
