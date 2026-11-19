# Testes da área packages dos plugins instaláveis: pacotes .takeplugin (zip, manifesto, hash,
# assinatura ed25519, instalação) e a ferramenta take-plugin-pack. Linkam só na biblioteca
# take_plugin_packages (não no takeui).
function(take_add_packages_test name)
    add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cpp ${CMAKE_CURRENT_SOURCE_DIR}/PkgTestSupport.h)
    target_link_libraries(${name} PRIVATE take_plugin_packages Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    take_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

take_add_packages_test(tst_pkg_zip)
take_add_packages_test(tst_pkg_manifest)
take_add_packages_test(tst_pkg_signature)
take_add_packages_test(tst_pkg_installer)
take_add_packages_test(tst_pkg_installed)
take_add_packages_test(tst_pkg_tool)
target_compile_definitions(tst_pkg_tool PRIVATE TAKE_PLUGIN_PACK_EXE="$<TARGET_FILE:take-plugin-pack>")
add_dependencies(tst_pkg_tool take-plugin-pack)
