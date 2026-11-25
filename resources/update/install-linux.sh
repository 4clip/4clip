#!/bin/sh
# Auxiliar de atualização do 4clip no Linux (src/update/ScriptUpdateInstaller). Roda fora do 4clip,
# depois que ele fecha: troca o arquivo .AppImage pelo baixado (já conferido pelo 4clip: tamanho e
# SHA-256 do feed assinado). A troca é um rename na mesma pasta: ou fica o antigo, ou o novo.
# Uso: install-linux.sh <pid do 4clip> <4clip-Linux-x86_64.AppImage baixado> <.AppImage instalado> <1|0: abrir depois> <log>
set -u
PID=$1
PACKAGE=$2
TARGET=$3
RELAUNCH=$4
LOG=$5
WAIT_TICKS=240 # meio segundo cada: dois minutos para o 4clip fechar
STAGE="$TARGET.new-update"

exec >>"$LOG" 2>&1
echo "$(date '+%Y-%m-%d %H:%M:%S') início: $PACKAGE -> $TARGET"

relaunch() {
    if [ "$RELAUNCH" = 1 ]; then nohup "$TARGET" >/dev/null 2>&1 & fi
}
fail() {
    echo "falhou: $1"
    rm -f "$STAGE"
    relaunch
    exit 1
}

ticks=0
while kill -0 "$PID" 2>/dev/null; do
    ticks=$((ticks + 1))
    if [ "$ticks" -gt "$WAIT_TICKS" ]; then echo "o 4clip não fechou"; exit 1; fi
    sleep 0.5
done

cp "$PACKAGE" "$STAGE" || fail "não copiou o AppImage novo para a pasta do 4clip"
chmod 755 "$STAGE" || fail "não deu permissão de execução ao AppImage novo"
mv -f "$STAGE" "$TARGET" || fail "sem permissão para trocar $TARGET"
rm -f "$PACKAGE"
echo "instalado"
relaunch
exit 0
