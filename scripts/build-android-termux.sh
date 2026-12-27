#!/data/data/com.termux/files/usr/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-termux"

for tool in cmake ninja clang clang++ llvm-config ctest; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Erro: ferramenta obrigatória não encontrada: %s\n' "$tool" >&2
        printf 'Instale as dependências com: pkg install clang cmake ninja llvm binutils\n' >&2
        exit 1
    fi
done

HOST_TARGET="$(llvm-config --host-target)"
case "$HOST_TARGET" in
    *android*) ;;
    *)
        printf 'Erro: LLVM não informa um target Android nativo (%s).\n' "$HOST_TARGET" >&2
        printf 'Não vou gerar um binário que possa ser incompatível com o Termux.\n' >&2
        exit 1
        ;;
esac

ELF_READER=""
if command -v llvm-readelf >/dev/null 2>&1; then
    ELF_READER="$(command -v llvm-readelf)"
elif command -v readelf >/dev/null 2>&1; then
    ELF_READER="$(command -v readelf)"
else
    printf 'Erro: instale binutils ou llvm para validar o formato ELF.\n' >&2
    exit 1
fi

LLVM_DIR="$(llvm-config --cmakedir)"
if [[ ! -f "${LLVM_DIR}/LLVMConfig.cmake" ]]; then
    printf 'Erro: LLVMConfig.cmake não foi encontrado em %s\n' "$LLVM_DIR" >&2
    exit 1
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$(command -v clang)" \
    -DCMAKE_CXX_COMPILER="$(command -v clang++)" \
    -DLLVM_DIR="$LLVM_DIR"

cmake --build "$BUILD_DIR" --parallel "$(nproc)"
ctest --test-dir "$BUILD_DIR" --output-on-failure

"$BUILD_DIR/titc" --version
"$BUILD_DIR/titc" check "$ROOT_DIR/tests/teste.ti"
"$BUILD_DIR/titc" build "$ROOT_DIR/tests/teste.ti" -o "$BUILD_DIR/titanium-termux-smoke"

"$ELF_READER" -h "$BUILD_DIR/titanium-termux-smoke" | grep -E 'Class:|Machine:|Type:'

actual_output="$("$BUILD_DIR/titanium-termux-smoke")"
expected_output="$(printf 'oi\n8+7=15')"
if [[ "$actual_output" != "$expected_output" ]]; then
    printf 'Erro: saída inesperada do executável Titanium.\nEsperado:\n%s\nObtido:\n%s\n' "$expected_output" "$actual_output" >&2
    exit 1
fi

printf 'Build Termux concluído; executável ELF nativo gerado em: %s\n' "$BUILD_DIR/titanium-termux-smoke"
