#!/usr/bin/env bash
# Smoke test do pacote do macOS: monta o DMG, confere a assinatura e abre o 4clip.app de dentro
# dele duas vezes, sem tela (QT_QPA_PLATFORM=offscreen) e sem câmeras/microfones
# (FOURCLIP_NO_DEVICES), salvando uma captura da janela (FOURCLIP_SCREENSHOT):
#   simulated  motor simulado (FOURCLIP_ENGINE=simulated): Qt, QML e plugins do pacote;
#   libobs     motor padrão: a libobs e os plugins dela também precisam carregar do pacote.
# Em cada abertura o processo precisa sair com 0, gerar a imagem e carregar só bibliotecas do
# sistema ou do próprio DMG (DYLD_PRINT_LIBRARIES): nada do Qt ou do OBS da máquina do build.
# Uso: tools/smoke-macos.sh <4clip-macOS-arm64.dmg> <pasta de saída>
set -euo pipefail

DMG=${1:?uso: smoke-macos.sh <dmg> <pasta de saída>}
OUT=${2:?uso: smoke-macos.sh <dmg> <pasta de saída>}
RUN_TIMEOUT_S=180

MOUNT=""
WORK=""
cleanup() {
    [[ -n "$MOUNT" ]] && hdiutil detach "$MOUNT" -quiet -force || true
    [[ -n "$WORK" ]] && rm -rf "$WORK"
}
trap cleanup EXIT

fail() {
    echo "FALHOU: $*" >&2
    exit 1
}

mount_dmg() {
    MOUNT=$(hdiutil attach -nobrowse -readonly -noautoopen "$DMG" | awk -F'\t' '/\/Volumes\//{print $NF}' | tail -1)
    [[ -d "$MOUNT/4clip.app" ]] || fail "4clip.app não está no DMG"
    [[ -L "$MOUNT/Applications" ]] || fail "atalho para /Applications não está no DMG"
    echo "DMG montado em $MOUNT"
}

check_signature() {
    codesign --verify --deep --strict --verbose=2 "$MOUNT/4clip.app" || fail "assinatura inválida"
    codesign -dv "$MOUNT/4clip.app" 2>&1 | sed 's/^/  /'
}

# Roda o 4clip com um limite de tempo; devolve o código de saída dele (124 se passou do limite).
run_with_timeout() {
    local log=$1
    shift
    "$@" >"$log" 2>&1 &
    local pid=$! waited=0
    while kill -0 "$pid" 2>/dev/null; do
        if ((waited >= RUN_TIMEOUT_S)); then
            kill -9 "$pid" 2>/dev/null || true
            wait "$pid" 2>/dev/null || true
            return 124
        fi
        sleep 1
        waited=$((waited + 1))
    done
    local rc=0
    wait "$pid" || rc=$?
    return "$rc"
}

# Toda biblioteca carregada precisa ser do sistema ou do DMG. Exceção: o runtime do NDI
# (libndi), que por projeto é o instalado pelo usuário e só é aberto em execução (src/ndi).
check_loaded_libraries() {
    local log=$1 foreign
    foreign=$(grep -E '^dyld\[[0-9]+\]: ' "$log" | sed -E 's/^dyld\[[0-9]+\]: //; s/^<[^>]*> //' \
        | grep '^/' | grep -vE "^(/System/|/usr/lib/|/Library/Apple/|$MOUNT/)" \
        | grep -vE '/libndi(\.[0-9]+)*\.dylib$' || true)
    [[ -z "$foreign" ]] || fail "bibliotecas de fora do pacote carregadas:
$foreign"
}

run_case() {
    local name=$1 engine=$2
    local shot="$OUT/smoke-$name.png" log="$OUT/smoke-$name.log" home="$WORK/home-$name"
    mkdir -p "$home"
    rm -f "$shot"
    local rc=0
    run_with_timeout "$log" env -u QT_PLUGIN_PATH -u QML2_IMPORT_PATH -u QML_IMPORT_PATH \
        -u DYLD_LIBRARY_PATH -u DYLD_FRAMEWORK_PATH \
        HOME="$home" CFFIXED_USER_HOME="$home" FOURCLIP_SETTINGS="$home/fourclip.ini" \
        QT_QPA_PLATFORM=offscreen FOURCLIP_NO_DEVICES=1 FOURCLIP_ENGINE="$engine" \
        FOURCLIP_SCREENSHOT="$shot" FOURCLIP_SCREENSHOT_DELAY_MS=4000 DYLD_PRINT_LIBRARIES=1 \
        "$MOUNT/4clip.app/Contents/MacOS/4clip" || rc=$?
    grep -v '^dyld\[' "$log" | tail -40 | sed 's/^/  /'
    [[ $rc -eq 0 ]] || fail "$name: o 4clip saiu com $rc (124 = passou de ${RUN_TIMEOUT_S}s)"
    [[ -s "$shot" ]] || fail "$name: a captura $shot não foi gerada"
    check_loaded_libraries "$log"
    echo "OK $name: saiu com 0, captura em $shot"
}

# Com o motor padrão, a libobs precisa ter iniciado (sem ela o 4clip cai no simulado e avisa).
check_libobs_started() {
    local log="$OUT/smoke-libobs.log"
    grep -q 'A libobs não iniciou' "$log" && fail "libobs: o 4clip caiu no motor simulado"
    grep -qE 'libobs [0-9.]+ iniciada' "$log" || fail "libobs: o log não mostra a libobs iniciada"
    grep -q "$MOUNT/4clip.app/Contents/Frameworks/libobs.framework/Versions/A/libobs" "$log" || fail "libobs: libobs.framework não foi carregada"
    echo "OK libobs: $(grep -oE 'libobs [0-9.]+ iniciada.*' "$log" | head -1)"
}

main() {
    mkdir -p "$OUT"
    OUT="$(cd "$OUT" && pwd)"
    WORK="$(mktemp -d)"
    mount_dmg
    check_signature
    run_case simulated simulated
    run_case libobs ""
    check_libobs_started
    echo "Smoke test do pacote passou."
}

main
