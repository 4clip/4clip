# Testes da área packages dos plugins instaláveis: pacotes .airoplugin (zip, manifesto, hash,
# assinatura ed25519, instalação) e a ferramenta airo-plugin-pack. Linkam só na biblioteca
# airo_plugin_packages (não no airoui).
function(airo_add_packages_test name)
    add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cpp ${CMAKE_CURRENT_SOURCE_DIR}/PkgTestSupport.h)
    target_link_libraries(${name} PRIVATE airo_plugin_packages Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    airo_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

airo_add_packages_test(tst_pkg_zip)
airo_add_packages_test(tst_pkg_manifest)
airo_add_packages_test(tst_pkg_signature)
airo_add_packages_test(tst_pkg_installer)
airo_add_packages_test(tst_pkg_installed)
airo_add_packages_test(tst_pkg_tool)
target_compile_definitions(tst_pkg_tool PRIVATE AIRO_PLUGIN_PACK_EXE="$<TARGET_FILE:airo-plugin-pack>")
add_dependencies(tst_pkg_tool airo-plugin-pack)
