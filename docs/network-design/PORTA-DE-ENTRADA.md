# Porta de entrada da autoridade — NET-PROT-06

**Estado:** regra em C++20, testada sem rede. Não é login, não usa criptografia e nada disto rodou no Unreal. Issue #59; prepara o adaptador da #27. Complementa [a volta à luta](VOLTA-A-LUTA.md).

`Source/CaisAmbar/Porta.h` fica entre o transporte e `Rede::Servidor`. Quem integra só leva bytes e sorteia bilhetes e desafios.

## Como funciona
```mermaid
sequenceDiagram
  participant C as Cliente (Visitante)
  participant P as Autoridade (Porta)
  C->>P: Apresentação: bilhete + selo (tentativa, personagem esperado, desafio)
  P->>C: Aceite: o mesmo selo + sessão
  P->>C: Retrato: o mesmo selo + sessão
  C->>P: Comandos
```

1. **Bilhete.** Um por personagem, com prazo, registrado do lado da autoridade. Ele só serve para entrar. Vencer, trocar ou revogar não derruba quem já está dentro.
2. **Selo.** Diz de qual tentativa de entrada se fala: o número da tentativa, que o cliente conta e só sobe, o personagem que ele espera e um desafio sorteado. Tudo o que a autoridade manda volta com o selo da tentativa a que responde. O cliente compara o selo inteiro antes de ler o resto e ignora o que não for igual. Dizer o personagem não dá direito a ele: a autoridade vai pelo bilhete e recusa se não baterem.
3. **Sessão.** Nasce no aceite. O cliente nunca a envia de volta: a autoridade sabe de quem é a mensagem pela ligação por onde ela veio.
4. **Reentrada.** O mesmo bilhete serve até vencer, porque o aceite pode se perder no caminho. Cada uso em ligação nova abre sessão nova e derruba a anterior. Há no máximo uma presença por personagem.
5. **Repetição.** A mesma apresentação na mesma ligação devolve o mesmo aceite. Uma apresentação diferente ali é falta.
6. **Faltas.** Mensagem malformada, mensagem antes do aceite e bilhete errado contam falta. Na quinta, a ligação é fechada. Quem não se apresenta em 5 segundos também é fechado. Comando repetido ou de outra luta não é falta, porque acontece quando a rede atrasa.
7. **Recusa sem motivo.** Bilhete inexistente, vencido ou revogado dão a mesma resposta.

## Contrato da tentativa
**A tela nunca mostra algo de uma tentativa anterior como se fosse da atual, nem por um instante.**

- `Visitante` é um só por programa aberto, e é a única fonte do que a tela mostra: `jogo()`, `desfechos()`, `aceito()` e `recusas()`.
- `recomeca` abre a tentativa seguinte e apaga tudo na hora, antes de qualquer mensagem. Até chegar algo dela, não há o que mostrar. A aplicação pode dizer "reconectando", mas não deve guardar cópia do que mostrava.
- O que separa uma tentativa da outra é o número dela, que não se repete. Não depende do sorteio, da ordem de chegada nem do número da sessão, que recomeça com o servidor.
- No limite de 32 bits, `recomeca` recusa e a tentativa atual continua.

O desafio separa o que o número não alcança: o programa fechado e aberto de novo, que recomeça a conta do 1. Quem quiser cobrir também isso sem sorteio pode guardar o último número e passá-lo ao criar o `Visitante`.

## Geração de cada ligação
O número da ligação sai de `abre()` e nunca se repete no mesmo processo. Ele é a geração daquela conexão, e não o lugar dela no transporte.

- Prenda o número à conexão quando ela abrir, e leve-o em todo aviso, mensagem ou tarefa que ela agendar. Nunca procure o número pelo lugar na hora em que a tarefa roda: o lugar já pode ser de outra pessoa.
- Uma geração extinta não faz mais nada. Mensagem dela manda fechar e não muda o resto, e o aviso de fechamento repetido ou atrasado não derruba a atual.
- `fecha` e `derruba` falam de gerações. Feche a conexão daquela geração, e não a que estiver no mesmo lugar agora.
- Zero em `abre()` quer dizer que os números acabaram. Recuse a conexão. Quem está dentro continua.

## Como quem integra usa
- `registra(personagem, bilhete, validade)` antes de abrir a entrada. Os 16 bytes do bilhete e os 8 do desafio vêm de um gerador seguro do sistema. Nenhum dos dois vai para log, captura ou anexo.
- `abre()` quando o transporte abrir, guardando o número, e `fechou(ligacao)` quando fechar.
- `chega(ligacao, bytes, tamanho)` a cada mensagem. Envie `resposta`. Feche a ligação se `fecha`, e também a ligação `derruba`, se vier. Aplique `efeito` uma vez, quando vier.
- A cada tique: `Servidor::avanca`, depois `avanca` da porta, e feche as ligações que ela devolver.
- No cliente: um `Visitante` por programa. A cada conexão nova, `recomeca(bilhete, desafio)` e envie `apresenta()`. Entregue tudo o que chegar a `chega`.
- Para cada ligação: envie `retrato(ligacao)` e, até serem confirmados, `desfechos(ligacao)`.

## O que foi testado
`Testes/porta.cpp`, com UBSan:
- troca de aceite, retrato e resultado entre dois clientes, antes do aceite, antes da primeira foto, depois de uma foto válida e depois de voltar;
- bilhete errado, vencido, trocado, revogado e usado em duas ligações, e a queda da ligação antiga chegando atrasada;
- comandos repetidos, antigos, do futuro e de outra luta, e confirmações a mais, comparados tique a tique com um servidor que não os recebeu;
- identificador zero, de outro personagem, de outra sessão e de outra luta, antes do aceite, antes da primeira foto e com a luta em andamento;
- o contrato da tentativa: 24 tentativas seguidas com o mesmo desafio e o mesmo bilhete, e com o servidor reiniciado para repetir também sessões e lutas. Depois de cada passo, tudo o que já tinha chegado antes é entregue de novo, e o que a tela mostraria não muda;
- mensagens e avisos atrasados de uma conexão que acabou por queda, reentrada, faltas ou prazo, com o lugar já reaproveitado, comparados tique a tique com um servidor que não os recebeu;
- oito programas sorteados, cada um sempre com o mesmo desafio, com mensagens guardadas, trocadas e estragadas. O teste anota à parte a quem e a qual tentativa cada mensagem foi mandada, e nenhuma das 146 mil de outra tentativa mudou a tela;
- 69 defeitos colocados de propósito, todos pegos, um deles só com ASan.

## Limites conhecidos
- Tudo isto supõe um adaptador correto: que ele prenda cada mensagem à geração certa, rode em uma linha de execução só e feche o que a porta mandar fechar. Isso só a #27 prova.
- **Quem copia o bilhete entra.** Sem conexão criptografada, ele pode ser lido no caminho. Serve para a prova na mesma máquina, e não para internet. O login de verdade substitui o bilhete.
- O selo evita engano de entrega e soma 18 bytes a cada mensagem da autoridade. Ele não prova ao cliente que o servidor é o verdadeiro.
- Duas pessoas com o mesmo bilhete ficam se derrubando. Não há limite de reentradas por minuto.
- Não há limite de ligações abertas nem de mensagens por segundo. Isso fica com o transporte.
- O prazo de 5 segundos e as cinco faltas são valores do ensaio.

Para reverter, remova `Porta.h`, `Testes/porta.cpp`, este arquivo e os tipos 3 a 8 de `Mensagem.h`.
