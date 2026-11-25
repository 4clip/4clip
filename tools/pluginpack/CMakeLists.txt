# fourclip-plugin-pack: monta um .4clipplugin a partir da pasta do plugin, com assinatura opcional.
#   fourclip-plugin-pack <pasta> <saida.fourclipplugin> [--sign <chave-privada> --key-id <id>]
#   fourclip-plugin-pack --genkey <prefixo>
add_executable(fourclip-plugin-pack
    main.cpp
    PluginPackCommand.cpp PluginPackCommand.h
)
target_link_libraries(fourclip-plugin-pack PRIVATE fourclip_plugin_packages Qt6::Core)
set_target_properties(fourclip-plugin-pack PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(fourclip-plugin-pack)
