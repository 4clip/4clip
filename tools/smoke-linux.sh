#!/usr/bin/env bash
# Teste de fumaça do AppImage do Airo (CI e máquina sem tela). Abre o pacote duas vezes e captura a
# janela (AIRO_SCREENSHOT, src/main.cpp), que fecha o Airo sozinho depois de salvar:
#   1. motor simulado, plataforma offscreen do Qt: a interface sobe com o Qt do pacote;
#   2. motor libobs, num X virtual (xvfb-run) com o OpenGL por software do Mesa (llvmpipe): a
#      libobs do pacote carrega, inicia o vídeo e os plugins.
# Sem FUSE (contêiner, CI) o AppImage roda com --appimage-extract-and-run.
#
# Uso: tools/smoke-linux.sh <AppImage> <pasta de saída>
# AIRO_SMOKE_LIBOBS=skip pula o passo 2 (pacote sem libobs).
set -euo pipefail

APPIMAGE="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
OUT="$2"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
TIMEOUT=180

run_airo() {
    timeout "$TIMEOUT" "$APPIMAGE" --appimage-extract-and-run "$@"
}

echo "== 1/2: motor simulado (offscreen)"
QT_QPA_PLATFORM=offscreen AIRO_ENGINE=simulated AIRO_NO_DEVICES=1 AIRO_SCREENSHOT="$OUT/airo-simulated.png" \
    run_airo >"$OUT/airo-simulated.log" 2>&1 || { cat "$OUT/airo-simulated.log"; exit 1; }
test -s "$OUT/airo-simulated.png" || { echo "Sem captura do motor simulado" >&2; exit 1; }
echo "ok: $OUT/airo-simulated.png"

if [[ "${AIRO_SMOKE_LIBOBS:-}" == "skip" ]]; then
    exit 0
fi

echo "== 2/2: motor libobs (xvfb + llvmpipe)"
export LIBGL_ALWAYS_SOFTWARE=1
status=0
xvfb-run -a -s "-screen 0 1920x1080x24" env QT_QPA_PLATFORM=xcb AIRO_NO_DEVICES=1 \
    AIRO_SCREENSHOT="$OUT/airo-libobs.png" AIRO_SCREENSHOT_DELAY_MS=5000 \
    timeout "$TIMEOUT" "$APPIMAGE" --appimage-extract-and-run >"$OUT/airo-libobs.log" 2>&1 || status=$?
grep -E '\[libobs\]|libobs|Plugin' "$OUT/airo-libobs.log" | head -80 || true
if [[ $status -ne 0 ]]; then
    echo "O Airo saiu com código $status" >&2
    tail -40 "$OUT/airo-libobs.log" >&2
    exit 1
fi
if ! grep -q 'iniciada em' "$OUT/airo-libobs.log"; then
    echo "A libobs não iniciou (o Airo caiu no motor simulado)" >&2
    exit 1
fi
test -s "$OUT/airo-libobs.png" || { echo "Sem captura do motor libobs" >&2; exit 1; }
echo "ok: $OUT/airo-libobs.png"
