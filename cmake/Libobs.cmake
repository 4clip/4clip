# Integração com a libobs.
#
# Binários oficiais do OBS Studio + cabeçalhos do código-fonte na mesma versão, em external/:
#   macOS:   tools/fetch-libobs.sh            (OBS.app)
#   Windows: tools/fetch-libobs-windows.ps1   (zip do OBS; a import library obs.lib sai do obs.dll)
#   FOURCLIP_OBS_APP      caminho do OBS.app                 (padrão: external/obs/OBS.app)
#   FOURCLIP_OBS_WINDOWS  pasta do zip do OBS para Windows   (padrão: external/obs-windows)
#   FOURCLIP_OBS_SOURCE   caminho do código obs-studio       (padrão: external/obs-studio-src)
#
# Linux: a libobs e os plugins compilados do código, na mesma versão do macOS, sem a interface do
# OBS, num prefixo (veja tools/fetch-libobs-linux.sh).
#   FOURCLIP_OBS_PREFIX  prefixo da instalação (padrão: external/obs-linux)

set(FOURCLIP_OBS_APP "${PROJECT_SOURCE_DIR}/external/obs/OBS.app" CACHE PATH "OBS.app com libobs.framework e plugins")
set(FOURCLIP_OBS_WINDOWS "${PROJECT_SOURCE_DIR}/external/obs-windows" CACHE PATH "Zip do OBS Studio para Windows x64, extraído")
set(FOURCLIP_OBS_SOURCE "${PROJECT_SOURCE_DIR}/external/obs-studio-src" CACHE PATH "Código-fonte do obs-studio (cabeçalhos)")
set(FOURCLIP_OBS_PREFIX "${PROJECT_SOURCE_DIR}/external/obs-linux" CACHE PATH "Prefixo da libobs compilada no Linux")

if(UNIX AND NOT APPLE)
    # Fonte de navegador no Linux ainda não: o obs-browser pede o CEF do OBS compilado junto.
    set(FOURCLIP_WITH_BROWSER OFF)
endif()

# Plugins copiados para todo pacote com libobs (fourclip_bundle_libobs), por sistema. Lista
# explícita: plugins do OBS com interface Qt própria (frontend-tools, painéis decklink) ficam de
# fora. Os nomes dos tipos de fonte e de encoder de cada sistema ficam em src/obs/ObsPlatformNames.h.
# Plugin da lista ausente do pacote é pulado ao carregar (ObsRuntime::loadPlugins).
set(FOURCLIP_OBS_COMMON_PLUGINS
    image-source
    obs-ffmpeg
    obs-filters
    obs-outputs
    obs-transitions
    obs-x264
    rtmp-services
    text-freetype2
)
set(FOURCLIP_OBS_PLUGINS ${FOURCLIP_OBS_COMMON_PLUGINS})
if(WIN32)
    # obs-nvenc, obs-qsv11 e o AMF (dentro do obs-ffmpeg) só registram encoders quando a placa
    # existe (cada um roda o seu obs-*-test.exe).
    list(APPEND FOURCLIP_OBS_PLUGINS obs-nvenc obs-qsv11 win-capture win-dshow win-wasapi)
elseif(APPLE)
    list(APPEND FOURCLIP_OBS_PLUGINS coreaudio-encoder mac-avcapture mac-capture mac-videotoolbox)
else()
    # Câmera (linux-v4l2), tela e áudio (linux-capture, linux-pulseaudio) e H.264 de hardware
    # (obs-nvenc; VA-API vem no obs-ffmpeg).
    list(APPEND FOURCLIP_OBS_PLUGINS linux-capture linux-pulseaudio linux-v4l2 obs-nvenc)
endif()

# Fonte de navegador (FOURCLIP_WITH_BROWSER): fora da lista acima, porque depende do CEF e do
# obs-frontend-api.dylib, que só fourclip_bundle_obs_browser copia (num pacote sem eles o plugin
# não carregaria e deixaria um aviso a cada abertura). Ele liga com @rpath/QtCore|QtGui|
# QtWidgets 6.x (feito no Qt 6.11.1, compatível para frente) e usa o Qt do 4clip: um Qt só fica
# no processo (conferido com DYLD_PRINT_LIBRARIES no 4clip.app e no tst_obsbrowser: nenhum Qt do
# OBS.app carregado). O ObsRuntime carrega FOURCLIP_OBS_PLUGINS mais este, e pula plugin ausente do
# pacote (os testes obs sem navegador).
set(FOURCLIP_OBS_BROWSER_PLUGIN obs-browser)

# Programas auxiliares que a libobs procura ao lado do executável (Contents/MacOS; no Windows e
# no Linux, a pasta do executável). obs-ffmpeg-mux: processo separado que grava o arquivo
# (ffmpeg_muxer). Sem ele, gravar falha com "Não foi possível iniciar o processo auxiliar de
# gravação". Os obs-*-test dizem se a placa tem NVENC, Quick Sync ou AMF.
if(WIN32)
    set(FOURCLIP_OBS_HELPERS obs-ffmpeg-mux obs-amf-test obs-nvenc-test obs-qsv-test)
elseif(APPLE)
    set(FOURCLIP_OBS_HELPERS obs-ffmpeg-mux)
else()
    set(FOURCLIP_OBS_HELPERS obs-ffmpeg-mux obs-nvenc-test)
endif()

# Windows: DLLs de bin/64bit do zip do OBS que NÃO vão para o pacote (o resto vai: obs.dll, o
# módulo gráfico, FFmpeg, x264, SRT, RIST, curl...). O Qt do OBS fica de fora: o 4clip leva o dele
# e nenhum plugin da lista acima usa Qt.
set(FOURCLIP_OBS_WINDOWS_EXCLUDED_DLLS
    "Qt6*.dll" obs-frontend-api.dll obs-scripting.dll lua51.dll datachannel.dll)

# Bibliotecas de que libobs e os plugins acima dependem (ficam em Contents/Frameworks).
set(FOURCLIP_OBS_DYLIBS
    libobs-opengl.dylib
    libavcodec.dylib libavdevice.dylib libavfilter.dylib libavformat.dylib libavutil.dylib
    libswresample.dylib libswscale.dylib
    libfreetype.dylib
    libmbedcrypto.dylib libmbedtls.dylib libmbedx509.dylib
    librist.dylib libsrt.dylib
    libx264.dylib
)

function(fourclip_find_libobs)
    if(WIN32)
        fourclip_find_libobs_windows()
        return()
    elseif(NOT APPLE)
        fourclip_find_libobs_linux()
        return()
    endif()

    set(framework "${FOURCLIP_OBS_APP}/Contents/Frameworks/libobs.framework")
    set(headers "${FOURCLIP_OBS_SOURCE}/libobs")
    if(NOT EXISTS "${framework}/Versions/A/libobs" OR NOT EXISTS "${headers}/obs.h")
        message(FATAL_ERROR
            "libobs não encontrada.\n"
            "  esperado: ${framework}\n"
            "            ${headers}/obs.h\n"
            "Rode tools/fetch-libobs.sh ou ajuste FOURCLIP_OBS_APP / FOURCLIP_OBS_SOURCE.")
    endif()

    # No ARM a libobs traduz instruções SSE com o SIMDe (só cabeçalhos; brew install simde).
    find_path(FOURCLIP_SIMDE_INCLUDE_DIR simde/x86/sse2.h HINTS /opt/homebrew/include /usr/local/include)
    if(NOT FOURCLIP_SIMDE_INCLUDE_DIR)
        message(FATAL_ERROR "SIMDe não encontrado. Instale com: brew install simde")
    endif()

    # obsconfig.h é gerado no build do OBS; geramos o nosso com os mesmos padrões.
    set(OBS_RELEASE_CANDIDATE 0)
    set(OBS_BETA 0)
    set(generated "${CMAKE_BINARY_DIR}/generated/libobs")
    configure_file("${headers}/obsconfig.h.in" "${generated}/obsconfig.h")

    add_library(OBS::libobs SHARED IMPORTED GLOBAL)
    set_target_properties(OBS::libobs PROPERTIES
        IMPORTED_LOCATION "${framework}/Versions/A/libobs"
        INTERFACE_INCLUDE_DIRECTORIES "${headers};${generated};${FOURCLIP_SIMDE_INCLUDE_DIR}"
    )
    # Cabeçalhos de terceiros não entram nos nossos avisos.
    set_property(TARGET OBS::libobs PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${headers};${generated};${FOURCLIP_SIMDE_INCLUDE_DIR}")
endfunction()

# Linux: libobs.so e os cabeçalhos instalados por tools/fetch-libobs-linux.sh (o obsconfig.h vem
# pronto do build dela). FOURCLIP_OBS_DEV_ROOT diz ao ObsRuntime onde achar plugins e dados quando o
# executável não está num pacote (build de desenvolvimento e testes).
function(fourclip_find_libobs_linux)
    set(headers "${FOURCLIP_OBS_PREFIX}/include/obs")
    find_library(FOURCLIP_LIBOBS_LIBRARY NAMES obs PATHS "${FOURCLIP_OBS_PREFIX}/lib" NO_DEFAULT_PATH)
    if(NOT FOURCLIP_LIBOBS_LIBRARY OR NOT EXISTS "${headers}/obs.h" OR NOT EXISTS "${headers}/obsconfig.h")
        message(FATAL_ERROR
            "libobs não encontrada em ${FOURCLIP_OBS_PREFIX}.\n"
            "Rode tools/fetch-libobs-linux.sh ou ajuste FOURCLIP_OBS_PREFIX.")
    endif()
    # Em ARM (build de conferência no Docker) os cabeçalhos traduzem SSE com o SIMDe (libsimde-dev).
    find_path(FOURCLIP_SIMDE_INCLUDE_DIR simde/x86/sse2.h)
    set(includes "${headers}")
    if(FOURCLIP_SIMDE_INCLUDE_DIR)
        list(APPEND includes "${FOURCLIP_SIMDE_INCLUDE_DIR}")
    endif()
    add_library(OBS::libobs SHARED IMPORTED GLOBAL)
    set_target_properties(OBS::libobs PROPERTIES
        IMPORTED_LOCATION "${FOURCLIP_LIBOBS_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${includes}"
        INTERFACE_COMPILE_DEFINITIONS "FOURCLIP_OBS_DEV_ROOT=\"${FOURCLIP_OBS_PREFIX}/bin\""
    )
    set_property(TARGET OBS::libobs PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${includes}")
endfunction()

# Windows: obs.dll e a import library gerada por tools/fetch-libobs-windows.ps1.
function(fourclip_find_libobs_windows)
    set(bin "${FOURCLIP_OBS_WINDOWS}/bin/64bit")
    set(implib "${FOURCLIP_OBS_WINDOWS}/lib/obs.lib")
    set(headers "${FOURCLIP_OBS_SOURCE}/libobs")
    if(NOT EXISTS "${bin}/obs.dll" OR NOT EXISTS "${implib}" OR NOT EXISTS "${headers}/obs.h")
        message(FATAL_ERROR
            "libobs não encontrada.\n"
            "  esperado: ${bin}/obs.dll\n"
            "            ${implib}\n"
            "            ${headers}/obs.h\n"
            "Rode tools/fetch-libobs-windows.ps1 ou ajuste FOURCLIP_OBS_WINDOWS / FOURCLIP_OBS_SOURCE.")
    endif()

    set(OBS_RELEASE_CANDIDATE 0)
    set(OBS_BETA 0)
    set(generated "${CMAKE_BINARY_DIR}/generated/libobs")
    configure_file("${headers}/obsconfig.h.in" "${generated}/obsconfig.h")

    add_library(OBS::libobs SHARED IMPORTED GLOBAL)
    set_target_properties(OBS::libobs PROPERTIES
        IMPORTED_LOCATION "${bin}/obs.dll"
        IMPORTED_IMPLIB "${implib}"
        INTERFACE_INCLUDE_DIRECTORIES "${headers};${generated}"
    )
    set_property(TARGET OBS::libobs PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${headers};${generated}")
endfunction()

# Copia libobs, dependências e plugins permitidos para junto do executável: no macOS dentro do
# .app, no mesmo layout do OBS.app (Contents/Frameworks e Contents/PlugIns); no Windows ao lado do
# .exe, no layout do zip do OBS (DLLs na pasta do exe, core/<plugin>/ e data/libobs/). No Linux o
# pacote é o AppImage (tools/package-linux.sh); aqui só os auxiliares vão para o lado do
# executável, que é onde a libobs os procura, e o resto é lido do prefixo (FOURCLIP_OBS_DEV_ROOT).
function(fourclip_bundle_libobs target)
    if(WIN32)
        # Listas com ",": o ";" não atravessa os argumentos do comando, e o "|" o cmd.exe lê como pipe.
        list(JOIN FOURCLIP_OBS_PLUGINS "," plugins)
        list(JOIN FOURCLIP_OBS_HELPERS "," helpers)
        list(JOIN FOURCLIP_OBS_WINDOWS_EXCLUDED_DLLS "," excluded)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} "-DOBS=${FOURCLIP_OBS_WINDOWS}" "-DDEST=$<TARGET_FILE_DIR:${target}>"
                    "-DPLUGINS=${plugins}" "-DHELPERS=${helpers}" "-DEXCLUDED=${excluded}"
                    -P "${PROJECT_SOURCE_DIR}/cmake/bundle-obs-windows.cmake"
            COMMENT "Copiando libobs e plugins para junto de ${target}.exe"
            VERBATIM)
        return()
    elseif(NOT APPLE)
        foreach(helper IN LISTS FOURCLIP_OBS_HELPERS)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${FOURCLIP_OBS_PREFIX}/bin/${helper}"
                        "$<TARGET_FILE_DIR:${target}>/${helper}"
                COMMENT "Copiando ${helper} para o lado de ${target}"
                VERBATIM)
        endforeach()
        return()
    endif()
    set(contents "$<TARGET_BUNDLE_CONTENT_DIR:${target}>")
    set(source_frameworks "${FOURCLIP_OBS_APP}/Contents/Frameworks")
    set(source_plugins "${FOURCLIP_OBS_APP}/Contents/PlugIns")

    set(commands
        COMMAND ${CMAKE_COMMAND} -E make_directory "${contents}/Frameworks" "${contents}/PlugIns"
        COMMAND ditto "${source_frameworks}/libobs.framework" "${contents}/Frameworks/libobs.framework"
    )
    foreach(dylib IN LISTS FOURCLIP_OBS_DYLIBS)
        list(APPEND commands COMMAND ditto "${source_frameworks}/${dylib}" "${contents}/Frameworks/${dylib}")
    endforeach()
    foreach(plugin IN LISTS FOURCLIP_OBS_PLUGINS)
        list(APPEND commands COMMAND ditto "${source_plugins}/${plugin}.plugin" "${contents}/PlugIns/${plugin}.plugin")
    endforeach()
    foreach(helper IN LISTS FOURCLIP_OBS_HELPERS)
        list(APPEND commands COMMAND ditto "${FOURCLIP_OBS_APP}/Contents/MacOS/${helper}" "${contents}/MacOS/${helper}")
    endforeach()

    add_custom_command(TARGET ${target} POST_BUILD ${commands}
        COMMENT "Copiando libobs e plugins para ${target}.app"
        VERBATIM)

    set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH "@executable_path/../Frameworks")
    set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "@executable_path/../Frameworks")
endfunction()

# Fonte de navegador (obs-browser + Chromium Embedded Framework, ~260 MB depois de tirar as
# traduções que o 4clip não usa) no .app. Os auxiliares do CEF ganham o nome do executável
# ("4clip Helper (GPU).app"), que é onde o CEF os procura. Os carimbos que evitam recopiar e
# reassinar o CEF a cada link ficam fora do .app. Com FOURCLIP_WITH_BROWSER=OFF, tira do .app o que
# um build anterior com ON deixou: o input Navegador vira placeholder e os plugins voltam aos
# quadros desenhados.
function(fourclip_bundle_obs_browser target)
    if(NOT APPLE)
        # Windows e Linux: a fonte de navegador (CEF) ainda não vai no pacote.
        return()
    endif()
    set(contents "$<TARGET_BUNDLE_CONTENT_DIR:${target}>")
    set(stamps "${CMAKE_CURRENT_BINARY_DIR}/obs-browser-stamps/${target}")
    if(NOT FOURCLIP_WITH_BROWSER)
        fourclip_remove_obs_browser(${target} "${contents}" "${stamps}")
        return()
    endif()
    get_target_property(identifier ${target} MACOSX_BUNDLE_GUI_IDENTIFIER)
    if(NOT identifier)
        set(identifier "io.fourclip.${target}")
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND sh "${PROJECT_SOURCE_DIR}/cmake/bundle-obs-browser.sh" "${FOURCLIP_OBS_APP}" "${contents}"
                "$<TARGET_FILE_NAME:${target}>" "${identifier}" "${stamps}"
        COMMENT "Copiando a fonte de navegador (CEF) para ${target}.app"
        VERBATIM)
endfunction()

function(fourclip_remove_obs_browser target contents stamps)
    set(frameworks "${contents}/Frameworks")
    set(exe "$<TARGET_FILE_NAME:${target}>")
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -rf
                "${contents}/PlugIns/${FOURCLIP_OBS_BROWSER_PLUGIN}.plugin"
                "${frameworks}/Chromium Embedded Framework.framework"
                "${frameworks}/obs-frontend-api.dylib" "${frameworks}/libobs-frontend-api.1.dylib"
                "${frameworks}/${exe} Helper.app" "${frameworks}/${exe} Helper (GPU).app"
                "${frameworks}/${exe} Helper (Plugin).app" "${frameworks}/${exe} Helper (Renderer).app"
                "${stamps}"
        COMMENT "Tirando a fonte de navegador de ${target}.app (FOURCLIP_WITH_BROWSER=OFF)"
        VERBATIM)
endfunction()
