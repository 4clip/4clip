find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

# Testes do domínio da Bíblia, com o pacote sintético plugins/biblia/tests/data/bible-mini.json.
biblia_add_test(tst_bb_package biblia_domain)
biblia_add_test(tst_bb_passage biblia_domain)
biblia_add_test(tst_bb_reference biblia_domain)
biblia_add_test(tst_bb_format biblia_domain)
biblia_add_test(tst_bb_slides biblia_domain)
biblia_add_test(tst_bb_style biblia_domain)
biblia_add_test(tst_bb_reading biblia_domain)
biblia_add_test(tst_bb_versesearch biblia_domain)
