# Cross-compilation da Titanium

O compilador aceita aliases de destino e triples LLVM explícitos. A emissão de Assembly/objeto depende dos backends incluídos na distribuição LLVM. A geração de um executável também exige um linker driver, sysroot, bibliotecas de sistema e runtime corretos para o destino.

## Matriz de aliases

| Alias | LLVM target triple | Plataforma / ABI |
|---|---|---|
| `linux-x86` | `i386-unknown-linux-gnu` | Linux x86 |
| `linux-x86_64` | `x86_64-unknown-linux-gnu` | Linux x86_64 |
| `linux-arm64` | `aarch64-unknown-linux-gnu` | Linux ARM64 |
| `linux-armv7` | `armv7-unknown-linux-gnueabihf` | Linux ARMv7 hard-float |
| `windows-x86` | `i686-w64-windows-gnu` | Windows x86 / MinGW |
| `windows-x86_64` | `x86_64-w64-windows-gnu` | Windows x86_64 / MinGW |
| `windows-arm64` | `aarch64-w64-windows-gnu` | Windows ARM64 / MinGW LLVM |
| `android-arm64` | `aarch64-linux-android21` | Android arm64-v8a, API 21+ |
| `android-armv7` | `armv7a-linux-androideabi21` | Android armeabi-v7a, API 21+ |
| `android-x86` | `i686-linux-android21` | Android x86, API 21+ |
| `android-x86_64` | `x86_64-linux-android21` | Android x86_64, API 21+ |

Confira os aliases com:

```sh
titc targets
```

A lista mostra os aliases configurados no compilador, não uma garantia de que todos os backends estejam presentes no LLVM instalado. Linux e Android geram ELF; Windows usa PE/COFF, portanto um executável Windows não é um ELF.

## Comandos

Emitir Assembly para outro destino não requer sysroot:

```sh
titc emit-asm programa.ti -o build/programa-arm64.s --target linux-arm64
```

Gerar LLVM IR com triple de destino:

```sh
titc emit-ir programa.ti -o build/programa-android.ll --target android-arm64
```

Gerar e linkar um executável:

```sh
titc build programa.ti -o build/programa-arm64 \
  --target linux-arm64 \
  --sysroot /opt/sysroots/aarch64-linux-gnu \
  --linker aarch64-linux-gnu-gcc
```

Opções disponíveis:

- `--target`: um dos aliases acima ou qualquer triple LLVM aceito pelo backend.
- `--cpu`: nome da CPU para o backend LLVM.
- `--features`: recursos LLVM separados por vírgula, por exemplo `+neon`.
- `--sysroot`: raiz de headers e bibliotecas do sistema de destino.
- `--linker`: caminho absoluto ou nome de um driver encontrado no `PATH`.
- `--linker-arg`: argumento adicional ao driver; pode ser repetido.

Os argumentos do linker são passados como elementos separados para `ExecuteAndWait`; não são concatenados em um comando de shell.

## Descoberta de ferramentas

A escolha do driver segue esta ordem:

1. Valor explícito de `--linker`.
2. Variável `TITANIUM_LINKER`.
3. Variáveis `CC` e `CXX`, se contiverem somente o nome/caminho de um executável.
4. Primeira ferramenta encontrada no `PATH`: `clang`, `cc` ou `gcc`.

O sysroot segue esta ordem: `--sysroot`, `TITANIUM_SYSROOT`, `SYSROOT`.

Drivers Clang recebem `--target=<triple>`. Drivers GCC específicos de arquitetura (por exemplo, `aarch64-linux-gnu-gcc`) já codificam o destino no próprio nome e não recebem essa opção. Um valor `CC` ou `CXX` com flags embutidas, como `ccache clang`, não é interpretado; informe o executável em `--linker` e passe cada flag por `--linker-arg`.

## Toolchains por plataforma

### Linux

Instale um cross-compiler e um sysroot para a arquitetura desejada. Exemplos de drivers GNU:

- x86: `i686-linux-gnu-gcc`
- x86_64: `gcc` nativo ou `clang`
- ARM64: `aarch64-linux-gnu-gcc`
- ARMv7 hard-float: `arm-linux-gnueabihf-gcc`

Exemplo ARM64:

```sh
titc build programa.ti -o dist/programa-aarch64 \
  --target linux-arm64 \
  --sysroot /usr/aarch64-linux-gnu \
  --linker aarch64-linux-gnu-gcc
```

### Windows

Para x86 e x86_64, use uma distribuição MinGW-w64 que contenha os headers, bibliotecas e runtime correspondentes. Drivers comuns são `i686-w64-mingw32-gcc` e `x86_64-w64-mingw32-gcc`.

Para ARM64, use uma toolchain MinGW/LLVM que forneça explicitamente o target `aarch64-w64-windows-gnu` e seu sysroot. Não reutilize um sysroot x86_64 para ARM64. O alias permite a geração de código LLVM; a linkedição ARM64 exige essa toolchain específica. Windows não usa as ABIs Android `armeabi-v7a` ou `arm64-v8a`, nem executa ELF: seus executáveis são PE/COFF.

### Android

Use o Android NDK e o sysroot em:

`<NDK>/toolchains/llvm/prebuilt/<host-tag>/sysroot`

O NDK fornece drivers Clang específicos por ABI e API, por exemplo:

- `aarch64-linux-android21-clang`
- `armv7a-linux-androideabi21-clang`
- `i686-linux-android21-clang`
- `x86_64-linux-android21-clang`

Exemplo arm64-v8a:

```sh
titc build programa.ti -o dist/programa-android-arm64 \
  --target android-arm64 \
  --sysroot "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/sysroot" \
  --linker "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android21-clang"
```

Ajuste o host-tag e o caminho conforme o sistema onde o NDK foi instalado. O nível de API usado no triple acima é 21; escolha um nível compatível com o mínimo de Android definido pelo aplicativo.

Para produzir executáveis destinados a ambientes Termux atuais, use API 24 ou superior e o driver NDK correspondente ao mesmo nível. Exemplo para ARMv7:

```sh
NDK_TOOLCHAIN="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64"
titc build programa.ti -o dist/programa-termux-armv7 \
  --target armv7a-linux-androideabi24 \
  --sysroot "$NDK_TOOLCHAIN/sysroot" \
  --linker "$NDK_TOOLCHAIN/bin/armv7a-linux-androideabi24-clang"
```

Para ARM64, use `aarch64-linux-android24` e `aarch64-linux-android24-clang`. A execução deve ocorrer no Termux de uma ABI compatível. A compilação nativa dentro do próprio Termux é mais simples e está automatizada em `scripts/build-android-termux.sh`.

### Termux nativo

No próprio Termux, o compilador usa a toolchain Clang/LLVM instalada no ambiente e o triple Android nativo informado por `llvm-config --host-target`. Não é necessário fornecer um NDK externo nem um sysroot manual para esse build nativo:

```sh
pkg install clang cmake ninja llvm binutils git
./scripts/build-android-termux.sh
```

O script compila o Titanium, executa CTest, gera um executável ELF PIE com Bionic, confere classe, arquitetura e interpretador dinâmico Android e executa o programa no próprio dispositivo. O resultado é um executável ELF para Termux, não um APK.

## Backends LLVM necessários

Os onze aliases usam os backends LLVM X86, ARM e AArch64. O CMake exige esses três backends e liga seus componentes de CodeGen, MC, Assembly e descritores. Configure LLVM com `-DLLVM_TARGETS_TO_BUILD="X86;ARM;AArch64"` (ou `all`). Se algum backend não estiver presente, a configuração do Titanium falha explicitamente antes da compilação.

O `CMAKE_TOOLCHAIN_FILE` configura a compilação do próprio compilador Titanium. Ele não substitui `--target`, `--sysroot` e `--linker` usados posteriormente para compilar programas Titanium.

## Critério de validação

Há três níveis distintos:

1. **Alias reconhecido:** o nome resolve para um triple.
2. **Backend LLVM:** o compilador emite Assembly/objeto para o triple.
3. **Executável compatível:** o linker conclui usando sysroot e runtime corretos; o artefato é executado ou validado em ambiente correspondente.

Não marque um destino como plenamente suportado apenas porque aparece em `titc targets` ou porque a emissão de Assembly funcionou. A matriz oficial só estará certificada depois de testes de linkedição e compatibilidade para cada ABI. O CI valida Linux x86/x86_64/ARMv7/ARM64, Android nas quatro ABIs NDK e Windows x86/x86_64; Windows ARM64 requer uma toolchain MinGW/LLVM dedicada.


## Formatos de saída

O comando `build` aceita `--format=elf` (ELF Linux/Android), `--format=pe` (PE/COFF Windows), `--format=bin` (raw binary via LLD), `--format=deb` (pacote Debian com ar + tar.zst) e `--format=appimage` (AppImage Type 2 com payload SquashFS/Zstandard).

Exemplos:

```sh
titc build programa.ti --target linux-x86_64 --format=elf -o dist/programa
titc build programa.ti --target windows-x86_64 --format=pe -o dist/programa.exe
titc build programa.ti --target linux-x86_64 --format=bin -o dist/programa.bin
titc build programa.ti --target linux-x86_64 --format=deb -o dist/titanium.deb
TITANIUM_APPIMAGE_RUNTIME=/opt/appimage/runtime-x86_64 titc build programa.ti --target linux-x86_64 --format=appimage -o dist/titanium.AppImage
```

O empacotador C++ usa `tar`, `zstd`, `ar` e, para AppImage, `mksquashfs` disponíveis no PATH. São dependências de build/empacotamento, não do programa instalado. O runtime Type-2 oficial deve corresponder à arquitetura de destino e ser indicado por `TITANIUM_APPIMAGE_RUNTIME`. Sem runtime, o compilador falha explicitamente em vez de gerar um arquivo AppImage inválido.
