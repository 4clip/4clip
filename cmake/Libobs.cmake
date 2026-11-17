# Integração com a libobs.
#
# Desenvolvimento (hoje): binários do OBS.app oficial + cabeçalhos do código-fonte na
# mesma versão, os dois em external/ (veja tools/fetch-libobs.sh).
#   TAKE_OBS_APP     caminho do OBS.app            (padrão: external/obs/OBS.app)
#   TAKE_OBS_SOURCE  caminho do código obs-studio  (padrão: external/obs-studio-src)
#
# Distribuição (etapa futura): compilar a libobs nós mesmos e apontar estas variáveis
# para o resultado; o resto do build não muda.

set(TAKE_OBS_APP "${PROJECT_SOURCE_DIR}/external/obs/OBS.app" CACHE PATH "OBS.app com libobs.framework e plugins")
set(TAKE_OBS_SOURCE "${PROJECT_SOURCE_DIR}/external/obs-studio-src" CACHE PATH "Código-fonte do obs-studio (cabeçalhos)")

# Plugins carregados pelo Take. Lista explícita: plugins do OBS com interface Qt
# (frontend-tools, obs-browser, painéis decklink) trariam outro Qt para dentro do app.
set(TAKE_OBS_PLUGINS
    coreaudio-encoder
    image-source
    mac-avcapture
    mac-capture
    mac-videotoolbox
    obs-ffmpeg
    obs-filters
    obs-outputs
    obs-transitions
    obs-x264
    rtmp-services
    text-freetype2
)

# Programas auxiliares que a libobs procura ao lado do executável (Contents/MacOS).
# obs-ffmpeg-mux: processo separado que grava o arquivo (ffmpeg_muxer). Sem ele, gravar falha
# com "Não foi possível iniciar o processo auxiliar de gravação".
set(TAKE_OBS_HELPERS
    obs-ffmpeg-mux
)

# Bibliotecas de que libobs e os plugins acima dependem (ficam em Contents/Frameworks).
set(TAKE_OBS_DYLIBS
    libobs-opengl.dylib
    libavcodec.dylib libavdevice.dylib libavfilter.dylib libavformat.dylib libavutil.dylib
    libswresample.dylib libswscale.dylib
    libfreetype.dylib
    libmbedcrypto.dylib libmbedtls.dylib libmbedx509.dylib
    librist.dylib libsrt.dylib
    libx264.dylib
)

function(take_find_libobs)
    if(NOT APPLE)
        message(FATAL_ERROR "TAKE_WITH_LIBOBS: por enquanto só macOS. Windows entra quando compilarmos a libobs.")
    endif()

    set(framework "${TAKE_OBS_APP}/Contents/Frameworks/libobs.framework")
    set(headers "${TAKE_OBS_SOURCE}/libobs")
    if(NOT EXISTS "${framework}/Versions/A/libobs" OR NOT EXISTS "${headers}/obs.h")
        message(FATAL_ERROR
            "libobs não encontrada.\n"
            "  esperado: ${framework}\n"
            "            ${headers}/obs.h\n"
            "Rode tools/fetch-libobs.sh ou ajuste TAKE_OBS_APP / TAKE_OBS_SOURCE.")
    endif()

    # No ARM a libobs traduz instruções SSE com o SIMDe (só cabeçalhos; brew install simde).
    find_path(TAKE_SIMDE_INCLUDE_DIR simde/x86/sse2.h HINTS /opt/homebrew/include /usr/local/include)
    if(NOT TAKE_SIMDE_INCLUDE_DIR)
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
        INTERFACE_INCLUDE_DIRECTORIES "${headers};${generated};${TAKE_SIMDE_INCLUDE_DIR}"
    )
    # Cabeçalhos de terceiros não entram nos nossos avisos.
    set_property(TARGET OBS::libobs PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${headers};${generated};${TAKE_SIMDE_INCLUDE_DIR}")
endfunction()

# Copia libobs, dependências e plugins permitidos para dentro do .app, no mesmo
# layout do OBS.app: Contents/Frameworks e Contents/PlugIns.
function(take_bundle_libobs target)
    set(contents "$<TARGET_BUNDLE_CONTENT_DIR:${target}>")
    set(source_frameworks "${TAKE_OBS_APP}/Contents/Frameworks")
    set(source_plugins "${TAKE_OBS_APP}/Contents/PlugIns")

    set(commands
        COMMAND ${CMAKE_COMMAND} -E make_directory "${contents}/Frameworks" "${contents}/PlugIns"
        COMMAND ditto "${source_frameworks}/libobs.framework" "${contents}/Frameworks/libobs.framework"
    )
    foreach(dylib IN LISTS TAKE_OBS_DYLIBS)
        list(APPEND commands COMMAND ditto "${source_frameworks}/${dylib}" "${contents}/Frameworks/${dylib}")
    endforeach()
    foreach(plugin IN LISTS TAKE_OBS_PLUGINS)
        list(APPEND commands COMMAND ditto "${source_plugins}/${plugin}.plugin" "${contents}/PlugIns/${plugin}.plugin")
    endforeach()
    foreach(helper IN LISTS TAKE_OBS_HELPERS)
        list(APPEND commands COMMAND ditto "${TAKE_OBS_APP}/Contents/MacOS/${helper}" "${contents}/MacOS/${helper}")
    endforeach()

    add_custom_command(TARGET ${target} POST_BUILD ${commands}
        COMMENT "Copiando libobs e plugins para ${target}.app"
        VERBATIM)

    set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH "@executable_path/../Frameworks")
    set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "@executable_path/../Frameworks")
endfunction()
