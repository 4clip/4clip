# Build e distribuição

Como o Take vira um instalador. O dia a dia de desenvolvimento (presets `macos` e `macos-obs`)
está no `CLAUDE.md`; aqui fica o que vai para quem baixa o app.

Nomes fixos dos arquivos (o site aponta para eles nas releases do repositório público
`take-app/take-app.github.io`, pelo link
`https://github.com/take-app/take-app.github.io/releases/latest/download/<nome>`):

| Sistema | Arquivo |
|---|---|
| macOS (Apple Silicon) | `Take-macOS-arm64.dmg` |

## macOS (Apple Silicon)

Workflow: `.github/workflows/build-macos.yml` (runner `macos-26`, arm64). Roda em push na
branch `ci/macos` e por `workflow_dispatch`. O DMG sai como artifact `Take-macOS-arm64`; as
capturas e os logs do smoke test, como artifact `smoke-macos`.

### O que o pacote leva

- Build **Release** com `TAKE_WITH_LIBOBS=ON` e a fonte de navegador (`TAKE_WITH_BROWSER`, padrão
  ON): libobs, plugins e o Chromium Embedded Framework vêm do OBS.app oficial
  (`tools/fetch-libobs.sh`, OBS 33.0.1), como no build de desenvolvimento.
- **Qt 6.12.0** do instalador oficial (no CI, `jurplel/install-qt-action`). É a última versão com
  o módulo Qt PDF publicado para macOS (o 6.12.1 ainda não tem). O Qt 6.12 pede macOS 14.4, que
  vira o mínimo do pacote (`LSMinimumSystemVersion` em `cmake/Info.plist.in` e
  `CMAKE_OSX_DEPLOYMENT_TARGET` no preset).
- **OpenSSL 3.5 estática** (`tools/build-openssl-macos.sh`, em `external/openssl`). A do Homebrew
  é feita para o macOS da máquina que compila (num runner novo, macOS 26) e o app não abriria
  em Macs mais antigos.

### Passos

```bash
tools/fetch-libobs.sh                 # OBS.app e cabeçalhos da libobs em external/
tools/build-openssl-macos.sh          # OpenSSL estática em external/openssl
cmake --preset macos-release -DCMAKE_PREFIX_PATH=<Qt>/6.12.0/macos
cmake --build --preset macos-release --target take
tools/package-macos.sh build/macos-release/Take.app dist/Take-macOS-arm64.dmg
tools/smoke-macos.sh dist/Take-macOS-arm64.dmg smoke
```

O preset `macos-release` não tem caminho do Qt: ele vem do ambiente (`CMAKE_PREFIX_PATH`, ou o
`QT_ROOT_DIR` do install-qt-action no CI). Com o Qt do Homebrew também funciona, mas aí o
mínimo de sistema é o que o Homebrew compilou.

`tools/package-macos.sh`:

1. copia o `Take.app` do build para uma pasta de trabalho;
2. `macdeployqt` com `-qmldir` de `qml/` e de cada `plugins/*/qml` (o qmlimportscanner acha os
   módulos QML do Qt usados) e com o `obs-browser` como executável extra (ele liga com
   QtWidgets, que o Take não usa); copia também a plataforma `offscreen` (para abrir o pacote
   sem tela nas checagens);
3. tira do executável os rpaths absolutos (o Qt e o OBS.app da máquina do build);
4. assina tudo ad-hoc (`codesign --force --deep --preserve-metadata=entitlements -s -`; os
   auxiliares do CEF mantêm os entitlements do OBS) e confere com `codesign --verify --deep
   --strict`;
5. `hdiutil` cria o DMG (UDZO) com `Take.app` e um atalho para `/Applications`.

`tools/smoke-macos.sh` monta o DMG, confere a assinatura e abre o `Take.app` de dentro dele com
`QT_QPA_PLATFORM=offscreen`, `TAKE_NO_DEVICES=1` e `TAKE_SCREENSHOT`, duas vezes: com
`TAKE_ENGINE=simulated` e com o motor padrão (a libobs precisa iniciar). Em cada uma, o
processo precisa sair com 0, gerar a captura e carregar só bibliotecas do sistema ou do DMG
(`DYLD_PRINT_LIBRARIES`).

### Testes no CI do macOS

Minuto de macOS custa 10 vezes o de Linux no plano grátis, e compilar os ~150 executáveis de
teste dobraria o tempo do run. Por isso o macOS roda um subconjunto (variável `MAC_TESTS` do
workflow): `tst_switchercontroller`, `tst_overlaycontroller`, `tst_outputcontroller`,
`tst_inputscontroller`, `tst_thirdpartynotices`, `tst_languagecontroller` e os testes dos
avisos de terceiros dentro do pacote. A suíte inteira roda nos runners mais baratos.

`tst_obscaptures` (gravação de verdade pela libobs) fica fora do CI: a máquina virtual do
runner não tem o codificador de vídeo do hardware, e o MultiCorder grava "0 vídeos". Num Mac
de verdade ele passa com o mesmo preset; a libobs carregando do pacote é conferida pelo smoke
test.

### Custos e caches

- `concurrency` com `cancel-in-progress`: um push novo cancela o run anterior da mesma branch.
- Caches: Qt (`install-qt-action`, `cache: true`), DMG do OBS e cabeçalhos da libobs, OpenSSL
  compilada, e o `ccache` (guardado mesmo quando um passo depois do build falha).

### Assinatura e Gatekeeper

O app é assinado só ad-hoc, sem Developer ID e sem notarização: `spctl -a -vv` recusa
("rejected"), e na primeira abertura o macOS pede liberação. O texto para o site está em
[INSTALAR-MACOS.md](INSTALAR-MACOS.md). Notarizar exige conta paga no Apple Developer Program
(etapa futura).
