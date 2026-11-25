find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

# Testes do app/ da Bíblia (o FourclipPlugin e os objetos do QML), com o FakeHost comum
# (fourclipplugin_testsupport), o pacote sintético bible-mini.json e HubFixture.h. Sem rede.
biblia_add_test(tst_bb_hub biblia_plugin fourclipplugin_testsupport)
biblia_add_test(tst_bb_commands biblia_plugin fourclipplugin_testsupport)
biblia_add_test(tst_bb_events biblia_plugin fourclipplugin_testsupport)
# Prévia do "Adicionar input": o quadro do rascunho, sem mexer na leitura.
biblia_add_test(tst_bb_draft biblia_plugin fourclipplugin_testsupport)
# Transparência de cada modelo no SlideRenderer e a mensagem do panel.html.
biblia_add_test(tst_bb_look biblia_plugin)
# panel.html por fonte web local: a página pedida uma vez e o PNG junto.
biblia_add_test(tst_bb_output biblia_plugin fourclipplugin_testsupport)
biblia_add_test(tst_bb_models biblia_plugin fourclipplugin_testsupport)
# Contrato com o QML (qml/): arquivos registrados no módulo, settings.state do formulário e a
# sequência que abre um resultado da busca.
biblia_add_test(tst_bb_interface biblia_plugin fourclipplugin_testsupport)
# Janela e aba Bíblia: versículo escolhido, motivo da recusa, versículos da leitura, índice velho
# da fila e remover a versão no ar.
biblia_add_test(tst_bb_window biblia_plugin fourclipplugin_testsupport)
# O modelo "Culto" do core cita o plugin e o tipo da Bíblia em texto: confere as cópias (só o
# teste liga o core; o código do core continua sem depender do plugin).
biblia_add_test(tst_bb_template biblia_plugin fourclipui)
