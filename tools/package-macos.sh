#!/usr/bin/env bash
# Monta o Airo-macOS-arm64.dmg a partir do Airo.app do build (preset macos-release).
#   1. copia o .app para uma pasta de trabalho (o do build fica como está);
#   2. macdeployqt: frameworks, plugins e módulos QML do Qt dentro do .app;
#   3. tira do executável os caminhos de busca absolutos da máquina que compilou (o Qt do build
#      e o OBS.app de external/): o .app só usa o que leva dentro;
#   4. assinatura ad-hoc de tudo (o app não é notarizado; docs/INSTALAR-MACOS.md);
#   5. DMG com o Airo.app e um atalho para /Applications.
# Uso: tools/package-macos.sh <Airo.app do build> <saída .dmg>
# O macdeployqt vem de $MACDEPLOYQT, de $QT_ROOT_DIR/bin (install-qt-action) ou do PATH.
set -euo pipefail

SOURCE_APP=${1:?uso: package-macos.sh <Airo.app> <saída.dmg>}
DMG=${2:?uso: package-macos.sh <Airo.app> <saída.dmg>}
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VOLUME_NAME=Airo
HDIUTIL_ATTEMPTS=4 # o hdiutil do runner às vezes falha com "Resource busy"

find_macdeployqt() {
    if [[ -n "${MACDEPLOYQT:-}" ]]; then
        echo "$MACDEPLOYQT"
    elif [[ -n "${QT_ROOT_DIR:-}" && -x "$QT_ROOT_DIR/bin/macdeployqt" ]]; then
        echo "$QT_ROOT_DIR/bin/macdeployqt"
    else
        command -v macdeployqt
    fi
}

# Pastas com o QML que o Airo carrega: o qmlimportscanner lê os imports delas para saber quais
# módulos QML do Qt copiar (o QML do Airo é compilado no executável).
qml_dir_args() {
    echo "-qmldir=$ROOT/qml"
    for dir in "$ROOT"/plugins/*/qml; do
        [[ -d "$dir" ]] && echo "-qmldir=$dir"
    done
}

# A fonte de navegador (obs-browser) liga com QtWidgets, que o Airo não usa: o macdeployqt só
# copia o que os executáveis indicados pedem, então ela entra como executável extra.
extra_executable_args() {
    local app=$1
    local browser="$app/Contents/PlugIns/obs-browser.plugin/Contents/MacOS/obs-browser"
    [[ -f "$browser" ]] && echo "-executable=$browser"
    return 0
}

deploy_qt() {
    local app=$1
    local args=()
    while IFS= read -r arg; do args+=("$arg"); done < <(qml_dir_args; extra_executable_args "$app")
    # -appstore-compliant: deixa de fora os drivers SQL do ODBC e do PostgreSQL, que ligam com
    # bibliotecas que o Mac do usuário não tem (o QtSql só vem junto pelo LocalStorage do QML).
    # -no-codesign: a assinatura é feita depois, de uma vez (sign_bundle).
    "$(find_macdeployqt)" "$app" "${args[@]}" -appstore-compliant -no-codesign -verbose=1
    # O driver do Mimer SQL também liga com uma biblioteca de fora (/usr/local/lib/libmimerapi).
    rm -f "$app/Contents/PlugIns/sqldrivers/libqsqlmimer.dylib"
    # Plataforma offscreen: o macdeployqt só leva a cocoa; a offscreen permite abrir o pacote sem
    # tela (smoke test do CI e capturas com AIRO_SCREENSHOT).
    local plugins
    plugins="$("$(dirname "$(find_macdeployqt)")/qtpaths" --query QT_INSTALL_PLUGINS)"
    if [[ -f "$plugins/platforms/libqoffscreen.dylib" ]]; then
        ditto "$plugins/platforms/libqoffscreen.dylib" "$app/Contents/PlugIns/platforms/libqoffscreen.dylib"
        install_name_tool -add_rpath @loader_path/../../Frameworks \
            "$app/Contents/PlugIns/platforms/libqoffscreen.dylib" 2>/dev/null || true
    fi
}

# Caminhos de busca (LC_RPATH) que não começam com @ apontam para a máquina do build.
strip_absolute_rpaths() {
    local app=$1 file rpath
    for file in "$app"/Contents/MacOS/*; do
        file -b "$file" | grep -q Mach-O || continue
        while IFS= read -r rpath; do
            echo "Tirando o rpath $rpath de ${file##*/}"
            install_name_tool -delete_rpath "$rpath" "$file"
        done < <(otool -l "$file" | awk '/cmd LC_RPATH/{getline; getline; print $2}' | grep -v '^@' || true)
    done
}

# Ad-hoc em tudo, de dentro para fora (--deep), mantendo os entitlements de cada peça (os
# auxiliares do CEF levam os do OBS, como o bundle-obs-browser.sh deixou).
sign_bundle() {
    local app=$1
    codesign --force --deep --preserve-metadata=entitlements --sign - "$app"
    codesign --verify --deep --strict --verbose=2 "$app"
}

make_dmg() {
    local stage=$1 attempt
    rm -f "$DMG"
    mkdir -p "$(dirname "$DMG")"
    for ((attempt = 1; attempt <= HDIUTIL_ATTEMPTS; attempt++)); do
        if hdiutil create -volname "$VOLUME_NAME" -srcfolder "$stage" -fs HFS+ -format UDZO -ov "$DMG"; then
            return 0
        fi
        echo "hdiutil falhou (tentativa $attempt de $HDIUTIL_ATTEMPTS); tentando de novo..." >&2
        sleep 5
    done
    return 1
}

main() {
    local stage app
    WORK="$(mktemp -d)"
    trap 'rm -rf "$WORK"' EXIT
    stage="$WORK/$VOLUME_NAME"
    app="$stage/Airo.app"
    mkdir -p "$stage"
    ditto "$SOURCE_APP" "$app"

    deploy_qt "$app"
    strip_absolute_rpaths "$app"
    sign_bundle "$app"
    ln -s /Applications "$stage/Applications"
    make_dmg "$stage"
    echo "Pronto: $DMG ($(du -h "$DMG" | cut -f1))"
}

main
