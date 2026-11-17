#!/usr/bin/env bash
# Baixa o necessário para compilar o Take com a libobs no macOS (TAKE_WITH_LIBOBS=ON):
#   external/obs/OBS.app          binários oficiais (libobs.framework, plugins, dylibs)
#   external/obs-studio-src/libobs cabeçalhos na mesma versão
# Uso: tools/fetch-libobs.sh [versão]     (padrão: 33.0.1)
set -euo pipefail

VERSION="${1:-33.0.1}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EXTERNAL="$ROOT/external"
DMG="$EXTERNAL/downloads/obs-studio-$VERSION-macos-apple.dmg"
URL="https://cdn-fastly.obsproject.com/downloads/obs-studio-$VERSION-macos-apple.dmg"

mkdir -p "$EXTERNAL/downloads" "$EXTERNAL/obs"

if ! [[ -f /opt/homebrew/include/simde/x86/sse2.h || -f /usr/local/include/simde/x86/sse2.h ]]; then
    echo "Instalando SIMDe (cabeçalhos usados pela libobs no ARM)..."
    brew install simde
fi

if [[ ! -f "$DMG" ]]; then
    echo "Baixando OBS $VERSION..."
    curl -fL --progress-bar -o "$DMG" "$URL"
fi
echo "SHA-256 do DMG (confira com o publicado pelo OBS ou pelo Homebrew):"
shasum -a 256 "$DMG"

if [[ ! -d "$EXTERNAL/obs/OBS.app" ]]; then
    MOUNT=$(hdiutil attach -nobrowse -readonly "$DMG" | awk -F'\t' '/\/Volumes/{print $NF}' | tail -1)
    ditto "$MOUNT/OBS.app" "$EXTERNAL/obs/OBS.app"
    hdiutil detach "$MOUNT" -quiet
fi

if [[ ! -f "$EXTERNAL/obs-studio-src/libobs/obs.h" ]]; then
    echo "Baixando cabeçalhos da libobs $VERSION..."
    git clone -q --depth 1 --branch "$VERSION" --filter=blob:none --sparse \
        https://github.com/obsproject/obs-studio.git "$EXTERNAL/obs-studio-src"
    git -C "$EXTERNAL/obs-studio-src" sparse-checkout set libobs
fi

APP_VERSION=$(defaults read "$EXTERNAL/obs/OBS.app/Contents/Info.plist" CFBundleShortVersionString)
if [[ "$APP_VERSION" != "$VERSION" ]]; then
    echo "Atenção: OBS.app é $APP_VERSION, cabeçalhos são $VERSION. Use a mesma versão." >&2
    exit 1
fi
echo "Pronto: libobs $VERSION em $EXTERNAL"
