# Build e distribuição

Como o Take vira um instalador. O dia a dia de desenvolvimento (presets `macos` e `macos-obs`)
está no `CLAUDE.md`; aqui fica o que vai para quem baixa o app.

Nomes fixos dos arquivos (o site aponta para eles nas releases do repositório público
`take-app/take-app.github.io`, pelo link
`https://github.com/take-app/take-app.github.io/releases/latest/download/<nome>`):

| Sistema | Arquivo |
|---|---|
| macOS (Apple Silicon) | `Take-macOS-arm64.dmg` |
| Linux (x86_64) | `Take-Linux-x86_64.AppImage` |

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

## Linux (x86_64, AppImage)

O pacote é `Take-Linux-x86_64.AppImage`, montado no Ubuntu 22.04: roda no 22.04, no 24.04 e nos
derivados (Mint, Pop!_OS, Zorin), sem instalar nada. O CI está em
`.github/workflows/build-linux.yml` (push na branch `ci/linux` ou "Run workflow").

### Na máquina (Ubuntu 22.04 ou mais novo)

```bash
# 1. Dependências do apt e a libobs (FFmpeg 8, mbedTLS 3 e OBS na versão do macOS), compiladas
#    do código em external/obs-linux. Demora (uns 20 min); depois fica pronto.
pip install cmake                      # o OBS pede CMake 3.28+; o do apt do 22.04 é o 3.22
tools/fetch-libobs-linux.sh --apt

# 2. Qt 6.12 (o do apt é velho): pelo aqtinstall, com os mesmos módulos do CI.
pip install aqtinstall
aqt install-qt linux desktop 6.12.0 linux_gcc_64 -O ~/Qt \
    -m qtpdf qthttpserver qtwebsockets qtnetworkauth qtmultimedia qtremoteobjects \
       qtimageformats qtshadertools qttasktree

# 3. Take com a libobs e os testes.
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64 -DTAKE_WITH_LIBOBS=ON
cmake --build build/linux
ctest --test-dir build/linux --output-on-failure

# 4. AppImage e teste de fumaça (o segundo passo precisa de xvfb e libgl1-mesa-dri).
QT_ROOT_DIR=$HOME/Qt/6.12.0/gcc_64 tools/package-linux.sh build/linux dist/Take-Linux-x86_64.AppImage external/obs-linux
tools/smoke-linux.sh dist/Take-Linux-x86_64.AppImage smoke
```

Sem a libobs (só o motor simulado), pule o passo 1 e configure com `-DTAKE_WITH_LIBOBS=OFF`;
o Avahi (anúncio na rede local) entra se `libavahi-client-dev` estiver instalado.

### Como a libobs entra

- `tools/fetch-libobs-linux.sh [--apt | --apt-only] [versão] [prefixo]` compila, a partir do
  código e com a soma SHA-256 de cada download conferida, o nv-codec-headers, o mbedTLS 3, o
  FFmpeg 8 (LGPL, sem `--enable-gpl`) e a libobs com os plugins, sem a interface do OBS, sem o
  obs-browser e sem o obs-websocket (os submódulos que o tarball da tag não traz viram pastas que
  só se desligam). A versão padrão é a do `tools/fetch-libobs.sh` do macOS. No fim, o RUNPATH de
  tudo fica relativo (`$ORIGIN`), o que vale no prefixo e no AppImage.
- `cmake/Libobs.cmake` (`take_find_libobs_linux`) usa `libobs.so` e `include/obs` do prefixo
  (`TAKE_OBS_PREFIX`, padrão `external/obs-linux`). No build de desenvolvimento o ObsRuntime acha
  plugins e dados no prefixo (`TAKE_OBS_DEV_ROOT`) e o `obs-ffmpeg-mux` vai para o lado do
  executável.
- No AppImage, `tools/package-linux.sh` copia o prefixo para `usr/` no mesmo layout e o
  linuxdeploy traz as bibliotecas de que o Take, os plugins e o `obs-ffmpeg-mux` dependem.

### No CI

- Qt pelo `jurplel/install-qt-action` (cache), libobs em `actions/cache` (chave: versão do OBS e o
  próprio script; trocar o script refaz a libobs), ccache para o Take.
- `ctest` roda no build com a libobs. Os testes com a libobs de verdade (`tst_obs*`) são `.app` do
  macOS e ficam de fora no Linux; o teste de fumaça cobre a libobs do pacote.
- O teste de fumaça (`tools/smoke-linux.sh`) abre o AppImage duas vezes: motor simulado em
  offscreen e motor libobs num X virtual com o OpenGL por software do Mesa (llvmpipe). As
  capturas e os logs ficam no artifact `Take-Linux-smoke`; o pacote, em `Take-Linux-x86_64`.

### Limitações conhecidas no Linux

- Sem a fonte de navegador (obs-browser e CEF).
- Captura de tela só no X11 (`xshm_input`); no Wayland o Take abre pelo XWayland e captura só o que
  o XWayland vê.
- Câmeras V4L2 sem a lista de resoluções: ficam na resolução que o aparelho escolhe.
- Sem MIDI e sem chaveiro do sistema: tokens e chaves guardados só valem enquanto o Take está
  aberto (`MemorySecretStore`).
