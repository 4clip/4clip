# Confere o THIRD-PARTY-NOTICES.txt dentro do 4clip.app (cmake/ThirdPartyNotices.cmake).
#   cmake -DNOTICES=<arquivo> -DWITH_LIBOBS=ON|OFF -DWITH_BROWSER=ON|OFF -P check-third-party-notices.cmake
# ALLOW_MISSING_QT_SBOM e ALLOW_MISSING_FFMPEG_CONFIG (check-third-party-notices-script.cmake)
# aceitam os marcadores de pendência no lugar do que o build real sempre tem.
# Os títulos são os de cmake/make-third-party-notices.sh.
if(NOT EXISTS "${NOTICES}")
    message(FATAL_ERROR "Avisos de terceiros fora do pacote: ${NOTICES}")
endif()
file(READ "${NOTICES}" text)

function(expect pattern)
    string(FIND "${text}" "${pattern}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Falta \"${pattern}\" em ${NOTICES}")
    endif()
endfunction()

function(expect_absent pattern)
    string(FIND "${text}" "${pattern}" at)
    if(NOT at EQUAL -1)
        message(FATAL_ERROR "\"${pattern}\" não devia estar em ${NOTICES}")
    endif()
endfunction()

foreach(heading "Oferta do código-fonte (GPL)" "Qt" "OpenSSL" "Meu Hinário (panel.html)"
                "Textos das licenças")
    expect("\n== ${heading} ==\n")
endforeach()
expect("mediante pedido")
expect("GNU GENERAL PUBLIC LICENSE\n                       Version 2")
expect("GNU LESSER GENERAL PUBLIC LICENSE\n                       Version 3")
expect("Permission is hereby granted, free of charge")
# A lista do Qt vem do SBOM: sem ela, o primeiro item (Unicode, no qtbase) não aparece. As
# licenças dos módulos também: HttpServer não tem a opção LGPL.
if(NOT ALLOW_MISSING_QT_SBOM)
    expect("Unicode, Inc.")
    expect("- Qt Core: LicenseRef-Qt-Commercial OR LGPL-3.0-only")
    expect("- Qt HttpServer: LicenseRef-Qt-Commercial OR GPL-3.0-only")
    expect_absent("SBOM do qt")
endif()

set(obs_headings "libobs (OBS Studio)" "Bibliotecas que acompanham a libobs")
set(browser_headings "obs-browser" "Chromium Embedded Framework" "Chromium")
foreach(heading IN LISTS obs_headings)
    if(WITH_LIBOBS)
        expect("\n== ${heading} ==\n")
    else()
        expect_absent("\n== ${heading} ==\n")
    endif()
endforeach()
foreach(heading IN LISTS browser_headings)
    if(WITH_BROWSER)
        expect("\n== ${heading} ==\n")
    else()
        expect_absent("\n== ${heading} ==\n")
    endif()
endforeach()
# Textos que só as bibliotecas da libobs pedem: LGPL v2.1 (FFmpeg, Blink) e MPL 2.0 (SRT).
set(obs_license_texts "GNU LESSER GENERAL PUBLIC LICENSE\n                       Version 2.1"
                      "Mozilla Public License Version 2.0")
foreach(license IN LISTS obs_license_texts)
    if(WITH_LIBOBS)
        expect("${license}")
    else()
        expect_absent("${license}")
    endif()
endforeach()
if(WITH_LIBOBS AND NOT ALLOW_MISSING_FFMPEG_CONFIG)
    # A licença do FFmpeg sai da linha de configuração do libavcodec do OBS.app (GPL v3 hoje).
    expect("compilado com --enable-gpl")
    expect_absent("configuração do FFmpeg não encontrada")
endif()
if(WITH_BROWSER)
    # Licença do CEF tirada do resources.pak do framework.
    expect("Marshall A. Greenblatt")
    expect_absent("licença do CEF não encontrada")
endif()
