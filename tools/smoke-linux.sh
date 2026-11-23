#!/usr/bin/env bash
# Teste de fumaça do AppImage do Take (CI e máquina sem tela). Abre o pacote duas vezes e captura a
# janela (TAKE_SCREENSHOT, src/main.cpp), que fecha o Take sozinho depois de salvar:
#   1. motor simulado, plataforma offscreen do Qt: a interface sobe com o Qt do pacote;
#   2. motor libobs, num X virtual (xvfb-run) com o OpenGL por software do Mesa (llvmpipe): a
#      libobs do pacote carrega, inicia o vídeo e os plugins.
# Sem FUSE (contêiner, CI) o AppImage roda com --appimage-extract-and-run.
#
# Uso: tools/smoke-linux.sh <AppImage> <pasta de saída>
# TAKE_SMOKE_LIBOBS=skip pula o passo 2 (pacote sem libobs).
set -euo pipefail

APPIMAGE="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
OUT="$2"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
TIMEOUT=180

run_take() {
    timeout "$TIMEOUT" "$APPIMAGE" --appimage-extract-and-run "$@"
}

echo "== 1/2: motor simulado (offscreen)"
QT_QPA_PLATFORM=offscreen TAKE_ENGINE=simulated TAKE_NO_DEVICES=1 TAKE_SCREENSHOT="$OUT/take-simulated.png" \
    run_take >"$OUT/take-simulated.log" 2>&1 || { cat "$OUT/take-simulated.log"; exit 1; }
test -s "$OUT/take-simulated.png" || { echo "Sem captura do motor simulado" >&2; exit 1; }
echo "ok: $OUT/take-simulated.png"

if [[ "${TAKE_SMOKE_LIBOBS:-}" == "skip" ]]; then
    exit 0
fi

echo "== 2/2: motor libobs (xvfb + llvmpipe)"
export LIBGL_ALWAYS_SOFTWARE=1
status=0
xvfb-run -a -s "-screen 0 1920x1080x24" env QT_QPA_PLATFORM=xcb TAKE_NO_DEVICES=1 \
    TAKE_SCREENSHOT="$OUT/take-libobs.png" TAKE_SCREENSHOT_DELAY_MS=5000 \
    timeout "$TIMEOUT" "$APPIMAGE" --appimage-extract-and-run >"$OUT/take-libobs.log" 2>&1 || status=$?
grep -E '\[libobs\]|libobs|Plugin' "$OUT/take-libobs.log" | head -80 || true
if [[ $status -ne 0 ]]; then
    echo "O Take saiu com código $status" >&2
    tail -40 "$OUT/take-libobs.log" >&2
    exit 1
fi
if ! grep -q 'iniciada em' "$OUT/take-libobs.log"; then
    echo "A libobs não iniciou (o Take caiu no motor simulado)" >&2
    exit 1
fi
test -s "$OUT/take-libobs.png" || { echo "Sem captura do motor libobs" >&2; exit 1; }
echo "ok: $OUT/take-libobs.png"
