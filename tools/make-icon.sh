#!/usr/bin/env bash
# Refaz resources/Take.icns a partir de design/logo/take-icon.svg.
# Rode depois de alterar o SVG e faça commit do .icns gerado.
# Precisa de rsvg-convert (brew install librsvg) e do iconutil do macOS.
# Uso: tools/make-icon.sh
set -euo pipefail

cd "$(dirname "$0")/.."
SOURCE="design/logo/take-icon.svg"
TARGET="resources/Take.icns"
ICONSET="$(mktemp -d)/Take.iconset"

mkdir -p "$ICONSET" "$(dirname "$TARGET")"

render() { # tamanho-em-pixels nome-do-arquivo
    rsvg-convert --width "$1" --height "$1" "$SOURCE" --output "$ICONSET/$2"
}

for size in 16 32 128 256 512; do
    render "$size" "icon_${size}x${size}.png"
    render "$((size * 2))" "icon_${size}x${size}@2x.png"
done

iconutil --convert icns "$ICONSET" --output "$TARGET"
rm -rf "$(dirname "$ICONSET")"
echo "Gerado $TARGET"
