find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_mh_hub tst_mh_hub.cpp FakeHost.h)
target_link_libraries(tst_mh_hub PRIVATE meuhinario_plugin Qt6::Test)
set_target_properties(tst_mh_hub PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
take_set_compiler_options(tst_mh_hub)
add_test(NAME tst_mh_hub COMMAND tst_mh_hub)
set_tests_properties(tst_mh_hub PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
