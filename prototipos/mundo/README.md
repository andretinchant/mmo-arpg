# NET-PROT-04 · Da cidade à incursão em grupo, e de volta

Regras em C++20 do caminho descrito em [mapas e incursões](../../docs/network-design/MAPAS-E-INCURSOES.md): cidade compartilhada, grupo de 1 a 4, entrada, percurso e volta. Issue #53, prepara a #27 e **não a substitui**. É uma autoridade só, em memória. Não há transporte, login, disco, combate nem Unreal.

```bash
bash prototipos/mundo/executar.sh          # testes, perto de 5 s
bash prototipos/mundo/executar.sh tabela   # quantas presenças cada jogador recebe na cidade
```

## Como funciona
1. **Conexão.** Quem integra valida o jogador e chama `conecta`. A conexão anterior deixa de valer, e o personagem volta para onde a autoridade diz que ele está.
2. **Cidade.** Cada um recebe só quem está ligado, na cidade e dentro do alcance da vista.
3. **Grupo.** Por convite do líder, até quatro. Se o líder sai, o seguinte assume.
4. **Entrada em duas fases.** O líder pede, e a autoridade reserva uma incursão para a composição daquele momento. Cada cliente avisa que carregou. Quando o último avisa, o grupo inteiro muda de lugar no mesmo passo. Se alguém desiste, cai ou estoura o prazo, ninguém sai da cidade.
5. **Percurso.** Um corredor com alavanca, porta e fim. A autoridade confere lugar, distância e ordem.
6. **Conclusão e volta.** Concluir marca cada integrante uma vez e não expulsa ninguém, para a janela de extração caber ali. Cada um volta quando pede.

## Pedidos repetidos e atrasados
- **Todo pedido diz sobre o que é.** Andar, abrir, concluir, desistir e voltar levam o número da execução, que nunca se repete. Se o personagem já está em outra, o pedido é recusado sem efeito.
- **Pedidos de grupo e de entrada levam o `Momento` da vista que a pessoa tinha:** grupo, `versao` e `vinculo`. O `vinculo` é do personagem: muda quando ele entra ou sai de grupo, reserva ou incursão, cai ou se conecta. A `versao` é do grupo: muda sempre que isso acontece com qualquer integrante. Os dois só sobem. Um pedido novo só vale se o momento ainda for o mesmo. Assim, um pedido feito antes de todos poderem entrar não abre nada quando passam a poder: o líder precisa pedir de novo.
- **Cada convite tem um número e vale uma vez.** Aceitar leva esse número e o `vinculo`.
- **Repetir** com a mesma chave e o mesmo pedido devolve o resultado original, sem repetir o efeito, inclusive quando foi uma recusa. A mesma chave com outro pedido é conflito. Para tentar de novo, use outra chave e a vista atual.
- **O resultado traz o estado de agora.** `estado` diz se a execução está reservada, em curso, concluída, cancelada, vencida ou encerrada, e `dentro` diz se o personagem ainda está ligado a ela.

## Casos do ensaio
| Caso | Simulado aqui | Falta provar com rede real |
|---|---|---|
| N01 cidade | presença, movimento e alcance da vista | atraso observado, dois clientes de verdade |
| N02 máximo e solo | quatro, solo e quinto recusado, mesmo com convites a mais | o mesmo, com processos separados |
| N03 repetição | uma incursão por pedido repetido ou chave nova; composição trocada é recusada | perda de pacote real |
| N04 interrupção | todos entram ou ninguém entra; desistência atrasada não derruba a reserva nova | carga real de mapa |
| N05 avanço isolado | a porta abre só na incursão certa | obstáculo visível na tela |
| N06 acesso indevido | ordem, alcance, número e sessão alheios recusados | conferir o que chega a cada receptor |
| N07 volta | mesma incursão, lugar e estado; sessão antiga recusada | queda real de conexão |
| N08 expiração | sai da incursão e do grupo em 60 s exatos | o mesmo, com relógio real |
| N09 conclusão única | um marcador por integrante | gravação que sobreviva a reinício |
| N10 volta e nova entrada | volta única, nova incursão começa fechada; volta atrasada não tira da nova | transição de mapa |

Além dos casos, 225 mil pedidos sorteados, com conexões e telas velhas, chaves repetidas e números alheios, não quebraram nenhuma destas regras: um lugar por personagem, grupo até quatro, nada visto de outra incursão e um marcador por conclusão. Oitenta defeitos colocados de propósito em `mundo.h` foram pegos.

## Quanto a cidade pesa
Presenças que cada jogador recebe por tique, numa praça de 60 m de lado e vista de 18 m:

| Jogadores | Espalhados, média | Todos juntos na praça |
|---:|---:|---:|
| 50 | 11 | 49 |
| 100 | 21 | 99 |
| 200 | 42 | 199 |
| 500 | 106 | 499 |

O alcance da vista ajuda quando as pessoas se espalham e não ajuda em nada quando se juntam, que é o que uma praça provoca. Isso pesa na escolha entre um mundo só e canais.

## Hipóteses, não decisões
- Tolerância de 60 s, prazo de carga de 30 s, vista de 18 m e 20 tiques por segundo.
- Quem caiu há menos de 60 s quando o grupo conclui também recebe o marcador.
- Todos precisam estar na cidade e ligados para entrar. Ninguém entra depois.
- Voltar põe o personagem no centro da cidade.

## Decisões do André
- Quantas pessoas por cidade, e se haverá canais.
- Se dá para entrar numa incursão já começada, ou repor quem saiu.
- Se quem caiu antes do fim merece o resultado do grupo.

## Limites
- Não está ligado a `Source/CaisAmbar/Rede.h`. A volta à luta (#50) tem um número de sessão próprio. Na integração, os dois devem nascer da mesma conexão validada.
- As chaves de pedido e o fim de cada execução ficam guardados para sempre. Um serviço real precisa de prazo de descarte.
- Um passo atrasado, dado na cidade antes de ir e voltar de uma incursão, ainda vale: move no máximo um passo. A ordem dos comandos de movimento é assunto de `Rede.h`.
- Se alguém do grupo chega, cai ou se reconecta bem na hora em que o líder convida ou pede a entrada, o pedido é recusado e precisa ser refeito com a vista nova.
- Os contadores têm 32 bits e não há recusa no limite. Um serviço real precisa dela.
- Nada sobrevive a reinício da autoridade.

Para reverter, remova `prototipos/mundo/`.
