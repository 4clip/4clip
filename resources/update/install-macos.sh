#!/bin/sh
# Auxiliar de atualização do Airo no macOS (src/update/ScriptUpdateInstaller). Roda fora do Airo,
# depois que ele fecha: monta o DMG baixado (já conferido pelo Airo: tamanho e SHA-256 do feed
# assinado), confere a assinatura do Airo.app de dentro e troca o Airo.app instalado. Se algo
# falhar, o Airo antigo fica (ou volta) no lugar.
# Uso: install-macos.sh <pid do Airo> <Airo-macOS-arm64.dmg> <Airo.app instalado> <1|0: abrir depois> <log>
set -u
PID=$1
PACKAGE=$2
TARGET=$3
RELAUNCH=$4
LOG=$5
WAIT_TICKS=240 # meio segundo cada: dois minutos para o Airo fechar
WORK=$(mktemp -d "${TMPDIR:-/tmp}/airo-update.XXXXXX") || exit 1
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

# 1. Espera o Airo fechar. Se ele não fechar, não mexe em nada.
ticks=0
while kill -0 "$PID" 2>/dev/null; do
    ticks=$((ticks + 1))
    if [ "$ticks" -gt "$WAIT_TICKS" ]; then echo "o Airo não fechou"; cleanup; exit 1; fi
    sleep 0.5
done

# 2. O Airo.app novo, conferido, numa pasta de trabalho.
mkdir -p "$MOUNT"
hdiutil attach "$PACKAGE" -nobrowse -readonly -noautoopen -mountpoint "$MOUNT" -quiet || fail "não montou o DMG"
[ -d "$MOUNT/Airo.app" ] || fail "o DMG não tem o Airo.app"
codesign --verify --deep --strict "$MOUNT/Airo.app" || fail "assinatura do Airo.app novo não confere"
ditto "$MOUNT/Airo.app" "$WORK/Airo.app" || fail "não copiou o Airo.app novo"
hdiutil detach "$MOUNT" -quiet -force
# Baixado pelo próprio Airo não ganha quarentena; tira por garantia (abrir sem o aviso do Gatekeeper).
xattr -dr com.apple.quarantine "$WORK/Airo.app" 2>/dev/null

# 3. Troca: o antigo vai para o lado, o novo entra; se a cópia falhar, o antigo volta.
rm -rf "$BACKUP"
mv "$TARGET" "$BACKUP" || fail "sem permissão para trocar $TARGET"
if ! ditto "$WORK/Airo.app" "$TARGET"; then
    rm -rf "$TARGET"
    mv "$BACKUP" "$TARGET"
    fail "não copiou o Airo.app novo para $TARGET"
fi
rm -rf "$BACKUP"
rm -f "$PACKAGE"
echo "instalado"
cleanup
relaunch
exit 0
