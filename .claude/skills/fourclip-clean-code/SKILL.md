---
name: fourclip-clean-code
description: Limites de tamanho (métodos, classes, arquivos, QML) e práticas de código limpo e orientação a objetos do 4clip — responsabilidade única, dependência de abstrações, nomes, parâmetros, aninhamento, comentários. Use ao escrever, revisar ou refatorar qualquer código C++ ou QML do projeto, e antes de dar uma tarefa por pronta.
---

# Código limpo no 4clip

O 4clip vai crescer por anos (libobs, presets, API, mobile, plugins como o do Meu Hinário). Código pequeno, com
uma responsabilidade por peça, é o que deixa essa evolução barata. Os limites abaixo são
**referências, não leis**: tente sempre ficar dentro; quando passar, que seja uma decisão
consciente e explicada, não descuido.

## Limites de referência

| Unidade | Ideal | Atenção (revise) | Quebre em partes |
|---|---|---|---|
| Método / função C++ | até 20 linhas | 21–40 | > 40 |
| Parâmetros | até 3 | 4 | ≥ 5 → agrupe numa `struct` |
| Aninhamento (if/for/switch) | até 2 níveis | 3 | ≥ 4 |
| Classe C++ (`.cpp`) | até 200 linhas | 201–350 | > 350 |
| API pública de uma classe | até ~12 métodos | 13–20 | > 20 → provavelmente 2 responsabilidades |
| Arquivo C++ (`.h` ou `.cpp`) | até 300 linhas | 301–450 | > 450 |
| Componente QML (arquivo) | até 150 linhas | 151–250 | > 250 → extraia subcomponentes |
| Função JS dentro do QML | até 10 linhas | 11–20 | > 20 → a regra deveria estar em C++ |
| `switch` / cadeia de `if` | até ~7 casos | 8–12 | mais → tabela, mapa ou polimorfismo |

Contam-se linhas de código, sem comentários e linhas em branco. Para ver os arquivos acima do limite:
`tools/size-report.sh`.

**Quando passar do limite é aceitável:** tabelas de dados (ex.: `DemoProject.cpp`, `roleNames()`),
`switch` exaustivo sobre um enum que só mapeia valores, testes com muitos casos. Nesses casos, deixe
claro pelo formato (dados, não lógica). Se não for um desses, refatore ou escreva no comentário da
classe por que ela é maior.

## Princípios

**Responsabilidade única.** Uma classe tem um motivo para mudar. Se a descrição dela precisa de
"e" ("controla transições *e* gravação"), são duas. Sinais de alerta: nome genérico (`Manager`,
`Helper`, `Utils`), muitos membros sem relação entre si, testes que precisam montar meio app.

**Dependa de abstrações nas fronteiras.** Vídeo e áudio só pelo `Engine`; arquivos, rede e relógio
também devem entrar por interfaces quando o código precisar ser testado sem eles (ex.:
`ProjectSerializer`, `Clock`). Construtores recebem as dependências; nada de singletons
escondidos, exceto o `App` do QML.

**Aberto para extensão.** Coisas que vão ganhar variações (tipos de input, transições, destinos de
transmissão, eventos de webhook) devem crescer acrescentando um item a uma tabela ou registro, ou
uma classe nova, e não um `if` a mais espalhado pelo código.

**Composição antes de herança.** Herança só para implementar uma interface (`Engine`,
`QAbstractListModel`). Reaproveitar comportamento: compor objetos.

**Lei de Deméter.** Fale com os vizinhos diretos. No QML, `App.switcher.programId` está ok;
`App.switcher.engine.algumaCoisa` não (e nem é exposto).

**Estado válido sempre.** Construtor deixa o objeto utilizável; métodos públicos validam entrada
(ids do QML) e ignoram comandos inválidos sem corromper estado. Prefira `const`, valores imutáveis e
retornos por valor a ponteiros de saída.

## Métodos

- Um nível de abstração por método: ou orquestra passos com nomes claros, ou faz um passo.
- Retorno antecipado em vez de aninhar (`if (!valid) return;`).
- Sem parâmetro `bool` que muda o comportamento (`begin(t, true)`): prefira dois métodos ou um enum.
- Sem efeitos colaterais escondidos: um `get`/consulta não altera estado.
- Duplicou a mesma lógica pela terceira vez? Extraia.

## Nomes

- Nomes dizem intenção no vocabulário do domínio (vMix/igreja): `cutDirect`, `overlayChannel`,
  `program`, `preview`, não `doIt`, `data2`, `tmp`.
- Booleanos como pergunta: `isProgram`, `hasSecondScreen`, `transitioning`.
- Sem abreviações obscuras; unidades no nome quando ajudam (`durationMs`, `volumeDb`).

## Comentários

- Explique **por quê** (regra do vMix, limitação da libobs, decisão de UX), não o que o código diz.
- Contrato de interfaces (`Engine`) documentado no cabeçalho.
- Código comentado não fica no repositório. `TODO` só com etapa: `// TODO(etapa 3): ...`.

## QML

- Componente faz uma coisa visual; arquivos grandes viram subcomponentes (`component X:` inline
  para peças usadas só ali; arquivo próprio quando reutilizadas).
- Lógica em JS no QML é sinal de regra no lugar errado: leve para um controlador C++ e teste.

## Checklist rápido antes de entregar

1. Algum método > 40 linhas, classe > 350, arquivo > 450, QML > 250? Refatore ou justifique.
2. Cada classe nova tem uma responsabilidade que cabe numa frase sem "e"?
3. Dependências entram pelo construtor e as externas (motor, disco, rede) por interface?
4. Acrescentar a próxima variação (outro tipo de input, outra transição) exigiria mexer em
   vários lugares? Se sim, centralize.
5. Os nomes leem como o domínio e os testes leem como especificação?
