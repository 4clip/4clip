# Copia a libobs do zip do OBS Studio para Windows para junto de um executável do 4clip
# (fourclip_bundle_libobs no Windows). Layout, relativo à pasta do .exe:
#   *.dll, obs-*.exe      obs.dll, módulo gráfico (libobs-d3d11), FFmpeg... e os auxiliares
#   data/libobs/          efeitos da libobs (ObsPlatformWindows.cpp passa a pasta à libobs)
#   core/<plugin>/        <plugin>.dll e data/ de cada plugin permitido
# Uso: cmake -DOBS=<pasta do zip> -DDEST=<pasta do exe> -DPLUGINS=a,b -DHELPERS=a,b
#            -DEXCLUDED=Qt6*.dll,x.dll -P bundle-obs-windows.cmake
# file(COPY) não recopia arquivo que não mudou: o link seguinte fica rápido.
foreach(var OBS DEST PLUGINS HELPERS)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "bundle-obs-windows.cmake: falta -D${var}")
    endif()
endforeach()
string(REPLACE "," ";" PLUGINS "${PLUGINS}")
string(REPLACE "," ";" HELPERS "${HELPERS}")
string(REPLACE "," ";" EXCLUDED "${EXCLUDED}")

set(bin "${OBS}/bin/64bit")
file(GLOB dlls "${bin}/*.dll")
foreach(pattern IN LISTS EXCLUDED)
    file(GLOB excluded_files "${bin}/${pattern}")
    if(excluded_files)
        list(REMOVE_ITEM dlls ${excluded_files})
    endif()
endforeach()
file(COPY ${dlls} DESTINATION "${DEST}")

foreach(helper IN LISTS HELPERS)
    if(NOT EXISTS "${bin}/${helper}.exe")
        message(FATAL_ERROR "Auxiliar da libobs ausente: ${bin}/${helper}.exe")
    endif()
    file(COPY "${bin}/${helper}.exe" DESTINATION "${DEST}")
endforeach()

file(COPY "${OBS}/data/libobs" DESTINATION "${DEST}/data")

foreach(plugin IN LISTS PLUGINS)
    if(NOT EXISTS "${OBS}/core/${plugin}/${plugin}.dll")
        message(FATAL_ERROR "Plugin da libobs ausente: ${OBS}/core/${plugin}/${plugin}.dll")
    endif()
    # Sem os .pdb (símbolos de depuração do OBS, centenas de MB).
    file(COPY "${OBS}/core/${plugin}" DESTINATION "${DEST}/core" PATTERN "*.pdb" EXCLUDE)
endforeach()
