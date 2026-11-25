---
name: fourclip-qml-screen
description: Como escrever ou alterar telas e componentes QML do 4clip fiéis ao mockup (design/mockup) e ao tema escuro — Theme, TButton, TFader, required properties, qsTr, acessibilidade e o que nunca colocar no QML. Use ao criar diálogos (adicionar input, configurações, presets), painéis ou qualquer componente visual.
---

# Telas QML do 4clip

## Antes de escrever

1. Abra a tela de referência em `design/mockup/<Tela>.dc.html` e `design/STYLE.md`. O app deve
   ser fiel ao mockup em layout, textos e estados; diferenças precisam de motivo.
2. Veja os componentes que já existem em `qml/` e reutilize-os (`TButton`, `TFader`, `MonitorPanel`,
   `VideoView`, `ProgramComposite`). Não duplique um componente para mudar uma cor: use as
   propriedades (`fill`, `stroke`, `ink`, `subtitle`).

## Regras

- **Cores e medidas só de `Theme`.** Se faltar um token, acrescente em `qml/Theme.qml` com o valor
  do `design/STYLE.md`.
- **Sem estado de negócio no QML.** Leia de `App.<controlador>` e chame `Q_INVOKABLE`. Nada de
  `property int programId` local ou lógica "se isso então vai ao ar".
- **Delegates com `required property`** nomeadas como os papéis do modelo; nada de `model.x`.
- **Textos com `qsTr()`** e `.arg()` para valores; plural com `%n`. Marca "4clip" e dados do
  usuário ficam fora de `qsTr`.
- **Idioma ao vivo:** não guarde texto traduzido em propriedade fixa; o operador troca o idioma
  em Ajustes e a tela muda sem reiniciar. Rode `tools/check-i18n.sh` ao terminar.
- **`pragma ComponentBehavior: Bound`** em arquivos com delegates ou `component` internos.
- **Acessibilidade:** `Accessible.name` em todo botão sem texto claro; foco visível (o `TButton`
  já desenha); alvos principais ≥ 36 px.
- **Não implementado ainda:** `enabled: false` + comentário `// etapa N`. Nunca um clique vazio.
- **Layouts:** `RowLayout`/`ColumnLayout` com `Layout.*`; evite tamanhos fixos fora de controles
  pequenos. Telas grandes do mockup têm tamanho de referência, mas a janela real redimensiona.
- **Diálogos** (adicionar input, configurações): seguir as cascas A/B/C do `design/STYLE.md`
  (título, trilho lateral, conteúdo, rodapé com ação principal à direita).
- **Vídeo:** três camadas, nesta ordem de baixo para cima:
  `VideoView` (placeholder do motor simulado), `ThumbnailView` (quadro real pequeno, item QML
  comum) e, só onde precisa de 30 fps, `VideoSurface` (janela nativa). Use `VideoSurface` só
  em áreas fixas e grandes (monitores, telão): por ser nativa, ela não rola, não é recortada e
  cobre tudo o que o QML desenhar por cima. Em grades e listas roláveis, use `ThumbnailView`.
  Os dois recebem `target: VideoTarget.Program / Preview / Input`.
- **Diálogos, painéis e popups da janela principal** declaram `ModalTracker { watched: <id> }`.
  Enquanto algum estiver aberto, `ModalState.active` suspende as `VideoSurface` (que ficariam
  por cima do diálogo) e a miniatura aparece no lugar.
- **Dicas de campo:** explicação ("para que serve", "como exportar") vai no ícone `InfoTip`
  (um "i" redondo; o texto aparece ao passar o mouse ou com foco pelo Tab), via a propriedade
  `info` de `FormField`, `FormSection` e `TSwitchRow`. Texto embaixo do campo (`status` do
  `FormField`) é só para **estado** que o operador precisa ver sem procurar: nada encontrado,
  contagem, erro (`statusIsWarning: true`). Exemplo de formato vira `placeholderText`.

## Registrar e conferir

1. Arquivo novo em `QML_FILES` do `CMakeLists.txt`.
2. Compile e rode: `cmake --build --preset macos && open build/macos/4clip.app`.
3. Compare lado a lado com o mockup e ajuste espaçamentos e estados (hover, foco, desabilitado,
   program/preview).
