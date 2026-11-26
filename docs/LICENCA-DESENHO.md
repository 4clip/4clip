# Assinatura do 4clip: desenho (rascunho para decisão)

Status: **decidido em 25/11/2026** e implementado: servidor em `4clip/conta`, app em `src/licensing/` (ver ARCHITECTURE.md, "Assinatura"). As seções abaixo mostram a
proposta original; onde a decisão mudou algo, vale esta lista.

## Decisões do dono

| Tema | Decisão |
|---|---|
| Provedor | **Asaas** (cartão recorrente, Pix Automático e boleto; há CNPJ com 6+ meses) |
| Planos | **Mensal R$ 59,90** e **anual R$ 599** (2 meses grátis), mesmos recursos; site ganha o anual |
| Teste | 15 dias, sem cartão |
| Máquinas | **1 por assinatura**, "Liberar este computador" no app ou na conta, até 3 trocas por 30 dias |
| Carência / offline | **7 dias** de carência após falha de pagamento; **30 dias** sem internet |
| Vencida | **Só a tela de assinatura** abre ("Assinar/Renovar", "Já paguei, verificar", "Sair"); o switcher não abre |
| Quando trava | **Só na próxima abertura**; nada muda com o app aberto, no ar ou não |
| Servidor | **`4clip-conta`, um monolito Laravel 13** (repo novo `4clip/conta`, privado): páginas de cadastro, conta e assinatura com **Inertia + Vue 3 + TypeScript + shadcn-vue** (o mesmo front do Meu Hinário), e a **API `/api/v1`** que o desktop usa (login por código, licença, computadores). Pest + Sanctum. Roda na **mesma VPS** do Meu Hinário (container e banco próprios, deploy pelo GitHub Actions). O site de divulgação continua no GitHub Pages e migra para o `4clip-conta` junto com o domínio |
| Conta | Conta própria do 4clip, separada do Meu Hinário. **Cadastro numa página do servidor: nome, e-mail, senha e os dados de cobrança** (CPF ou CNPJ, telefone e endereço, que o Asaas pede para cobrar e emitir boleto), com confirmação do e-mail e "esqueci a senha". No app, login por código no navegador (device flow) |
| Domínio | **ainda não decidido**: a URL do servidor é configurável no app e no servidor; entra antes do deploy |

Mudanças em relação à proposta: a seção 1 (servidor) passa a ser um serviço novo; na seção 6, o
vencido não tem modo de demonstração nem marca d'água: abre só a tela de assinatura, e nada
precisa mudar no motor; na seção 9, o login por código do app aponta para o servidor do 4clip
(o `DeviceLogin` do plugin serve de modelo, não é compartilhado).

## Ponto de partida

- **Site** (`index.html` do repositório `4clip/site`, seção Preços): um plano só, **R$ 59,90 por mês**, tudo incluído,
  **15 dias grátis sem cartão**, **um computador por assinatura**, sem fidelidade, cancelou → vale
  até o fim do mês pago, "nada é cobrado sozinho" ao fim do teste.
- **App:** já tem cofre de segredos (`SecretStore`: Keychain no macOS; memória nos outros),
  verificação Ed25519 pela OpenSSL (`src/plugins/packages/Ed25519Signer`, usada nos pacotes
  `.4clipplugin`), `OnAirWatch` (sabe se há transmissão/gravação no ar) e o login por código do
  Meu Hinário (`plugins/meuhinario/library/DeviceLogin`, `POST /api/v1/device-codes`).
- **Servidor Meu Hinário** (Laravel 13, Sanctum, Pest em sqlite `:memory:` no `phpunit.xml`, sem
  `bootstrap/cache/config.php`, deploy pelo GitHub Actions): contas, login social, device flow e
  tokens com habilidades (`catalogue:read`...).
- **Código aberto:** quem compila o 4clip pode tirar a checagem. A licença protege o **binário
  oficial** e os **serviços do servidor**; não há segredo no app. A chave embutida é pública.

## 1. Onde fica o servidor de licenças

**Recomendação: módulo `4clip` dentro do Laravel do Meu Hinário.** Ele já tem contas, login por
código, Sanctum, e-mail, fila, deploy e monitoramento. Um serviço novo duplicaria tudo isso e
mais um servidor para manter. O módulo fica isolado (`app/4clip/...`, rotas `/api/v1/fourclip/...`,
tabelas `fourclip_*`) para poder sair dali no futuro sem mexer no resto.

Consequência: a conta do 4clip é a conta do Meu Hinário (o mesmo login do plugin). ❓

## 2. Provedor de cobrança

| | Asaas | Mercado Pago | Stripe | Pagar.me |
|---|---|---|---|---|
| Cartão recorrente | sim (assinaturas nativas) | sim (preapproval) | sim (Billing, o melhor) | sim |
| Pix na assinatura | **Pix Automático** (PJ com CNPJ ≥ 6 meses) ou Pix/boleto gerado todo mês | não (só cartão na assinatura) | Pix avulso; Pix Automático com acesso restrito no Brasil | Pix avulso |
| Custo aprox. (tabela pública) | cartão 2,99% + R$ 0,49; Pix/boleto R$ 1,99 | cartão ~3–5% conforme prazo; Pix 0,99% | cartão ~3,99% + R$ 0,39; Pix ~1,19% | sob proposta, foco em volume |
| Página de pagamento hospedada | sim (fatura com cartão/Pix/boleto) | sim | sim (Checkout + portal do cliente) | sim |
| Webhooks | sim, com token no cabeçalho | sim, assinados | sim, assinados (o melhor) | sim |
| Sandbox | sim | sim | sim (modo teste) | sim |
| Cliente precisa de CPF/CNPJ | sim | não na assinatura por cartão | não | sim |

Taxas aproximadas, conferir na conta antes de decidir. Em R$ 59,90: Asaas ≈ R$ 2,28 no cartão
e R$ 1,99 no Pix; Stripe ≈ R$ 2,78 no cartão.

**Recomendação: Asaas.** Feito para assinatura no Brasil, cartão + Pix (+ boleto, bom para
tesouraria de igreja) na mesma assinatura, Pix Automático quando houver CNPJ elegível, fatura
hospedada (o 4clip e o servidor nunca tocam em dados de cartão), sandbox completo. Stripe é a
alternativa se a prioridade for o melhor cartão e o portal do cliente pronto, aceitando Pix só
avulso.

## 3. Fluxo e estados

```
            login no app (1ª vez, com internet)
                         │
                    ┌────▼────┐ 15 dias  ┌──────────┐
                    │  Teste  ├─────────►│ Vencida  │◄──────────────┐
                    └────┬────┘          └────┬─────┘               │
                   assina│                    │ assina              │ fim da carência
                    ┌────▼────┐  pagamento    │                ┌────┴─────┐
                    │  Ativa  ├──falhou──────────────────────►│ Carência  │
                    └─┬──▲────┘               │                └────┬─────┘
          renovou     │  │◄───────────────────┘   pagou na carência  │
          (webhook)───┘  └───────────────────────────────────────────┘
       cancelou → Ativa até o fim do período pago → Vencida
```

1. **Teste:** começa no primeiro login do app com internet. 15 dias por **conta** e por
   **computador** (o servidor guarda o hash da máquina que já testou: conta nova no mesmo
   computador não ganha outro teste). Sem cartão.
2. **Assinatura:** "Assinar" no app abre o navegador na página do servidor (já logada por link
   de uso único), que cria cliente e assinatura no provedor e manda para a fatura hospedada.
3. **Renovação:** o provedor cobra sozinho; o webhook de pagamento confirmado estende
   `paid_until` em um período.
4. **Falha de pagamento:** webhook de atraso → **Carência** por N dias ❓; o operador vê aviso.
5. **Vencimento:** carência acabou ou assinatura cancelada passou do período pago.
6. **Bloqueio:** ver seção 6.

## 4. Licença assinada (Ed25519)

O servidor devolve um documento JSON compacto e a assinatura Ed25519 (base64url), guardados no
`SecretStore` do app:

```json
{ "v": 1, "kid": "2026-11", "account": 123, "machine": "<sha256>", "plan": "monthly",
  "status": "active|trial|grace|cancelled", "paid_until": "...", "grace_until": "...",
  "issued_at": "...", "valid_until": "...", "server_time": "..." }
```

- **Verificação offline** com a chave pública embutida no app (`kid` permite trocar de chave
  sem quebrar versões antigas: o app leva a atual e a próxima).
- **`valid_until`** = o que vier primeiro entre o direito pago (`paid_until` + carência, ou fim
  do teste) e `issued_at` + **tolerância offline** ❓. Numa assinatura ativa com renovação
  automática, o direito pago não corta a licença offline: ela vale até o fim da tolerância
  (igreja paga sem internet não pode ser bloqueada só porque o app não viu a renovação).
- **Renovação da licença:** ao abrir, a cada 6 h com o app aberto e ao voltar a internet. Falha
  de rede nunca muda o estado; só uma resposta assinada muda.
- **Chave privada:** gerada pelo dono, nunca por mim:
  `openssl genpkey -algorithm ed25519 -out fourclip-license.pem` e
  `openssl pkey -in fourclip-license.pem -pubout` (a pública vai para o código). A privada entra
  como segredo do servidor (`FOURCLIP_LICENSE_PRIVATE_KEY`), nunca no repositório.

## 5. Computador e relógio

- **Vínculo:** hash SHA-256 de `QSysInfo::machineUniqueId()` + um sal fixo do 4clip. Só o hash
  sai do computador, mais o nome que o operador vê na lista (opcional). Limite de máquinas ❓.
  **Trocar de computador:** "Liberar este computador" no app ou na página da conta; o novo
  ativa sozinho. Limite de trocas (ex.: 3 por 30 dias) contra compartilhamento.
- **Relógio adulterado:** o app guarda a **maior hora já vista** (do servidor e do próprio
  relógio) junto da licença. Se o relógio voltar mais de 1 h antes dessa marca, a conta usa a
  marca, não o relógio: atrasar o relógio não estende a licença. Adiantar só encurta. Com
  internet, a hora do servidor (`server_time`) manda. O aviso ao operador é "o relógio do
  computador parece errado", nunca acusação.

## 6. O que "bloqueio" significa

Regras fixas (não são decisão, são segurança do culto):

- **Nunca** muda nada durante uma transmissão, gravação ou saída no ar. O estado é lido na
  **abertura do app**; se vencer com o app aberto, vale na próxima abertura.
- **Avisos antes:** 7 dias antes de vencer (só quando não há renovação automática garantida:
  teste, cancelada, carência), faixa discreta no topo e cartão em Configurações › Assinatura.
  Nada de janela por cima do switcher; com algo no ar, o aviso espera.
- **Sem internet não bloqueia** enquanto a tolerância offline durar.

O que fica limitado depois de vencer ❓ (recomendação: **modo demonstração com marca d'água**):
o switcher inteiro funciona, mas program, telão, transmissão e gravação levam a marca
"4clip · assinatura vencida". A igreja nunca fica sem culto por esquecimento; a marca d'água é o
incentivo. A marca é um comando novo do motor (`setWatermark`), decidido pelo controlador.

## 7. Telas (mockup novo em `design/mockup`)

- **Configurações › Assinatura:** estado (Teste: faltam X dias / Ativa até / Carência / Vencida),
  conta, este computador, "Assinar" ou "Gerenciar assinatura" (abre o navegador),
  "Verificar agora", "Liberar este computador", "Sair".
- **Faixa de aviso** no topo (só quando falta ≤ 7 dias ou em carência/vencida).
- **Tela de entrada** (sem conta): "Entrar para começar o teste de 15 dias" com o login por código.
- **Tela de vencida** na abertura: "Renovar" (navegador), "Já paguei, verificar",
  "Continuar em demonstração".

## 8. Servidor (módulo `4clip` no Laravel)

- Tabelas: `fourclip_subscriptions` (conta, status, plano, provedor, ids externos, `paid_until`,
  `grace_until`, `trial_ends_at`), `fourclip_machines` (assinatura, hash, nome, ativada/liberada em),
  `fourclip_trial_machines` (hash que já usou teste), `fourclip_webhook_events` (id do evento,
  idempotência).
- Rotas (Sanctum, habilidade `fourclip:license`): `POST /api/v1/fourclip/license` (hash, nome, versão →
  licença assinada), `DELETE /api/v1/fourclip/machines/current`, `POST /api/v1/fourclip/checkout-link`;
  `POST /webhooks/asaas` (token do cabeçalho conferido, eventos idempotentes).
- Testes Pest em sqlite `:memory:` com o provedor falso; webhooks testados contra o sandbox.

## 9. App (C++)

`src/licensing/`, sem regra no QML nem no motor:

- `LicenseDocument` (parse e validação dos campos), `LicenseVerifier` (Ed25519, reaproveita a
  OpenSSL dos pacotes), `TrustedClock` (relógio + maior hora vista; interface para teste),
  `LicenseStore` (`SecretStore`), `LicenseClient` (rede, interface para teste),
  `LicenseController` (estado, avisos, decide a marca d'água só na abertura e nunca no ar).
- O login por código sai do plugin para um lugar comum (`src/account/`), usado pelo plugin e
  pela licença: uma conta só no app.
- Testes com relógio e servidor falsos: teste, ativa, carência, vencida, sem internet dentro e
  fora da tolerância, relógio atrasado, vencer com o app aberto e no ar, licença adulterada,
  `kid` desconhecido, máquina diferente.

## 10. Privacidade (LGPD)

Sai do computador: hash da máquina (não reversível), nome do computador (opcional), versão do
app e sistema. Não sai: presets, mídias, nomes de inputs, IPs da rede local. No servidor: e-mail
da conta e, pelo provedor, nome e CPF/CNPJ exigidos pela cobrança (dados de cartão ficam só no
provedor). Precisa de política de privacidade e termos no site antes de cobrar.
