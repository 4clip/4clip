find_package(Qt6 REQUIRED COMPONENTS Test)

# Cada teste é um executável QtTest que linka direto na biblioteca takeui.
function(take_add_test name)
    qt_add_executable(${name} ${name}.cpp FakeEngine.h)
    target_link_libraries(${name} PRIVATE takeui Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    take_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

take_add_test(tst_switchercontroller)
take_add_test(tst_overlaycontroller)
take_add_test(tst_inputmodels)
take_add_test(tst_outputcontroller)
take_add_test(tst_inputscontroller)
