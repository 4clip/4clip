#!/usr/bin/env bash
# Monta o 4clip-macOS-arm64.dmg a partir do 4clip.app do build (preset macos-release).
#   1. copia o .app para uma pasta de trabalho (o do build fica como está);
#   2. macdeployqt: frameworks, plugins e módulos QML do Qt dentro do .app;
#   3. tira o que o macdeployqt leva e o 4clip não carrega (estilos do Qt Quick Controls além do
#      Basic, módulos QML sem import) e confere que nada do que fica liga com o que saiu;
#   4. deixa só a arquitetura do executável nos binários universais (OBS, FFmpeg, Qt);
#   5. tira do executável os caminhos de busca absolutos da máquina que compilou (o Qt do build
#      e o OBS.app de external/): o .app só usa o que leva dentro;
#   6. assinatura ad-hoc de tudo (o app não é notarizado; docs/INSTALAR-MACOS.md);
#   7. DMG comprimido com LZMA (ULMO, abre do macOS 10.15 em diante; o mínimo do 4clip é 14.4)
#      com o 4clip.app e um atalho para /Applications.
# Uso: tools/package-macos.sh <4clip.app do build> <saída .dmg>
# O macdeployqt vem de $MACDEPLOYQT, de $QT_ROOT_DIR/bin (install-qt-action) ou do PATH.
set -euo pipefail

SOURCE_APP=${1:?uso: package-macos.sh <4clip.app> <saída.dmg>}
DMG=${2:?uso: package-macos.sh <4clip.app> <saída.dmg>}
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VOLUME_NAME=4clip
HDIUTIL_ATTEMPTS=4 # o hdiutil do runner às vezes falha com "Resource busy"

# Estilos do Qt Quick Controls que o 4clip não usa: o main.cpp fixa o "Basic" (QQuickStyle) e o QML
# importa QtQuick.Controls.Basic; o QtQuick.Controls só carrega o estilo escolhido (os outros são
# "optional import"). O QML de plugin externo importa QtQuick.Controls, que cai no mesmo Basic.
UNUSED_STYLES=(Fusion Imagine Material Universal FluentWinUI3 macOS iOS)
UNUSED_STYLE_FRAMEWORKS=(
    QtQuickControls2Fusion QtQuickControls2FusionStyleImpl
    QtQuickControls2Imagine QtQuickControls2ImagineStyleImpl
    QtQuickControls2Material QtQuickControls2MaterialStyleImpl
    QtQuickControls2Universal QtQuickControls2UniversalStyleImpl
    QtQuickControls2FluentWinUI3 QtQuickControls2FluentWinUI3StyleImpl
    QtQuickControls2Macos QtQuickControls2MacOSStyleImpl
    QtQuickControls2IOS QtQuickControls2IOSStyleImpl
    QtQuickControls2Native QtQuickNativeStyle
)
# Módulos QML que o qmlimportscanner traz sem nenhum import no QML do 4clip, dos plugins nem dos
# módulos do Qt que ficam (o FileDialog do QtQuick.Dialogs usa o Qt.labs.folderlistmodel, que
# fica). O QtSql e os drivers SQL só vinham pelo QtQuick.LocalStorage.
UNUSED_QML_MODULES=(
    QtQuick/Controls/Native QtQuick/NativeStyle QtQuick/Controls/designer
    QtQuick/Particles QtQuick/LocalStorage QtQuick/Pdf QtQuick/VectorImage
    QtQuick/Shapes/DesignHelpers QtQml/XmlListModel QtQml/DesignSupport
)
UNUSED_MODULE_FRAMEWORKS=(
    QtQuickParticles QtQmlLocalStorage QtSql QtPdfQuick
    QtQuickVectorImage QtQuickVectorImageGenerator QtQuickVectorImageHelpers
    QtQuickShapesDesignHelpers QtQmlXmlListModel QtQmlDesignSupport
)
UNUSED_QML_PLUGINS=(
    libparticlesplugin libqmllocalstorageplugin libpdfquickplugin
    libqquickvectorimageplugin libqquickvectorimagehelpersplugin
    libqtquickshapesdesignhelpersplugin libqmlxmllistmodelplugin libqmldesignsupportplugin
    libqtquickcontrols2nativestyleplugin libqtquicknativestyleplugin
)

find_macdeployqt() {
    if [[ -n "${MACDEPLOYQT:-}" ]]; then
        echo "$MACDEPLOYQT"
    elif [[ -n "${QT_ROOT_DIR:-}" && -x "$QT_ROOT_DIR/bin/macdeployqt" ]]; then
        echo "$QT_ROOT_DIR/bin/macdeployqt"
    else
        command -v macdeployqt
    fi
}

# Pastas com o QML que o 4clip carrega: o qmlimportscanner lê os imports delas para saber quais
# módulos QML do Qt copiar (o QML do 4clip é compilado no executável).
qml_dir_args() {
    echo "-qmldir=$ROOT/qml"
    for dir in "$ROOT"/plugins/*/qml; do
        [[ -d "$dir" ]] && echo "-qmldir=$dir"
    done
}

# A fonte de navegador (obs-browser) liga com QtWidgets, que o 4clip não usa: o macdeployqt só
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
    # bibliotecas que o Mac do usuário não tem (o resto dos drivers e o QtSql saem depois, com
    # o QtQuick.LocalStorage: remove_unused_qml_modules).
    # -no-codesign: a assinatura é feita depois, de uma vez (sign_bundle).
    "$(find_macdeployqt)" "$app" "${args[@]}" -appstore-compliant -no-codesign -verbose=1
    # Plataforma offscreen: o macdeployqt só leva a cocoa; a offscreen permite abrir o pacote sem
    # tela (smoke test do CI e capturas com FOURCLIP_SCREENSHOT).
    local plugins
    plugins="$("$(dirname "$(find_macdeployqt)")/qtpaths" --query QT_INSTALL_PLUGINS)"
    if [[ -f "$plugins/platforms/libqoffscreen.dylib" ]]; then
        ditto "$plugins/platforms/libqoffscreen.dylib" "$app/Contents/PlugIns/platforms/libqoffscreen.dylib"
        install_name_tool -add_rpath @loader_path/../../Frameworks \
            "$app/Contents/PlugIns/platforms/libqoffscreen.dylib" 2>/dev/null || true
    fi
}

# Tudo de um estilo: o framework, o plugin QML (libqtquickcontrols2<estilo>style[impl]plugin) e a
# pasta do módulo em Resources/qml.
remove_unused_styles() {
    local app=$1 style lower
    for style in "${UNUSED_STYLES[@]}"; do
        lower=$(echo "$style" | tr '[:upper:]' '[:lower:]')
        rm -f "$app/Contents/PlugIns/quick/libqtquickcontrols2${lower}style"{,impl}plugin.dylib
        rm -rf "$app/Contents/Resources/qml/QtQuick/Controls/$style"
    done
    remove_frameworks "$app" "${UNUSED_STYLE_FRAMEWORKS[@]}"
}

remove_unused_qml_modules() {
    local app=$1 module plugin
    for module in "${UNUSED_QML_MODULES[@]}"; do
        rm -rf "$app/Contents/Resources/qml/$module"
    done
    for plugin in "${UNUSED_QML_PLUGINS[@]}"; do
        rm -f "$app/Contents/PlugIns/quick/$plugin.dylib"
    done
    remove_frameworks "$app" "${UNUSED_MODULE_FRAMEWORKS[@]}"
    # Os drivers SQL só serviam ao QtSql, que saiu com o LocalStorage.
    rm -rf "$app/Contents/PlugIns/sqldrivers"
}

remove_frameworks() {
    local app=$1 name
    shift
    for name in "$@"; do
        rm -rf "$app/Contents/Frameworks/$name.framework"
    done
}

# Todo binário Mach-O do pacote (o executável, frameworks, plugins do Qt e do OBS, CEF).
macho_files() {
    local app=$1 file
    while IFS= read -r -d '' file; do
        file -b "$file" | grep -q Mach-O && printf '%s\0' "$file"
    done < <(find "$app" -type f -print0)
    return 0
}

# Guarda contra uma versão nova do Qt: nada do que ficou pode ligar com um framework que saiu.
check_no_removed_links() {
    local app=$1 file name broken=""
    while IFS= read -r -d '' file; do
        for name in "${UNUSED_STYLE_FRAMEWORKS[@]}" "${UNUSED_MODULE_FRAMEWORKS[@]}"; do
            otool -L "$file" | grep -q "/$name.framework/" && broken+="${file#"$app"/} -> $name"$'\n'
        done
    done < <(macho_files "$app")
    if [[ -n "$broken" ]]; then
        echo "Binários ligados com o que foi tirado do pacote:" >&2
        echo "$broken" >&2
        return 1
    fi
}

remove_unused_qt() {
    local app=$1
    remove_unused_styles "$app"
    remove_unused_qml_modules "$app"
    check_no_removed_links "$app"
}

# O OBS.app traz FFmpeg, x264, mbedTLS e outros universais (x86_64 + arm64), e o Qt do instalador
# também. O executável do 4clip tem uma arquitetura só (a do runner): a outra fatia nunca carrega.
# lipo -thin preserva a assinatura da fatia que fica; a assinatura ad-hoc vem depois de qualquer
# jeito. Executável universal: nada a fazer.
thin_universal_binaries() {
    local app=$1 arch file
    arch=$(lipo -archs "$app/Contents/MacOS/4clip")
    [[ "$arch" == *" "* ]] && return 0
    while IFS= read -r -d '' file; do
        [[ "$(lipo -archs "$file" 2>/dev/null)" == *" "* ]] || continue
        lipo "$file" -thin "$arch" -output "$file.thin"
        cat "$file.thin" >"$file" # mantém permissões e atributos do original
        rm "$file.thin"
    done < <(macho_files "$app")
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
        if hdiutil create -volname "$VOLUME_NAME" -srcfolder "$stage" -fs HFS+ -format ULMO -ov "$DMG"; then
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
    app="$stage/4clip.app"
    mkdir -p "$stage"
    ditto "$SOURCE_APP" "$app"

    deploy_qt "$app"
    remove_unused_qt "$app"
    thin_universal_binaries "$app"
    strip_absolute_rpaths "$app"
    sign_bundle "$app"
    ln -s /Applications "$stage/Applications"
    make_dmg "$stage"
    echo "Pronto: $DMG ($(du -h "$DMG" | cut -f1))"
}

main
