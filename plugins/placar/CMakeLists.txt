# Plugin Placar (vem com o Take). Ver o desenho em docs/plugins/PLACAR.md (etapa sb-modelo).
#   domain/   regras dos esportes, partida, relógio, desfazer, serialização e desenho (testes próprios)
# As próximas etapas acrescentam app/ (o TakePlugin), qml/ e resources/ (página do placar).
# Só depende do contrato de plugins (take_plugin_api) e do Qt, nunca do resto do Take.
add_subdirectory(domain)
