#!/usr/bin/env bash
# Compila a libobs e os plugins que o Take usa no Linux (TAKE_WITH_LIBOBS=ON), na MESMA versão do
# macOS (tools/fetch-libobs.sh), a partir do código, sem a interface do OBS, sem o navegador e sem
# o obs-websocket. Instala tudo num prefixo, que o cmake/Libobs.cmake lê (TAKE_OBS_PREFIX):
#   <prefixo>/lib/libobs.so*, libobs-opengl.so, FFmpeg e mbedTLS
#   <prefixo>/lib/obs-modules/core/*.so      plugins
#   <prefixo>/share/obs/                      dados da libobs e dos plugins
#   <prefixo>/bin/obs-ffmpeg-mux              gravador em processo separado
#   <prefixo>/include/obs/                    cabeçalhos (com o obsconfig.h do build)
#
# O Ubuntu 22.04 (base do AppImage: roda no 22.04 e mais novos) não tem o FFmpeg 8 nem o mbedTLS 3
# que a libobs pede; os dois são compilados aqui também, no mesmo prefixo. O resto vem do apt.
#
# Uso: tools/fetch-libobs-linux.sh [--apt | --apt-only] [versão] [prefixo]
#   --apt       instala as dependências de compilação com apt-get (pede sudo fora do root)
#   --apt-only  só as dependências (o Take linka na libobs e precisa delas mesmo com o prefixo pronto)
#   versão    padrão: a do tools/fetch-libobs.sh
#   prefixo   padrão: external/obs-linux
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
INSTALL_APT=0
APT_ONLY=0
case "${1:-}" in
    --apt) INSTALL_APT=1; shift ;;
    --apt-only) INSTALL_APT=1; APT_ONLY=1; shift ;;
esac
DEFAULT_VERSION=$(sed -n 's/^VERSION="\${1:-\(.*\)}"$/\1/p' "$ROOT/tools/fetch-libobs.sh")
VERSION="${1:-$DEFAULT_VERSION}"
PREFIX="$(mkdir -p "${2:-$ROOT/external/obs-linux}" && cd "${2:-$ROOT/external/obs-linux}" && pwd)"
WORK="${TAKE_OBS_WORK:-$ROOT/external/obs-linux-build}"
JOBS="$(nproc)"

# Versões e somas das dependências compiladas aqui. Trocar a versão pede trocar a soma.
FFMPEG_VERSION=8.0
FFMPEG_SHA256=b2751fccb6cc4c77708113cd78b561059b6fa904b24162fa0be2d60273d27b8e
MBEDTLS_VERSION=3.6.2
MBEDTLS_SHA256=8b54fb9bcf4d5a7078028e0520acddefb7900b3e66fec7f7175bb5b7d85ccdca
NVCODEC_VERSION=12.2.72.0
NVCODEC_SHA256=dbeaec433d93b850714760282f1d0992b1254fc3b5a6cb7d76fc1340a1e47563
# Código do OBS (tarball da tag no GitHub), por versão. Versão nova: rode uma vez, confira a soma
# impressa com a do GitHub e acrescente aqui.
declare -A OBS_SHA256=(
    [33.0.1]=9174ee0e3677c92d0d060bdce4c5d44dfee9fd3afddfb6333f098fd029b8de2b
)

APT_PACKAGES=(
    build-essential ninja-build pkg-config nasm curl ca-certificates patchelf extra-cmake-modules
    libx11-dev libx11-xcb-dev libxcb1-dev libxcb-xinput-dev libxcb-composite0-dev libxcb-xfixes0-dev
    libxcb-randr0-dev libxcb-shm0-dev libxcb-xinerama0-dev libxcomposite-dev libxinerama-dev
    libxfixes-dev libxrandr-dev libxss-dev libgl-dev libopengl-dev libegl-dev libgles-dev libwayland-dev
    libxkbcommon-dev uuid-dev libjansson-dev uthash-dev libsimde-dev libpulse-dev libv4l-dev
    libudev-dev libva-dev libpci-dev libdrm-dev libx264-dev libfreetype-dev libfontconfig-dev
    libcurl4-openssl-dev libspeexdsp-dev zlib1g-dev libssl-dev
)

log() { echo "== $*"; }

install_apt() {
    local sudo=""
    [[ $(id -u) -ne 0 ]] && sudo=sudo
    $sudo apt-get update -qq
    DEBIAN_FRONTEND=noninteractive $sudo apt-get install -y -qq --no-install-recommends "${APT_PACKAGES[@]}"
}

# download <url> <arquivo> <sha256>
download() {
    if [[ ! -f "$2" ]]; then
        curl -fL --retry 3 --progress-bar -o "$2.part" "$1"
        mv "$2.part" "$2"
    fi
    echo "$3  $2" | sha256sum -c --quiet - || { echo "Soma SHA-256 diferente: $2" >&2; exit 1; }
}

build_nvcodec() {
    [[ -f "$PREFIX/include/ffnvcodec/nvEncodeAPI.h" ]] && return
    log "nv-codec-headers $NVCODEC_VERSION (cabeçalhos do NVENC)"
    download "https://github.com/FFmpeg/nv-codec-headers/archive/refs/tags/n$NVCODEC_VERSION.tar.gz" \
        "$WORK/nv-codec-headers.tar.gz" "$NVCODEC_SHA256"
    rm -rf "$WORK/nv-codec-headers" && mkdir -p "$WORK/nv-codec-headers"
    tar -xzf "$WORK/nv-codec-headers.tar.gz" -C "$WORK/nv-codec-headers" --strip-components=1
    make -C "$WORK/nv-codec-headers" install PREFIX="$PREFIX" >/dev/null
}

build_mbedtls() {
    [[ -f "$PREFIX/lib/libmbedtls.so" ]] && return
    log "mbedTLS $MBEDTLS_VERSION"
    download "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$MBEDTLS_VERSION/mbedtls-$MBEDTLS_VERSION.tar.bz2" \
        "$WORK/mbedtls.tar.bz2" "$MBEDTLS_SHA256"
    rm -rf "$WORK/mbedtls" && mkdir -p "$WORK/mbedtls"
    tar -xjf "$WORK/mbedtls.tar.bz2" -C "$WORK/mbedtls" --strip-components=1
    cmake -S "$WORK/mbedtls" -B "$WORK/mbedtls/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" -DUSE_SHARED_MBEDTLS_LIBRARY=ON -DUSE_STATIC_MBEDTLS_LIBRARY=OFF \
        -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF >/dev/null
    cmake --build "$WORK/mbedtls/build" >/dev/null
    cmake --install "$WORK/mbedtls/build" >/dev/null
}

# LGPL (sem --enable-gpl): o x264 entra pelo plugin obs-x264, não pelo FFmpeg.
build_ffmpeg() {
    [[ -f "$PREFIX/lib/libavcodec.so" ]] && return
    log "FFmpeg $FFMPEG_VERSION"
    download "https://ffmpeg.org/releases/ffmpeg-$FFMPEG_VERSION.tar.xz" "$WORK/ffmpeg.tar.xz" "$FFMPEG_SHA256"
    rm -rf "$WORK/ffmpeg" && mkdir -p "$WORK/ffmpeg"
    tar -xJf "$WORK/ffmpeg.tar.xz" -C "$WORK/ffmpeg" --strip-components=1
    (cd "$WORK/ffmpeg" && ./configure --prefix="$PREFIX" --enable-shared --disable-static \
        --disable-programs --disable-doc --disable-debug --enable-vaapi \
        --extra-cflags="-I$PREFIX/include" --extra-ldflags="-L$PREFIX/lib" >/dev/null)
    make -C "$WORK/ffmpeg" -j"$JOBS" >/dev/null
    make -C "$WORK/ffmpeg" install >/dev/null
}

# O código do OBS vem do tarball da tag (sem submódulos): obs-browser e obs-websocket viram
# pastas que só se desligam, e o frontend-tools (precisa da interface) também.
fetch_obs_source() {
    local source="$WORK/obs-studio-$VERSION"
    [[ -f "$source/CMakeLists.txt" ]] && return
    log "Código do OBS $VERSION"
    local url="https://github.com/obsproject/obs-studio/archive/refs/tags/$VERSION.tar.gz"
    if [[ -n "${OBS_SHA256[$VERSION]:-}" ]]; then
        download "$url" "$WORK/obs-studio-$VERSION.tar.gz" "${OBS_SHA256[$VERSION]}"
    else
        curl -fL --retry 3 --progress-bar -o "$WORK/obs-studio-$VERSION.tar.gz" "$url"
        echo "Atenção: sem soma conhecida para o OBS $VERSION. SHA-256 baixado:" >&2
        sha256sum "$WORK/obs-studio-$VERSION.tar.gz" >&2
    fi
    tar -xzf "$WORK/obs-studio-$VERSION.tar.gz" -C "$WORK"
    for module in obs-browser obs-websocket frontend-tools; do
        printf 'target_disable(%s)\n' "$module" > "$source/plugins/$module/CMakeLists.txt"
    done
}

build_obs() {
    local source="$WORK/obs-studio-$VERSION"
    log "libobs $VERSION e plugins"
    cmake -S "$source" -B "$source/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_PREFIX_PATH="$PREFIX" -DOBS_VERSION_OVERRIDE="$VERSION" \
        -DENABLE_FRONTEND=OFF -DENABLE_SCRIPTING=OFF -DENABLE_BROWSER=OFF -DENABLE_WEBSOCKET=OFF \
        -DENABLE_AJA=OFF -DENABLE_DECKLINK=OFF -DENABLE_VLC=OFF -DENABLE_VST=OFF -DENABLE_WEBRTC=OFF \
        -DENABLE_QSV11=OFF -DENABLE_PIPEWIRE=OFF -DENABLE_ALSA=OFF -DENABLE_JACK=OFF -DENABLE_SNDIO=OFF \
        -DENABLE_LIBFDK=OFF -DENABLE_NEW_MPEGTS_OUTPUT=OFF -DENABLE_SERVICE_UPDATES=OFF \
        -DENABLE_RNNOISE=ON -DENABLE_TEST_INPUT=OFF -DENABLE_CCACHE=OFF >"$WORK/obs-configure.log" \
        || { tail -40 "$WORK/obs-configure.log"; exit 1; }
    cmake --build "$source/build" -j"$JOBS"
    cmake --install "$source/build" >/dev/null
}

# Sem caminhos absolutos: bibliotecas procuram as irmãs na própria pasta, os plugins duas pastas
# acima (lib/obs-modules/core → lib) e o obs-ffmpeg-mux em ../lib. Vale no prefixo e no AppImage.
fix_runpaths() {
    log "RUNPATH relativo"
    find "$PREFIX/lib" -maxdepth 1 -name '*.so*' -type f -exec patchelf --set-rpath '$ORIGIN' {} \;
    find "$PREFIX/lib/obs-modules" -name '*.so' -type f -exec patchelf --set-rpath '$ORIGIN:$ORIGIN/../..' {} \;
    for helper in "$PREFIX"/bin/obs-*; do
        patchelf --set-rpath '$ORIGIN/../lib' "$helper"
    done
    # O ObsRuntime abre o módulo gráfico pelo nome sem versão.
    [[ -e "$PREFIX/lib/libobs-opengl.so" ]] || ln -s "$(basename "$(ls "$PREFIX"/lib/libobs-opengl.so.* | head -1)")" \
        "$PREFIX/lib/libobs-opengl.so"
}

# O OBS pede CMake 3.28 ou mais novo; o do apt do 22.04 é o 3.22 (use o do pip ou o do runner).
check_cmake() {
    local version
    version=$(cmake --version | sed -n 's/^cmake version \([0-9]*\.[0-9]*\).*/\1/p')
    if ! printf '3.28\n%s\n' "$version" | sort -VC; then
        echo "CMake $version é velho demais: o OBS pede 3.28+ (pip install cmake)." >&2
        exit 1
    fi
}

if [[ $INSTALL_APT -eq 1 ]]; then
    install_apt
fi
if [[ $APT_ONLY -eq 1 ]]; then
    exit 0
fi
check_cmake
mkdir -p "$WORK"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
build_nvcodec
build_mbedtls
build_ffmpeg
fetch_obs_source
build_obs
fix_runpaths
echo "$VERSION" > "$PREFIX/obs-version.txt"
log "Pronto: libobs $VERSION em $PREFIX"
