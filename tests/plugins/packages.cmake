# Testes da área packages dos plugins instaláveis: pacotes .4clipplugin (zip, manifesto, hash,
# assinatura ed25519, instalação) e a ferramenta fourclip-plugin-pack. Linkam só na biblioteca
# fourclip_plugin_packages (não no fourclipui).
function(fourclip_add_packages_test name)
    add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cpp ${CMAKE_CURRENT_SOURCE_DIR}/PkgTestSupport.h)
    target_link_libraries(${name} PRIVATE fourclip_plugin_packages Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

fourclip_add_packages_test(tst_pkg_zip)
fourclip_add_packages_test(tst_pkg_manifest)
fourclip_add_packages_test(tst_pkg_signature)
fourclip_add_packages_test(tst_pkg_installer)
fourclip_add_packages_test(tst_pkg_installed)
fourclip_add_packages_test(tst_pkg_tool)
target_compile_definitions(tst_pkg_tool PRIVATE FOURCLIP_PLUGIN_PACK_EXE="$<TARGET_FILE:fourclip-plugin-pack>")
add_dependencies(tst_pkg_tool fourclip-plugin-pack)
