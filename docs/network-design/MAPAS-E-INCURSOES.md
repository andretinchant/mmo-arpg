# Mapas compartilhados e incursões privadas — NET-DES-01

**Estado:** proposta de desenho para revisão; nenhuma rede implementada.  
**Referências:** [issue #17](https://github.com/andretinchant/mmo-arpg/issues/17), [conceito em revisão #13](https://github.com/andretinchant/mmo-arpg/pull/13) (versão consultada: 6bcc595), [plano vigente](../PLANO.md) e [validação local #1](https://github.com/andretinchant/mmo-arpg/issues/1). O protótipo UE 5.9 é local; testes sintéticos do combate não demonstram sincronização entre clientes.

## 1. Requisitos e fronteiras

Confirmado por André (01/01/2027): MMO ARPG com câmera elevada; vários jogadores coexistem nos mapas públicos; cada incursão recebe um jogador solo **ou** o seu próprio grupo de até quatro pessoas. A incursão tem percurso com sentido narrativo, verticalidade, bloqueios, aquisição de capacidade/recurso, retorno e novos acessos. Cada percurso deve ser completável solo. O site e jogo compartilham definições de conteúdo, não o estado privado do personagem. A distribuição pretendida é Steam. Direção adicional confirmada: login, criação/seleção de personagens entre as quatro profissões iniciais em uma cena de casa/base; entrar no jogo retorna à última cidade-hub registrada. Cidades são espaço de convivência, mercados e exploração; a casa é base importante para recrutamento/produção. Confirmado às 18h51: a casa é sede da guilda pessoal gerenciada pelo jogador; todos os personagens da conta pertencem à mesma guilda, com progressão compartilhada. NPCs são membros/funcionários contratados. A referência PokéIdle informa a delegação/idle, não regras específicas ou propriedade intelectual. Equipamentos, níveis/atributos individuais e outros detalhes de estado ainda precisam de delimitação; regras de produção, salário e funcionamento durante ausência seguem abertas. Às 19h12, André confirmou que o boss vencido abre uma fase de extração antes do fechamento da instância: o jogador pode despachar coletores da sua guilda, percorrer o cenário e protegê-los, retornando recursos à infraestrutura produtiva da sede. Às 19h21, confirmou especializações (sushiman coleta tentáculos de polvos derrotados e minerador coleta minério), manutenção dos contratos e decisão de quantos NPCs levar/proteger para lucrar. Morte do coletor confirmada pelo servidor impede o retorno do mesmo NPC àquela instância para nova coleta. Isso não define disponibilidade após o fechamento ou perda permanente de contrato. A janela, quantidade, dano, custos, respawns, partilha, demais falhas e fechamento dependem de design; nunca tornam o coletor obrigatório para concluir a incursão.

Proposta para o primeiro ensaio, não regra definitiva de gameplay: mapa público único de teste; grupo explícito, sem fila automática; membros são admitidos somente ao criar uma incursão; nenhum estranho entra; grupo coopera em um desbloqueio comum daquela instância. Um marcador de conclusão por integrante admitido e simples retorno ao ponto público são suficientes para testar consistência, sem definir economia, loot real, dificuldade, morte, divisão do grupo ou persistência final. A prova não exige mundo inteiro, contas Steam, catálogo web funcional, chat, matchmaking, infraestrutura de produção ou escolha de banco/protocolo.

## 2. Responsabilidades lógicas (não processos/serviços obrigatórios)

```mermaid
flowchart TB
  C[Clientes de jogo]
  A[Autoridade de sessão e transferência]
  W[Mapa público P: presença e estado]
  I1[Instância privada I1: grupo A-D]
  I2[Instância privada I2: solo E]
  S[Estado privado autorizado e registro de operações]
  K[Catálogo canônico versionado]
  V[Visão pública aprovada]
  WEB[Site / enciclopédia]
  C -->|pedidos e eventos| A
  A --> W
  A --> I1
  A --> I2
  W --> S
  I1 --> S
  I2 --> S
  K --> W
  K --> I1
  K --> I2
  K --> V
  V --> WEB
```

A identidade da conta e a titularidade do personagem escolhido devem ser verificadas por uma futura fronteira de login/seleção. O cliente não define o hub de retorno nem seleciona personagem de outra conta. A autoridade usa o último hub autorizado registrado para esse personagem ao entrar no mundo, incluindo recuperação de uma saída sem incursão retomável. A casa da seleção, sede da guilda pessoal comum aos personagens da conta, não é automaticamente uma cidade pública. A fronteira de autorização associa conta, personagem e guilda; mudar de personagem não cria outra guilda nem copia seu progresso. A sessão e execução da incursão continuam vinculadas ao personagem admitido: não transferir automaticamente vaga, estado de combate ou autorização a outro personagem da mesma guilda. Este ensaio assume identidades sintéticas e um único hub de teste; login, criação, cena de seleção, mercado, recrutamento e produção permanecem fora da implementação.

O diagrama expressa fronteiras de autoridade, não a obrigação de distribuir cada caixa em um serviço. O cliente representa o jogo, coleta controles e pode prever/apresentar efeitos, mas a autoridade valida deslocamento, colisão, alcance, tempo de ataque, dano, interações, metas, desbloqueios, inventário e recompensas. Correções do servidor devem substituir previsões divergentes; resultado de teste visual não substitui a comparação do estado autorizado. Em mapa público somente presenças e eventos autorizados naquele mapa são replicados. Em incursão só os integrantes autorizados recebem o estado da sua instância. Uma coordenada idêntica em duas instâncias não torna seus objetos ou personagens equivalentes.

Identidades lógicas necessárias (não esquema físico):
- Identificador estável de personagem de teste e sessão autenticada/validada; não confiar no identificador fornecido pelo cliente como identidade.
- ID de mapa de conteúdo + ID de execução pública; ID de incursão de conteúdo + ID único de execução privada; versão de conteúdo usada na execução. Identidade das entidades deve distinguir as respectivas execuções.
- ID de grupo, versão da composição e lista de integrantes admitidos (1–4) vinculados à incursão; liderança e elegibilidade são validadas, e o registro autorizado define quem pode ingressar. Não tratar conhecimento do ID de execução como permissão.
- Estado do objetivo por instância: obstáculo fechado/aberto, item/estado de acesso, encontro resolvido, conclusão. Progressão compartilhada pertence à guilda pessoal da conta; inventário/equipamentos e demais detalhes individuais/compartilhados ainda precisam ser definidos. Ambos são privados, separados do progresso transitório da execução e da presença do personagem específico.
- Chave de operação e resultado registrado para transferências/conclusão, vinculados ao ator, tipo de operação, execução de origem/destino e parâmetros válidos. Dados sintéticos para teste; nenhum token, dado pessoal ou segredo em log de evidência.

O site consulta apenas definições publicáveis (identidade e versão compatíveis com o jogo, traduções, fichas de itens etc.). Sessões, composição de grupos, posições, inventário, logs internos e resultados de operações não são dados públicos. Nem o cliente nem o site recebem acesso direto ao armazenamento privado.

## 3. Ciclo de jogo e admissão

```mermaid
stateDiagram-v2
    [*] --> Publico
    Publico --> Transferindo: solicitar entrada e validar
    Transferindo --> Publico: falha confirmada antes de efetivar
    Transferindo --> Incursao: destino validado e entrada efetivada
    Incursao --> Desconectado: transporte perdido
    Desconectado --> Incursao: mesma identidade dentro da tolerancia
    Desconectado --> Retorno: sessao expirada
    Incursao --> Extracao: boss concluido validado
    Extracao --> Desconectado: transporte perdido
    Desconectado --> Extracao: reconectar durante fase elegivel
    Extracao --> Retorno: fechar janela ou sair
    Incursao --> Retorno: sair antes do boss
    Retorno --> Publico: destino publico efetivado
```

1. Entrar no mapa público com identidade e versão compatíveis. O servidor registra a execução pública e transmite aos demais jogadores elegíveis uma representação coerente de presença, posição e ações visíveis.
2. Solo conta como grupo de um. Antes da transferência, a autoridade confere presença, elegibilidade, composição, limite de quatro e ausência de transferência/participação conflitante. Composição não pode mudar entre validação e criação sem nova validação. Se grupo completo, não destacar um quinto participante implicitamente.
3. O pedido de entrada carrega uma chave de operação. O controlador autoriza e cria/reserva **uma** execução da incursão para a composição admitida. Cada cliente recebe admissão ligada à sua identidade, validade e execução; destino revalida a identidade e autorização. O ID isoladamente não concede acesso.
4. A transição tem estado explícito: reservar destino, confirmar entrada e retirar presença da origem sem personagem ativo em ambas. A interface mostra transferência pendente, falha recuperável ou destino confirmado. Não há execução concorrente de combate/loot em dois espaços para o mesmo personagem. Se falhar antes do compromisso, liberar reserva e manter origem; se resposta for perdida depois do compromisso, reconciliar o resultado registrado, não criar outra execução. Uma falha de membro não autoriza substituição silenciosa; no ensaio, entrada parcial não inicia objetivo e pode recuperar ou cancelar para o grupo, sem recompensas.
5. Na incursão, os membros movem-se, enfrentam o encontro e atravessam o percurso. A aquisição que libera o novo acesso é representada como estado daquela execução; qualquer membro autorizado observa sua evolução. Outra instância começa com estado independente. O cliente não pode sinalizar arbitrariamente "encontro venceu" ou "recompensa concedida".
6. Completado o objetivo, servidor verifica condições e elegibilidade, registra evento de conclusão e (quando houver recompensa de teste) seu efeito uma única vez. Saída antecipada não equivale a conclusão; proposta do ensaio: retorna ao mapa sem recompensa. No desenho ampliado, vencer o boss autoritativamente abre fase de extração, separada da conclusão do boss. Antes do fechamento, o jogador escolhe solicitar coletor próprio da guilda para ocorrência local autorizada. O servidor valida o vínculo da guilda, execução, identidade estável do contratado, disponibilidade, especialização compatível com recurso e controles de admissão, e controla entidades/ameaças, movimento, progresso de coleta e resultado; a mesma ocorrência não fica disponível simultaneamente para consumos incompatíveis. O grupo escolhe quantos coletores levar e pode protegê-los de ameaças/respawns menores conforme design, equilibrando manutenção e possibilidade de retorno. A autoridade confirma dano/morte, registra o estado terminal morto nesta execução pela identidade do contratado + ID da instância e recusa a reentrada/retomada do mesmo NPC nessa instância, inclusive com nova chave, troca de sessão ou personagem. Não assumir perda permanente do contrato, recuperação pós-instância ou disponibilidade futura. Ausência/desconexão não é automaticamente morte. Estações da sede e regras econômicas pertencem ao desenho #23; sem acesso cruzado de I1/I2. Recurso coletado/reservado não é entrega confirmada: vincular o efeito ao despacho, execução e titular elegível permite retorno/reconciliação sem duplicar recursos. Após fechamento, não aceitar novo despacho; conferir resultados confirmados/pendentes e falhas sob política a decidir, sem perda, recompensa ou penalidade automática não aprovada, além da vedação de reentrada na execução em caso de morte confirmada. Na prova inicial de rede, a fase poderá ser representada por marcador autorizado sem NPC/produção; as regras de extração terão tarefa incremental própria. Ao finalizar/abandonar, transferir para uma execução pública autorizada; a referência de retorno é a última cidade-hub registrada e autorizada, não necessariamente o mesmo canal futuramente. A política de troca de hub e atualização desse registro ainda precisa de definição; não gravar a localização transitória da incursão como hub. Liberar instância apenas quando não houver participantes elegíveis para retomada nem resultados pendentes de reconciliação.

## 4. Reconexão, repetição, falhas e isolamento

**Retomada:** para a prova, usar tolerância de desconexão configurável de 60 s (valor apenas do teste). Enquanto vigente, a lista de admissão e a execução continuam vinculadas ao personagem; avatar sem conexão não aceita comandos. Ao retornar, validar identidade, invalidar sessão antiga, restaurar estado autorizado atual (combate ou extração, conforme fase elegível; não reabrir instância fechada) sem clonar avatar ou reaplicar início/recompensa. Não prometer imunidade, pausa, posição exata após combate ou política de morte. Ao expirar, marcar saída e reconciliar retorno público; se todos saírem, encerrar após resolver operações. Recuperação de processo/host ou queda permanente requer política de persistência distinta; ainda não demonstrada pelo teste de perda de conexão. A tolerância proposta não escolhe regra comercial.

**Operações duplicadas:** uma resposta perdida não prova falha. A mesma identidade e chave com mesma intenção retorna o resultado original (inclusive erro terminal), não repete efeito. Mesma chave com destino/parâmetros distintos deve ser rejeitada. Operações concorrentes para o mesmo personagem/grupo são serializadas logicamente ou resolvidas por uma transição condicional sobre versão/estado; nova chave não contorna associação exclusiva à execução. O efeito de conclusão por identidade elegível e evento da incursão deve ser único independentemente da chave apresentada. Quando houver efeito de progressão da guilda, associá-lo à guilda autorizada e evento elegível correspondente, sem multiplicar efeito ao selecionar outro personagem da conta. Regras de participação de personagens da mesma conta e recompensa individual/coletiva não foram escolhidas. Em uma futura implementação persistente, registrar deduplicação e efeito de progresso/recompensa atomicamente, ou com um mecanismo equivalente de reconciliação verificável. Retentativas operacionais devem tratar estados pendentes explicitamente. Isso é requisito de efeito único, não afirmação de entrega de mensagens exatamente uma vez. O ensaio pode usar armazenamento temporário sob uma autoridade viva; não validará durabilidade após reinício.

**Isolamento e limites de confiança:** validar cada ação usando execução, entidade, sessão, composição e estado autorizados. Ignorar/rejeitar pedidos com entidade de outro espaço, admissão ausente, sessão antiga, objetivo fora de sequência ou alcance inválido. IDs de instância não são tokens. Não difundir estado privado para o mapa público, outro grupo/destino ou site. Registre rejeição sem expor estado privado do alvo. Nunca aceitar dano, abertura, recompensa, posição ou resultado enviados pelo cliente como fato. O teste deve observar tanto ausência de mensagens privativas indevidas no receptor quanto ausência de efeitos entre instâncias: invisibilidade na UI é insuficiente. Prever limitação de requisições e expiração de credenciais no projeto futuro, sem implementar login, chaves ou produção nesta issue.

## 5. Decisões pendentes e opções

A confirmação do gênero não define automaticamente topologia de servidores. Priorizar escolhas que a experiência e a prova possam distinguir. Propostas de ensaio não são decisões do produto.

| Pergunta para André | Opções e consequência | Proposta para validar primeiro |
|---|---|---|
| Como o mundo social é organizado? | Mundo contínuo maximiza encontro espontâneo, exige gestão de carga; mapas/canais limitam a carga e facilitam agrupar, mas podem separar amigos; capacidade por área e troca de canal exigem regras. | Um mapa público pequeno com cinco clientes. Medir presença, visibilidade e latência; só então definir canais e política de encontro. |
| Como formar grupo e entrar? | Convites/grupo próprio preservam intenção; fila automática reduz espera mas introduz composição, critérios e deserção; ingresso depois do início exige regras de elegibilidade e checkpoint. | Convites/identidades de teste, composição fixa 1–4 no ingresso, rejeitar estranhos e quinto participante. Discutir entrada tardia e expulsão depois. |
| Como progresso coletivo funciona? | Desbloqueio comum da instância facilita exploração conjunta; desbloqueio pessoal cria diferenças de acesso e espera; progresso persistente compartilhado muda repetição e reentrada. | Estado comum daquela execução e possibilidade solo equivalente; testar cooperação e retorno, sem decidir se a capacidade persiste. |
| Como tratar saída/reconexão? | Manter execução por tolerância permite retomar; checkpoint persistente suporta reinício e sessões longas com maior complexidade; reiniciar reduz custo mas pode punir jogador. | Reconexão após interrupção curta em execução ainda viva e expiração controlada. Escolher tolerância real após feedback e medir custos. |
| Como loot e recompensa convivem com solo/grupo? | Loot comum favorece disputa/negociação; loot pessoal facilita justiça e impõe economia; elegibilidade por presença/contribuição, reentrada e desconexão têm trade-offs. | Marcador sintético individual de conclusão; sem valor econômico. Definir regras de recompensa e participação antes de persistir inventário. |
| Capacidade, disponibilidade, região, orçamento? | Mais jogadores por mapa aumentam presença e custo/complexidade de replicação; canais/áreas isolam falhas, podem fragmentar a população. Metas de latência e simultaneidade mudam custo e estratégia. | Baseline verificável com cinco clientes, sem prometer escala. Observar consumo de recursos, eventos, latência e falhas. Definir metas de produto e carga antes da arquitetura de produção. |

Outras regras necessárias antes de compromisso técnico: persistência e validade do último hub (fallback se fechado), permissões da sede da guilda pessoal e granularidade de inventário/níveis/equipamentos entre personagens, limites de mercados/produção e extração pós-boss (janela, partilha, quantidade e especialização de coletores, proteção, dano, interrupção/abandono, condição após morte fora da execução e entrega no fechamento; escopo de economia e rede incremental), PvP/segurança no mapa público, morte e reviver na incursão, composição de profissões, dificuldade adaptativa, perda de progresso, elegibilidade e retorno após desconexão, recuperação após crash, versão antiga do cliente, moderação. Decisões de segurança e proteção de dados são requisitos transversais; seleção de motor de backend, protocolo, hospedagem, tecnologia de armazenamento, login/Steam e forma de implantação ficam para tarefas posteriores.

## 6. Evidência da próxima etapa

A implementação mínima terá sua própria issue e critérios descritos em [ensaio multiplayer](ENSAIO-MULTIPLAYER.md). A aprovação deste desenho não confirma código, build, comportamento sincronizado, segurança em produção ou capacidade de MMO. Após o ensaio, André deverá jogar o trecho, inicialmente solo e depois em grupo, avaliar leitura dos demais jogadores, continuidade do percurso, motivo do desbloqueio e sensação de retorno; só então priorizar o próximo incremento. O trailer usa gameplay verificado e aprovado, não este diagrama.
