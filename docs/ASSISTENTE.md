# Assistente de IA (proposta)

Status: **beta, desligado por padrão** (Configurações › Assistente). Feito, com testes: cadastro
de ações, controlador, cliente da API da Claude, chave própria no cofre e o chat na tela (botão ✦
na lateral, janela flutuante, cartões de confirmação e de escolha). Falta: barra de comando
(⌘K), montagem do preset pela conversa, serviço do 4clip, voz e o conjunto de frases de avaliação. Este documento registra o que foi decidido com o dono do projeto e como a funcionalidade é
construída.

Protótipo clicável: [design/prototipos/assistente.html](../design/prototipos/assistente.html)
(abre direto no navegador; as respostas são roteirizadas, sem IA). Mockup:
[design/mockup/Assistant.dc.html](../design/mockup/Assistant.dc.html).

## O que é

Um chat dentro do 4clip. O operador escreve (ou fala) o que quer, e o assistente faz no app:

- "põe a câmera geral no preview e prepara um fade"
- "abre o hino 15 da Harpa Cristã e põe por cima da câmera", "agora o refrão"
- "começa a gravar e a transmitir"
- "hoje vamos transmitir o culto com duas câmeras, o áudio da interface, Meu Hinário e Bíblia,
  uma playlist com os solos e vídeos sobre a igreja" → monta o preset inteiro, conversando

O requisito do projeto vale aqui mais do que em qualquer lugar: **funcionar de forma confiável no
ao vivo, não ser uma demonstração.**

## Decisões tomadas

| Assunto | Decisão |
|---|---|
| Quem paga a IA | Por padrão, um **serviço do 4clip**. Nas configurações, o usuário pode colocar a **própria chave de API**. |
| Sem internet | O assistente **não funciona offline**. O painel avisa e o resto do 4clip segue igual: nada do switcher depende da IA. |
| Idiomas | **Português e inglês**, por enquanto. |
| Alcance | A v1 começa com poucas ações; com o tempo, mais coisas passam a ser controladas pela IA (ver [Cadastro de ações](#cadastro-de-ações)). |
| Conversa | Chat com **cartões clicáveis** (opções, listas, confirmação, resumo). O assistente pergunta quando há dúvida. |
| Interface | **Chat flutuante** por cima da tela, aberto e fechado pelo botão ✦ da lateral direita. Mais a **barra de comando** (⌘K / Ctrl+K) para pedidos rápidos ao vivo. |
| Voz | Prevista, com **apertar para falar**. Vem depois do texto. |

## Princípio: uma camada fina sobre o que já existe

O assistente **não mexe no estado do switcher**. Ele só traduz o texto em chamadas das funções
que o 4clip já tem, com nome, parâmetros validados e permissão: as mesmas da API
([API.md](API.md), `ApiFunctions`), que rodam pelos mesmos controladores dos botões e atalhos.

- A IA escolhe **qual função** e **com quais parâmetros**. Quem valida e executa é o C++.
- Input que não existe, parâmetro inválido ou função sem permissão falham como falhariam vindos
  de um Stream Deck. O pior caso de um erro de interpretação é uma ação válida errada, e é para
  isso que existem a confirmação e o modo prévia.
- A IA nunca escreve arquivo de preset, nunca recebe nem devolve chaves de transmissão e nunca
  decide sozinha o que vai ao ar.

## Cadastro de ações

A execução continua num lugar só: `ApiFunctions`, usada por API, atalhos e assistente, com nome,
parâmetros validados e permissão. O assistente acrescenta, em `src/assistant/ActionCatalog`, para
cada ação que expõe:

- **formato dos parâmetros** (tipo, obrigatório), de onde sai a ferramenta da IA com esquema
  estrito;
- **nível de risco**, de onde sai a regra de confirmação.

Cada linha do catálogo aponta para uma função da API, e um teste confere que a função existe e
que o assistente tem a permissão dela. Assim a lista do assistente cresce aos poucos, sem mexer
nas funções.

| Nível | Exemplos | No assistente |
|---|---|---|
| Lê | `state`, `HymnSearch` | roda direto |
| Prepara | `PreviewInput`, `HymnQueueAdd`, `BibleQueueAdd` | roda direto (nada muda no ar) |
| Navega no que já está no ar | `HymnNext`, `HymnStanza`, `NextItem`, `FirstItem` | roda direto, como a seta do teclado |
| Vai ao ar | `Cut`, `Fade`, `OverlayInput1In`, `FadeToBlack`, `HymnOpen`, `BibleOpen`, `StartRecording`, `StartStreaming` | **cartão de confirmação** |
| Para algo | `StopStreaming`, `StopRecording`, `StopMultiCorder` | **confirmação em vermelho**, sempre |

`HymnOpen` e `BibleOpen` ficam em "vai ao ar": se o Hinário ou a Bíblia já estão no ar, abrir
troca a letra na hora. Para preparar sem mostrar, a IA usa a fila (`HymnQueueAdd`,
`BibleQueueAdd`).
Quando houver centenas de ações, a API da Claude tem busca de ferramentas (carrega só as que
servem para o pedido).

O assistente chama `execute()` dentro do processo, sem passar pela rede, com um **conjunto de
permissões próprio** (`ApiPermissions`), configurável.

**Lacuna conhecida:** a API não cria inputs nem troca o texto de um Título. "Cria um lower third
com o nome do pastor" precisa antes de funções como `SetText` / `AddTitle` (com teste), e só
depois entra no assistente.

## Confirmação e modo prévia

- O padrão é **montar no preview**: o assistente prepara (preview, transição, hino aberto) e o
  operador corta, no botão, no T-bar ou no Executar do cartão.
- O cartão de confirmação diz por extenso o que vai acontecer: "Fade para Câmera Geral · 500 ms".
- Cartão respondido fica travado e mostra o resultado (Executado / Cancelado).
- Fechar o chat com uma confirmação pendente acende um selo vermelho no botão ✦ da lateral.
- A API pula a confirmação ao parar gravação ou transmissão (quem integra já decidiu). **O
  assistente nunca pula.**

## Conversa com cartões

A IA não desenha a tela. Ela usa ferramentas de conversa com formato fixo, e o controlador
transforma cada uma num item do modelo de mensagens:

| Cartão | Ferramenta (nome provisório) | Uso |
|---|---|---|
| Texto | resposta normal | respostas e perguntas abertas |
| Opções | `perguntar_opcoes` | uma escolha: entrada de áudio, destino, "nome ou posição?" |
| Lista com marcação | `perguntar_lista` | várias escolhas: câmeras, hinos para a fila, arquivos |
| Confirmação | gerado pelo controlador a partir do nível de risco | Executar / Cancelar |
| Resumo do preset | `propor_preset` | o que será criado, com pendências |
| Ação feita | gerado pelo controlador | "✓ PreviewInput · Câmera Geral" no histórico |

- **As opções vêm dos dados do 4clip**, com o id de cada coisa (aparelho, input, hinário). O
  clique devolve o id à conversa. Opção que não existe no 4clip é descartada antes de aparecer.
- O operador pode responder escrevendo em vez de clicar.
- Só perguntar quando há ambiguidade real ou falta algo sem padrão razoável. O resto segue o
  padrão e aparece no resumo, onde dá para mudar.
- A conversa guarda o contexto: depois de "abre o hino 15", "agora o refrão" funciona.

## Montar o preset pela conversa

1. O operador descreve o evento.
2. A IA conversa (câmeras, áudio, pastas, destino) e devolve um **plano** em JSON num formato
   fixo (`PresetPlan`): modelo base ("Igreja"), inputs, canais de áudio, listas, transmissão.
3. `PresetPlanBuilder`, no domínio (`src/core`, sem Qt de interface), confere o plano e monta o
   `Project` com as mesmas peças dos modelos de evento (`TemplateParts`: `systemCamera`,
   `camera`, `lowerThird`, `video`, `microphone`...). O que estiver fora do formato é recusado.
4. A tela mostra o resumo com as **pendências**. O preset só é criado quando o operador clica em
   "Criar preset". Nada vai ao ar e nada começa a transmitir.

O que a IA não sabe e como resolver:

- **Aparelhos:** o 4clip manda só os nomes dos aparelhos conectados (`InputsController::devices`).
- **Arquivos:** a IA não vê o disco. A lista é criada vazia, com pendência, ou recebe só os
  **nomes** dos arquivos de uma pasta que o operador escolher.
- **Chave de transmissão:** nunca passa pela IA. Fica pendente e é colada direto no cofre.

Partir de um modelo existente e aplicar ajustes deixa o resultado mais previsível que montar
do zero.

## Interface

Referência visual: o protótipo e o mockup.

- **Botão ✦ na lateral direita** abre e fecha o chat. Não há bolha flutuante.
- **Chat flutuante** no canto inferior direito, por cima de tudo, inclusive dos monitores. A
  grade e os monitores não mudam de tamanho. Dá para **arrastar pelo cabeçalho** para descobrir
  o que estiver por baixo.
- **Barra de comando** (⌘K / Ctrl+K, ou o botão "Comando" no topo; ainda não feita): uma linha
  no rodapé para pedidos rápidos. O cartão aparece logo acima e a barra some depois de responder. Se o pedido
  for longo (montar o preset), a conversa passa para o chat.
- Composição: campo de texto, botão de microfone (desligado até a etapa da voz) e Enviar.
  Sugestões de pedidos acima do campo ficam para depois.
- O chat é uma janela própria sem moldura, sempre acima da principal. Um item QML por cima da
  janela não serviria: os monitores de vídeo são janelas nativas e ficariam por cima dele.
  Como bônus, a janela pode ir para um segundo monitor.
- Sem chave, o chat mostra onde colocar (botão "Configurar" leva a Configurações › Assistente).
- Tudo em `qsTr()`, cores do `Theme`, botões `TButton`, alvos ≥ 36 px, `Accessible.name` no ✦,
  no microfone e no fechar.

## Voz

- A API da Claude recebe texto. A fala precisa de uma transcrição à parte (reconhecimento do
  sistema, que no macOS funciona em português, ou um serviço de transcrição) e, para responder
  falando, da síntese de voz do Qt (Qt TextToSpeech).
- **Apertar para falar** (segurar uma tecla, o botão ou um botão do controlador MIDI). Microfone
  sempre aberto no meio do culto, com música e caixa de som, capta coisa errada.
- O texto transcrito aparece antes de qualquer ação que vai ao ar.

## Privacidade

| Vai para a nuvem | Não vai |
|---|---|
| o pedido escrito ou transcrito | vídeo e áudio |
| o estado: nomes dos inputs, do projeto, dos canais, o que está no ar | chaves de transmissão, tokens, senhas |
| nomes dos aparelhos e, se o operador escolher uma pasta, nomes de arquivos | conteúdo dos arquivos |
| o nome digitado num lower third | URLs de inputs Navegador (filtrar do estado) |

O painel diz isso numa linha. A política de privacidade do serviço do 4clip precisa dizer o que
fica guardado e por quanto tempo.

## Chave e serviço

- **Chave própria:** guardada no cofre do sistema (`SecretStore`): Keychain no macOS,
  Gerenciador de Credenciais no Windows e Secret Service (libsecret) no Linux. Linux compilado
  sem libsecret guarda em memória (aviso no log) e a chave se perde a cada abertura. Os cofres do
  Windows e do Linux compilam no CI, mas ainda não foram conferidos num computador de verdade.
- **Serviço do 4clip:** como o código é aberto, um intermediário gratuito sem controle seria
  abusado. Precisa de conta ou registro do aparelho, limite de uso por conta, política de
  privacidade e alguém pagando a conta da Anthropic.

## Modelo, custo e latência

Valores de novembro de 2026 (preço por milhão de tokens, entrada / saída):

| Modelo | Preço | Uso |
|---|---|---|
| Claude Opus 5.5 (`claude-opus-5-5`) | US$ 4 / 20 | mais capaz; referência |
| Claude Haiku 5.5 (`claude-haiku-5-5`) | US$ 0,10 / 0,50 | mais rápido e barato |

- Com a lista de ferramentas e o estado em cache, um comando custa centavos de dólar no Opus e
  frações de centavo no Haiku. A escolha sai de **medir os dois** no conjunto de frases de teste.
- Latência de 1 a 5 segundos por pedido. Serve para "prepara o próximo", não para cortar no tempo
  da música: por isso o modo prévia.
- Como o cliente fala com a API (`ClaudeMessages`): não há SDK oficial para C++, então a chamada
  é por HTTP (`QNetworkAccessManager`, versão `2026-10-21`); ferramentas com `strict: true`;
  sem `tool_choice` forçado (recusado no Opus 5.5); `stop_reason: "refusal"` vira aviso; tempo
  limite de 45 s, e se estourar, "não respondeu" e nada roda.
- Histórico só por acréscimo: o Opus 5.5 guarda o raciocínio preso à conversa que o gerou, e
  recusa um histórico editado. Por isso o estado do 4clip vai num bloco do turno em que foi lido
  (nunca reescrito), a resposta volta exatamente como chegou, e o pedido manda
  `block_binding: drop_block` para o caso de as ferramentas mudarem no meio (plugin ligado):
  a API descarta o raciocínio antigo em vez de falhar.
- `fallbacks: "default"`: se o modelo recusar por engano, a API tenta outro na mesma chamada.
- Esforço `medium` (o padrão do modelo). Medir `low` no conjunto de frases: responde mais rápido.

## Camadas e classes

Segue o [ARCHITECTURE.md](ARCHITECTURE.md): regra no controlador, QML só mostra.

| Onde | Classe (nome provisório) | Responsabilidade |
|---|---|---|
| `src/assistant` | `ActionCatalog`, `AssistantAction` (feito) | formato dos parâmetros e nível de risco de cada ação, apontando para a função da API |
| `src/core` | `PresetPlan`, `PresetPlanBuilder` | plano do preset e montagem do `Project`, sem Qt de interface |
| `src/assistant` | `AiClient` (interface, feito) | manda a conversa, recebe texto e chamadas de ferramenta |
| `src/assistant` | `ClaudeAiClient`, `ClaudeMessages` (feito) | API Messages por HTTPS: formato do pedido, resposta, erros, tempo limite |
| `src/assistant` | `AssistantKey` (feito) | a chave própria no cofre do sistema |
| | `ClaudeAiClient` | implementação real por HTTP, serviço do 4clip ou chave própria |
| `src/assistant` | `AssistantCalls` (feito) | ferramentas de uma resposta: roda direto ou para no cartão, pelo nível de risco |
| `src/controllers` | `AssistantController` (feito) | conversa e idas e voltas com a IA; executa por `ApiFunctions` via `AssistantCalls` |
| `src/models` | `AssistantMessagesModel` (feito) | mensagens e cartões para o QML (papel `kind` por tipo) |
| `qml/` | `AssistantPanel.qml`, `AssistantCommandBar.qml`, um delegate por cartão | só apresentação |

`AppController` só cria e liga. Nenhuma regra do assistente no QML nem no motor.

## Testes

- `AssistantController` com `FakeEngine` e um **`FakeAiClient`** que devolve chamadas prontas,
  inclusive erradas: input que não existe, parâmetro inválido, ação de risco sem confirmação,
  opção que não existe no 4clip, resposta fora do formato, tempo esgotado.
- `PresetPlanBuilder` com planos válidos e inválidos.
- **Conjunto de frases de avaliação** (umas 100, em português e inglês), cada uma com a chamada
  ou o plano esperado, rodado contra a IA de verdade antes de cada versão. Se o acerto não passar
  do patamar combinado, não lança.

## Etapas

1. **Cadastro de ações:** formato dos parâmetros e nível de risco na tabela de funções, com teste.
2. **`AssistantController` com `FakeAiClient`:** preview, overlays, Hinário e Bíblia, com
   confirmação e cartões.
3. **Preset pela conversa:** `PresetPlan`, `PresetPlanBuilder` e o resumo com pendências.
4. **Serviço do 4clip, chave própria** e cofre no Windows e no Linux.
5. **Chat flutuante e barra de comando** no QML, seguindo o mockup.
6. **Voz** com apertar para falar.

Em todas: conjunto de frases medido antes de liberar. Primeira versão como beta, desligada por
padrão.

## Fora da v1

- Cortar direto no program sem o operador (fica o modo prévia).
- Mexer no áudio pelo assistente.
- Criar ou editar inputs fora da montagem do preset, inclusive o lower third, até a API ter as
  funções.
- Voz.
- Funcionar offline.

## Em aberto

- Conta, limite de uso e custo do serviço do 4clip.
- Qual modelo, depois de medir.
- Qual transcrição de voz usar em cada sistema.
- Funções de Título na API (`SetText` / `AddTitle`).
