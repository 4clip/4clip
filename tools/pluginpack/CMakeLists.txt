# take-plugin-pack: monta um .takeplugin a partir da pasta do plugin, com assinatura opcional.
#   take-plugin-pack <pasta> <saida.takeplugin> [--sign <chave-privada> --key-id <id>]
#   take-plugin-pack --genkey <prefixo>
add_executable(take-plugin-pack
    main.cpp
    PluginPackCommand.cpp PluginPackCommand.h
)
target_link_libraries(take-plugin-pack PRIVATE take_plugin_packages Qt6::Core)
set_target_properties(take-plugin-pack PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
take_set_compiler_options(take-plugin-pack)
