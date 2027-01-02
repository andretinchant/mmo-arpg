# COM-PROT-03 — Encontro experimental no percurso (#34)

**Hipótese de playtest local.** Após #30 (duelo G) e relato positivo de André, testar a mecânica dentro do Cais real. Não é integração final #6, nem combate do serviço online #27. A build Unreal desta revisão ainda não foi executada.

## Para testar (depois do build Win64)

- Abra o `Iniciar.bat` no clone **separado** desta branch. O cais normal abre como antes.
- **H**, no percurso, alterna entre A (rota normal) e H (rota experimental) e **reinicia a incursão**. O HUD mostra `ROTA EXPERIMENTAL`; o alvo tem rótulos `CONCHA FECHADA`, `POLVO EXPOSTO` ou `POLVO PAUSADO`. H não atua nos duelos.
- Siga o corredor para leste desde o fronte: o **primeiro polvo comum**, no piso 0, é o único escolhido. Após vencê-lo, siga normalmente para elevador leste, módulo, retorno por queda/elevador, chefe e eclusa. Nenhum progresso é reiniciado ao derrotar esse polvo.
- **R** reinicia a rota na mesma opção; **H** volta à baseline (reinicia). **T/G** abrem o duelo original/experimental de #30 como antes; T volta ao cais normal. **1–3** preservam escolha de ritmo no duelo; movimento, esquiva, Q, F, E e M continuam.
- Pré-cheque mover nos dois sentidos com A/D ou setas. Faça três tentativas A e três H, alternando a ordem. Sem ensinar a estratégia: registre HP após primeiro polvo, tempo desde ponto de partida comum (cronômetro), número de erros e o relato espontâneo da leitura. O indicador H conta tempo **ativo no recorte**, não tempo total da incursão.
- Depois da leitura espontânea, compare dentro/fora da faixa, frente/flanco, esquiva e retorno à janela, inclusive perto das paredes. Observe se outros inimigos, mapa, sinais e câmera dificultam entender o ataque. Durante a linha vermelha, teste atravessar o limite azul de 8m (o golpe cancela sem contar esquiva); em presença de outro inimigo próximo/atacando, confirme que o polvo pausado tem concha dourada e texto distinto, enquanto o vizinho continua vulnerável. Prossiga até a eclusa em ao menos uma tentativa H; anote se o tempo adicional parece interessante ou espera.

## Regras específicas **deste** recorte (não aprovadas para produção)

O mapa, posições iniciais, pisos e progressão são os legados. Só `enemies[0]` (x18,y7, piso 0) recebe a máquina de estados de G. A vida continua 60, o martelo 25, o dano inimigo 12 e a velocidade de aproximação 2,35 m/s (valores legados deste encontro). Sinalização reutiliza referências mínimas de G: âmbar defesa, vermelho linha travada, pulso do tentáculo no impacto, turquesa cansaço. Tempos de G ritmo 2 como ponto de partida: defesa .55s, preparação 1.05s, recuperação 1.32s, pausa após resposta .54s; faixa 8m × 1.7m, inclusive nas bordas. São hipóteses, não novo balanceamento definitivo.

O perímetro experimental é de 8m do ponto inicial do primeiro polvo. É marcado em azul/turquesa no chão caminhável enquanto o alvo está vivo e o jogador no piso 0. A linha vermelha mostra a geometria do tentáculo e pode ultrapassar esse limite; o HUD explica que atravessar o limite cancela a estocada (não é esquiva bem-sucedida). A concha dourada fica visível em toda fase protegida, inclusive quando pausado, e desaparece na recuperação. A representação do perímetro usa 120 segmentos aproximando o círculo (não altera o cálculo matemático). Não bloqueia navegação, não exige matar o polvo para avançar e não teleporta/recarrega sua vida. Sair da área, mudar de piso/viagem, morrer ou vencer o encontro cancela a preparação e limpa os indicadores. Ao retornar, o inimigo vivo inicia novo ciclo com HP restante. A escolha de cancelar o ataque e de manter o inimigo de teste inativo fora do perímetro é **uma limitação deliberada do ensaio**, não uma regra de aggro futura.

Para isolar o teste, enquanto H está ativo o **vizinho ainda não engajado aguarda a vez de se aproximar**. Um outro inimigo vivo do mesmo piso já preparando golpe ou a menos de 3,2m tem prioridade: cancela-se o ciclo especial (sem dano fantasma, teleporte ou restaurar HP), enquanto o legado segue inalterado. Depois da morte do polvo de teste, das mudanças de piso ou da saída do recorte, os normais voltam à aproximação original. Esta arbitragem temporária não é decisão final de combate em grupo; testar se parece artificial. Chefe e demais ataques legados não adotam fases.

Q pode aplicar rede. F, caso o jogador retorne com o módulo, não quebra a guarda nem desloca a linha comprometida; na recuperação faz o puxão e 55 de dano legados, consumindo uma resposta. A queda do indutor conserva o dano/efeito original inclusive no polvo de teste, se estiver dentro do alcance. A fase especial não se estende aos outros inimigos.

## Evidência sintética e limitações

```bash
bash tools/test.sh
bash prototipos/sede/executar.sh test
```

G++ 14.2/C++20 com warnings como erro, UBSan. `Testes/rota_guarda.cpp` cobre defesa/bloqueio, compromisso, impacto frente/lado/trás, borda exata, invulnerabilidade e impacto único, recuperação e resposta única, derrota, saída do perímetro e piso, arbitragem com inimigo já comprometido, os dois repros de revisão (linha fora do perímetro e alvo pausado no mesmo golpe que acerta vizinho), predicados de visibilidade/cancelamento, reinício/modos, Q/F/queda e sequência de progressão. Compara ainda 300 passos dos inimigos normais após abater o alvo especial ao legado sem H. A suíte completa inclui duelos originais, G/C/D, limites, rota e rede independente A, sem alterar Arena/Rede.

| Política sintética, mesmo ponto inicial | HP ao matar primeiro polvo | Tempo simulado a 120Hz |
|---|---:|---:|
| A, aproxima e martela | 100 | 2,41s |
| H, reage lateralmente depois de .25s | 100 | 8,16s |
| H, aproxima e martela sem esquiva | 64 | 8,16s |

A leitura lateral evita 36 HP de dano nesta política; não prova que todo jogador precisa esquivar para ganhar nem que a espera/tempo adicional seja agradável. O terceiro bot ainda vence: diferença de risco, não dificuldade artificial por mais HP. Nos 12 percursos sintéticos A/H em 24,30,60,90,144,240 FPS, **todos** abriram o elevador leste, pegaram módulo, usaram queda, chegaram ao último piso, derrotaram o chefe e fecharam a eclusa com HP52 e três abates. A rota de regressão não representa toda política ou sequência possível.

Pendentes: build real UE, conferir HUD e H/A/T/G/R, correspondência visual-geometria, movimento/câmera, relatório humano. Sem arte final, sem adoção de regra de rede ou folga #26, sem publicação. Nenhuma alteração em site, sede, Arena.h, Rede.h, mapa/ativos e parâmetros dos outros inimigos. Reverter commits remove a opt-in e testes/documentação. #6 continua dependente de #3/#5 e resultado deste playtest.

