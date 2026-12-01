# Roadmap de vídeos para as redes

Plano dos vídeos do 4clip para Instagram, Facebook, TikTok e YouTube, no padrão de
[VIDEOS.md](VIDEOS.md): animação em Remotion, sem voz e sem rosto.

**Para que servem:** trazer testes grátis. A meta comercial pede cerca de 20 testes novos por semana,
e cada vídeo é medido por isso, não por curtidas.

---

## 1. Princípios

- **Um vídeo-mestre por semana, três publicações.** De cada mestre saem a versão 16:9 (YouTube e
  site), a 9:16 (Reels, Shorts, TikTok e Facebook), um corte de 15 s e um carrossel com quadros
  parados. Com 1 a 2 horas por semana, sobra tempo só para publicar e responder comentários.
- **Abrir pelo resultado, não pela marca.** Todo vídeo começa com a cena pronta no ar (padrão
  do gancho em VIDEOS.md) ou com uma dor que a equipe de mídia reconhece.
- **Um recurso por vídeo.** Quem assiste precisa sair sabendo fazer uma coisa.
- **Facebook conta tanto quanto o Instagram.** É onde boa parte das igrejas já transmite e onde
  os pastores estão.
- **Regras de texto de VIDEOS.md, seção 5:** "igreja", clareza no ao vivo, sem apelo a voluntário
  leigo, sem "em português", sem fragilidades.
- **Antes de roteirizar, confirmar que o recurso existe na versão publicada.** Vídeo de recurso
  que ainda não saiu vira frustração no teste.

## 2. Séries

| Série | O que é | Duração | Papel no funil |
| --- | --- | --- | --- |
| **A. Recurso** | Um recurso do 4clip do começo ao fim, como o explainer | ~45 s, mais o corte de 15 s | Converte: mostra que resolve |
| **B. Dica de transmissão** | Ensino que vale para qualquer igreja (luz, áudio, enquadramento, letra legível). O 4clip só aparece no fim | 20 a 30 s | Alcance: é salvo e compartilhado, e traz quem ainda não procura um switcher |
| **C. Antes e depois** | A mesma cena do culto em duas versões, a confusa e a limpa, lado a lado | 10 a 15 s | Gancho rápido para o feed |
| **D. Datas** | Natal, culto da virada, Páscoa, congressos | ~30 s | Pega a época em que a igreja mais transmite |
| **E. Prova** | Depoimento em texto de uma igreja que usa (Tabernáculo primeiro), sobre imagens do culto dela, com permissão | 15 a 20 s | Confiança, quando houver igrejas usando |

**Trilha por série:** cada série tem seu estilo em `music/trilha.py` (`recurso` para A, `dica` para B,
`natal` e `virada` para D), e cada vídeo usa uma semente nova (VIDEOS.md, seção 7).

A série B precisa de um modelo novo, sem a interface: diagramas e ícones animados no mesmo estilo
visual. Vale fazê-lo uma vez, no primeiro vídeo da série, e reusar.

## 3. Calendário das primeiras 12 semanas

| Semana | Mestre | Série | Gancho | Recorte e extras |
| --- | --- | --- | --- | --- |
| 1 (1–6/12) | Corte de 15 s do explainer atual | A | "A letra certa, na hora certa." | Carrossel "como funciona em 4 passos" |
| 2 (7–13/12) | **Cantata de Natal ao vivo** (pronto: `prontos/4clip-natal*.mp4`) | D | O telão com a letra e a câmera do coral no ar | 15 s e quadro para o Story |
| 3 (14–20/12) | Letra do hino com o Meu Hinário | A | Hino buscado pelo número e no ar em 3 s | 15 s |
| 4 (21–27/12) | Dica: "Letra legível no telão e na live" | B (estreia o modelo) | Letra ilegível ao lado da legível | Carrossel com as 3 regras |
| 5 (28/12–3/1) | **Culto da virada** | D | Contagem regressiva e corte no tempo certo | 15 s |
| 6 (4–10/1) | Programação do culto (rundown) | A | O culto inteiro preparado antes de começar | 15 s |
| 7 (11–17/1) | Antes e depois: corte atrasado × corte no tempo | C | Os dois lados ao mesmo tempo | Vira 3 publicações curtas |
| 8 (18–24/1) | Versículo na tela com o plugin Bíblia | A | A referência digitada e o versículo no ar | 15 s |
| 9 (25–31/1) | Dica: "Som da live do culto sem eco" | B | Medidor de áudio estourado e corrigido | Carrossel |
| 10 (1–7/2) | Telão e transmissão ao mesmo tempo (saídas) | A | Uma saída para o telão, outra para a live | 15 s |
| 11 (8–14/2) | Gravação de cada câmera e envio para a nuvem | A | Culto gravado e já no Drive | 15 s |
| 12 (15–21/2) | Revisão: refazer o formato que mais trouxe testes | — | — | — |

A partir da semana 12, a série E entra assim que a primeira igreja autorizar um depoimento. A
Páscoa (5/4/2027) pede o vídeo de data no começo de março.

**Banco de temas para depois:** controle pelo celular, overlays e lower thirds (nome do pregador),
multiview, playlist de vídeos de aviso, presets por tipo de culto, API e webhooks (para quem
integra), versão em inglês do explainer.

## 4. Publicação

| Rede | Formato | Observação |
| --- | --- | --- |
| Instagram Reels | 9:16 | Capa com o título do gancho; legenda curta com o benefício e "teste grátis em 4clip.io" |
| Facebook (Reels e página) | 9:16 e 16:9 | Publicar também em grupos de mídia de igreja, onde a regra do grupo permitir |
| TikTok | 9:16 | Mesmo arquivo do Reels |
| YouTube Shorts | 9:16 | Título com a busca que a pessoa faria ("como colocar letra do hino na live") |
| YouTube | 16:9 | Os mestres da série A viram uma playlist "Como fazer no 4clip" |

- Link de bio e descrições com UTM por rede e por vídeo
  (`4clip.io/?utm_source=instagram&utm_campaign=video-natal`), para saber o que trouxe cada teste.
- Os textos de legenda, título, descrição e hashtags saem prontos junto com cada vídeo.

## 5. Medida e revisão

- **Por vídeo**, uma semana depois de publicar: retenção nos 3 primeiros segundos, salvamentos,
  compartilhamentos e cliques no link.
- **Por mês:** testes novos com UTM de vídeo e quantos viraram assinatura.
- **Na semana 12:** a série que mais trouxe testes ganha mais espaço no trimestre seguinte, e a que
  menos trouxe sai ou muda de gancho.
