#!/bin/sh
# Copia a fonte de navegador do OBS (obs-browser + Chromium Embedded Framework) para um .app.
# O que ele põe no .app é tirado por fourclip_remove_obs_browser (cmake/Libobs.cmake).
#   $1  OBS.app de origem       $2  Contents/ do .app de destino
#   $3  nome do executável      $4  identificador base (io.fourclip.studio)
#   $5  pasta dos carimbos, fora do .app (arquivo solto em Contents/Frameworks atrapalharia a
#       assinatura do pacote para distribuição)
#
# O CEF no macOS abre os processos auxiliares em
#   Contents/Frameworks/<executável> Helper[ (GPU| Renderer| Plugin)].app
# por isso os "OBS Helper*.app" são copiados com o nome do nosso executável, com o Info.plist
# ajustado e assinatura ad-hoc que mantém os entitlements originais (JIT do V8).
set -eu

obs_app=$1
contents=$2
exe=$3
identifier=$4
stamps=$5
from_frameworks="$obs_app/Contents/Frameworks"
to_frameworks="$contents/Frameworks"

mkdir -p "$to_frameworks" "$contents/PlugIns" "$stamps"

# O passo roda a cada link: o CEF (uns 260 MB) só é copiado e reassinado quando o do OBS.app
# muda (carimbo), quando falta ou quando a cópia foi mexida. A assinatura ad-hoc reescreve o
# binário e cria o _CodeSignature, então comparar com o rsync a cada link recopiaria tudo. Das
# traduções do Chromium (uns 50 MB, mais de 50 idiomas) ficam só as dos idiomas do 4clip (pt-BR,
# en, es): o CEF usa a da libobs ("pt-BR") e cai para o inglês. Mexer nos recursos quebra o selo
# da assinatura do OBS, por isso a reassinatura.
cef_name="Chromium Embedded Framework"
cef="$to_frameworks/$cef_name.framework"
cef_stamp="$stamps/cef.stamp"
if [ ! -f "$cef_stamp" ] || [ ! -f "$cef/Versions/A/$cef_name" ] \
    || [ "$from_frameworks/$cef_name.framework/Versions/A/$cef_name" -nt "$cef_stamp" ] \
    || [ "$cef/Versions/A/$cef_name" -nt "$cef_stamp" ]; then
    rsync -a --delete --delete-excluded \
        --include='/Versions/A/Resources/en.lproj/***' --include='/Versions/A/Resources/en_*/***' \
        --include='/Versions/A/Resources/pt_BR.lproj/***' --include='/Versions/A/Resources/pt_BR_*/***' \
        --include='/Versions/A/Resources/es.lproj/***' --include='/Versions/A/Resources/es_*/***' \
        --exclude='/Versions/A/Resources/*.lproj' --exclude='/Versions/A/_CodeSignature' \
        "$from_frameworks/$cef_name.framework/" "$cef/"
    codesign --force --sign - "$cef" 2>/dev/null
    touch "$cef_stamp"
fi
rsync -a --delete "$obs_app/Contents/PlugIns/obs-browser.plugin/" "$contents/PlugIns/obs-browser.plugin/"
rsync -a "$from_frameworks/obs-frontend-api.dylib" "$to_frameworks/"
ln -sf obs-frontend-api.dylib "$to_frameworks/libobs-frontend-api.1.dylib"

copy_helper() {
    suffix=$1      # "", " (GPU)", ...
    id_suffix=$2   # "", ".gpu", ...
    source="$from_frameworks/OBS Helper$suffix.app"
    name="$exe Helper$suffix"
    target="$to_frameworks/$name.app"
    stamp="$stamps/$name.stamp"

    if [ -f "$stamp" ] && [ -d "$target" ] && [ ! "$source/Contents/MacOS/OBS Helper$suffix" -nt "$stamp" ]; then
        return
    fi
    rm -rf "$target"
    ditto "$source" "$target"
    mv "$target/Contents/MacOS/OBS Helper$suffix" "$target/Contents/MacOS/$name"
    rm -rf "$target/Contents/_CodeSignature"
    plist="$target/Contents/Info.plist"
    plutil -replace CFBundleExecutable -string "$name" "$plist"
    plutil -replace CFBundleName -string "$name" "$plist"
    plutil -replace CFBundleDisplayName -string "$name" "$plist"
    plutil -replace CFBundleIdentifier -string "$identifier.helper$id_suffix" "$plist"

    entitlements=$(mktemp -t fourclip-helper)
    codesign -d --entitlements - --xml "$source" > "$entitlements" 2>/dev/null
    codesign --force --deep --sign - --entitlements "$entitlements" "$target" 2>/dev/null
    rm -f "$entitlements"
    touch "$stamp"
}

copy_helper "" ""
copy_helper " (GPU)" ".gpu"
copy_helper " (Plugin)" ".plugin"
copy_helper " (Renderer)" ".renderer"
