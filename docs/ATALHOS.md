# Atalhos de teclado e controladores MIDI

Os atalhos de teclado valem com a janela do 4clip (principal ou telão) em primeiro plano. Não disparam:

- enquanto você digita num campo de texto (a não ser que tenham ⌘ ou ⌃);
- com um diálogo aberto (Configurações, propriedades, presets…);
- quando um botão ou a T-bar tem o foco do teclado (pelo Tab): nesse caso Espaço, Enter, setas e
  Esc ficam com o controle.

Na tela principal, aperte **?** para ver a lista dos atalhos que valem agora. Pads MIDI: veja
"Pads e controladores MIDI" abaixo. Para mudar, use
**Configurações › Atalhos e controladores**.

## Atalhos de fábrica

No Windows e no Linux, troque ⌘ por Ctrl e ⌃ por Meta (tecla Windows).

| Tecla | Função | Alvo |
|---|---|---|
| Espaço | CUT | troca preview e program na hora |
| Enter | Quick Play | o preview vai ao ar com a transição padrão (o 1º botão de transição) ou com a transição própria do input |
| 1 … 9 | Input no preview | 1º … 9º input da grade |
| ⌘1 … ⌘9 | Input direto no ar | 1º … 9º input da grade |
| ⌃1 … ⌃4 | Overlay liga/desliga | overlay 1 … 4, com o input do preview |
| → / ← | Próximo / anterior item ou página | o que está no ar (lista, slides) |
| Home | Reiniciar (primeiro item ou página) | o que está no ar: lista, slides ou a primeira tela do Hinário |
| B | FTB (tela preta) | aperte de novo para voltar |
| ⌘⇧R | Gravar / parar | parar pede confirmação |
| ⌘⇧L | Transmitir / encerrar | encerrar pede confirmação |
| ? | Mostrar os atalhos | |
| F9 | Salvar replay | os últimos segundos do program (com o replay ligado em Configurações › Gravação) |

Os números seguem a ordem da grade na aba **Todos**, não a aba aberta.

## Funções disponíveis

Além das de fábrica, um atalho novo pode:

- rodar uma **transição** específica com o preview: um dos 4 botões de transição, pelo nome que
  aparece no painel (`Fade`, `Wipe`, `Stinger 2`...). Quando dois botões têm o mesmo tipo, eles
  são numerados; um atalho gravado antes com só o tipo (`Stinger`) roda o primeiro deles. O
  atalho guarda o nome: se o botão mudar de tipo em Configurações › Transições, o atalho que
  usava o nome antigo não faz nada até ser editado;
- levar um input **ao ar com Quick Play**;
- apontar para um **input específico** em vez da posição na grade;
- **ligar/desligar o MultiCorder** (sem tecla de fábrica; parar pede confirmação, como a gravação).

F9 só vem nos atalhos de fábrica: quem já tinha mudado os atalhos gerais antes desta versão
acrescenta "Salvar replay" em **Configurações › Atalhos** (ou usa **Restaurar padrões**).

## Gerais e “só neste preset”

- **Gerais** ficam guardados neste computador e valem em qualquer preset.
- **Só neste preset** vão no arquivo `.4clip` e só valem com ele aberto. Atalho que aponta para um
  input específico é sempre do preset.
- Com as mesmas teclas nos dois, o do preset vale. A tela avisa o conflito.

**Restaurar padrões** volta os gerais aos de fábrica; os do preset ficam como estão.

## Pads e controladores MIDI

Qualquer controlador MIDI USB (APC mini, Launchpad, nanoKONTROL, pedal de teclado…) dispara as
mesmas funções das teclas. Para ligar um pad:

1. Conecte o aparelho. Ele aparece em **Configurações › Atalhos e controladores**, em
   **Controladores detectados** (se não aparecer, clique em **Procurar dispositivos**).
2. Clique em **+ Novo atalho** (ou edite um atalho) e, com "Pressione uma tecla ou toque um pad…"
   na tela, toque o pad.
3. Escolha a função e o alvo e salve.

- O atalho guarda o aparelho, o canal e a nota (ou o CC): o mesmo pad em outro aparelho não
  dispara nada. A tela mostra, por exemplo, "APC mini mk2 · nota C3 (canal 1)", com o dó central
  (nota 60) em C3.
- Notas disparam ao apertar (soltar não faz nada). Botões que mandam CC disparam quando o valor
  passa da metade; um fader ou knob ligado a um atalho dispara uma vez a cada subida pela metade.
- Os pads valem mesmo com o 4clip em segundo plano, mas não com um diálogo aberto (a gravação de
  um pad novo continua valendo).
- Conflito, "Gerais" e "Só neste preset" funcionam como nas teclas.
- Desconectou o aparelho? Os atalhos dele continuam salvos e o aparelho aparece como
  **Desconectado** na lista. Ao conectar de novo, o 4clip reconecta sozinho e os pads voltam a valer.
- Por enquanto só no macOS. Stream Deck e X-keys entram numa próxima etapa (etapa 5), ligados às
  mesmas funções.
