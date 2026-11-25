---
name: fourclip-feature
description: Roteiro para implementar uma funcionalidade nova no 4clip (switcher Qt/QML/libobs) passando por todas as camadas na ordem certa — domínio, motor, modelo, controlador, App, QML, testes e docs. Use sempre que for adicionar ou mudar comportamento do switcher, um tipo de input, uma saída, uma integração (API, webhook) ou uma tela.
---

# Implementar uma funcionalidade no 4clip

Leia `CLAUDE.md` (regras e camadas) e `docs/ARCHITECTURE.md` antes de começar. Todo o código
segue a skill `fourclip-clean-code` (tamanhos e princípios); a de telas, `fourclip-qml-screen`.

## 1. Entender e localizar

1. Ache a tela correspondente em `design/mockup/*.dc.html` e liste o que o operador vê e faz.
2. Classifique cada parte da mudança na camada certa:
   - dado que vai para o preset → `src/core/Project.h` (e futuramente o serializer);
   - algo que o vídeo/áudio precisa executar → método novo em `src/engine/Engine.h`;
   - lista exibida → modelo em `src/models/`;
   - regra (quando, o quê, validações) → controlador em `src/controllers/`;
   - exibição → `qml/`.
3. Se a regra não cabe em nenhum controlador existente sem misturar responsabilidades,
   crie um controlador novo em vez de inflar um existente ou o `AppController`.

## 2. Implementar de dentro para fora

1. **Domínio** (`src/core`): tipos simples, sem QObject. Enums novos no fim (valores ficam gravados em presets).
2. **Motor**: declare o comando/sinal em `Engine` (com comentário do contrato), implemente no
   `SimulatedEngine` (comportamento plausível, sem regra de negócio) e no `tests/FakeEngine.h`
   (só registra a chamada). Quando existir `ObsEngine`, implemente lá também.
3. **Modelo**: papéis novos no enum `Role` + `roleNames()`; notifique só os papéis alterados.
4. **Controlador**: `Q_PROPERTY` com `NOTIFY` só quando muda; `Q_INVOKABLE` valida ids/índices
   vindos do QML e ignora comandos inválidos sem travar. Log com `qCDebug(lc...)`.
5. **App**: exponha o controlador como propriedade `CONSTANT` do `AppController`, com
   `Q_MOC_INCLUDE` do cabeçalho, e ligue-o ao motor no construtor.
6. **QML**: siga a skill `fourclip-qml-screen`.
7. Arquivos novos entram em `SOURCES`/`QML_FILES` do `CMakeLists.txt` (ordem alfabética por pasta).

## 3. Testar

- Teste em `tests/tst_<controlador>.cpp` usando `FakeEngine`; registre em `tests/CMakeLists.txt`
  com `fourclip_add_test(...)`.
- Cubra: caminho feliz, entrada inválida ignorada, comando durante estado ocupado (ex.: transição),
  sinais emitidos exatamente quando o valor muda.
- `cmake --build --preset macos && ctest --test-dir build/macos --output-on-failure`.

## 4. Fechar

- Rode `tools/size-report.sh` e o checklist da skill `fourclip-clean-code`.
- Rode a checagem de pronto do `CLAUDE.md`.
- Atualize `docs/ARCHITECTURE.md` se criou camada, controlador ou comando de motor novo.
- Diga ao usuário o que foi feito, o que foi testado e o que ficou para a próxima etapa.
