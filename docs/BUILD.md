# Compilar e empacotar o Take

O desenvolvimento do dia a dia é no macOS (README e CLAUDE.md). Este arquivo cobre os outros
sistemas e a distribuição. A arquitetura do que muda por sistema está em
[ARCHITECTURE.md](ARCHITECTURE.md), seção "Build e distribuição".

## Windows x64 (MSVC)

O pacote é montado pelo GitHub Actions (`.github/workflows/build-windows.yml`, branch
`ci/windows` ou "Run workflow"). O run:

1. instala o Qt do repositório oficial (`tools/install-qt-windows.ps1`, `msvc2022_64`, a mesma
   versão do Homebrew no macOS), o OpenSSL e o zlib (vcpkg) e a libobs
   (`tools/fetch-libobs-windows.ps1`), todos com cache, e o sccache;
2. compila uma vez só, com a libobs e com os testes (`TAKE_WITH_LIBOBS=ON`,
   `TAKE_WITH_BROWSER=OFF`, `TAKE_BUILD_TESTS=ON`), e roda o `ctest` (dois por vez, com uma
   segunda chance; os testes que só valem no macOS pulam com o motivo no próprio teste);
3. monta `Take-Windows-x64.zip` (`tools/package-windows.ps1`);
4. abre o pacote descompactado (`tools/smoke-windows.ps1`, com `QT_QPA_PLATFORM=offscreen` e
   `TAKE_SCREENSHOT`): uma vez com o motor simulado e uma com a libobs, que precisa dizer no log
   que iniciou. As capturas e os logs vão no artifact `Take-Windows-smoke`; o zip, no artifact
   `Take-Windows-x64`.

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
    -DTAKE_WITH_LIBOBS=ON -DTAKE_WITH_BROWSER=OFF -DTAKE_BUILD_TESTS=OFF
cmake --build build/windows-obs --target take
pwsh tools/package-windows.ps1 -BuildDir build/windows-obs -QtDir C:/Qt/6.10.3/msvc2022_64 `
    -VcpkgPrefix C:/vcpkg/installed/x64-windows
```

Os testes: o mesmo configure com `-DTAKE_BUILD_TESTS=ON`, depois `ctest`, com `bin/` do Qt e do
vcpkg no `PATH`. O teste de fumaça: `pwsh tools/smoke-windows.ps1 -Zip dist/Take-Windows-x64.zip
-WorkDir smoke -QtDir <kit do Qt>` (o plugin `offscreen` vem do kit; o pacote só leva o `windows`).

### A libobs no Windows

- Binários oficiais do OBS Studio na mesma versão do macOS (33.0.1), do zip
  `OBS-Studio-<versão>-Windows-x64.zip` das releases do obsproject/obs-studio, e cabeçalhos da
  mesma tag. O zip não traz a import library: `fetch-libobs-windows.ps1` gera `obs.lib` das
  exportações do `obs.dll` (`dumpbin /exports` → `.def` → `lib /def /machine:x64`).
- Layout do pacote, relativo ao `Take.exe` (o mesmo do zip do OBS, sem o `bin/64bit`): as DLLs
  (obs.dll, libobs-d3d11, FFmpeg, x264, SRT, RIST, curl...) e os auxiliares `obs-ffmpeg-mux.exe`
  e `obs-*-test.exe` na pasta do exe; `core/<plugin>/<plugin>.dll` e `core/<plugin>/data`;
  `data/libobs/` com os efeitos (o Take aponta a libobs para lá com `obs_add_data_path`). O Qt do
  zip do OBS fica de fora: o Take leva o dele e nenhum plugin da lista usa Qt.
- Plugins carregados: `TAKE_OBS_PLUGINS` em `cmake/Libobs.cmake` (ramo `WIN32`).
- Runtime do Visual C++: as DLLs vão ao lado do exe (o pacote abre sem instalar o vc_redist).
- Sem placa de vídeo (o runner do CI), o Direct3D 11 roda no WARP, o renderizador de software
  do Windows: a libobs inicia e desenha a prévia, mas o NVENC não carrega (`obs-nvenc` falha sem
  placa NVIDIA, como esperado) e o desempenho não diz nada sobre uma máquina de verdade. O
  `graphics-hook` da captura de jogo não vem no pacote (o Take não usa captura de jogo).

### O que ainda falta no Windows

- Fonte de navegador (obs-browser + CEF em `core/obs-browser`): fora do pacote por enquanto
  (`TAKE_WITH_BROWSER=OFF`); o input Navegador vira um quadro de aviso.
- Resoluções da câmera: o DirectShow só diz os formatos de uma câmera aberta, então o formulário
  oferece todas as resoluções conhecidas; uma que o aparelho recusar fica preta.
- Testes com a libobs de verdade (`tst_obs*`): são `.app` do macOS; no Windows o pacote é
  conferido pelo teste de fumaça.
- Avisos do compilador: o build do Windows ainda não usa `TAKE_WARNINGS_AS_ERRORS`.
- Instalador (Inno Setup): só o zip portátil por enquanto.
- O teste de fumaça só confere que o app abre e que a libobs inicia; câmera, captura de tela,
  áudio WASAPI e saídas (gravação, transmissão, NDI) ainda precisam de um teste numa máquina
  Windows de verdade.
