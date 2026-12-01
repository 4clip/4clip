# Padrão de vídeos do 4clip

Os vídeos de apresentação do 4clip são **100% animados em código** com o
[Remotion](https://www.remotion.dev), no estilo dos lançamentos do Flutter: uma interface
estilizada do 4clip faz a ação sozinha (cursor, cliques, cortes), com títulos curtos e trilha
própria. Não gravamos a tela.

O primeiro vídeo nesse padrão é o `4clip-explainer`, de novembro de 2026, que está na home de
4clip.io. Use-o como modelo: `~/4clip-conteudo/editor/src/explainer/`.
O segundo, `src/natal/` (cantata de Natal, 32 s), mostra a versão curta: os cartões já entram
prontos, sem o menu "+ Input", e o vídeo reusa `explainer/anim.ts`. É o melhor ponto de partida
para vídeos de 30 s.

**Por que não gravar a tela:** nas tentativas de gravação apareceram rosto, nome, pastas e
notificações, os cliques ficaram lentos e o resultado precisou de muitos cortes. A animação sai
limpa, igual em 16:9 e 9:16, e muda com uma linha de código.

---

## 1. Pastas

O projeto dos vídeos fica fora deste repositório, em `~/4clip-conteudo` (os caminhos relativos deste
documento partem de lá). Este documento é a referência versionada.

```
~/4clip-conteudo/
├── referencias/          vídeos de estilo, só para estudo (nada deles entra nos vídeos)
├── brutos/               gravações antigas de tela (não é mais o padrão)
├── imagens/              vídeos e fotos de apoio baixados (Pexels), no tamanho original
├── editor/               projeto Remotion
│   ├── src/
│   │   ├── Root.tsx      registra as composições (cada vídeo tem uma 16:9 e uma 9:16)
│   │   ├── theme.ts      cores e fonte do 4clip (design/STYLE.md)
│   │   └── explainer/    o vídeo modelo
│   │       ├── timeline.ts   roteiro: tempos (T), títulos (HEADLINES), letras (VERSES)
│   │       ├── anim.ts       pop, ramp, window01, track (todas as animações usam estes)
│   │       ├── Switcher.tsx  a interface estilizada do 4clip e o cursor
│   │       ├── Feeds.tsx     "câmeras" (vídeos de apoio) e a letra no rodapé
│   │       └── Explainer.tsx fundo, gancho, títulos, câmera virtual, rodapé, fecho, áudio, guias
│   ├── public/           o que o vídeo carrega: cam.mp4, louvor.mp4, hook.mp4, hook-v.mp4,
│   │                     logo.png, trilha.wav e sfx/*.wav
│   └── music/            trilha.py (trilha original) e sfx.py (efeitos de interface)
└── prontos/              vídeos finais renderizados
```

## 2. Ferramentas

- Node 20 ou mais novo (a máquina tem o 25), com `npm install` dentro de `editor/`.
- Remotion 4 (`remotion`, `@remotion/cli`, `@remotion/google-fonts`), React 18.
- `ffmpeg` e `ffprobe`, para preparar as imagens de apoio, otimizar e conferir.
- `python3`, só com a biblioteca padrão, para a trilha.

## 3. Formato

| Item | Padrão |
| --- | --- |
| Duração | cerca de 45 a 50 s (o modelo tem 48 s) |
| Quadros | 30 fps |
| Saídas | `Nome` em 1920×1080 (site, YouTube) e `NomeReel` em 1080×1920 (Reels, Shorts, TikTok), do **mesmo** componente com `vertical` |
| Abertura (gancho) | 0 a 3 s: **o resultado já no ar no primeiro quadro**: congregação em tela cheia, letra limpa no rodapé, marca "4clip" e selo "AO VIVO" com relógio no alto, título `HOOK` ("A letra certa, na hora certa.") com subtítulo. Aos ~2,5 s o quadro encolhe e dá lugar à interface. Nada de abrir com logo: quem não conhece a marca desliza a tela |
| Blocos | um passo por bloco, de 3,5 a 6 s, cada um com título (e subtítulo opcional) e a ação acontecendo na interface |
| Fecho | últimos ~4,6 s: logo, "Teste grátis por 15 dias", pílula "4clip.io" com brilho, "Mac · Windows · Linux" |
| Rodapé no 9:16 | "4clip.io · 15 dias grátis" durante os blocos, logo acima da faixa da legenda da plataforma |
| Área segura do 9:16 | nada importante nos 250 px do alto, nos 440 px de baixo e nos 140 px da direita (`SAFE_V`), que o Instagram, o TikTok e os Shorts cobrem com legenda, botões e perfil |
| Áudio | trilha de `trilha.py` com fade de entrada e saída, mais um efeito de interface em cada ação (`SFX`). Trilha baixa, com volume 0,4 no `Explainer.tsx`; os efeitos ficam em destaque. Saída final normalizada em −17 LUFS, pico em −1,5 dBTP |

## 4. Estilo visual

- **Cores e fonte** só de `theme.ts`: fundo `#0B0C0F`, painel `#14161B`, borda `#262A33`, azul de
  destaque `#4F8BFF`, verde de preview `#22C55E` e vermelho de program/ao vivo `#F04438`. A fonte é a
  Inter (400 a 800).
- **Fundo:** gradientes radiais azul, vermelho e verde que se movem devagar, com uma grade de pontos
  sumindo nas bordas (`Backdrop`).
- **Títulos:** palavra a palavra, com mola, subida e desfoque que somem (`pop`). Têm 64 px no 16:9 e
  84 px no 9:16. O subtítulo vem em azul claro, logo depois. Cada título sai subindo quando o próximo
  entra.
- **Interface:** é um desenho do 4clip, não uma captura. Tem preview à esquerda (borda verde),
  program à direita (borda vermelha), CUT, Fade e Wipe no meio, mixer à direita, cartões de input
  embaixo e a barra com "+ Input", "Gravar" e "Transmitir". O tally dos cartões segue a regra real:
  verde no preview, vermelho no ar.
- **Cursor:** anda por uma trilha de pontos (`track`) e "aperta" o botão no tempo do evento (`press`).
- **Câmera virtual:** zoom e enquadramento por pontos `{t, z, x, y}`. `CAM` é a do 16:9 e `CAM_V`, a do
  9:16, que fica mais perto da ação. No 9:16 o centro útil fica 70 px à esquerda e a janela pode
  parar a 140 px da borda direita, para a ação não cair sob os botões da plataforma. A janela nunca
  sobe por trás do título (limite `TOP`) e, ampliada, não deixa vão nas laterais.
- **Gancho (`Hook`):** vídeo de apoio em tela cheia com aproximação lenta (escala 1,04 → 1,10),
  gradiente escuro no alto e embaixo, a primeira estrofe (`VERSES[0]`) com o componente `Lyrics`,
  logo e "4clip" à esquerda e a pílula "AO VIVO" (ponto vermelho pulsando e relógio correndo) à
  direita. O título entra palavra a palavra com `pop(f, -0.12 + i*0.05, 14)`: o atraso negativo
  faz o primeiro quadro já ter texto, que é o que aparece na miniatura do feed. Na saída
  (`T.introEnd - 0.55` a `T.introEnd`) o quadro encolhe para 0,58 com desfoque, e a interface
  aparece por trás.
- **Movimento:** tudo usa `pop` (mola), `ramp` (bezier suave 0,65/0/0,35/1) ou `window01`
  (entra e sai). Não use `interpolate` linear solto, porque quebra o ritmo.

## 5. Texto (regras de copy)

- Diga **igreja**, nunca "templo". O público são igrejas: cultos e eventos.
- Fale de **clareza na transmissão ao vivo**: ver antes, cortar no tempo certo, a letra legível.
- Sem apelo a "voluntário leigo", sem destacar "em português" e sem expor fragilidades (como a
  falta de notarização).
- Títulos curtos, de no máximo ~6 palavras, no imperativo ou como benefício ("Adicione uma câmera",
  "Troque a estrofe com um clique"). O subtítulo diz o detalhe ("USB, placa de captura, NDI ou celular").
- A letra de hino mostrada precisa ser de domínio público ou do Meu Hinário com permissão. O modelo
  usa "Cristo tem amor por mim".
- O fecho é sempre "Teste grátis por 15 dias · 4clip.io".

## 6. Imagens de apoio (as "câmeras")

1. Baixe vídeos gratuitos do [Pexels](https://www.pexels.com) (Licença Pexels: uso comercial livre,
   sem atribuição obrigatória) para `imagens/`. Busque por igreja, louvor, Bíblia ou congregação, sem
   rostos em close e sem logos.
2. **Anote o link de cada um em `imagens/CREDITOS.md`** (arquivo, link do Pexels, autor). No site,
   o README de `4clip/site` cita o Pexels.
3. Prepare-os para o Remotion: 1280×720, 30 fps, sem áudio e com a duração do vídeo mais uma folga.
   Um vídeo curto entra em loop com `-stream_loop`:

```bash
cd ~/4clip-conteudo/editor/public
ffmpeg -y -i ../../imagens/biblia.mp4 -t 50 -vf "scale=1280:720,fps=30" -an -c:v libx264 -crf 20 -pix_fmt yuv420p cam.mp4
ffmpeg -y -stream_loop 9 -i ../../imagens/louvor.mp4 -t 50 -vf "scale=1280:720,fps=30" -an -c:v libx264 -crf 20 -pix_fmt yuv420p louvor.mp4
```

**Vídeo do gancho.** Um trecho de 4 s, em 1920×1080 e num recorte vertical próprio, para não
depender do `cover` do navegador cortar o que importa. Escolha um trecho sem rostos reconhecíveis
(o `congregacao-vertical.mp4` foi descartado por isso):

```bash
cd ~/4clip-conteudo/editor/public
ffmpeg -y -i ../../imagens/louvor.mp4 -t 4 -vf "scale=1920:1080,fps=30" -an -c:v libx264 -crf 18 -pix_fmt yuv420p hook.mp4
ffmpeg -y -i ../../imagens/louvor.mp4 -t 4 -vf "crop=1215:2160:1300:0,scale=1080:1920,fps=30" -an -c:v libx264 -crf 18 -pix_fmt yuv420p hook-v.mp4
```

O `crop` é largura:altura:x:y sobre o original em 4K; mude o `x` para enquadrar a cena.

`Feed` usa `OffthreadVideo` mudo. Todas as telas que mostram o mesmo vídeo ficam no mesmo ponto do
tempo, como num switcher de verdade.

## 7. Trilha original

`music/trilha.py` gera tudo por síntese, sem nenhum sample de terceiros: pad, bateria, baixo,
arpejo e outros instrumentos, mais o riser e o golpe da abertura, um whoosh em cada troca de título e
o acorde final. Como a trilha é nossa, não há risco de Content ID, de vídeo silenciado ou de receita
desviada.

```bash
cd ~/4clip-conteudo/editor
python3 music/trilha.py public/trilha.wav 48 "5.2,9.4,13.0,16.6,21.0,27.6,31.2,35.6,39.6,43.4" --estilo recurso
python3 music/trilha.py public/natal/trilha.wav 32 "2.8,5.0,8.8,12.2,15.6,20.0,23.6,27.4" --estilo natal
```

- 2º argumento: a duração total (`T.total`).
- 3º argumento: os tempos dos whooshes, que são os tempos de entrada dos títulos (`HEADLINES`) e do
  fecho (`T.endIn`). Mudou o roteiro? Gere a trilha de novo com os tempos novos.
- `--estilo`: o clima da trilha, de acordo com a série do vídeo (tabela abaixo).
- `--semente N`: muda a sequência de acordes, o desenho do arpejo e a melodia dos sinos dentro do
  estilo. A semente 0 é a versão base, e a mesma semente sempre gera a mesma trilha. **Use uma semente
  nova a cada vídeo**, para dois vídeos da mesma série não soarem iguais. Anote a semente no
  roteiro do vídeo.

| Estilo | Clima | Para | Andamento e instrumentos |
| --- | --- | --- | --- |
| `recurso` | animado | série A (recursos), explainer | 100 BPM, Dó maior: pad, bumbo, palma, hi-hat, baixo e arpejo |
| `natal` | festivo e calmo | Natal, cantatas | 76 BPM, Ré maior: pad mais cheio, sinos, celesta, guizos, bumbo leve e baixo longo; abre com um sino |
| `dica` | calmo, lo-fi | série B (dicas), conteúdo de ensino | 84 BPM, Sol maior com swing: piano elétrico, aro, hi-hat, chiado de vinil |
| `virada` | forte | culto da virada, congressos | 120 BPM, Mi maior: bumbo em todo tempo, baixo em colcheias, palma e arpejo |

Amostras de cada estilo, em 32 s e já em −17 LUFS: `~/4clip-conteudo/musica/amostras/`.

Para criar um estilo, acrescente uma entrada em `ESTILOS`, no começo do arquivo: andamento, tom
(0 = Dó, 2 = Ré...), progressões em graus da escala maior e o peso de cada instrumento (0 desliga).
O resto do código não muda. Para a Páscoa, por exemplo, vale um estilo próprio, mais solene, com
sinos e sem guizos.

### Efeitos de interface

`music/sfx.py` gera, também por síntese, os efeitos que dão a sensação de produto de verdade:
`click` (botões e menus), `pop` (cartão entrando na grade), `key` (digitação na busca), `toggle`
(chave de efeito), `cut` (batida grave do CUT), `swoosh` (Fade) e `live` (dois bipes ao entrar no ar).

```bash
cd ~/4clip-conteudo/editor
python3 music/sfx.py public/sfx
```

Os tempos ficam em `SFX`, no `timeline.ts`, escritos a partir de `T`. O componente `Sfx` toca cada um
no seu quadro, e por isso, ao contrário dos whooshes da trilha, eles acompanham sozinhos qualquer
mudança de roteiro. Toda ação que o cursor faz na tela deve ter um efeito.

### Mixagem

Os volumes ficam no `Explainer.tsx` e foram acertados de ouvido no modelo:

| Som | Volume |
| --- | --- |
| Trilha (`trilha.wav`) | 0,4, com fade de 0 a 0,4 na entrada e de 0,4 a 0 no fecho |
| `click`, `pop`, `toggle` | 1 |
| `key`, `swoosh` | 0,9 |
| `cut` | 0,75 (é grave e forte; mais alto embola com a trilha) |
| `live` | 0,7 |

Com isso a trilha fica cerca de 4,6 dB abaixo dos efeitos. Se um clique sumir, suba o efeito em
`SFX_VOLUME` antes de baixar a trilha; um evento específico pode ter `volume` próprio em `SFX`.

## 8. Passo a passo de um vídeo novo

1. **Roteiro.** Comece pelo gancho: qual resultado aparece no primeiro quadro e qual título o
   acompanha. Depois escreva os blocos (o que acontece e o título de cada um) e some as durações
   para chegar a ~48 s.
2. **Copie o modelo.** Copie `src/explainer/` para `src/<tema>/` (por exemplo `src/presets/`),
   renomeie o componente e registre as duas composições em `Root.tsx`:

   ```tsx
   <Composition id="Presets" component={Presets} durationInFrames={Math.round(T.total * FPS)} fps={FPS} width={1920} height={1080} />
   <Composition id="PresetsReel" component={Presets} defaultProps={{vertical: true}} durationInFrames={Math.round(T.total * FPS)} fps={FPS} width={1080} height={1920} />
   ```

3. **Tempos em `timeline.ts`.** Todo evento tem um nome em `T`, em segundos. A animação só lê daqui:
   para mudar o ritmo, mude só os números. Escreva os títulos em `HEADLINES`.
4. **Interface em `Switcher.tsx`.** Desenhe os estados a partir dos tempos (`pop(f, T.x)`,
   `ramp(f, T.a, T.b)`, `t >= T.cut`). O cursor ganha um ponto por clique.
5. **Câmera virtual.** Ajuste `CAM` (16:9) e `CAM_V` (9:16) para dar zoom onde está a ação.
6. **Preview ao vivo:**

   ```bash
   cd ~/4clip-conteudo/editor && npm run studio
   ```

7. **Confira por quadros soltos** (rápido, sem renderizar tudo). Escolha um quadro de cada bloco:

   ```bash
   npx remotion still src/index.ts Presets /tmp/q_0900.png --frame=900 --scale=0.5
   ```

   No 9:16, ligue as guias da área segura para ver o que a plataforma cobre:

   ```bash
   npx remotion still src/index.ts PresetsReel /tmp/r_0900.png --frame=900 --scale=0.4 --props='{"vertical":true,"guides":true}'
   ```

8. **Trilha** com os tempos finais e os efeitos (seção 7).
9. **Render final:**

   ```bash
   npx remotion render src/index.ts Presets ../prontos/raw-presets.mp4 --codec=h264 --crf=18 --audio-bitrate=256k
   npx remotion render src/index.ts PresetsReel ../prontos/raw-presets-reel.mp4 --codec=h264 --crf=18 --audio-bitrate=256k
   ```

   O Remotion grava em `raw-*.mp4`; o volume final sai do passo seguinte.

10. **Normalize o volume** para −17 LUFS, sem reconverter o vídeo. Sem narração, a trilha é só fundo.
    Normalizar em −14 traria a música de volta ao volume alto, porque ela é contínua e domina a medida.
    As plataformas abaixam o que passa de −14 e não sobem o resto, então o vídeo segue confortável no feed:

    ```bash
    cd ~/4clip-conteudo/prontos
    ffmpeg -y -i raw-presets.mp4 -c:v copy -af loudnorm=I=-17:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k -movflags +faststart 4clip-presets.mp4
    ```

11. **Revise com o checklist** (seção 10) e só então publique (seção 9).

## 9. Saídas e publicação

- `prontos/4clip-<tema>.mp4` (16:9) e `prontos/4clip-<tema>-reel.mp4` (9:16) são as mestras, em
  CRF 18 e AAC 256k (~9 MB para 48 s). Vão para YouTube, Reels, Shorts e TikTok sem reconverter.
- **Para o site**, gere versões leves com `+faststart` (o vídeo começa a tocar antes de baixar
  tudo) e posters de um quadro em que a interface esteja completa e o título parado:

  ```bash
  ffmpeg -y -i 4clip-<tema>.mp4 -c:v libx264 -preset slower -crf 26 -profile:v high -pix_fmt yuv420p -c:a aac -b:a 96k -movflags +faststart <tema>.mp4
  ffmpeg -y -i 4clip-<tema>-reel.mp4 -vf scale=720:1280:flags=lanczos -c:v libx264 -preset slower -crf 26 -profile:v high -pix_fmt yuv420p -c:a aac -b:a 96k -movflags +faststart <tema>-vertical.mp4
  ffmpeg -y -ss 30.5 -i 4clip-<tema>.mp4 -frames:v 1 -vf scale=1600:-1:flags=lanczos -q:v 4 <tema>.jpg
  ffmpeg -y -ss 30.5 -i 4clip-<tema>-reel.mp4 -frames:v 1 -vf scale=720:-1:flags=lanczos -q:v 4 <tema>-vertical.jpg
  ```

  No modelo isso deu 3,9 MB (16:9), 2,4 MB (9:16) e posters de ~100 KB. A meta é de 3 a 5 MB por
  vídeo. Para achar o quadro do poster, monte uma folha de contato:
  `ffmpeg -i 4clip-<tema>.mp4 -vf "fps=1/4,scale=480:-1,tile=4x3" -frames:v 1 folha.jpg`.

- **No site** (`4clip/site`), o modelo está no hero do `index.html`: `<video muted playsinline loop
  autoplay preload="metadata">` com `<source media="(max-width: 640px)">` para a versão vertical,
  botões "Ativar o som" (volta ao início) e "Pausar", e os textos no dicionário `FOURCLIP_EN`.
  Arquivos em `img/`. Publicação por PR na `main`; a VPS põe no ar em cerca de um minuto.

## 10. Checklist antes de publicar

- [ ] Nenhuma borda de cartão ou janela passa por cima do título (foi o único defeito do primeiro
      corte; o limite `TOP` em `Stage` evita).
- [ ] O primeiro quadro já mostra o resultado no ar e o título do gancho (sem tela preta nem logo sozinho).
- [ ] No 9:16, com `guides`, nenhum título, letra, botão em destaque ou rodapé cai nas faixas
      vermelhas.
- [ ] Toda ação do cursor tem um efeito de som, e nenhum efeito toca sem ação na tela.
- [ ] No 9:16, o texto da interface fica legível no celular e o rodapé "4clip.io" não some atrás da
      ação.
- [ ] O tally confere: verde no preview, vermelho no program, nunca os dois no mesmo input ao mesmo
      tempo, a não ser que ele esteja nos dois de fato.
- [ ] Cada título fica tempo bastante para ser lido (~1 s por 3 palavras, no mínimo 2,5 s).
- [ ] O texto segue a seção 5 ("igreja", sem "voluntário leigo", sem fragilidades, fecho com 15 dias).
- [ ] Os whooshes batem com as trocas de título (trilha gerada com os tempos finais).
- [ ] Áudio em cerca de −17 LUFS, sem estouro, com a música por baixo dos efeitos. Para medir:
      `ffmpeg -i video.mp4 -af ebur128=framelog=quiet -f null - 2>&1 | grep -A1 Integrated`.
- [ ] As imagens de apoio estão anotadas em `imagens/CREDITOS.md`.
- [ ] Não aparece nada pessoal: nome, e-mail, pastas, notificações.

## 11. Armadilhas já encontradas

- **`Lyrics` e outros `AbsoluteFill` ignoram o `padding` do pai.** Para tirar a letra da faixa de
  baixo do 9:16, embrulhe-a num `div` absoluto com `bottom: SAFE_V.bottom`.
- **Baixar a trilha e normalizar em −14 não muda nada:** a normalização sobe tudo de volta. Por
  isso o padrão é −17 LUFS.
- **Cliques inaudíveis** no primeiro corte: os efeitos estavam todos em 0,55. O volume por tipo
  (`SFX_VOLUME`) resolveu.
- **O editor não é um repositório git.** Antes de mexer num vídeo pronto, copie `src/<tema>/` para
  um backup, e guarde as mestras anteriores como `*-v1.mp4` em `prontos/`.

## 12. Ideias de próximos vídeos no mesmo padrão

Presets e troca de culto, o 4clip Remoto pelo celular, overlays e Lower thirds, programação do
culto, a API e os webhooks para quem integra. Cada um em ~48 s, reusando a interface do modelo.
