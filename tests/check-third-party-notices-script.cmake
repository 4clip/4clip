# Roda cmake/make-third-party-notices.sh fora do build, nos casos que o build da máquina não
# cobre, e confere o resultado com check-third-party-notices.cmake.
#   cmake -DSCRIPT=<sh> -DLICENSES=<resources/licenses> -DQT_SBOM=<share/qt/sbom> -DWORK=<pasta>
#         -DCHECK=<check-third-party-notices.cmake> -P check-third-party-notices-script.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/sbom" "${WORK}/OBS.app/Contents/Frameworks")

# Só o SBOM do qtbase: os outros repositórios da lista ficam sem SBOM.
file(GLOB qtbase_sbom "${QT_SBOM}/qtbase-*.spdx")
# O Qt do instalador oficial traz também o SBOM do código-fonte, sem os módulos: fica de fora.
list(FILTER qtbase_sbom EXCLUDE REGEX "\\.source\\.spdx$")
if(NOT qtbase_sbom)
    message(FATAL_ERROR "SBOM do qtbase não encontrado em \"${QT_SBOM}\"")
endif()
# No Homebrew o SBOM é um link relativo para o Cellar: copia o arquivo de verdade.
list(GET qtbase_sbom 0 qtbase_sbom)
get_filename_component(qtbase_name "${qtbase_sbom}" NAME)
file(REAL_PATH "${qtbase_sbom}" qtbase_real)
file(COPY_FILE "${qtbase_real}" "${WORK}/sbom/${qtbase_name}")

function(run_script out with_libobs with_browser)
    execute_process(
        COMMAND sh "${SCRIPT}" "${out}" "${LICENSES}" 0.0.0 ${with_libobs} ${with_browser}
                "${WORK}/OBS.app" "${WORK}/sbom" "qtbase:Core" "qtsvg:Svg"
        RESULT_VARIABLE result ERROR_VARIABLE errors)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "O script falhou (${result}) com libobs=${with_libobs}: ${errors}")
    endif()
endfunction()

function(expect file pattern)
    file(READ "${file}" text)
    string(FIND "${text}" "${pattern}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Falta \"${pattern}\" em ${file}")
    endif()
endfunction()

function(check file with_libobs)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -DNOTICES=${file} -DWITH_LIBOBS=${with_libobs} -DWITH_BROWSER=OFF
                -DALLOW_MISSING_QT_SBOM=ON -DALLOW_MISSING_FFMPEG_CONFIG=ON -P "${CHECK}"
        RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "${file} não passou em check-third-party-notices.cmake")
    endif()
endfunction()

# Qt sem o SBOM do último repositório da lista: a seção sai com o marcador, sem derrubar o build.
run_script("${WORK}/sem-libobs.txt" OFF OFF)
check("${WORK}/sem-libobs.txt" OFF)
expect("${WORK}/sem-libobs.txt" "Unicode, Inc.")
expect("${WORK}/sem-libobs.txt" "- Qt Core: LicenseRef-Qt-Commercial OR LGPL-3.0-only")
expect("${WORK}/sem-libobs.txt" "[PENDENTE: SBOM do qtsvg não encontrado no build]")
expect("${WORK}/sem-libobs.txt" "- Qt Svg: [PENDENTE: SBOM do qtsvg não encontrado no build]")

# libobs sem navegador e um OBS.app sem libavcodec: a licença do FFmpeg fica pendente, nunca LGPL.
run_script("${WORK}/libobs-sem-navegador.txt" ON OFF)
check("${WORK}/libobs-sem-navegador.txt" ON)
expect("${WORK}/libobs-sem-navegador.txt"
       "[PENDENTE: configuração do FFmpeg não encontrada no libavcodec do OBS.app]")
