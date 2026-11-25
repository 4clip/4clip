#!/usr/bin/env bash
# Refaz os ícones do app a partir dos SVGs de design/logo:
#   macOS    resources/4clip.icns                      (fourclip-icon.svg, com margem)
#   Windows  resources/4clip.ico                       (fourclip-icon-square.svg)
#   Linux    resources/linux/icons/hicolor/...        (fourclip-icon-square.svg)
#   janela   resources/fourclip-icon.png                  (ícone da janela no Windows e no Linux)
# Rode depois de alterar um SVG e faça commit dos arquivos gerados.
# Precisa de rsvg-convert (brew install librsvg), python3 e, para o .icns, do iconutil do macOS.
# Uso: tools/make-icon.sh
set -euo pipefail

cd "$(dirname "$0")/.."
MAC_SOURCE="design/logo/fourclip-icon.svg"
SQUARE_SOURCE="design/logo/fourclip-icon-square.svg"
OUT="resources"
HICOLOR="$OUT/linux/icons/hicolor"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

render() { # svg tamanho-em-pixels arquivo-de-saída
    mkdir -p "$(dirname "$3")"
    rsvg-convert --width "$2" --height "$2" "$1" --output "$3"
}

make_icns() {
    local iconset="$WORK/4clip.iconset"
    for size in 16 32 128 256 512; do
        render "$MAC_SOURCE" "$size" "$iconset/icon_${size}x${size}.png"
        render "$MAC_SOURCE" "$((size * 2))" "$iconset/icon_${size}x${size}@2x.png"
    done
    iconutil --convert icns "$iconset" --output "$OUT/4clip.icns"
}

make_ico() {
    local pngs=()
    for size in 16 24 32 48 64 128 256; do
        render "$SQUARE_SOURCE" "$size" "$WORK/ico/$size.png"
        pngs+=("$WORK/ico/$size.png")
    done
    python3 tools/png-to-ico.py "$OUT/4clip.ico" "${pngs[@]}"
}

make_linux_icons() {
    for size in 16 24 32 48 64 128 256 512; do
        render "$SQUARE_SOURCE" "$size" "$HICOLOR/${size}x${size}/apps/fourclip.png"
    done
    mkdir -p "$HICOLOR/scalable/apps"
    cp "$SQUARE_SOURCE" "$HICOLOR/scalable/apps/fourclip.svg"
}

if command -v iconutil >/dev/null; then
    make_icns
else
    echo "iconutil não encontrado: resources/4clip.icns não foi refeito (só no macOS)."
fi
make_ico
make_linux_icons
render "$SQUARE_SOURCE" 256 "$OUT/fourclip-icon.png"
echo "Ícones gerados em $OUT"
