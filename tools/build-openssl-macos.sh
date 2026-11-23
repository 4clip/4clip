#!/usr/bin/env bash
# Compila a OpenSSL estática (só libcrypto e libssl, sem programas) em external/openssl para o
# pacote de distribuição do macOS (preset macos-release).
#
# Por quê: a OpenSSL do Homebrew é feita para a versão do macOS da máquina que compilou (num
# runner novo, macOS 26), e um Take.app levando essa biblioteca não abriria em Macs mais antigos.
# Compilada aqui, estática e com o alvo mínimo do pacote, ela entra no executável e o pacote
# vale para o mesmo macOS que o Qt aceita.
# Uso: tools/build-openssl-macos.sh            (resultado em external/openssl)
set -euo pipefail

VERSION=3.5.9 # série LTS
SHA256=603f5602e2eef00d77fbd429d34dcd5822bb301757a1bc9cdb24c670f1eb859a
MIN_MACOS="${MACOSX_DEPLOYMENT_TARGET:-14.4}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PREFIX="$ROOT/external/openssl"
TARBALL="$ROOT/external/downloads/openssl-$VERSION.tar.gz"
URL="https://github.com/openssl/openssl/releases/download/openssl-$VERSION/openssl-$VERSION.tar.gz"

if [[ -f "$PREFIX/lib/libcrypto.a" && "$(cat "$PREFIX/VERSION" 2>/dev/null)" == "$VERSION-$MIN_MACOS" ]]; then
    echo "OpenSSL $VERSION (macOS $MIN_MACOS) já está em $PREFIX"
    exit 0
fi

mkdir -p "$ROOT/external/downloads"
if [[ ! -f "$TARBALL" ]]; then
    echo "Baixando OpenSSL $VERSION..."
    curl -fL --progress-bar -o "$TARBALL" "$URL"
fi
echo "$SHA256  $TARBALL" | shasum -a 256 -c -

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
tar -xzf "$TARBALL" -C "$WORK"
cd "$WORK/openssl-$VERSION"
rm -rf "$PREFIX"
./Configure darwin64-arm64-cc no-shared no-tests no-docs no-apps \
    "-mmacosx-version-min=$MIN_MACOS" --prefix="$PREFIX" --libdir=lib
make -j"$(sysctl -n hw.ncpu)" build_libs >/dev/null
make install_dev >/dev/null
echo "$VERSION-$MIN_MACOS" > "$PREFIX/VERSION"
echo "Pronto: OpenSSL $VERSION estática em $PREFIX"
