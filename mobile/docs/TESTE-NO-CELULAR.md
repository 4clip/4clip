# Teste no celular

O que só dá para conferir com um iPhone ou Android de verdade, na mesma rede Wi-Fi do computador
com o 4clip. Leva uns 15 minutos.

## Antes

1. Gere o dev client no EAS (passos no [README](../README.md)) e instale pelo link do EAS.
2. No Mac do 4clip: **Ajustes do Sistema › Privacidade e Segurança › Rede local** e deixe o
   **4clip** ligado. Sem isso o 4clip não aparece em "Na rede" (o QR e o código continuam
   funcionando) e o NDI também não acha outros aparelhos.
3. No 4clip: **Configurações › API e WebSocket**, ligue o **Servidor WebSocket** e a **API HTTP**.
4. No computador, dentro de `mobile/`: `npx expo start --dev-client` e abra o projeto no app.

## Roteiro

| # | Faça | Tem que acontecer |
|---|------|-------------------|
| 1 | Abra o app pela primeira vez | O iPhone pede "Rede local" (aceite) |
| 2 | Conexão › **Na rede** | O computador do 4clip aparece com o nome dele |
| 3 | No 4clip, **Gerar código**; no app, Conexão › **QR code** e aponte para a tela | Pareia sem digitar nada; o topo mostra o nome do evento e a latência |
| 4 | Desconecte, gere outro código e use Conexão › **Código** | Pareia; um código errado mostra a mensagem de código inválido |
| 5 | Câmera do sistema apontada para o QR (fora do app) | Abre o 4clip Remoto direto no pareamento |
| 6 | Inputs: toque num input, depois **CUT** e **FADE** | O preview e o program mudam no 4clip e no app; vibra no Cut e no Fade |
| 7 | Overlays OV1 e **Fade to Black** | Ligam e desligam no 4clip |
| 8 | Prévias | Os quadros PREVIEW e PROGRAM mostram a imagem do 4clip |
| 9 | Áudio: destrave e arraste um fader | O volume muda no 4clip sem o fader pular de volta |
| 10 | Hinário (com o Meu Hinário ativo no 4clip): busque um hino, abra, avance estrofes, ponha na fila | A letra muda no 4clip; a fila sobe, desce e sai |
| 11 | Deixe o app aberto 5 minutos sem tocar | A tela não apaga enquanto está conectado |
| 12 | Desligue o Wi-Fi do celular por 10 s e ligue de novo | Mostra "Reconectando…" e volta sozinho com o estado certo |
| 13 | Mande o app para segundo plano e volte | Reconecta e mostra o estado atual |
| 14 | No 4clip, **Gerar novo** token | O app volta para Conexão pedindo para parear de novo |

Anote o aparelho, o sistema e o número do passo que falhou.
