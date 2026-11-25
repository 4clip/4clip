#!/bin/sh
# Monta o THIRD-PARTY-NOTICES.txt do 4clip.app (Contents/Resources) com o que está nesta máquina,
# sem baixar nada. Chamado por fourclip_add_third_party_notices (cmake/ThirdPartyNotices.cmake).
#   $1  arquivo de saída                     $2  resources/licenses (textos fixos versionados)
#   $3  versão do 4clip                       $4  ON quando o pacote leva a libobs
#   $5  ON quando leva a fonte de navegador  $6  OBS de origem (vazio sem libobs): o OBS.app no
#       macOS; no Windows, a pasta do zip do OBS (FOURCLIP_OBS_WINDOWS, com fourclip-obs-version.txt)
#   $7  pasta dos SBOMs do Qt (share/qt/sbom; vazia se não achou)
#   $8… um argumento por repositório do Qt que vai no pacote, "repo:Módulo Módulo…"
#       (FOURCLIP_QT_NOTICE_MODULES no CMakeLists.txt, ao lado dos find_package do Qt)
#
# Os títulos "== ... ==" são conferidos por tests/check-third-party-notices.cmake: mudar um aqui
# pede mudar lá também. O que é de cada versão sai dos próprios binários e SBOMs: a licença do
# CEF (dentro do resources.pak do framework), as versões do OBS e do CEF (Info.plist), as
# bibliotecas do FFmpeg (linha de configuração no libavcodec) e os terceiros dentro do Qt.
set -eu

out=$1
licenses=$2
version=$3
with_libobs=$4
with_browser=$5
obs_app=$6
qt_sbom=$7
shift 7
cef="$obs_app/Contents/Frameworks/Chromium Embedded Framework.framework"
tmp="$out.tmp"
here=$(dirname "$0")

section() {
    printf '\n\n== %s ==\n\n' "$1"
}

license_text() {
    printf '\n\n--- %s ---\n\n' "$1"
    cat "$licenses/$2"
}

plist_version() {
    plutil -extract CFBundleShortVersionString raw "$1" 2>/dev/null || echo "?"
}

# Versão do OBS de origem: Info.plist do OBS.app, ou o fourclip-obs-version.txt que
# tools/fetch-libobs-windows.ps1 grava na pasta do zip do Windows.
obs_version() {
    if [ -f "$obs_app/Contents/Info.plist" ]; then
        plist_version "$obs_app/Contents/Info.plist"
    else
        cat "$obs_app/fourclip-obs-version.txt" 2>/dev/null || echo "?"
    fi
}

# libavcodec do OBS de origem (dylib no OBS.app; avcodec-NN.dll no zip do Windows).
obs_avcodec() {
    for lib in "$obs_app/Contents/Frameworks/libavcodec.dylib" "$obs_app"/bin/64bit/avcodec-*.dll; do
        if [ -f "$lib" ]; then
            echo "$lib"
            return 0
        fi
    done
}

# Trechos de texto de um binário (o `strings` não existe no Git Bash do Windows).
printable_strings() {
    LC_ALL=C tr -c '[:print:]' '\n' < "$1" 2>/dev/null
}

header() {
    cat <<EOF
4clip $version — avisos de terceiros
====================================

O 4clip é distribuído sob a GNU General Public License. Este arquivo lista os componentes
de terceiros que acompanham este pacote, com a licença e os avisos de copyright de cada um.
Os textos completos das licenças estão no fim do arquivo.
EOF
    section "Oferta do código-fonte (GPL)"
    cat "$licenses/source-offer.txt"
}

# SBOM de um repositório do Qt (o nome traz a versão: qtbase-6.12.0.spdx), ou vazio. O Qt do
# instalador oficial traz também o SBOM do código-fonte (qtbase-6.12.0.source.spdx), sem os
# módulos nem os terceiros: esse fica de fora.
qt_sbom_file() {
    [ -n "$qt_sbom" ] || return 0
    for sbom in "$qt_sbom/$1"-*.spdx; do
        case "$sbom" in *.source.spdx) continue ;; esac
        if [ -f "$sbom" ]; then
            echo "$sbom"
            return 0
        fi
    done
}

# Uma linha por módulo, com a licença declarada no SBOM do repositório.
qt_modules() {
    for entry in "$@"; do
        repo=${entry%%:*}
        sbom=$(qt_sbom_file "$repo")
        for module in ${entry#*:}; do
            license="[PENDENTE: SBOM do $repo não encontrado no build]"
            if [ -n "$sbom" ]; then
                license=$(awk -v module="$module" '
                    /^PackageName: / { on = ($2 == module) }
                    on && /^PackageLicenseConcluded: / { print substr($0, 26); exit }' "$sbom")
            fi
            echo "- Qt $module: ${license:-[PENDENTE: licença não encontrada no SBOM do $repo]}"
        done
    done
}

# Terceiros dentro do Qt, tirados do SBOM de cada repositório do Qt que o 4clip usa.
qt_attributions() {
    for entry in "$@"; do
        repo=${entry%%:*}
        sbom=$(qt_sbom_file "$repo")
        if [ -n "$sbom" ]; then
            awk -f "$here/qt-sbom-attributions.awk" "$sbom"
        else
            echo "[PENDENTE: SBOM do $repo não encontrado no build]"
        fi
    done
}

qt() {
    section "Qt"
    cat <<EOF
Qt 6 (The Qt Company Ltd. e colaboradores). Cada módulo é usado sob a GNU LGPL v3 quando a
licença dele oferece essa opção; os que só oferecem a GPL v3 são usados sob a GNU GPL v3.
O Qt é ligado dinamicamente; você pode trocá-lo por outra versão compatível.

Módulos do Qt neste pacote (licença declarada no SBOM do Qt instalado no build):

EOF
    qt_modules "$@"
    printf '\nComponentes de terceiros dentro do Qt (do mesmo SBOM):\n\n'
    qt_attributions "$@"
}

openssl() {
    section "OpenSSL"
    cat <<EOF
OpenSSL 3 (The OpenSSL Project Authors), usado sob a Apache License 2.0 nos pacotes de
plugins do 4clip (assinatura ed25519).
EOF
}

meu_hinario() {
    section "Meu Hinário (panel.html)"
    echo "Página de exibição das letras do Meu Hinário, sob a licença MIT:"
    echo
    cat "$licenses/MIT-MeuHinario.txt"
}

libobs() {
    section "libobs (OBS Studio)"
    cat <<EOF
libobs e plugins do OBS Studio $(obs_version) (Hugh Bailey e colaboradores do OBS
Project), sob a GNU GPL v2 ou posterior.
EOF
}

# Uma linha por biblioteca; as do FFmpeg saem da linha de configuração gravada no libavcodec.
libobs_libraries() {
    section "Bibliotecas que acompanham a libobs"
    avcodec=$(obs_avcodec)
    config=""
    if [ -n "$avcodec" ]; then
        config=$(printable_strings "$avcodec" | grep -m1 -e '--enable-shared' || true)
    fi
    echo "- FFmpeg (libavcodec, libavdevice, libavfilter, libavformat, libavutil, libswresample,"
    echo "  libswscale; colaboradores do FFmpeg): $(ffmpeg_license "$config")"
    for lib in $(printf '%s\n' "$config" | grep -o -e '--enable-lib[a-z0-9]*' | sed 's/--enable-//' | sort -u); do
        echo "  - $lib, usada pelo FFmpeg: $(known_license "$lib")"
    done
    cat <<EOF
- x264 (x264 project): GNU GPL v2 ou posterior
- FreeType (The FreeType Project): FreeType License ou GNU GPL v2; usada sob a GPL v2
- Mbed TLS (The Mbed TLS Contributors): Apache License 2.0 ou GNU GPL v2 ou posterior
- SRT (Haivision Systems Inc.): Mozilla Public License 2.0
- librist (VideoLAN e colaboradores): BSD 2-Clause
EOF
}

# A licença do FFmpeg depende de como ele foi compilado. Sem a linha de configuração não dá para
# saber, e assumir a LGPL declararia obrigações menores que as reais.
ffmpeg_license() {
    case "$1" in
        "") echo "[PENDENTE: configuração do FFmpeg não encontrada no libavcodec do OBS.app]" ;;
        *--enable-gpl*--enable-version3*|*--enable-version3*--enable-gpl*)
            echo "GNU GPL v3 (compilado com --enable-gpl --enable-version3)" ;;
        *--enable-gpl*) echo "GNU GPL v2 ou posterior (compilado com --enable-gpl)" ;;
        *--enable-version3*) echo "GNU LGPL v3 ou posterior (compilado com --enable-version3)" ;;
        *) echo "GNU LGPL v2.1 ou posterior" ;;
    esac
}

known_license() {
    case "$1" in
        libx264) echo "GNU GPL v2 ou posterior" ;;
        libmp3lame) echo "GNU LGPL v2 ou posterior" ;;
        libsrt) echo "Mozilla Public License 2.0" ;;
        librist) echo "BSD 2-Clause" ;;
        libaom|libopus|libvorbis|libtheora|libvpx) echo "licença no estilo BSD" ;;
        *) echo "[PENDENTE: conferir a licença]" ;;
    esac
}

obs_browser() {
    section "obs-browser"
    cat <<EOF
Plugin obs-browser do OBS Studio $(obs_version) (colaboradores do OBS Project), sob a
GNU GPL v2 ou posterior. Ele liga o Chromium Embedded Framework abaixo.
EOF
}

# O texto da licença do CEF vai dentro do resources.pak (cabeçalho de um script interno).
cef_license() {
    LC_ALL=C tr -c '[:print:]\n' '\n' < "$cef/Resources/resources.pak" | awk '
        /Marshall A\. Greenblatt/ { on = 1; sub(/^.*\/\/ Copyright/, "// Copyright") }
        on { sub(/^\/\/ ?/, ""); print }
        on && /SUCH DAMAGE\./ { found = 1; exit }
        END { if (!found) print "[PENDENTE: licença do CEF não encontrada no resources.pak]" }'
}

chromium_embedded() {
    section "Chromium Embedded Framework"
    echo "Chromium Embedded Framework $(plist_version "$cef/Resources/Info.plist"), sob a licença BSD de 3 cláusulas:"
    echo
    cef_license
    section "Chromium"
    cat <<EOF
O CEF contém o Chromium (The Chromium Authors), sob a licença BSD de 3 cláusulas abaixo, e
o Blink, sob a GNU LGPL v2.1. O Chromium inclui centenas de bibliotecas de terceiros, cada
uma com o próprio aviso.

[PENDENTE: a lista completa de avisos do Chromium (a página "credits") não vem no framework
do OBS.app nem está nesta máquina; ela é gerada do código-fonte do CEF desta versão.]

EOF
    cat "$licenses/Chromium-BSD.txt"
}

license_texts() {
    section "Textos das licenças"
    license_text "GNU General Public License, versão 2" GPL-2.0.txt
    license_text "GNU General Public License, versão 3" GPL-3.0.txt
    license_text "GNU Lesser General Public License, versão 3" LGPL-3.0.txt
    license_text "Apache License, versão 2.0" Apache-2.0.txt
    if [ "$with_libobs" = ON ]; then
        license_text "GNU Lesser General Public License, versão 2.1" LGPL-2.1.txt
        license_text "Mozilla Public License, versão 2.0" MPL-2.0.txt
    fi
}

{
    header
    qt "$@"
    openssl
    meu_hinario
    if [ "$with_libobs" = ON ]; then
        libobs
        libobs_libraries
    fi
    if [ "$with_browser" = ON ]; then
        obs_browser
        chromium_embedded
    fi
    license_texts
} > "$tmp"
mv "$tmp" "$out"
