#!/usr/bin/env bash
# Monta o 4clip-Linux-x86_64.AppImage a partir de um build do 4clip (cmake --build) com linuxdeploy e
# linuxdeploy-plugin-qt. Com a libobs (FOURCLIP_WITH_LIBOBS=ON), leva o prefixo de
# tools/fetch-libobs-linux.sh no mesmo layout em usr/: lib/ (libobs, módulo gráfico, FFmpeg,
# mbedTLS), lib/obs-modules/core/ (plugins), share/obs/ (dados) e os auxiliares em bin/.
#
# Uso: tools/package-linux.sh <pasta do build> <AppImage de saída> [prefixo da libobs]
# Variáveis: QT_ROOT_DIR (Qt usado no build; padrão: o do CMakeCache), FOURCLIP_LINUXDEPLOY_DIR (onde
# ficam/baixam os linuxdeploy; padrão: external/linuxdeploy).
set -euo pipefail

BUILD="$(cd "$1" && pwd)"
OUTPUT="$2"
OBS_PREFIX="${3:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ARCH="$(uname -m)"
TOOLS="${FOURCLIP_LINUXDEPLOY_DIR:-$ROOT/external/linuxdeploy}"
APPDIR="$BUILD/AppDir"

log() { echo "== $*"; }

qt_root() {
    if [[ -n "${QT_ROOT_DIR:-}" ]]; then
        echo "$QT_ROOT_DIR"
        return
    fi
    local qt_dir
    qt_dir=$(sed -n 's/^Qt6_DIR:[A-Z]*=//p' "$BUILD/CMakeCache.txt")
    (cd "$qt_dir/../../.." && pwd)
}

fetch_tools() {
    mkdir -p "$TOOLS"
    local base=https://github.com/linuxdeploy
    for tool in "linuxdeploy/releases/download/continuous/linuxdeploy-$ARCH.AppImage" \
        "linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-$ARCH.AppImage"; do
        local file="$TOOLS/$(basename "$tool")"
        [[ -x "$file" ]] && continue
        curl -fL --retry 3 --progress-bar -o "$file" "$base/$tool"
        chmod +x "$file"
    done
}

install_fourclip() {
    log "4clip em $APPDIR"
    rm -rf "$APPDIR"
    cmake --install "$BUILD" --prefix "$APPDIR/usr" >/dev/null
    local doc="$APPDIR/usr/share/doc/fourclip"
    mkdir -p "$doc"
    cp "$ROOT"/resources/licenses/*.txt "$doc/"
}

# A libobs carrega plugins e o módulo gráfico com dlopen: o linuxdeploy não os acha pelo
# executável, então vão copiados aqui e as dependências deles entram com --deploy-deps-only.
install_libobs() {
    [[ -z "$OBS_PREFIX" ]] && return
    log "libobs de $OBS_PREFIX"
    local usr="$APPDIR/usr"
    mkdir -p "$usr/lib" "$usr/bin" "$usr/share"
    cp -a "$OBS_PREFIX"/lib/*.so* "$usr/lib/"
    cp -a "$OBS_PREFIX/lib/obs-modules" "$usr/lib/"
    cp -a "$OBS_PREFIX/share/obs" "$usr/share/"
    # obs-ffmpeg-mux (gravação) e obs-nvenc-test (se há NVENC): a libobs os procura ao lado do 4clip.
    cp -a "$OBS_PREFIX"/bin/obs-* "$usr/bin/"
}

run_linuxdeploy() {
    local qt
    qt=$(qt_root)
    log "linuxdeploy (Qt em $qt)"
    export APPIMAGE_EXTRACT_AND_RUN=1
    export QMAKE="$qt/bin/qmake"
    export LD_LIBRARY_PATH="$qt/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    # O QML vem compilado dentro do executável: o plugin-qt acha os imports lendo os fontes.
    export QML_SOURCES_PATHS="$ROOT/qml:$ROOT/plugins"
    # offscreen: o teste de fumaça do CI (sem tela).
    export EXTRA_PLATFORM_PLUGINS="libqoffscreen.so"
    export EXTRA_QT_MODULES="multimedia;tls"
    # O Qt Multimedia usa o backend do FFmpeg; o do GStreamer puxaria o GStreamer inteiro.
    export LINUXDEPLOY_EXCLUDED_LIBRARIES="libgstreamermediaplugin.so"
    export LDAI_OUTPUT="$OUTPUT"
    local deps=()
    if [[ -n "$OBS_PREFIX" ]]; then
        deps=(--deploy-deps-only "$APPDIR/usr/lib/obs-modules/core" --deploy-deps-only "$APPDIR/usr/bin/obs-ffmpeg-mux"
            --deploy-deps-only "$APPDIR/usr/bin/obs-nvenc-test")
    fi
    "$TOOLS/linuxdeploy-$ARCH.AppImage" --appdir "$APPDIR" \
        --executable "$APPDIR/usr/bin/fourclip" \
        --desktop-file "$APPDIR/usr/share/applications/io.fourclip.studio.desktop" \
        --icon-file "$ROOT/resources/linux/icons/hicolor/256x256/apps/fourclip.png" \
        "${deps[@]}" --plugin qt --output appimage
}

fetch_tools
install_fourclip
install_libobs
mkdir -p "$(dirname "$OUTPUT")"
OUTPUT="$(cd "$(dirname "$OUTPUT")" && pwd)/$(basename "$OUTPUT")"
run_linuxdeploy
log "Pronto: $OUTPUT ($(du -h "$OUTPUT" | cut -f1))"
