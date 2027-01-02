# Titanium ABI (TABI) — Especificação 27

**Identidade:** Titanium ABI  
**Sigla:** TABI  
**Versão da ABI:** 27.0.0 (major 27)  
**Linguagem proprietária:** Titanium  
**Interface pública padrão:** C ABI  
**Implementação de referência:** C++26 + LLVM  
**Plataformas-alvo:** Windows, Linux, Android, ChromeOS e Wear OS  
**iOS:** fora do escopo.

## 1. Escopo e garantias

TABI define contratos binários entre o compilador/runtime Titanium e módulos externos no mesmo processo. ABI não é API de alto nível e não torna objetos internos de C++, JVM, CLR, Python, Ruby ou Lua binariamente intercambiáveis.

A versão 27 define uma fronteira C estável, adaptadores idiomáticos por linguagem e IPC/RPC independente para processos e arquiteturas diferentes. A compatibilidade só pode ser anunciada para uma combinação de sistema operacional, arquitetura, toolchain e versão que tenha passado pelos testes TABI correspondentes.

## 2. Arquitetura normativa

1. **Titanium language layer:** semântica, módulos e tipos Titanium.
2. **C++26 implementation layer:** implementação de referência e integração LLVM. STL, exceções, RTTI, templates e classes C++ não atravessam a fronteira pública.
3. **TABI C ABI:** símbolos extern C, convenção de chamada definida, tipos C de largura fixa, estruturas versionadas e handles opacos.
4. **Language adapters:** Shell/CLI, Kotlin/JNI, C, C++26, C#/P/Invoke, Rust/extern C, Lua FFI, Python/ctypes e Ruby/Fiddle.
5. **IPC/RPC:** protocolo independente para processos. Não serializa structs nativas nem ponteiros.
6. **OS adapters:** carregamento dinâmico e APIs nativas isoladas por plataforma.

No mesmo processo, adaptadores chamam a biblioteca TABI pela C ABI. Entre processos, usar IPC/RPC; nunca transmitir ponteiros, handles locais ou layout nativo de structs.

## 3. Tipos e representação

| Tipo TABI | C | Largura | Regra |
|---|---|---:|---|
| U8 / I8 | uint8_t / int8_t | 8 | inteiro sem/com sinal |
| U16 / I16 | uint16_t / int16_t | 16 | little-endian apenas no wire format |
| U32 / I32 | uint32_t / int32_t | 32 | little-endian apenas no wire format |
| U64 / I64 | uint64_t / int64_t | 64 | little-endian apenas no wire format |
| F32 / F64 | float / double | 32 / 64 | IEEE 754 requerido |
| Bool | uint8_t | 8 | apenas 0 ou 1 |
| Byte view | ponteiro + uint64_t | variável | bytes emprestados, sem transferência de propriedade |
| Handle | ponteiro opaco | nativa | válido apenas na instância e processo que o criou |

size_t, long, wchar_t, bool nativo, enum de tamanho implícito e tipos STL não são tipos wire nem tipos públicos persistidos. Comprimentos da ABI são uint64_t; a implementação valida overflow antes de converter para size_t.

## 4. Convenção de chamada e símbolos

- Todos os símbolos públicos usam prefixo titanium_abi_ e linkage C.
- TITANIUM_ABI_CALL define __cdecl em Windows x86; nos demais targets segue a convenção C da plataforma.
- TITANIUM_ABI_API controla exportação/importação de DLL e visibilidade ELF.
- Símbolos C++ internos não são parte do contrato.
- O carregador dinâmico resolve símbolos exportados e valida abi_major antes de chamar funcionalidades opcionais.

## 5. Estruturas, alinhamento e packing

- Packing padrão do compilador C da plataforma; pragma pack não é permitido nos headers TABI.
- Cada estrutura extensível começa com uint32_t struct_size.
- Campos são adicionados somente ao final; campos existentes nunca mudam de tipo, posição ou significado dentro da mesma major.
- Campos reservados são inicializados com zero e ignorados pelos consumidores.
- O chamador inicializa struct_size com o tamanho da estrutura que conhece. A biblioteca não escreve além desse limite.
- Structs não são serializadas diretamente para disco ou rede.

## 6. Memória e propriedade

- Views de bytes são emprestadas e válidas apenas durante a chamada, salvo indicação explícita em contrato futuro.
- A biblioteca não libera memória fornecida pelo chamador.
- Memória interna não é liberada por free, delete, GC ou allocator de outra linguagem.
- Handles futuros terão função de destruição da mesma biblioteca que os criou.
- APIs assíncronas exigem contrato explícito de retenção, cancelamento e callback antes de serem estabilizadas.

## 7. Erros

- Funções retornam TITANIUM_ABI_Status.
- Nenhuma exceção C++ cruza a fronteira.
- Diagnósticos são escritos em buffer do chamador, terminados em NUL quando há capacidade.
- error_required informa o tamanho necessário incluindo NUL.
- Não existe estado global de erro por thread; cada chamada recebe seus próprios buffers.

## 8. Concorrência e sincronização

- Funções sem estado compartilhado são reentrantes.
- O contrato não autoriza mutação concorrente do mesmo handle.
- Implementações devem documentar se uma operação é thread-safe; handles futuros serão considerados não thread-safe até especificação contrária.
- A ABI não expõe mutex, atomics ou objetos de sincronização nativos entre runtimes.

## 9. Versionamento e compatibilidade

- ABI 27 é a major binária. Mudanças aditivas compatíveis incrementam minor; correções sem alteração de layout incrementam patch.
- Alterar layout, calling convention, ownership ou semântica de função existente exige nova major.
- Número da ABI é independente da versão do compilador Titanium.
- A biblioteca informa abi_major, abi_minor, abi_patch e versão do compilador.
- Consumidores rejeitam major incompatível e podem aceitar minor maior se usarem somente campos/símbolos conhecidos.
- Símbolos legados titanium_compiler_version e titanium_validate_source permanecem durante a transição.

## 10. Adaptadores por linguagem

| Linguagem | Adaptador | Contrato |
|---|---|---|
| Shell | CLI titc | processos, exit codes e streams UTF-8 |
| Kotlin | JNI; JNA opcional | conversão UTF-8 e lifetime JNI explícito |
| C | header público | chamada direta da C ABI |
| C++26 | wrapper RAII sobre C ABI | sem ABI C++ pública estável |
| C# | P/Invoke | CallingConvention.Cdecl, UTF-8 e buffers caller-owned |
| Rust | extern C | repr(C) e wrappers seguros |
| Lua | LuaJIT FFI ou módulo C para PUC-Lua | não presumir compatibilidade entre VMs |
| Python | ctypes | tipos fixos e buffers explícitos |
| Ruby | Fiddle | ponteiros e comprimentos explícitos |

Um adaptador só é considerado suportado depois de teste de integração real na matriz CI. A existência de exemplo de binding não significa suporte completo à linguagem.

## 11. IPC/RPC

O protocolo IPC/RPC será separado da C ABI. O envelope mínimo contém magic e versão, tipo de mensagem e flags, comprimento de largura fixa, payload UTF-8 ou campos binários explicitamente codificados e identificador de request. Ponteiros, endereços, size_t, handles locais e structs C não podem aparecer no wire format. Transporte, autenticação, limites, timeout, cancelamento e replay serão especificados antes de estabilizar o protocolo.

## 12. Plataformas e arquitetura

A ABI local é compilada por target: Windows PE/COFF, Linux ELF, Android ELF, ChromeOS (Linux/Android conforme runtime) e Wear OS (Android/ART + JNI). A biblioteca de uma arquitetura não é carregável em outra. Comunicação entre arquiteturas exige IPC/RPC.

Matriz planejada: x86, x86_64, ARMv7 e AArch64. RISC-V e WebAssembly são targets LLVM do compilador, mas não são automaticamente plataformas TABI suportadas para carregamento dinâmico.

## 13. Segurança

Validar ponteiros, tamanhos, overflow, UTF-8 e enumerações; não confiar em struct_size maior que o limite conhecido; não executar código recebido por IPC sem validação; nunca aceitar ponteiros de processo remoto; compilar com hardening disponível; manter fuzzing de parsers, SBOM e auditoria dos artefatos.

## 14. Critérios de conformidade

Uma combinação plataforma/arquitetura só recebe selo TABI 27 quando C e C++ compilam contra o header, export table passa, layout/alinhamento é verificado, versão incompatível é rejeitada, buffers nulos/pequenos/overflow passam, adaptadores disponíveis passam integração e compatibilidade binária entre releases é testada.

## 15. Estado da implementação

A implementação inicial fornece consulta de versão e validação de fonte pela C ABI. Compilação de módulos, handles, callbacks, IPC/RPC e bindings de produção são fases separadas e não são declarados implementados nesta especificação.
