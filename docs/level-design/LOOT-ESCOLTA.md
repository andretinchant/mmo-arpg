# Cais — recompensa da escolta (#62)

Incremento do percurso jogável #61, não outra cena. Após derrotar o guardião, volte à entrada (sem relógio de extração). Na porta, C alterna sushiman novato/experiente, E despacha. A equipe percorre os mesmos elevadores e a queda; proteja-a contra ameaças. Ao confirmar uma coleta, aparece um card de tentáculo com ícone, quantidade e raridade. A confirmação ainda não é depósito na guilda. E na saída ou fechamento da janela liquida os confirmados uma única vez. O resumo separa raridades. Morte do NPC interrompe a atividade da equipe na mesma incursão, não define morte permanente.

## Exemplos determinísticos, não balanceamento

| Corpo original | Condição | Raridade provisória do tentáculo |
|---|---|---|
| 0 (primeiro corredor) | Preservado | Comum |
| 1 | Danificado | Comum |
| 2 | Irrecuperável | Comum (sem coleta) |
| 3 | Preservado | Incomum |
| 4 | Danificado | Raro |
| 5 | Preservado | Comum |
| 6 (guardião) | Preservado | Raro |

Novato aproveita preservadas; experiente também danificadas; nenhum aproveita irrecuperáveis. Condição e raridade são dimensões independentes. Nome, raridade e quantidade 1 são provisórios: não há ficha de tentáculo no catálogo compartilhado atual. Cada confirmação gera um único evento local com identidade da carcaça, material, raridade, quantidade e instante; este mesmo histórico é fonte para UI e entrega. A janela de teste continua 150 s, coleta 3,2 s. Sem RNG, preço, contratação, progressão, venda, persistência ou multiplayer.

As primeiras quatro ameaças **mortas por golpe** geram carcaças distintas (inclui a irrecuperável); sequência de condição preservada/danificada/irrecuperável/preservada e raridade incomum/comum/raro/comum, em identidade de morte e não reutilizando o slot do inimigo vivo. Limite de carcaças é configurável 0–12; o padrão 4 não limita a ameaça em si. Despawn na transição ou fechamento não gera corpo. Depois do limite, ameaças adicionais não geram recurso. Coletor considera os novos corpos apenas no trecho corrente, sem retornar a trechos já concluídos. Cadáver de inimigo ainda vivo não existe; sem novo recurso artificial no cenário.

## Validação e próximo playtest

A/H até derrota real do chefe, volta à entrada, despacho, perseguição e transições de piso 0/1/0/2 sob 24/60/144 FPS (C++20/UBSan). Em execução assistida H60, novato confirmou 6 e experiente 9; ambos geraram quatro carcaças de ameaça. Parcial com dois inimigos originais vivos preserva identidade. Testes verificam limite, morte real vs despawn, condição vs raridade, troca antes de E, repetição, histórico fora do piso, morte/timeout e débito/entrega local exatamente uma vez. Sem evidência visual nativa nesta suíte.

André: jogue duas vezes, escolhendo C antes do E na segunda. Observe se os cards comunicam recompensas com clareza durante combate e troca de piso; se os corpos pulados e a decisão por um coletor melhor fazem sentido; se os respawns derrotados parecem compensar e se a escolta continua fluida sem prolongar artificialmente a dungeon. A configuração é demonstração, não balanceamento final. O HUD nativo e a aparência precisam de build Unreal e teste humano.
