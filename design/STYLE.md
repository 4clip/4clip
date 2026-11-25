# Guia para as telas do mockup "4clip" (switcher estilo vMix, mais moderno)

Produto: switcher de vídeo ao vivo baseado na libobs, com fluxo e layout fiéis ao vMix, mas com visual escuro, moderno e limpo.
Público: igrejas brasileiras, operadas por voluntários. **Usabilidade acima de tudo**: rótulos claros em português do Brasil, dicas no ícone "i" ao lado do rótulo (tooltip ao passar o mouse; embaixo do campo só estado, como erro ou nada encontrado), valores padrão sensatos, ação principal sempre óbvia (canto inferior direito), nada de jargão sem explicação.
Nome do produto: **4clip** (masculino: "o 4clip"; marca em `design/logo/fourclip-*.svg`). Projeto de exemplo aberto: **"Culto de domingo"** (1080p30).

Referências de código prontas (LEIA as duas antes de escrever, copie o estilo):
- `<ROOT>/project/Main.dc.html` (tela principal)
- `<ROOT>/project/Properties.dc.html` (painel lateral de propriedades, com abas, toggles, sliders)

## Formato do arquivo (.dc.html) — regras que quebram em silêncio

Esqueleto obrigatório:

```html
<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<title>Título curto da tela</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&amp;family=JetBrains+Mono:wght@500;600&amp;display=swap" rel="stylesheet">
<style>
body{margin:0;background:#0B0C0F}
a{color:#8AB4FF}a:hover{color:#B5CEFF}
button{font-family:inherit;cursor:pointer}
button:hover{filter:brightness(1.18)}
button:focus-visible,input:focus-visible,select:focus-visible,textarea:focus-visible,a:focus-visible{outline:2px solid #8AB4FF;outline-offset:2px}
</style>
</helmet>
<div style="width: Wpx; height: Hpx; box-sizing: border-box; ...">  <!-- raiz com tamanho FIXO W×H -->
  ...
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{"$preview":{"width":W,"height":H}}'>
class Component extends DCLogic {
  constructor(props) { super(props); this.state = { /* ... */ }; }
  renderVals() { return { /* ... */ }; }
}
</script>
</body>
</html>
```

- Mantenha a linha `<script src="./support.js"></script>` EXATAMENTE assim.
- Feche todo elemento não-void, aspas em todo atributo. `<svg>` filhos também fechados (`<path ...></path>`).
- `{{hole}}` é SÓ lookup com pontos (`{{item.name}}`), nunca expressão (`{{a+b}}`, `{{!x}}` falham). Calcule tudo em `renderVals()`.
- Eventos: `onClick="{{fn}}"`, `onChange="{{fn}}"` com função retornada de `renderVals()`. Handlers por item: monte no `.map()` dentro de `renderVals()`.
- Condicional: `<sc-if value="{{cond}}" hint-placeholder-val="{{true}}">…</sc-if>`. Repetição: `<sc-for list="{{items}}" as="item" hint-placeholder-count="3">…</sc-for>` (sempre com os `hint-*`).
- Estilos inline (`style="..."`). Em style, buracos só para valores que mudam por estado (`background: {{item.bg}}`). Cores estáticas literais inline.
- Todo UI em markup; nada de innerHTML/appendChild. JS clássico, sem import/export, `class Component extends DCLogic`.
- Sem rede, exceto o link do Google Fonts acima. Sem imagens externas: miniaturas e previews são blocos coloridos com ícone SVG inline (traço, `stroke="currentColor"`, `aria-hidden="true"`). Nunca emoji.
- Sem `<iframe>`, `<object>`, `<embed>`, sem handlers globais de teclado.
- `data-props` com aspas simples. Só `$preview` (não crie tweaks).
- Acessibilidade: `<button>` reais, `<input>`/`<select>`/`<textarea>` reais dentro de `<label>` com texto; `aria-label` em botão só-ícone; toggles são `<button aria-pressed="{{x.on}}">`. Contraste de texto ≥ 4.5:1 (use as cores abaixo, que passam). Alvos clicáveis principais ≥ 36–44px de altura.
- Inputs controlados: `value="{{v}}" onChange="{{setV}}"`. Para campos que não precisam mudar, use `value="..." readonly` ou só `placeholder`. Checkbox/toggle: prefira o botão toggle com `aria-pressed` (padrão do Properties.dc.html).
- Links entre telas (protótipo): `<a href="AddCamera.dc.html" style="...estilo de botão...">Texto</a>` — o `<a>` é o próprio botão; NUNCA `<button>` dentro de `<a>`. Só linke para arquivos que existem na lista abaixo.
- Nada de lorem ipsum, nem estatísticas inventadas fora do contexto. Dados que o usuário precisa preencher ficam como `[SEU-PAINEL]`, `[CHAVE-DE-TRANSMISSÃO]` etc. Letras de hinos e versículos: NUNCA texto real; use `[Primeira linha da estrofe]`, `[Texto do versículo]`.
- Idioma: português do Brasil, com acentos (UTF-8 direto, sem entidades).

## Paleta e tipografia

- Fundo da janela: `#0B0C0F`. Painel/superfície: `#14161B` (borda `#23262E`). Cartão: `#1A1D23` (borda `#262A33`). Campo: `#0E1013` (borda `#333844`). Botão secundário: fundo `#1E2128`, borda `#333844`.
- Texto: `#E6E8EC`; secundário `#9BA1AC`; terciário `#7D8490` (só ≥ 12px); texto em botão `#C9CDD4`.
- Destaque (acento): `#4F8BFF`; acento sobre fundo escuro (texto): `#8AB4FF` / `#B5CEFF`; selecionado: fundo `#17233D` + borda `#4F8BFF`.
- Botão primário: fundo `#3B6FE0`, texto `#FFFFFF`, sem borda (contraste ok).
- Program/ao vivo: `#F04438` (borda/ponto), etiqueta com texto branco usa `#C8261B`. Preview: `#22C55E`, etiqueta `#15803D`. Sucesso texto `#4ADE80`. Aviso: `#EAB308` (texto `#FACC15`). Perigo: fundo `#2A1717`, borda `#5A2A2A`, texto `#FFB4AB`.
- Fonte: Inter; números/código/URLs: 'JetBrains Mono'. Tamanhos: corpo 13px; secundário 11.5–12px; rótulo de seção 11px 700 letter-spacing 1.2px MAIÚSCULAS cor `#9BA1AC`; título de janela 16–18px 600.
- Raios: janela 12px, cartão 9px, botão/campo 7–8px. Espaçamento: múltiplos de 4.
- Sem gradientes decorativos, sem cartões com borda lateral colorida, sem emoji.

## Temas: escuro e claro

O mockup é desenhado no tema **escuro** (a paleta acima). O app também tem o tema **claro** e a opção
**Do sistema** (segue o modo claro/escuro do macOS e troca junto com ele), escolhidos em
Configurações › Geral › Tema. A escolha é deste computador (`App.preferences.theme`, chave
`preferences/theme`) e vale na hora, sem reiniciar.

- No QML, cor só por `Theme.<token>`. Os dois temas têm os mesmos tokens: os nomes em
  `qml/ThemePalette.qml`, os valores em `qml/DarkPalette.qml` e `qml/LightPalette.qml`, e o alias
  em `qml/Theme.qml`; token novo entra nos quatro. Hex solto fora do Theme e das paletas não passa
  na revisão (`grep -rn "#[0-9A-Fa-f]\{6\}" qml/*.qml`).
- **Vídeo continua escuro nos dois temas**: fundo de monitor, miniatura, multiview e saída em tela
  cheia usam `Theme.video` (preto) e o que fica sobre o quadro usa `videoOverlay*` e `videoText`.
- **Estados do switcher** mantêm o significado: program/ao vivo vermelho, preview verde, aviso
  âmbar, perigo vermelho. No claro os tons são mais fechados para o texto passar no contraste.
- Texto sobre `primary`, `accent` e etiquetas program/preview: `textOnPrimary` (branco nos dois).
  Texto sobre `selected`: `selectedText`. Véu de hover: `hoverTint` com `opacity`.
- Tokens de vídeo (`video`, `videoText`, `videoLabel`, `videoTextSecondary`, `videoOverlay`,
  `videoFrame`, `videoAccent`…) são fixos: o que fica sobre o quadro nunca usa `text`, `window`
  ou `accent` da interface, senão some no tema claro e a saída muda com o tema do operador.
- Nome de token não pode começar com `on` + maiúscula (`onPrimary`): o QML lê como tratador
  de sinal e a cor vira preta. Por isso `textOnPrimary`.

### Paleta clara

- Fundo da janela `#E9ECF1`; painel `#F6F7F9` (borda `#D3D8E0`); cartão e campo `#FFFFFF`
  (borda do campo `#868D9A`); botão secundário `#EEF0F4`; moldura `#DFE3E9`.
- Texto `#12151A`; secundário `#454C58`; terciário `#565D6A`; texto em botão `#262B33`.
- Acento `#2563EB` (texto `#1D4ED8` / `#1E3A8A`); selecionado `#DCE6FB` com texto `#0F2A66`;
  primário `#2563EB` com texto branco.
- Program `#C81E1E` (etiqueta `#C8261B`), preview `#16A34A` (etiqueta `#15803D`), sucesso
  `#166534`, aviso `#8A5A00` (texto `#734700`, faixa `#FEF3C7`), perigo texto `#A3211A` sobre
  `#FDECEA`.

### Contraste conferido (WCAG 2.1, texto ≥ 4,5:1; contorno de controle ≥ 3:1)

Pior caso de cada texto entre janela, painel, cartão, campo, botão e moldura:

| Token | Escuro | Claro |
|---|---|---|
| text | 13,13 | 14,20 |
| textSecondary | 6,20 | 6,71 |
| textTertiary | 4,28 (só ≥ 12 px, sobre botão) | 5,14 |
| textButton | 10,10 | 11,05 |
| accentText | 7,71 | 5,20 |
| accentTextStrong | 10,16 | 8,04 |
| success | 9,25 | 5,54 |
| warning | 8,40 | 4,60 |
| warningText | 10,52 | 6,20 |
| dangerText | 9,49 | 5,84 |

Pares específicos (claro): branco sobre primário 5,17; branco sobre etiqueta program 5,60 e
preview 5,02; `selectedText` sobre `selected` 10,86; `liveText` sobre `dangerBg` 7,80;
`warningText` sobre `warningBg` 7,17; `success` sobre `successBg` 6,10; `chipActiveText` sobre
`chipActive` 8,04. Contornos (claro): borda do campo 3,34; interruptor desligado 3,11; preview
sobre painel 3,07; program sobre painel 5,35. O escuro é o tema original, sem mudança de cor.

## Shells (cascas) padrão

### A) Diálogo "Adicionar input" — 1120×760
Janela única (raiz 1120×760, fundo `#14161B`, borda `#23262E`, raio 12px, overflow hidden), colunas:
1. **Barra de título** (altura ~56px, borda inferior): "Adicionar input" + subtítulo do tipo; botão fechar (X) à direita.
2. **Trilho esquerdo** (largura 220px, fundo `#101216`, borda direita): busca no topo + lista de tipos agrupada por categoria, cada item com ícone + nome. Item do tipo atual selecionado (fundo `#17233D`, texto branco, borda esquerda NÃO — use fundo e ícone em acento). Cada item é `<a href="ArquivoDoTipo.dc.html">` estilizado (todos os tipos têm tela, ver lista).
   Categorias e itens (nesta ordem):
   - CÂMERAS E CAPTURA: Câmera (AddCamera), Captura de tela (AddScreen), NDI / SRT / Stream (AddNetwork)
   - MÍDIA: Vídeo e áudio (AddVideo), Imagem e cor (AddImage), Lista / Playlist (AddList)
   - APRESENTAÇÃO: Slides PDF / PowerPoint (AddSlides), Título e lower third (AddTitle), Navegador (AddBrowser)
   - ~~IGREJA: Hinário (AddHymnal), Bíblia (AddBible)~~ — fora do 4clip: hinário e bíblia vêm por plugin (Meu Hinário). As telas AddHymnal, AddBible e MobileHymnal ficam só como referência.
   - PLUGINS: Placar (AddScoreboard) — tipo do plugin Placar, que vem com o 4clip; a aba dele no painel de propriedades é ScoreboardTab e a janela de operação, ScoreboardControl.
   - Topo do trilho: "Todos os tipos" → AddInput.dc.html
3. **Área central**: formulário do tipo (seções com rótulos, dicas, padrões).
4. **Coluna direita** (largura ~300px): **preview ao vivo** 16:9 do input, informações (resolução, fps, áudio), e opções comuns: "Nome do input", "Adicionar à aba" (select: Todos, Câmeras, Louvor, Palavra, Avisos), "Mandar direto para o preview" (toggle).
5. **Rodapé** (altura ~64px, borda superior): dica à esquerda; à direita "Cancelar" (secundário) e **"Adicionar input"** (primário).

### B) Janela "Configurações" — 1280×820
Raiz 1280×820, mesmo estilo de janela. Barra de título "Configurações" + busca de configuração + fechar. Navegação lateral (240px) com itens (cada um `<a href>` quando há tela; senão `<button>`):
Geral → SettingsGeneral, Vídeo e saída → SettingsGeneral (mesma), Áudio → SettingsAudio, Transmissão → Streaming, Contas conectadas → YouTubeConnect, Gravação → Recording, Saídas externas e multiview → Outputs, Atalhos e controladores → Shortcuts, Webhooks → Webhooks, API e WebSocket → ApiWebsocket, Abas de inputs → TabsManage, Presets → PresetsHome.
Item atual selecionado. Conteúdo à direita rolável com seções em cartões. Rodapé: "Restaurar padrões" à esquerda; "Cancelar" e **"Salvar"** à direita (ou "Alterações aplicadas automaticamente" quando fizer sentido).

### C) Diálogo pequeno — 720×620
Para salvar preset e gerenciar abas: janela com título, conteúdo, rodapé com ações.

### D) App mobile (controle remoto) — 390×844
Raiz 390×844, fundo `#0B0C0F`. SEM barra de status falsa do sistema. Barra superior do app com nome do projeto conectado + indicador de conexão; barra de navegação inferior com 4 abas: Inputs (MobileInputs), Áudio (MobileAudio), Hinário (MobileHymnal), Conexão (MobileConnect) — cada uma `<a href>`. Alvos de toque ≥ 44px.

## Mapa completo de arquivos (para links)

Main, Properties, AddInput, AddCamera, AddScreen, AddNetwork, AddVideo, AddImage, AddList, AddSlides, AddTitle, AddBrowser, AddHymnal, AddBible, AddScoreboard, ScoreboardTab, ScoreboardControl, SettingsGeneral, SettingsAudio, Streaming, YouTubeConnect, Recording, Outputs, Shortcuts, Webhooks, WebhookNew, ApiWebsocket, TabsManage, PresetsHome, PresetSave, MobileConnect, MobileInputs, MobileAudio, MobileHymnal  (todos `.dc.html`, mesma pasta).

## Regras de trabalho

- Escreva SOMENTE os arquivos que te foram atribuídos, em `<ROOT>/project/<Nome>.dc.html`, com a ferramenta Write. Um arquivo por vez.
- NÃO mexa em `canvas.json`, `Main.dc.html`, `Properties.dc.html` nem em arquivos de outra frente. NÃO publique (sem ferramenta Artifact). NÃO renderize, NÃO abra navegador, NÃO rode scripts para verificar.
- Cada tela deve ser rica e realista (conteúdo de exemplo plausível para igreja), fiel ao que o vMix oferece naquela função, mas com usabilidade melhor. Deixe interativo o que for barato: abas internas, seleção de itens, toggles, sliders.
- Ao terminar, responda com a lista de arquivos escritos e, para cada um, 1 linha do que a tela mostra e 1 linha de decisão de usabilidade relevante.
