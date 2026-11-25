# Envio das gravações para a nuvem

O 4clip grava sempre no disco do computador. Com o envio ligado, cada arquivo de gravação sobe
sozinho para a nuvem depois que fecha, e a cópia no computador continua (a não ser que você peça
para apagá-la depois de N dias). Tudo fica em **Configurações › Gravação › Enviar para a nuvem**.

Destinos aceitos:

- **S3 e compatíveis**: Amazon S3, Backblaze B2, Cloudflare R2, Wasabi, MinIO e outros serviços
  que falam o protocolo S3.
- **Google Drive**: a conta do Google da igreja, numa pasta criada pelo 4clip.

As opções valem para **este computador** (não vão para o preset). O preset só pode escolher
outro destino ou pedir para não enviar (campo "Destino deste preset").

## Como o envio funciona

- **O que sobe:** o program sempre que o envio está ligado. Os arquivos ISO do MultiCorder (os WAV
  dos inputs só de áudio também) e os
  replays salvos só com as opções "Enviar também os arquivos ISO" e "Enviar também os replays
  salvos".
- **Quando sobe:** com a gravação dividida por tempo ou tamanho, cada parte entra na fila assim
  que fecha; o resto entra ao parar a gravação. ISOs entram quando o MultiCorder para; replays,
  quando são salvos.
- **Um arquivo por vez,** na ordem de chegada. A fila fica salva no computador: se o 4clip fechar
  (ou o computador desligar) no meio de um envio, ele continua de onde parou ao abrir de novo.
- **Retomada:** o arquivo sobe em pedaços de 8 MiB. No S3 é um envio multipart (o 4clip guarda o
  número do envio e as partes já confirmadas); no Drive é um envio retomável (o 4clip guarda o
  endereço da sessão). Se a internet cair, o envio tenta de novo depois de 30 s, 2 min, 10 min,
  30 min e 1 h. Depois de 6 falhas seguidas (sem nada avançar entre elas), o arquivo aparece como
  **Falhou**, com o motivo e o botão **Tentar de novo**. Se o envio avança entre uma queda e outra,
  a conta recomeça: um arquivo grande numa internet instável não desiste no meio.
- **Recomeço do zero:** se a sessão de envio sumiu no serviço, ou se a conferência do fim não
  bate, o arquivo sobe de novo inteiro. Isso acontece no máximo duas vezes (a segunda espera
  30 s); depois, o arquivo fica como **Falhou**.
- **Conferência no fim:** cada pedaço vai com a sua soma de verificação. No S3, o 4clip confere o
  tamanho e o ETag do arquivo pronto; no Drive, o tamanho e o MD5. Só depois disso o arquivo fica
  como **Enviado**.

### A transmissão vem primeiro

- **"Enviar só quando a transmissão parar"** vem **ligado**. Com a transmissão no ar, a fila
  espera; se a transmissão começar no meio de um envio, ele pausa na hora e continua quando ela
  terminar. É o recomendado para quase todas as igrejas.
- Se desligar essa opção, use um **limite de banda** (em Mbps). Deixe folga: se a sua internet
  sobe 20 Mbps e a transmissão usa 6, um limite de 5 a 8 Mbps é seguro. Vazio = sem limite. O
  limite vale a cada instante (o envio sai em blocos pequenos no ritmo escolhido), não só na média.
- **Pausar envio** (na fila) para tudo até você retomar ou até fechar o 4clip.

### Apagar a cópia do computador

Desligado por padrão: o 4clip nunca apaga gravações sozinho. Ligando "Apagar a cópia do
computador depois de enviada", ele apaga só os arquivos que a nuvem **confirmou por inteiro**, N
dias depois da confirmação (30 por padrão). Arquivos que falharam ou ainda não subiram nunca são
apagados. A conferência roda ao abrir o 4clip e depois de hora em hora.

### Avisos

- Na tela, um aviso curto quando um arquivo termina de subir ou quando o 4clip desiste dele.
- Webhooks `recording.uploaded` (com o balde e a chave no S3, ou a pasta e o link no Drive) e
  `recording.upload_failed` (com o erro). Veja [WEBHOOKS.md](WEBHOOKS.md).

### Testar a conexão

O botão **Testar conexão** confere o destino escolhido sem enviar gravação nenhuma: no S3, lista
um item do balde (confere endereço, região, chave e segredo); no Drive, confere a conta e a pasta.

## S3 e compatíveis

Campos da tela:

| Campo | O que pôr |
|---|---|
| Endereço do servidor | Vazio para a Amazon (o 4clip usa a região). Nos outros serviços, o endereço S3 que eles mostram (tabela abaixo). Sem `https://` na frente, o 4clip usa https. `http://` só vale para um servidor na rede local (ex.: MinIO). |
| Balde (bucket) | O nome do balde, criado antes no painel do serviço. |
| Região | A região do balde. Vazio = `us-east-1`. |
| Pasta no balde (prefixo) | Onde os arquivos ficam dentro do balde. `{preset}` vira o nome do preset (sem preset, `Sem preset`, igual em qualquer idioma) e `{data}` a data da gravação (aaaa-mm-dd). Padrão: `{preset}/{data}`. |
| Chave de acesso | O "Access Key ID" (ou "keyID"). |
| Segredo da chave | O "Secret Access Key" (ou "applicationKey"). Fica no Keychain deste Mac, nunca no preset nem nas configurações. |
| Endereço do balde | **Automático** serve para quase todos: na Amazon usa o balde no nome do servidor; nos outros, no caminho. Escolha "No caminho" para MinIO e servidores próprios se o automático falhar. |

Endereços e regiões de cada serviço:

| Serviço | Endereço do servidor | Região |
|---|---|---|
| Amazon S3 | vazio | a do balde, ex.: `sa-east-1` (São Paulo) |
| Backblaze B2 | `https://s3.<região>.backblazeb2.com` (aparece como "Endpoint" no balde) | a do endpoint, ex.: `us-east-005` |
| Cloudflare R2 | `https://<ID da conta>.r2.cloudflarestorage.com` | `auto` |
| Wasabi | `https://s3.<região>.wasabisys.com` | a do balde, ex.: `us-east-1` |
| MinIO | `http://<IP do servidor>:9000` (ou `https://…` se tiver certificado) | `us-east-1`, ou a configurada no MinIO |

### Amazon S3

1. No console da AWS, abra o **S3** e crie um balde (ex.: `gravacoes-igreja`) na região mais
   perto (São Paulo é `sa-east-1`). Deixe "Bloquear todo o acesso público" ligado.
2. Em **IAM › Usuários**, crie um usuário só para o 4clip (sem acesso ao console) e dê a ele a
   política mínima abaixo, trocando `gravacoes-igreja` pelo nome do seu balde:

   ```json
   {
     "Version": "2012-10-17",
     "Statement": [
       {
         "Sid": "TestarConexao",
         "Effect": "Allow",
         "Action": "s3:ListBucket",
         "Resource": "arn:aws:s3:::gravacoes-igreja"
       },
       {
         "Sid": "EnviarGravacoes",
         "Effect": "Allow",
         "Action": [
           "s3:PutObject",
           "s3:GetObject",
           "s3:AbortMultipartUpload",
           "s3:ListMultipartUploadParts"
         ],
         "Resource": "arn:aws:s3:::gravacoes-igreja/*"
       }
     ]
   }
   ```

   Para que serve cada uma: `PutObject` cria o envio, manda as partes e conclui;
   `ListMultipartUploadParts` retoma um envio interrompido; `AbortMultipartUpload` desiste de um
   envio removido da fila; `GetObject` permite o HEAD que confere o arquivo pronto; `ListBucket`
   é o "Testar conexão". O 4clip não apaga nada na nuvem.
3. Em **Credenciais de segurança** do usuário, crie uma **chave de acesso** ("Aplicação
   executada fora da AWS"). Copie a chave e o segredo para o 4clip (o segredo só aparece uma vez).
4. Recomendado: no balde, crie uma **regra de ciclo de vida** que exclui "uploads multipartes
   incompletos" depois de 7 dias. Envios abandonados no meio deixam partes que a AWS cobra.

### Backblaze B2

1. Crie um balde **privado**. Na página dele, anote o **Endpoint** (ex.:
   `s3.us-east-005.backblazeb2.com`).
2. Em **Application Keys**, crie uma chave com acesso **Read and Write** só a esse balde.
3. No 4clip: endereço `https://` + o endpoint, região = o trecho do meio do endpoint
   (`us-east-005`), chave de acesso = **keyID**, segredo = **applicationKey**.

### Cloudflare R2

1. Em **R2**, crie o balde. Anote o **ID da conta** (aparece na página do R2).
2. Em **Gerenciar tokens de API do R2**, crie um token com permissão **Object Read & Write**
   limitado a esse balde. Copie o **Access Key ID** e o **Secret Access Key**.
3. No 4clip: endereço `https://<ID da conta>.r2.cloudflarestorage.com`, região `auto`.

### Wasabi

1. Crie o balde na região desejada e anote o endereço do serviço dessa região (ex.:
   `s3.us-east-1.wasabisys.com`).
2. Crie um usuário só para o 4clip com uma política de acesso ao balde (a mesma da AWS acima
   funciona) e gere a chave de acesso dele.
3. No 4clip: endereço `https://s3.<região>.wasabisys.com`, região do balde.
4. Atenção: o Wasabi cobra um tempo mínimo de armazenamento por arquivo; apagar antes disso
   não economiza. Confira as regras do seu plano.

### MinIO (servidor próprio)

1. Crie o balde (`mc mb meuminio/gravacoes`) e um usuário com uma política de leitura e escrita
   nesse balde (a da AWS acima funciona), e gere a chave de acesso dele.
2. No 4clip: endereço `http://<IP>:9000` (ou `https://` com certificado válido), região
   `us-east-1` (ou a do `MINIO_REGION`), endereço do balde **No caminho** se o automático falhar.
3. Com `http://` a gravação viaja sem criptografia: use só na rede local da igreja.

## Google Drive

O 4clip envia para uma pasta do Drive da conta conectada. Ele usa o acesso **drive.file**: só
enxerga e mexe nos arquivos e pastas que ele mesmo criou, nunca no resto do Drive. Por isso a
pasta de destino é criada pelo próprio 4clip (botão **Criar pasta**).

Para o operador:

1. Em **Destino**, escolha **Google Drive** e clique em **Conectar conta do Google**. O navegador
   abre na tela de permissão do Google; confirme. A resposta volta para o 4clip sozinha (por um
   endereço local `127.0.0.1`, aberto só durante a conexão).
2. Crie a pasta (ex.: "Gravações da igreja") ou escolha uma que o 4clip já criou.
3. **Desconectar** apaga o acesso deste computador e pede ao Google para revogá-lo.

O acesso de renovação (refresh token) fica no Keychain deste Mac. Se o Google deixar de aceitar
o acesso (senha trocada, acesso revogado), os envios falham pedindo para conectar de novo.

### Client ID do Google (para quem compila o 4clip)

Sem um client ID, a opção do Drive aparece desligada com o motivo "Falta configurar o client ID
do Google nesta versão do 4clip". Para criar um:

1. Em <https://console.cloud.google.com>, crie um projeto (ex.: "4clip").
2. Em **APIs e serviços › Biblioteca**, procure **Google Drive API** e clique em **Ativar**.
3. Configure a **tela de consentimento OAuth** (Google Auth Platform):
   - Tipo de usuário **Externo** (ou **Interno**, se a igreja tiver Google Workspace e só contas
     dela forem usar).
   - Nome do app, e-mail de suporte e e-mail do desenvolvedor.
   - Escopo: `https://www.googleapis.com/auth/drive.file` (não é um escopo sensível).
   - Enquanto o app estiver **Em teste**, só os usuários de teste cadastrados conseguem conectar,
     e o Google derruba o acesso depois de 7 dias. Para uso de verdade, publique o app
     (**Publicar app** / "Em produção").
4. Em **Credenciais › Criar credenciais › ID do cliente OAuth**, escolha o tipo **App para
   computador** ("Desktop app"). Copie o **ID do cliente** e a **chave secreta do cliente**. Num
   app para computador a chave secreta não protege nada (vai junto do programa); o Google ainda
   pede que ela seja enviada na troca do código, por isso o 4clip aceita as duas.
5. Passe os valores ao 4clip de um destes jeitos:
   - **No build** (fica dentro do app):

     ```bash
     cmake --preset macos -DFOURCLIP_GOOGLE_CLIENT_ID="123-abc.apps.googleusercontent.com" \
                          -DFOURCLIP_GOOGLE_CLIENT_SECRET="GOCSPX-..."
     cmake --build --preset macos
     ```

   - **No ambiente** (vence o valor do build; útil para testar):

     ```bash
     FOURCLIP_GOOGLE_CLIENT_ID="123-abc.apps.googleusercontent.com" \
     FOURCLIP_GOOGLE_CLIENT_SECRET="GOCSPX-..." open build/macos/4clip.app
     ```

## Onde ficam as coisas

| O quê | Onde |
|---|---|
| Opções do envio (destino, regras, campos do S3, pasta do Drive) | Configurações do 4clip neste computador (`cloud/…`) |
| Segredo do S3 | Keychain (`cloud/s3/secret`) |
| Acesso da conta do Google | Keychain (`cloud/google/refresh`) |
| Fila de envio (com o estado de retomada, sem segredos) | `~/Library/Application Support/4clip/4clip/cloud/uploads.json` |
| Destino do preset | No arquivo `.4clip`, só quando escolhido |

Detalhes de implementação: [ARCHITECTURE.md](ARCHITECTURE.md#envio-para-a-nuvem).
