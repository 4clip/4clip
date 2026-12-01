# Build e distribuição

Como o 4clip vira um instalador. O dia a dia de desenvolvimento (presets `macos` e `macos-obs`)
está no `CLAUDE.md`; aqui fica o que vai para quem baixa o app.

Nomes fixos dos arquivos (o site aponta para eles nas releases do repositório público
`4clip/downloads`, pelo link
`https://github.com/4clip/downloads/releases/latest/download/<nome>`):

| Sistema | Arquivo |
|---|---|
| macOS (Apple Silicon) | `4clip-macOS-arm64.dmg` |
| Windows (x64) | `4clip-Windows-x64-setup.exe` (instalador, o que o site oferece) e `4clip-Windows-x64.zip` (pasta `4clip/` com `4clip.exe`, o pacote da atualização automática) |
| Linux (x86_64) | `4clip-Linux-x86_64.AppImage` |

## GitHub Actions

Dois workflows, e um job por sistema. Com `4clip/4clip` privado, eles consomem minutos pagos do
GitHub; enquanto a cobrança da organização estiver bloqueada (Settings › Billing), não rodam
([DEPLOY.md, seção 7](DEPLOY.md#7-o-que-falta-configurar)).

- `.github/workflows/build.yml`: push na `main`, pull request e "Run workflow"
  (`workflow_dispatch`). Os jobs `linux` e `windows` rodam sempre; o `macos` (minuto 10x mais
  caro) só no "Run workflow", em tag e em commit com `[mac]` na mensagem. Cada job compila, roda
  os testes, monta o pacote, faz o teste de fumaça e guarda o pacote como artifact
  (`4clip-macOS-arm64`, `4clip-Windows-x64`, `4clip-Linux-x86_64`), com as capturas e os logs do
  teste de fumaça ao lado (`4clip-<sistema>-smoke`). Push novo cancela o run anterior da mesma
  ref (`concurrency`); Qt, libobs, OpenSSL/vcpkg e o cache do compilador ficam em cache.
- `.github/workflows/release.yml`: tag `v*` (`git tag v0.1.0 && git push origin v0.1.0`). Chama o
  `build.yml` (`workflow_call`, os três sistemas) e cria a release da tag no repositório privado
  com os três arquivos. Se existir o secret `PUBLIC_RELEASES_TOKEN` (token com permissão de
  escrita só em `4clip/downloads`, criado à mão por quem administra a organização),
  cria a mesma release no repositório público, que é de onde o site baixa; sem ele, o job
  termina com um aviso e a cópia para o público é feita à mão:

  ```bash
  gh release download v0.1.0 --repo 4clip/4clip --dir dist
  gh release create v0.1.0 dist/* --repo 4clip/downloads --title "4clip 0.1.0" --notes "..."
  ```

  Com o secret `FOURCLIP_UPDATE_SIGNING_KEY`, a release também leva o `4clip-update.json` e o
  `4clip-update.json.sig`, de onde os 4clip instalados ficam sabendo da versão nova (o `dist/*` acima
  já os leva na cópia manual). Sem ele, o passo avisa e a release sai sem o feed. Chave e
  formato em [ATUALIZACOES.md](ATUALIZACOES.md).

### Servidor e chave das licenças

O `build.yml` compila os três sistemas com `FOURCLIP_LICENSE_SERVER_URL=https://conta.4clip.io`
(o 4clip-conta) e com a chave pública das licenças do secret `FOURCLIP_LICENSE_PUBLIC_KEYS`, no
formato `id=base64` (ex.: `2026-11=<chave pública Ed25519 em base64>`). A chave nunca entra no
repositório. Sem o secret, o app sai sem conferir licença (`LicenseController::enabled` só liga
com chave), como antes. Quem administra o servidor gera o par de chaves (a privada vai para a
`ENV_FILE` da conta; veja o `docs/DEPLOY.md` de `4clip/conta`) e grava a pública:

```bash
gh secret set FOURCLIP_LICENSE_PUBLIC_KEYS --repo 4clip/4clip --body '2026-11=<base64>'
```

A partir da release seguinte, os pacotes passam a conferir as licenças assinadas por essa chave.

## Site (https://4clip.io)

O site é estático (HTML, CSS e JS, sem build) e fica no repositório **privado** `4clip/site`
(clone em `/Users/jeidison/Projects/4clip-site`), junto com as rotas dele no edge
(`deploy/caddy/4clip.caddy`). Ele **não usa o GitHub Pages** nem o GitHub Actions: é servido pelo
Caddy global da VPS, a partir de `/srv/sites/4clip`. Para publicar, faça commit na `main` de
`4clip/site`; a VPS busca a `main` a cada minuto e publica sozinha (timer `4clip-site-sync`). Enquanto
o timer não estiver ligado, a publicação é manual. Detalhes em
[DEPLOY.md, seção do site](DEPLOY.md#3-site-4clipio) e no `README.md` de `4clip/site`.

Os downloads continuam vindo das releases de `4clip/downloads` (link fixo acima), que hoje só tem o
`README.md` e as releases. Numa versão nova, troque no `index.html` de `4clip/site` a versão e o
tamanho de cada pacote.

## macOS (Apple Silicon)

Job `macos` do `.github/workflows/build.yml` (runner `macos-26`, arm64). O DMG sai como artifact
`4clip-macOS-arm64`; as capturas e os logs do smoke test, como artifact `4clip-macOS-smoke`.

### O que o pacote leva

- Build **Release** com `FOURCLIP_WITH_LIBOBS=ON` e a fonte de navegador (`FOURCLIP_WITH_BROWSER`, padrão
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
cmake --build --preset macos-release --target fourclip
tools/package-macos.sh build/macos-release/4clip.app dist/4clip-macOS-arm64.dmg
tools/smoke-macos.sh dist/4clip-macOS-arm64.dmg smoke
```

O preset `macos-release` não tem caminho do Qt: ele vem do ambiente (`CMAKE_PREFIX_PATH`, ou o
`QT_ROOT_DIR` do install-qt-action no CI). Com o Qt do Homebrew também funciona, mas aí o
mínimo de sistema é o que o Homebrew compilou.

`tools/package-macos.sh`:

1. copia o `4clip.app` do build para uma pasta de trabalho;
2. `macdeployqt` com `-qmldir` de `qml/` e de cada `plugins/*/qml` (o qmlimportscanner acha os
   módulos QML do Qt usados) e com o `obs-browser` como executável extra (ele liga com
   QtWidgets, que o 4clip não usa); copia também a plataforma `offscreen` (para abrir o pacote
   sem tela nas checagens);
3. tira o que o macdeployqt leva e o 4clip não carrega: os estilos do Qt Quick Controls além do
   Basic (o `main.cpp` fixa o Basic) e os módulos QML sem nenhum import (Particles,
   LocalStorage com o QtSql e os drivers SQL, Pdf, VectorImage, XmlListModel, DesignSupport,
   ajudantes do Qt Design Studio); falha se algum binário que fica ligar com o que saiu. As
   listas ficam no topo do script;
4. deixa só a arquitetura do executável (`lipo -thin`) nos binários universais do OBS.app
   (FFmpeg, x264, mbedTLS) e do Qt;
5. tira do executável os rpaths absolutos (o Qt e o OBS.app da máquina do build);
6. assina tudo ad-hoc (`codesign --force --deep --preserve-metadata=entitlements -s -`; os
   auxiliares do CEF mantêm os entitlements do OBS) e confere com `codesign --verify --deep
   --strict`;
7. `hdiutil` cria o DMG comprimido com LZMA (ULMO, macOS 10.15 ou mais novo) com `4clip.app` e
   um atalho para `/Applications`.

Os binários do OBS.app, do Qt e do CEF já vêm sem símbolos: `strip -x` não diminui nada.

`tools/smoke-macos.sh` monta o DMG, confere a assinatura e abre o `4clip.app` de dentro dele com
`QT_QPA_PLATFORM=offscreen`, `FOURCLIP_NO_DEVICES=1` e `FOURCLIP_SCREENSHOT`, duas vezes: com
`FOURCLIP_ENGINE=simulated` e com o motor padrão (a libobs precisa iniciar). Em cada uma, o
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

- O job só roda quando pedido (veja "GitHub Actions" acima); `concurrency` com
  `cancel-in-progress`: um push novo cancela o run anterior da mesma ref.
- Caches: Qt (`install-qt-action`, `cache: true`), DMG do OBS e cabeçalhos da libobs, OpenSSL
  compilada, e o `ccache` (guardado mesmo quando um passo depois do build falha).

### Assinatura e Gatekeeper

O app é assinado só ad-hoc, sem Developer ID e sem notarização: `spctl -a -vv` recusa
("rejected"), e na primeira abertura o macOS pede liberação. O texto para o site está em
[INSTALAR-MACOS.md](INSTALAR-MACOS.md). Notarizar exige conta paga no Apple Developer Program
(etapa futura).

## Linux (x86_64, AppImage)

O pacote é `4clip-Linux-x86_64.AppImage`, montado no Ubuntu 22.04: roda no 22.04, no 24.04 e nos
derivados (Mint, Pop!_OS, Zorin), sem instalar nada. O CI é o job `linux` do
`.github/workflows/build.yml`.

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

# 3. 4clip com a libobs e os testes.
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64 -DFOURCLIP_WITH_LIBOBS=ON
cmake --build build/linux
ctest --test-dir build/linux --output-on-failure

# 4. AppImage e teste de fumaça (o segundo passo precisa de xvfb e libgl1-mesa-dri).
QT_ROOT_DIR=$HOME/Qt/6.12.0/gcc_64 tools/package-linux.sh build/linux dist/4clip-Linux-x86_64.AppImage external/obs-linux
tools/smoke-linux.sh dist/4clip-Linux-x86_64.AppImage smoke
```

Sem a libobs (só o motor simulado), pule o passo 1 e configure com `-DFOURCLIP_WITH_LIBOBS=OFF`;
o Avahi (anúncio na rede local) entra se `libavahi-client-dev` estiver instalado.

### Como a libobs entra

- `tools/fetch-libobs-linux.sh [--apt | --apt-only] [versão] [prefixo]` compila, a partir do
  código e com a soma SHA-256 de cada download conferida, o nv-codec-headers, o mbedTLS 3, o
  FFmpeg 8 (LGPL, sem `--enable-gpl`) e a libobs com os plugins, sem a interface do OBS, sem o
  obs-browser e sem o obs-websocket (os submódulos que o tarball da tag não traz viram pastas que
  só se desligam). A versão padrão é a do `tools/fetch-libobs.sh` do macOS. No fim, o RUNPATH de
  tudo fica relativo (`$ORIGIN`), o que vale no prefixo e no AppImage.
- `cmake/Libobs.cmake` (`fourclip_find_libobs_linux`) usa `libobs.so` e `include/obs` do prefixo
  (`FOURCLIP_OBS_PREFIX`, padrão `external/obs-linux`). No build de desenvolvimento o ObsRuntime acha
  plugins e dados no prefixo (`FOURCLIP_OBS_DEV_ROOT`) e o `obs-ffmpeg-mux` vai para o lado do
  executável.
- No AppImage, `tools/package-linux.sh` copia o prefixo para `usr/` no mesmo layout e o
  linuxdeploy traz as bibliotecas de que o 4clip, os plugins e o `obs-ffmpeg-mux` dependem.

### No CI

- Qt pelo `jurplel/install-qt-action` (cache), libobs em `actions/cache` (chave: versão do OBS e o
  próprio script; trocar o script refaz a libobs), ccache para o 4clip.
- `ctest` roda no build com a libobs. Os testes com a libobs de verdade (`tst_obs*`) são `.app` do
  macOS e ficam de fora no Linux; o teste de fumaça cobre a libobs do pacote.
- O teste de fumaça (`tools/smoke-linux.sh`) abre o AppImage duas vezes: motor simulado em
  offscreen e motor libobs num X virtual com o OpenGL por software do Mesa (llvmpipe). As
  capturas e os logs ficam no artifact `4clip-Linux-smoke`; o pacote, em `4clip-Linux-x86_64`.

### Limitações conhecidas no Linux

- Sem a fonte de navegador (obs-browser e CEF).
- Captura de tela só no X11 (`xshm_input`); no Wayland o 4clip abre pelo XWayland e captura só o que
  o XWayland vê.
- Câmeras V4L2 sem a lista de resoluções: ficam na resolução que o aparelho escolhe.
- Sem MIDI e sem chaveiro do sistema: tokens e chaves guardados só valem enquanto o 4clip está
  aberto (`MemorySecretStore`).

## Windows x64 (MSVC)

O pacote é montado pelo job `windows` do `.github/workflows/build.yml`. O job:

1. instala o Qt do repositório oficial (`tools/install-qt-windows.ps1`, `msvc2022_64`, a mesma
   versão do Homebrew no macOS), o OpenSSL e o zlib (vcpkg) e a libobs
   (`tools/fetch-libobs-windows.ps1`), todos com cache, e o sccache;
2. compila uma vez só, com a libobs e com os testes (`FOURCLIP_WITH_LIBOBS=ON`,
   `FOURCLIP_WITH_BROWSER=OFF`, `FOURCLIP_BUILD_TESTS=ON`), e roda o `ctest` (dois por vez, com uma
   segunda chance; os testes que só valem no macOS pulam com o motivo no próprio teste);
3. monta `4clip-Windows-x64.zip` e o instalador `4clip-Windows-x64-setup.exe` (`tools/package-windows.ps1`,
   com o Inno Setup 6 e `installer/4clip.iss`);
4. abre o pacote descompactado (`tools/smoke-windows.ps1`, com `QT_QPA_PLATFORM=offscreen` e
   `FOURCLIP_SCREENSHOT`): uma vez com o motor simulado e uma com a libobs, que precisa dizer no log
   que iniciou. Nas duas, o log tem de estar em UTF-8 com a linha acentuada do início
   (`sessão iniciada`; veja "Logs em UTF-8" abaixo). As capturas e os logs vão no artifact `4clip-Windows-smoke`; o zip, no artifact
   `4clip-Windows-x64`;
5. instala o `setup.exe` sem perguntas numa pasta de teste, confere os arquivos e o link `fourclip://`
   no registro, e desinstala.

### Na própria máquina

Precisa do Visual Studio 2022 (C++), do CMake, do Ninja, do Git (o `sh` dele monta os avisos de
terceiros), do Qt 6.8 ou mais novo para MSVC com os módulos Pdf, Multimedia, WebSockets,
HttpServer, NetworkAuth, RemoteObjects e ShaderTools, e do vcpkg. No "x64 Native Tools Command
Prompt", com o PowerShell 7:

```powershell
vcpkg install openssl:x64-windows zlib:x64-windows
pwsh tools/fetch-libobs-windows.ps1            # external/obs-windows e external/obs-studio-src
cmake -S . -B build/windows-obs -G Ninja -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH="C:/Qt/6.10.3/msvc2022_64;C:/vcpkg/installed/x64-windows" `
    -DOPENSSL_ROOT_DIR=C:/vcpkg/installed/x64-windows `
    -DFOURCLIP_WITH_LIBOBS=ON -DFOURCLIP_WITH_BROWSER=OFF -DFOURCLIP_BUILD_TESTS=OFF
cmake --build build/windows-obs --target fourclip
pwsh tools/package-windows.ps1 -BuildDir build/windows-obs -QtDir C:/Qt/6.10.3/msvc2022_64 `
    -VcpkgPrefix C:/vcpkg/installed/x64-windows
```

Os testes: o mesmo configure com `-DFOURCLIP_BUILD_TESTS=ON`, depois `ctest`, com `bin/` do Qt e do
vcpkg no `PATH`. O teste de fumaça: `pwsh tools/smoke-windows.ps1 -Zip dist/4clip-Windows-x64.zip
-WorkDir smoke -QtDir <kit do Qt>` (o plugin `offscreen` vem do kit; o pacote só leva o `windows`).

### A libobs no Windows

- Binários oficiais do OBS Studio na mesma versão do macOS (33.0.1), do zip
  `OBS-Studio-<versão>-Windows-x64.zip` das releases do obsproject/obs-studio, e cabeçalhos da
  mesma tag. O zip não traz a import library: `fetch-libobs-windows.ps1` gera `obs.lib` das
  exportações do `obs.dll` (`dumpbin /exports` → `.def` → `lib /def /machine:x64`).
- Layout do pacote, relativo ao `4clip.exe` (o mesmo do zip do OBS, sem o `bin/64bit`): as DLLs
  (obs.dll, libobs-d3d11, FFmpeg, x264, SRT, RIST, curl...) e os auxiliares `obs-ffmpeg-mux.exe`
  e `obs-*-test.exe` na pasta do exe; `core/<plugin>/<plugin>.dll` e `core/<plugin>/data`;
  `data/libobs/` com os efeitos (o 4clip aponta a libobs para lá com `obs_add_data_path`). O Qt do
  zip do OBS fica de fora: o 4clip leva o dele e nenhum plugin da lista usa Qt.
- Plugins carregados: `FOURCLIP_OBS_PLUGINS` em `cmake/Libobs.cmake` (ramo `WIN32`).
- Runtime do Visual C++: as DLLs vão ao lado do exe (o pacote abre sem instalar o vc_redist).
- Sem placa de vídeo (o runner do CI), o Direct3D 11 roda no WARP, o renderizador de software
  do Windows: a libobs inicia e desenha a prévia, mas o NVENC não carrega (`obs-nvenc` falha sem
  placa NVIDIA, como esperado) e o desempenho não diz nada sobre uma máquina de verdade. O
  `graphics-hook` da captura de jogo não vem no pacote (o 4clip não usa captura de jogo).

### Logs em UTF-8

O Qt escreve o stderr (com `QT_FORCE_STDERR_LOGGING=1`) convertendo o texto para a página de
código ANSI do processo (`toLocal8Bit`), que num Windows em português é a 1252: lido como UTF-8, o
log saía com os acentos quebrados. O `4clip.exe` leva um manifesto (`resources/4clip.manifest`) com
`<activeCodePage>UTF-8</activeCodePage>`: a partir do Windows 10 1903, a página ANSI do processo
vira UTF-8, e o stderr, os logs e os caminhos passados às APIs "A" (inclusive pela libobs) saem em
UTF-8. Em Windows mais antigo a chave é ignorada e o log volta à página ANSI.

O manifesto entra no `CMakeLists.txt` como fonte do alvo `fourclip` (só no `WIN32`): com o MSVC, o
CMake junta um `.manifest` listado entre as fontes ao que o linker gera e o embute no exe (não
vai pelo `4clip.rc`, que daria recurso de manifesto duplicado). Para conferir num build:
`mt -inputresource:4clip.exe;#1 -out:con` mostra o manifesto embutido. O `main.cpp` escreve
`4clip <versão>: sessão iniciada` ao abrir, e o `smoke-windows.ps1` lê o log como UTF-8 estrito e
procura essa linha: sem o manifesto, o "ã" sai como um byte só e o teste falha.

### O que ainda falta no Windows

- Fonte de navegador (obs-browser + CEF em `core/obs-browser`): fora do pacote por enquanto
  (`FOURCLIP_WITH_BROWSER=OFF`); o input Navegador vira um quadro de aviso.
- Resoluções da câmera: a lista vem dos formatos que o win-dshow lê do aparelho (as propriedades
  da fonte com a câmera escolhida). A automática pede a mais perto do canvas, com o FPS do canvas e
  decodificação do MJPEG na placa de vídeo: o formato padrão do DirectShow costuma ser o mais lento
  (placas USB-HDMI em 1080p a 5 quadros, câmeras virtuais como o Iriun em 4K).
- Testes com a libobs de verdade (`tst_obs*`): são `.app` do macOS; no Windows o pacote é
  conferido pelo teste de fumaça.
- Avisos do compilador: o build do Windows ainda não usa `FOURCLIP_WARNINGS_AS_ERRORS`.
- Instalador (Inno Setup): só para o usuário atual, sem administrador, em
  `%LOCALAPPDATA%\Programs\4clip`. Depois de uma atualização automática (pelo zip), a versão em
  Configurações › Aplicativos fica a da instalação até o próximo `setup.exe`.
- O teste de fumaça só confere que o app abre e que a libobs inicia; câmera, captura de tela,
  áudio WASAPI e saídas (gravação, transmissão, NDI) ainda precisam de um teste numa máquina
  Windows de verdade.
