# Voltar para a mesma luta depois de cair — NET-PROT-03

**Estado:** regra em C++20, testada em simulação. Não há conexão, login nem gravação em disco reais, e nada disto rodou no Unreal. Issue #50; prepara os casos N07 e N09 do [ensaio](ENSAIO-MULTIPLAYER.md) e a #27.

## O que corrige
O cliente da #26 recomeçava a contar os comandos do 1, e a autoridade ignora números já vistos. Quem fechava o jogo depois de 5 s de luta e voltava na hora ficava mais 5 s sem andar.

## Como quem integra usa
1. Validou a conexão nova do personagem: chame `Servidor::entra(personagem)` e guarde a `Conexao` devolvida **do lado da autoridade**, junto da conexão de rede. A anterior deixa de valer na hora, e o que ela tinha na fila é descartado. Se não vier `Conexao`, recuse a entrada: os números de sessão acabaram (são 32 bits), nada mudou para quem já está, e só reiniciar a autoridade libera novas entradas.
2. Passe essa `Conexao` em toda chamada: `recebe`, `retrato`, `pendentes` e `confirma`. O pacote do cliente não declara sessão nem personagem, e nada que venha dele deve preencher esses campos.
3. Peça `retrato` **depois** de `entra`. Se houver retrato, o personagem está em uma luta, e o retrato diz qual. O jogador não escolhe a luta.
4. Crie `Cliente(instancia, tela, sessao)` e entregue o retrato. Até recebê-lo, o cliente não envia comandos. Ele descarta retratos feitos para outra sessão.
5. Ao encerrar uma luta terminada, cada integrante ganha um `Desfecho`, mesmo que tenha caído. Ele fica em `pendentes` até a conexão atual chamar `confirma`, que só devolve verdadeiro uma vez. A confirmação atrasada de uma conexão antiga não gasta o resultado.

O número da sessão separa a conexão velha da nova e não se repete no mesmo servidor, nem entre personagens: o retrato de um, entregue por engano a outro, é ignorado. Ele é previsível, não é segredo e **não prova quem é o jogador**: isso continua sendo da conexão validada. Usar só o personagem, sem sessão, vale apenas para quem nunca chamou `entra`.

## As mensagens em bytes
`Source/CaisAmbar/Mensagem.h` escreve e lê `Pacote` e `Retrato` (issue #57). Mande `escreve(...)` e, na chegada, use só o que `lePacote` ou `leRetrato` devolver.

- A mensagem vale inteira ou é recusada: cortada, com sobra, de outra versão ou tipo, com quantidade acima do limite, com bit desconhecido ou com número não finito.
- Ler não é autorizar nem provar. A leitura confere só a forma: não diz quem mandou, nem se os valores de um retrato fazem sentido juntos. Quem garante a origem é a conexão validada do adaptador (#27). Um pacote bem formado ainda passa por `Servidor::recebe`, com a `Conexao` guardada pela autoridade. Nenhuma mensagem do cliente tem campo de personagem ou sessão.
- Os números vão sem perda, para a previsão do cliente bater com a autoridade. Compactar fica para depois, se a medição real pedir.
- Mudou um campo, mude `Versao`.

Tamanho medido a 60 envios por segundo, sem contar o que o transporte acrescenta: pacote de até 307 bytes e retrato de 216 (sozinho) a 372 bytes (quatro pessoas). Por pessoa, com 10% de perda, sobem perto de 15 kB/s e descem de 11 a 20 kB/s.

## O que foi medido
- 419 quedas simuladas em instantes diferentes, com atraso de até 9 tiques por sentido e perda de até 20%: o herói voltou a obedecer em no máximo 25 tiques (0,4 s), e cliente e autoridade terminaram iguais.
- Dezoito defeitos colocados de propósito em `Rede.h` foram todos pegos por `Testes/volta.cpp`.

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
- Desfechos e sessões ficam só na memória. Se o processo da autoridade cair, perdem-se, e os números recomeçam. O adaptador precisa derrubar toda conexão do processo anterior.
- Não há prazo de expiração (N08), convite, saída voluntária nem retorno ao mapa público.
- `Desfecho` diz se a luta foi vencida. Quem tem direito a prêmio, e qual, não está decidido.
