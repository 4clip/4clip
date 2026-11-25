#!/bin/sh
# Auxiliar de atualização do 4clip no macOS (src/update/ScriptUpdateInstaller). Roda fora do 4clip,
# depois que ele fecha: monta o DMG baixado (já conferido pelo 4clip: tamanho e SHA-256 do feed
# assinado), confere a assinatura do 4clip.app de dentro e troca o 4clip.app instalado. Se algo
# falhar, o 4clip antigo fica (ou volta) no lugar.
# Uso: install-macos.sh <pid do 4clip> <4clip-macOS-arm64.dmg> <4clip.app instalado> <1|0: abrir depois> <log>
set -u
PID=$1
PACKAGE=$2
TARGET=$3
RELAUNCH=$4
LOG=$5
WAIT_TICKS=240 # meio segundo cada: dois minutos para o 4clip fechar
WORK=$(mktemp -d "${TMPDIR:-/tmp}/4clip-update.XXXXXX") || exit 1
MOUNT="$WORK/mnt"
BACKUP="$TARGET.old-update"

exec >>"$LOG" 2>&1
echo "$(date '+%Y-%m-%d %H:%M:%S') início: $PACKAGE -> $TARGET"

relaunch() {
    if [ "$RELAUNCH" = 1 ]; then open "$TARGET"; fi
}
cleanup() {
    hdiutil detach "$MOUNT" -quiet -force 2>/dev/null
    rm -rf "$WORK"
}
fail() {
    echo "falhou: $1"
    cleanup
    relaunch
    exit 1
}

# 1. Espera o 4clip fechar. Se ele não fechar, não mexe em nada.
ticks=0
while kill -0 "$PID" 2>/dev/null; do
    ticks=$((ticks + 1))
    if [ "$ticks" -gt "$WAIT_TICKS" ]; then echo "o 4clip não fechou"; cleanup; exit 1; fi
    sleep 0.5
done

# 2. O 4clip.app novo, conferido, numa pasta de trabalho.
mkdir -p "$MOUNT"
hdiutil attach "$PACKAGE" -nobrowse -readonly -noautoopen -mountpoint "$MOUNT" -quiet || fail "não montou o DMG"
[ -d "$MOUNT/4clip.app" ] || fail "o DMG não tem o 4clip.app"
codesign --verify --deep --strict "$MOUNT/4clip.app" || fail "assinatura do 4clip.app novo não confere"
ditto "$MOUNT/4clip.app" "$WORK/4clip.app" || fail "não copiou o 4clip.app novo"
hdiutil detach "$MOUNT" -quiet -force
# Baixado pelo próprio 4clip não ganha quarentena; tira por garantia (abrir sem o aviso do Gatekeeper).
xattr -dr com.apple.quarantine "$WORK/4clip.app" 2>/dev/null

# 3. Troca: o antigo vai para o lado, o novo entra; se a cópia falhar, o antigo volta.
rm -rf "$BACKUP"
mv "$TARGET" "$BACKUP" || fail "sem permissão para trocar $TARGET"
if ! ditto "$WORK/4clip.app" "$TARGET"; then
    rm -rf "$TARGET"
    mv "$BACKUP" "$TARGET"
    fail "não copiou o 4clip.app novo para $TARGET"
fi
rm -rf "$BACKUP"
rm -f "$PACKAGE"
echo "instalado"
cleanup
relaunch
exit 0
