# TABI 27 — Arquitetura e estrutura do projeto

## Estrutura proposta

- include/titanium/abi/titanium_abi.h — C ABI pública, tipos e símbolos.
- include/titanium/abi/titanium_abi.hpp — wrapper C++26 opcional.
- src/abi/abi_version.cpp — versão e capacidades.
- src/abi/abi_validation.cpp — validação de entradas.
- src/abi/abi_error.cpp — diagnóstico e códigos.
- src/ffi/jni/ — Kotlin/JVM e Android.
- src/ffi/csharp/ — P/Invoke e testes.
- bindings/shell, c, cpp, csharp, kotlin, rust, lua, python e ruby.
- protocol/ipc/ — envelope e codecs versionados.
- tests/abi/c, cpp, layout, symbols, compatibility e fuzz.
- docs/abi/TABI-27.md — especificação formal.
- docs/abi/ARCHITECTURE.md — decisões arquiteturais.
- docs/abi/COMPATIBILITY.md — política binária.

## Componentes e dependências

- titanium_abi: biblioteca compartilhada pública; depende do frontend Titanium.
- titanium_abi.hpp: wrapper C++26 opcional; depende do header C.
- Adaptadores: dependem da biblioteca C ABI e runtimes nativos (JNI, CLR, LuaJIT, CPython, Ruby).
- IPC/RPC: biblioteca independente, sem dependência de layout C.
- Testes: símbolos, layout, ownership, erros, carregamento dinâmico e interoperabilidade.

## Decisões

1. C ABI é a fronteira binária estável; C++26 é implementação e wrapper, não ABI pública.
2. Nenhum tipo de runtime estrangeiro cruza a fronteira.
3. Buffers são caller-owned; handles futuros serão opacos e destruídos pela mesma biblioteca.
4. IPC/RPC não reutiliza a ABI local.
5. Cada adaptador tem testes próprios e estado de suporte explícito.
6. TABI major 27 não altera a versão do compilador nem sua política de versionamento.

## Fases

- Fase 1: especificação, header C ABI, consulta de versão, validação e testes de layout/erro.
- Fase 2: wrapper C++26 e integração C#, Python, Rust, Ruby, Lua e Kotlin.
- Fase 3: testes reais multi-OS e arquiteturas, carregamento dinâmico e compatibilidade binária.
- Fase 4: protocolo IPC/RPC e adaptadores de processo.
