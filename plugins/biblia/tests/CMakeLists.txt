find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

# Testes do app/ da Bíblia (o TakePlugin e os objetos do QML), com o FakeHost comum
# (takeplugin_testsupport), o pacote sintético bible-mini.json e HubFixture.h. Sem rede.
biblia_add_test(tst_bb_hub biblia_plugin takeplugin_testsupport)
biblia_add_test(tst_bb_commands biblia_plugin takeplugin_testsupport)
biblia_add_test(tst_bb_events biblia_plugin takeplugin_testsupport)
# Prévia do "Adicionar input": o quadro do rascunho, sem mexer na leitura.
biblia_add_test(tst_bb_draft biblia_plugin takeplugin_testsupport)
# Transparência de cada modelo no SlideRenderer e a mensagem do panel.html.
biblia_add_test(tst_bb_look biblia_plugin)
# panel.html por fonte web local: a página pedida uma vez e o PNG junto.
biblia_add_test(tst_bb_output biblia_plugin takeplugin_testsupport)
biblia_add_test(tst_bb_models biblia_plugin takeplugin_testsupport)
# Contrato com o QML (qml/): arquivos registrados no módulo, settings.state do formulário e a
# sequência que abre um resultado da busca.
biblia_add_test(tst_bb_interface biblia_plugin takeplugin_testsupport)
# Janela e aba Bíblia: versículo escolhido, motivo da recusa, versículos da leitura, índice velho
# da fila e remover a versão no ar.
biblia_add_test(tst_bb_window biblia_plugin takeplugin_testsupport)
