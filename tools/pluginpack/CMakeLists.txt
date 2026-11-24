# airo-plugin-pack: monta um .airoplugin a partir da pasta do plugin, com assinatura opcional.
#   airo-plugin-pack <pasta> <saida.airoplugin> [--sign <chave-privada> --key-id <id>]
#   airo-plugin-pack --genkey <prefixo>
add_executable(airo-plugin-pack
    main.cpp
    PluginPackCommand.cpp PluginPackCommand.h
)
target_link_libraries(airo-plugin-pack PRIVATE airo_plugin_packages Qt6::Core)
set_target_properties(airo-plugin-pack PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
airo_set_compiler_options(airo-plugin-pack)
