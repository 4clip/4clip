# Testes da área store dos plugins instaláveis: cliente da loja (src/plugins/store) contra um
# servidor falso em 127.0.0.1. Nunca acessa a rede de fora.
find_package(Qt6 REQUIRED COMPONENTS Test HttpServer)

function(fourclip_add_store_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE fourclip_plugin_store Qt6::Test ${ARGN})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

fourclip_add_store_test(tst_store_parsing)
fourclip_add_store_test(tst_store_client Qt6::HttpServer)
