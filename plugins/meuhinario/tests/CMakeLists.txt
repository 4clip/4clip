find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_mh_hub tst_mh_hub.cpp)
target_link_libraries(tst_mh_hub PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
set_target_properties(tst_mh_hub PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_hub)
add_test(NAME tst_mh_hub COMMAND tst_mh_hub)
set_tests_properties(tst_mh_hub PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_mh_commands tst_mh_commands.cpp)
target_link_libraries(tst_mh_commands PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
set_target_properties(tst_mh_commands PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_commands)
add_test(NAME tst_mh_commands COMMAND tst_mh_commands)
set_tests_properties(tst_mh_commands PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Hinos da fila como itens da Programação do 4clip (consulta e ação Cue).
qt_add_executable(tst_mh_rundowncues tst_mh_rundowncues.cpp)
target_link_libraries(tst_mh_rundowncues PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
set_target_properties(tst_mh_rundowncues PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_rundowncues)
add_test(NAME tst_mh_rundowncues COMMAND tst_mh_rundowncues)
set_tests_properties(tst_mh_rundowncues PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Prévia do "Adicionar input": o quadro do rascunho, sem mexer nas apresentações.
qt_add_executable(tst_mh_draft tst_mh_draft.cpp)
target_link_libraries(tst_mh_draft PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
target_include_directories(tst_mh_draft PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../library/tests) # ApiSamples
set_target_properties(tst_mh_draft PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_draft)
add_test(NAME tst_mh_draft COMMAND tst_mh_draft)
set_tests_properties(tst_mh_draft PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_mh_titlesearch tst_mh_titlesearch.cpp)
target_link_libraries(tst_mh_titlesearch PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
set_target_properties(tst_mh_titlesearch PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_titlesearch)
add_test(NAME tst_mh_titlesearch COMMAND tst_mh_titlesearch)
set_tests_properties(tst_mh_titlesearch PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# panel.html por fonte web local: servidor em 127.0.0.1 e o estado pelo WebSocket.
qt_add_executable(tst_mh_panel tst_mh_panel.cpp)
target_link_libraries(tst_mh_panel PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test Qt6::Network Qt6::WebSockets)
set_target_properties(tst_mh_panel PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_panel)
add_test(NAME tst_mh_panel COMMAND tst_mh_panel)
set_tests_properties(tst_mh_panel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Saída da conta: revoga o token, cancela a sincronização em voo e avisa sem resposta.
qt_add_executable(tst_mh_account tst_mh_account.cpp)
target_link_libraries(tst_mh_account PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
target_include_directories(tst_mh_account PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../library/tests) # ApiSamples
set_target_properties(tst_mh_account PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_account)
add_test(NAME tst_mh_account COMMAND tst_mh_account)
set_tests_properties(tst_mh_account PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Janela Hinário lembra posição e tamanho, só quando o lugar salvo ainda cabe numa tela.
qt_add_executable(tst_mh_windowplacement tst_mh_windowplacement.cpp)
target_link_libraries(tst_mh_windowplacement PRIVATE meuhinario_plugin fourclipplugin_testsupport Qt6::Test)
set_target_properties(tst_mh_windowplacement PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_windowplacement)
add_test(NAME tst_mh_windowplacement COMMAND tst_mh_windowplacement)
set_tests_properties(tst_mh_windowplacement PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# O modelo "Culto" do core cita o plugin e o tipo do Hinário em texto: confere as cópias (só o
# teste liga o core; o código do core continua sem depender do plugin).
qt_add_executable(tst_mh_template tst_mh_template.cpp)
target_link_libraries(tst_mh_template PRIVATE meuhinario_plugin fourclipui Qt6::Test)
set_target_properties(tst_mh_template PROPERTIES AUTOMOC ON MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(tst_mh_template)
add_test(NAME tst_mh_template COMMAND tst_mh_template)
set_tests_properties(tst_mh_template PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
