# Voltar para a mesma luta depois de cair — NET-PROT-03

**Estado:** regra em C++20, testada em simulação. Não há conexão, login nem gravação em disco reais, e nada disto rodou no Unreal. Issue #50; prepara os casos N07 e N09 do [ensaio](ENSAIO-MULTIPLAYER.md) e a #27.

## O que corrige
O cliente da #26 recomeçava a contar os comandos do 1, e a autoridade ignora números já vistos. Quem fechava o jogo depois de 5 s de luta e voltava na hora ficava mais 5 s sem andar.

## Como quem integra usa
1. Validou a conexão nova do personagem: chame `Servidor::entra(personagem)`. Ele devolve o número da sessão. A anterior deixa de valer na hora, e o que ela tinha na fila é descartado.
2. Peça `Servidor::retrato(personagem)` **depois** de `entra`. Se houver retrato, o personagem está em uma luta, e o retrato diz qual. O jogador não escolhe a luta.
3. Crie `Cliente(instancia, tela, sessao)` e entregue o retrato. Até recebê-lo, o cliente não envia comandos.
4. Ao encerrar uma luta terminada, cada integrante ganha um `Desfecho`, mesmo que tenha caído. Ele fica em `pendentes` até `confirma`, que só devolve verdadeiro uma vez. Um efeito único, como gravar a conclusão, pende desse verdadeiro.

O número da sessão só separa a conexão velha da nova. **Não prova quem é o jogador:** isso continua sendo da conexão validada. Quem nunca chamou `entra` está na sessão 0.

## O que foi medido
- 419 quedas simuladas em instantes diferentes, com atraso de até 9 tiques por sentido e perda de até 20%: o herói voltou a obedecer em no máximo 25 tiques (0,4 s), e cliente e autoridade terminaram iguais.
- Doze defeitos colocados de propósito em `Rede.h` foram todos pegos por `Testes/volta.cpp`.

Enquanto a pessoa está fora, o herói fica parado e pode ser atingido, como já era:

| Ritmo | Sozinho e parado desde o início |
|---|---|
| 1 | perde em 11,3 s |
| 2 | perde em 9,6 s |
| 3 | perde em 8,6 s |

Em dupla, com o parceiro perto do inimigo e jogando bem, a luta foi vencida e quem caiu não levou dano, porque o inimigo persegue o mais próximo. `Testes/volta.cpp` com o argumento `tabela` repete a medição.

## Decisão que fica para o André
A tolerância de 60 s do ensaio não ajuda quem joga sozinho: a luta acaba antes. Opções para avaliar na #27, sem escolha feita aqui: deixar como está; proteger por alguns segundos quem caiu, o que abre a fraude de desligar a internet para escapar de um golpe; ou pausar só a luta solo, com limite de vezes.

## Limites conhecidos
- Desfechos e sessões ficam só na memória. Se o processo da autoridade cair, perdem-se.
- Não há prazo de expiração (N08), convite, saída voluntária nem retorno ao mapa público.
- `Desfecho` diz se a luta foi vencida. Quem tem direito a prêmio, e qual, não está decidido.
