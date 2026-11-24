# Airo

Switcher de vídeo ao vivo para igrejas, com fluxo inspirado no vMix e motor de vídeo baseado na libobs.

Estado atual: **etapa 1, interface**. A janela principal é fiel ao mockup (`design/mockup/Main.dc.html`) e roda sobre um **motor simulado**: preview/program, transições, T-bar, overlays, FTB, mixer de áudio, abas de inputs e saída em tela cheia no segundo monitor funcionam, mas as imagens são placeholders. A libobs entra na etapa 2, atrás da mesma interface (veja [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)).

Código: [airo-app/airo](https://github.com/airo-app/airo) (privado) · Site: [airo-app.github.io](https://airo-app.github.io)

## Baixar

Os instaladores ficam nas releases públicas de `airo-app/airo-app.github.io`, sempre no mesmo link:

- macOS (Apple Silicon): [Airo-macOS-arm64.dmg](https://github.com/airo-app/airo-app.github.io/releases/latest/download/Airo-macOS-arm64.dmg)
- Windows (x64): [Airo-Windows-x64.zip](https://github.com/airo-app/airo-app.github.io/releases/latest/download/Airo-Windows-x64.zip)
- Linux (x86_64): [Airo-Linux-x86_64.AppImage](https://github.com/airo-app/airo-app.github.io/releases/latest/download/Airo-Linux-x86_64.AppImage)

Como gerar os pacotes: [docs/BUILD.md](docs/BUILD.md).

## Requisitos

- Qt 6.8 ou mais novo (módulos Quick e QuickControls2)
- CMake 3.21+ e Ninja
- macOS: Xcode Command Line Tools · Windows: Visual Studio 2022 (MSVC)

macOS com Homebrew:

```bash
brew install qt cmake ninja
```

## Compilar, testar e rodar

```bash
cmake --preset macos
cmake --build --preset macos
ctest --preset macos
open build/macos/Airo.app
```

No Windows, ajuste o caminho do Qt em `CMakePresets.json` (preset `windows`) ou crie um `CMakeUserPresets.json`.

### Com a libobs (vídeo real, macOS)

```bash
tools/fetch-libobs.sh
cmake --preset macos-obs
cmake --build --preset macos-obs
open build/macos-obs/Airo.app
```

O script baixa o OBS 33.0.1 oficial e os cabeçalhos da libobs na mesma versão para `external/`
(fora do git). O Airo.app recebe a libobs e só os plugins sem interface. Na primeira vez, o macOS
pede permissão de câmera e microfone. Variáveis úteis:

- `AIRO_ENGINE=simulated`: força o motor simulado mesmo nesse build.
- `AIRO_NO_DEVICES=1`: abre sem câmera nem microfone (não acende a luz da câmera).
- `AIRO_SCREENSHOT=arquivo.png`: salva a janela principal e fecha (use com `QT_QPA_PLATFORM=offscreen`
  para não abrir janela; as miniaturas da libobs aparecem na captura).
- `AIRO_SETTINGS=arquivo.ini`: guarda idioma e presets recentes nesse arquivo, sem mexer nas
  configurações reais do Airo.
- `--open=presets`, `--open=save-preset`, `--open=add-input[:Tipo]`, `--open=settings`,
  `--open=properties:<id>[:aba]`, `--open=main`: abre direto uma tela (sem `--open`, o Airo
  mostra a tela de presets quando nenhum abriu sozinho).
O preset `ci` compila em Release com avisos tratados como erro.

## Idiomas

O texto-fonte da interface é português do Brasil. O idioma é escolhido em **Configurações** (rodapé),
fica guardado e muda na hora, sem reiniciar. Só aparecem idiomas que tenham tradução.

Para adicionar um idioma (exemplo: inglês):

1. Acrescente `i18n/airo_en.ts` em `TS_FILES` no `qt_add_translations` do `CMakeLists.txt`
   (o inglês já está lá).
2. Gere ou atualize o arquivo com os textos atuais:
   `cmake --build --preset macos --target update_translations`
3. Traduza no Qt Linguist (`open -a Linguist i18n/airo_en.ts`) e marque cada texto como pronto.
4. Compile: o idioma aparece em Configurações.

Antes de entregar uma tela, rode `tools/check-i18n.sh`: acusa texto no QML sem `qsTr()`, roda o
`qmllint` e atualiza os arquivos de tradução.

## Estrutura

```
design/            mockup navegável (31 telas) e guia de estilo
docs/              arquitetura e roteiro
qml/               interface (Qt Quick), só apresentação
src/core/          domínio puro: Project, Input, InputKind, Group
src/engine/        interface Engine + SimulatedEngine (libobs na etapa 2)
src/models/        modelos de lista para o QML: inputs, abas, áudio
src/controllers/   regras: switcher, overlays, saídas, estatísticas
src/app/           AppController, raiz de composição exposta ao QML como `App`
tests/             testes QtTest com FakeEngine
i18n/              traduções (texto-fonte em pt_BR)
.claude/skills/    roteiros para implementar funcionalidades e telas
```

As regras de código estão em [CLAUDE.md](CLAUDE.md).

## Atalhos na tela de saída

- `Esc` fecha a saída em tela cheia.
