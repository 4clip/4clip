# 4clip — regras do projeto

Switcher de vídeo ao vivo para igrejas, com fluxo do vMix e motor libobs. C++20, Qt 6.8+, QML.
O projeto é novo e vai crescer muito (libobs, presets, API, app mobile, plugins como o do Meu Hinário).
**Cada mudança precisa deixar o código mais fácil de estender, nunca mais difícil.**

Leia antes de mexer: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Referência visual de toda tela:
[design/mockup](design/mockup) (31 telas) e [design/STYLE.md](design/STYLE.md).

## Camadas e dependências (não quebre)

```
qml/  ──►  App (src/app)  ──►  controllers/  ──►  Engine (interface)  ◄──  SimulatedEngine / ObsEngine
                 │                  │
                 └──► models/ ◄─────┘          core/ (domínio puro) é usado por todas
```

- `src/core/`: domínio puro (`Project`, `Input`, `InputKind`, `Group`). Sem QObject, sem QML, sem motor.
- `src/engine/`: `Engine` é a única porta para vídeo/áudio. Nenhuma regra de negócio no motor;
  ele executa comandos e emite sinais. Código da libobs **só** dentro de `ObsEngine`.
- `src/models/`: `QAbstractListModel` para listas exibidas no QML. Mudanças com `dataChanged`
  e os papéis exatos que mudaram; nunca `beginResetModel` para alterar um item só.
- `src/controllers/`: uma responsabilidade por controlador (switcher, overlays, saídas, stats).
  Regras do switcher (o que vai ao ar, quando) moram aqui e têm teste.
- `src/app/AppController`: raiz de composição exposta como singleton `App`. Só cria, liga e abre
  projetos. Se uma regra está indo parar nele, ela pertence a um controlador.
- `qml/`: apresentação. O QML lê propriedades e chama `Q_INVOKABLE`; **nunca** decide estado
  do switcher nem fala com o motor.

## Código limpo e tamanhos

Siga a skill `fourclip-clean-code` em todo código novo ou alterado: métodos pequenos (ideal até 20
linhas), classes pequenas (ideal até 200), uma responsabilidade por classe, dependências pelo
construtor e por interfaces, sem parâmetros `bool` que mudam comportamento. Os limites são
referência, não lei: passar deles exige motivo. `tools/size-report.sh` aponta o que passou.

## C++

- Namespace `fourclip`. Classes em PascalCase, um par `.h/.cpp` por classe, membros `m_`, constantes
  `PascalCase` (`OverlayChannelCount`), sem números mágicos soltos.
- Ids são `InputId` (nunca índice de linha); `NoInput` para vazio. Valide ids recebidos do QML.
- Strings: `QStringLiteral` / `QLatin1String`; texto visível com `tr()`. O build usa
  `QT_NO_CAST_FROM_ASCII`: conversão implícita de `const char*` não compila.
- Ownership explícito: filhos com parent Qt; ponteiros para objetos de outro dono em `QPointer`.
- Sinais `NOTIFY` só quando o valor muda de fato. Propriedades `CONSTANT` quando não mudam.
- Logs com categorias de `Logging.h` (`qCDebug(lcSwitcher)`), nunca `qDebug()` solto.
- Formatação: `.clang-format`. Análise: `.clang-tidy`. Sem avisos novos de compilação.

## QML

- Cores, fontes e raios só via `Theme` (nunca hex solto, exceto preto/branco puros).
- Botões são `TButton`, sliders verticais `TFader`. Componente novo reutilizável vira arquivo próprio
  e entra em `QML_FILES` no `CMakeLists.txt`.
- Delegates usam `required property` com os nomes dos papéis do modelo.
- Todo texto visível em `qsTr()`, com `.arg()` para valores (nunca concatenação). Nomes de marca
  ("4clip") e dados do usuário não passam por `qsTr`. O idioma muda ao vivo: texto traduzido no
  C++ e lido pelo QML precisa de NOTIFY ligado a `LanguageController::changed` (nunca CONSTANT);
  prefira traduzir no QML quando der.
- Arquivos com delegates ou `component` internos que usam ids de fora: `pragma ComponentBehavior: Bound`.
- `qmllint` sem avisos (`cmake --build --preset macos --target all_qmllint`).
- Tipos C++ em `Q_PROPERTY` sempre com o namespace (`fourclip::InputModel *`), senão o qmllint não os acha.
- Acessibilidade: botão só com ícone tem `Accessible.name`. Alvos clicáveis principais ≥ 36 px.
- Funcionalidade ainda não implementada fica `enabled: false` com comentário da etapa, nunca um
  botão que não faz nada.

## Testes

- Toda regra de controlador ou modelo tem teste em `tests/` (QtTest + `FakeEngine`).
- Bug corrigido ganha teste que falhava antes da correção.
- Rodar: `ctest --preset macos` (ou `ctest --test-dir build/macos --output-on-failure`).

## Build

```bash
cmake --preset macos
cmake --build --preset macos
ctest --test-dir build/macos --output-on-failure
open build/macos/4clip.app
```

## Definição de pronto

1. Compila sem avisos novos e `ctest` passa.
2. Respeita as camadas acima; nenhuma regra de negócio em QML, motor ou `AppController`.
   `tools/size-report.sh` sem itens novos em "QUEBRAR" (ou com o motivo explicado).
   `tools/check-i18n.sh` sem pendências (textos sem tradução, qmllint).
3. Testes cobrindo a regra nova.
4. Interface conferida com o mockup correspondente em `design/mockup`.
5. Textos em `qsTr()` e `docs/ARCHITECTURE.md` atualizado se a arquitetura mudou.

## Commits

- Mensagens em português, no imperativo ("Adiciona saída NDI").
- Nunca adicionar Claude, Anthropic ou qualquer agente de IA como coautor; sem `Co-authored-by`.
