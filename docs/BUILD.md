# Build e pacotes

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
