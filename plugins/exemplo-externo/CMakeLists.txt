# Plugin de exemplo em processo separado (airo-plugin-exemplo, id io.airo.exemplo).
# Só usa o SDK (airo_plugin_sdk, que traz o QtNetwork do servidor local) e o QtGui para desenhar
# o quadro. Ver plugin.json. O QML do pacote (qml/) não é compilado: vai como arquivo no pacote.
set(airo_exemplo_qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorAba.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorConfig.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorPainel.qml
)
qt_add_executable(airo-plugin-exemplo
    CounterController.cpp
    CounterController.h
    CounterFrame.cpp
    CounterFrame.h
    CounterPage.cpp
    CounterPage.h
    ExemploIds.h
    ExemploPlugin.cpp
    ExemploPlugin.h
    main.cpp
)
target_link_libraries(airo-plugin-exemplo PRIVATE airo_plugin_sdk Qt6::Gui)
set_target_properties(airo-plugin-exemplo PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
airo_set_compiler_options(airo-plugin-exemplo)
# A pasta qml/ ao lado do executável: os testes rodam o exemplo do build com essa pasta como a
# "pasta do pacote" (ExternalPluginSpec::workingDirectory).
add_custom_command(TARGET airo-plugin-exemplo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml $<TARGET_FILE_DIR:airo-plugin-exemplo>/qml
    VERBATIM)

# Plataforma no formato do plugin.json (PluginPlatform::current no Airo).
if(APPLE)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
        set(airo_exemplo_platform macos-arm64)
    else()
        set(airo_exemplo_platform macos-x64)
    endif()
elseif(WIN32)
    set(airo_exemplo_platform windows-x64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(airo_exemplo_platform linux-arm64)
else()
    set(airo_exemplo_platform linux-x64)
endif()

# exemplo-externo.airoplugin sem assinatura (instale com a opção de desenvolvedor). Só existe
# quando a ferramenta de empacotar (tools/pluginpack) faz parte do build. O pacote leva só o
# executável desta plataforma, então o plugin.json dele lista só ela.
if(TARGET airo-plugin-pack)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS plugin.json)
    file(READ ${CMAKE_CURRENT_SOURCE_DIR}/plugin.json airo_exemplo_json)
    string(JSON airo_exemplo_exe GET "${airo_exemplo_json}" platforms ${airo_exemplo_platform})
    string(JSON airo_exemplo_json SET "${airo_exemplo_json}" platforms "{}")
    string(JSON airo_exemplo_json SET "${airo_exemplo_json}" platforms ${airo_exemplo_platform} "\"${airo_exemplo_exe}\"")
    set(airo_exemplo_manifest ${CMAKE_CURRENT_BINARY_DIR}/plugin.json)
    file(WRITE ${airo_exemplo_manifest} "${airo_exemplo_json}\n")

    set(airo_exemplo_stage ${CMAKE_CURRENT_BINARY_DIR}/pacote)
    set(airo_exemplo_package ${CMAKE_CURRENT_BINARY_DIR}/exemplo-externo.airoplugin)
    add_custom_command(
        OUTPUT ${airo_exemplo_package}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${airo_exemplo_stage}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${airo_exemplo_stage}/bin/${airo_exemplo_platform}
        COMMAND ${CMAKE_COMMAND} -E copy ${airo_exemplo_manifest} ${airo_exemplo_stage}/plugin.json
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:airo-plugin-exemplo> ${airo_exemplo_stage}/${airo_exemplo_exe}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml ${airo_exemplo_stage}/qml
        COMMAND airo-plugin-pack ${airo_exemplo_stage} ${airo_exemplo_package}
        DEPENDS airo-plugin-exemplo airo-plugin-pack ${airo_exemplo_manifest} ${airo_exemplo_qml}
        COMMENT "Montando exemplo-externo.airoplugin"
        VERBATIM)
    add_custom_target(exemplo-externo-pacote ALL DEPENDS ${airo_exemplo_package})
endif()
