# Avisos de terceiros do pacote (docs/ARCHITECTURE.md, "Licença"): THIRD-PARTY-NOTICES.txt em
# Contents/Resources do .app, montado no build por make-third-party-notices.sh com os textos
# versionados em resources/licenses e o que é de cada versão (licença do CEF, versões do OBS e
# do CEF, bibliotecas do FFmpeg, terceiros do Qt) lido do OBS.app e dos SBOMs do Qt instalados.
# Nada é baixado. macOS: em Contents/Resources do .app. Windows: ao lado do 4clip.exe (o sh do Git
# para Windows roda o script). Linux entra com o empacotamento dele.
#
# Única fonte do nome do arquivo: o app recebe o mesmo nome pela definição de compilação
# FOURCLIP_THIRD_PARTY_NOTICES_NAME (fourclip_third_party_notices_name_for), e o teste do pacote lê a
# variável abaixo.
set(FOURCLIP_THIRD_PARTY_NOTICES_NAME THIRD-PARTY-NOTICES.txt)

# Passa o nome do arquivo ao código que o procura (src/app/ThirdPartyNotices.cpp).
function(fourclip_third_party_notices_name_for target)
    target_compile_definitions(${target} PRIVATE
        FOURCLIP_THIRD_PARTY_NOTICES_NAME="${FOURCLIP_THIRD_PARTY_NOTICES_NAME}")
endfunction()

# Pasta share/qt/sbom do Qt em uso (Homebrew junta a de todos os módulos em opt/qt). O Qt do
# instalador oficial (e do install-qt-action no CI) deixa os SBOMs em <prefixo>/sbom.
function(fourclip_find_qt_sbom_dir out)
    get_filename_component(qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
    foreach(candidate "${qt_prefix}/share/qt/sbom" "${QT6_INSTALL_PREFIX}/share/qt/sbom"
                      "${qt_prefix}/sbom" "${QT6_INSTALL_PREFIX}/sbom")
        if(EXISTS "${candidate}/qtbase-${Qt6_VERSION}.spdx")
            set(${out} "${candidate}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(STATUS "SBOM do Qt não encontrado: os avisos de terceiros saem sem a lista do Qt")
    set(${out} "" PARENT_SCOPE)
endfunction()

# Monta o arquivo e o põe em Contents/Resources de `target`. Os módulos do Qt vêm de
# FOURCLIP_QT_NOTICE_MODULES ("repo:Módulo…", no CMakeLists.txt ao lado dos find_package do Qt).
# O que foi decidido fica nas propriedades FOURCLIP_NOTICES_WITH_LIBOBS, FOURCLIP_NOTICES_WITH_BROWSER e
# FOURCLIP_NOTICES_QT_SBOM do alvo: o teste do pacote lê de lá em vez de refazer a conta.
function(fourclip_add_third_party_notices target)
    if(NOT APPLE AND NOT WIN32)
        return()
    endif()
    find_program(FOURCLIP_SH sh HINTS "C:/Program Files/Git/bin" "C:/Program Files/Git/usr/bin")
    if(NOT FOURCLIP_SH)
        message(WARNING "sh não encontrado: o pacote sai sem ${FOURCLIP_THIRD_PARTY_NOTICES_NAME}")
        return()
    endif()
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${FOURCLIP_THIRD_PARTY_NOTICES_NAME}")
    set(licenses "${PROJECT_SOURCE_DIR}/resources/licenses")
    set(script "${PROJECT_SOURCE_DIR}/cmake/make-third-party-notices.sh")
    fourclip_find_qt_sbom_dir(qt_sbom)

    set(with_libobs OFF)
    set(with_browser OFF)
    set(obs_app "")
    set(depends "")
    if(FOURCLIP_WITH_LIBOBS AND WIN32)
        # Windows: a pasta do zip do OBS; a fonte de navegador ainda não vai no pacote.
        set(with_libobs ON)
        set(obs_app "${FOURCLIP_OBS_WINDOWS}")
        list(APPEND depends "${obs_app}/fourclip-obs-version.txt")
    elseif(FOURCLIP_WITH_LIBOBS)
        set(with_libobs ON)
        set(obs_app "${FOURCLIP_OBS_APP}")
        list(APPEND depends "${obs_app}/Contents/Info.plist")
        if(FOURCLIP_WITH_BROWSER)
            set(with_browser ON)
            list(APPEND depends "${obs_app}/Contents/Frameworks/Chromium Embedded Framework.framework/Resources/Info.plist")
        endif()
    endif()
    file(GLOB license_files CONFIGURE_DEPENDS "${licenses}/*.txt")
    if(qt_sbom)
        file(GLOB qt_sboms "${qt_sbom}/*.spdx")
        list(APPEND depends ${qt_sboms})
    endif()

    # As opções entram no arquivo de carimbo: mudar FOURCLIP_WITH_BROWSER refaz o arquivo.
    set(options_stamp "${CMAKE_CURRENT_BINARY_DIR}/third-party-notices.options")
    file(CONFIGURE OUTPUT "${options_stamp}" CONTENT "${PROJECT_VERSION} ${with_libobs} ${with_browser} ${obs_app} ${qt_sbom} ${FOURCLIP_QT_NOTICE_MODULES}\n")

    set_target_properties(${target} PROPERTIES FOURCLIP_NOTICES_WITH_LIBOBS ${with_libobs}
        FOURCLIP_NOTICES_WITH_BROWSER ${with_browser} FOURCLIP_NOTICES_QT_SBOM "${qt_sbom}")

    add_custom_command(OUTPUT "${output}"
        COMMAND "${FOURCLIP_SH}" "${script}" "${output}" "${licenses}" "${PROJECT_VERSION}" ${with_libobs} ${with_browser}
                "${obs_app}" "${qt_sbom}" ${FOURCLIP_QT_NOTICE_MODULES}
        DEPENDS "${script}" "${PROJECT_SOURCE_DIR}/cmake/qt-sbom-attributions.awk" "${options_stamp}"
                ${license_files} ${depends}
        COMMENT "Montando os avisos de terceiros (${FOURCLIP_THIRD_PARTY_NOTICES_NAME})"
        VERBATIM)
    target_sources(${target} PRIVATE "${output}")
    set_source_files_properties("${output}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources GENERATED TRUE)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${output}" "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
