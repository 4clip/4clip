find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

# Testes de rede, disco e carga da Bíblia. Nenhum faz rede de verdade: FakeTransport responde.
biblia_add_test(tst_bb_client biblia_library fourclipplugin_testsupport)
biblia_add_test(tst_bb_store biblia_library fourclipplugin_testsupport)
biblia_add_test(tst_bb_downloads biblia_library fourclipplugin_testsupport)
biblia_add_test(tst_bb_loaded biblia_library fourclipplugin_testsupport)
