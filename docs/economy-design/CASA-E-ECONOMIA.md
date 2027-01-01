# Economia da casa — recrutamento, produção e reinvestimento (ECO-DES-01)

**Proposta de modelagem**, sem código, valores de balanceamento, esquema de banco, API ou monetização. Fonte: [issue #21](https://github.com/andretinchant/mmo-arpg/issues/21), [conceito #13](https://github.com/andretinchant/mmo-arpg/pull/13) (blob 5fc1e43e2a41394a017452910fc35c5fb9f32651 consultado), [rede #19](https://github.com/andretinchant/mmo-arpg/pull/19) e [plano](../PLANO.md). O protótipo atual ainda é local.

## 1. Direção confirmada e fronteiras

André confirmou em 01/01/2027 que a casa não é apenas cosmética: o jogador contrata NPCs para trabalharem em sua base, paga salários e pode melhorar sua equipe. Trabalhadores melhores podem produzir mais rápido, com maior qualidade, proporcionar buffs ou ampliar o resultado, conforme função e características. A exploração/combate nas incursões solo ou em grupo até quatro fornece recursos ou itens; o jogador volta à cidade-hub compartilhada, compra/vende no mercado, e a renda sustenta/reinveste na casa. A seleção de personagem ocorre em cena de casa e a entrada no mundo retorna à última cidade-hub autorizada. Em complemento confirmado às 18h51, a guilda pessoal é gerenciada pelo jogador: todos os personagens da conta pertencem à mesma guilda, com progressão compartilhada entre eles, e a casa é a sede. NPCs recrutados são membros/funcionários da guilda. O conceito de delegação/idle tem referência em PokéIdle, sem copiar suas propriedades intelectuais ou regras. A progressão compartilhada é direção confirmada, mas quais componentes de nível individual, inventário/equipamento, atributos ou estado de sessão são compartilhados ainda devem ser especificados.

O desenho busca criar decisões interessantes entre aventuras: a casa transforma recursos obtidos em capacidade de produzir, novas escolhas de combate/exploração e itens comercializáveis. O jogador deve perceber a contribuição concreta de cada contratado. A produção é delegada/idle, com o jogador gerenciando a guilda; a confirmação dessa direção não define a política temporal, inclusive o que acontece quando a conta está offline. Não está definido se a produção substitui ou complementa crafting pessoal, quais trabalhadores/funções existem, nem se o jogador deve voltar diariamente. Não presumir punição por ausência, produção ilimitada, regras de despedimento, empréstimos, compra com dinheiro real, negociação fora do jogo, raridades, periodicidade salarial ou desbloqueios obrigatórios. Todos os recursos monetários abaixo são **ficcionais, internos ao jogo**.

## 2. Modelo de domínio lógico

```mermaid
flowchart TB
  CAT[Catálogo aprovado e versionado]
  DEF[Definições NPC / funções / atributos]
  REC[Definições de itens / receitas / benefícios]
  WEB[Site e enciclopédia pública]
  CAT --> DEF
  CAT --> REC
  CAT --> WEB
  A[Conta autenticada] -->|titularidade| P[Personagem escolhido]
  A --> O[Guilda pessoal e progressão compartilhada]
  P -->|membro da mesma guilda da conta| O
  O --> H[Sede da guilda]
  P --> I[Incursão e resultado autorizado]
  I --> V[Inventário e recursos privados]
  H --> CT[Contrato / NPC contratado]
  DEF --> CT
  CT --> OPR[Ordem de produção]
  REC --> OPR
  V -->|reserva de insumos| OPR
  OPR -->|resultado validado| V
  CT --> W[Obrigação salarial]
  O --> L[Saldo e registros de movimentação autorizados]
  W -->|liquidação| L
  V --> M[Oferta/compra/venda no mercado do jogo]
  M -->|liquidação| L
  L -->|reinvestir| CT
  CT --> B[Benefícios autorizados ao personagem]
```

As setas são relacionamentos/responsabilidades e fluxos de valor, não serviços, tabelas, cardinalidades comerciais ou operações de API. A conta autoriza o personagem e delimita a guilda pessoal: todos os seus personagens têm a mesma guilda/sede e progridem nela em comum. Modelar esse progresso como canônico da guilda, não cópias por personagem. O sistema futuro deve explicitar como cada personagem acessa a guilda e qual saldo/inventário o contrato movimenta; não inferir que equipamentos, atributos individuais específicos, sessão ou todos os estoques são partilhados.

| Conceito lógico | Identidade e vínculo | Estado e responsabilidade |
|---|---|---|
| Conta e personagem | A identidade autenticada autoriza a seleção de um personagem de sua titularidade. | Identificadores, permissões, último hub e estado de sessão do personagem; progresso compartilhado é da guilda. Campos individuais e equipamentos ainda a detalhar; estado privado. |
| Guilda pessoal e sede | Guilda canônica vinculada à conta, todos os seus personagens membros; casa como sede. | Progressão compartilhada, membros NPC/funcionários, instalações, capacidade, acesso, estoque ou vínculo a inventário; regras de visita e expansão abertas. |
| Definição de NPC, função e atributos | ID público canônico + versão; descrição, capacidades possíveis, requisitos e referências de apresentação. | Catálogo compartilhado entre jogo/site após aprovação; não presumir atributos concretos de um empregado ou divulgar conteúdo inédito. |
| NPC contratado / contrato | Identidade de contratação ligada à guilda/sede autorizada, definição/versionamento, vigência e condições aceitas. | Atributos efetivos, disponibilidade, função atribuída, benefícios reconhecidos, remuneração e obrigações. Distinto de ficha pública; estado individual privado. Não decidir se o NPC é único no mundo ou pode haver vários da mesma definição. |
| Receita, insumo, item, benefício | Definições de conteúdo versionadas; relações de elegibilidade, inputs/outputs possíveis. | Informação de produto publicável após revisão; fórmulas ocultas, spoilers e dados administrativos não precisam estar no site. |
| Ordem de produção | Identidade da ordem, base/contrato/receita e versões/snapshot das condições válidas, autor, associação de insumos. | Reserva, execução, bloqueio, resultado, coleta/entrega, cancelamento e motivo. Estados/etapas concretas variam com política futura. |
| Obrigação salarial | Identidade única por contrato e competência/evento remunerável definido. | Condições registradas, pendência/liquidação e histórico de valores; sem presumir duração, calendário nem efeito do atraso. |
| Saldo e movimentações | Titular autorizado, unidade monetária virtual, ID de operação/effect. | Créditos, débitos, reservas, obrigações, origens/destinos, lançamentos auditáveis. Saldo resultante é derivado de operações válidas; nenhuma integração com dinheiro real. |
| Inventário/estoque | Titular autorizado, identidade de item efetivo, definição/quantidade, lote/qualidade se aplicável. | Disponibilidade, reserva, transferência e consumo; não expor coleção privada no catálogo. |
| Incursão | Identidade de execução/evento de conclusão + elegibilidade por participante, conforme desenho #19. | Somente resultado confirmado pelo servidor habilita recursos ou recompensa; não aceitar declaração do cliente. Regras de loot e vínculo do titular pendentes. |
| Mercado | Identidade de oferta, vendedor/comprador autorizados, item reservado e condições comerciais aceitas. | Visibilidade de oferta conforme regra do hub, estoque, preço, venda/cancelamento, crédito/débito. Vitrine pública não é acesso ao livro privado. |

O site pode apresentar fichas e receitas publicadas, não contratos, salários, saldo, histórico de venda de um usuário, identificadores de sessões, ou configuração de seus limites. A exposição de estatísticas agregadas ou ofertas públicas depende de modelo posterior; não é necessária para o catálogo MVP. Separar versões de conteúdo em vigor e condições capturadas em uma ordem/contrato para que uma revisão de item/NPC não altere retroativamente obrigações/resultados já confirmados. A regra de migração e expiração de versões é outra decisão.

## 3. Exemplo de jornada fictícia (sem valores, fórmulas ou prazos)

As funções abaixo são rótulos demonstrativos, não NPCs, itens ou receitas aprovados. Na troca de personagem, todos os membros da conta continuam na mesma guilda e encontram a progressão da sede/equipe compartilhada, sem recriar o contrato ou a ordem.

1. Um personagem volta de uma incursão ao hub com material recuperado. O servidor associa o recurso à participação elegível e registra a aquisição no inventário. O jogador escolhe entre vender o material, atribuí-lo a uma ordem ou preservá-lo para outra necessidade.
2. Na base, compara fichas publicáveis de dois candidatos fictícios: um orientado à velocidade e outro à qualidade. Escolhe um segundo suas prioridades e confirma condições salariais apresentadas pelo jogo. Um contrato privado liga o candidato à base; o mesmo NPC de catálogo não equivale à mesma contratação.
3. O jogador delega uma ordem aceita pelo trabalhador, com insumos e definição de receita/versão elegíveis. O sistema reserva os insumos, reconhece a capacidade do contratado e apresenta o estado. Capacidade, quando começar e quando concluir são regras por definir. O servidor registra consumo e resultado; se houver espera, oferece retorno claro, não promete coleta automática.
4. A produção de material ou equipamento fica no estoque autorizado. O jogador decide usar o resultado na próxima incursão ou anunciar para venda. Se houver venda aceita por outro jogador, a autoridade transfere item e saldo entre titulares e registra o efeito. Uma oferta não equivale a renda até confirmar a venda.
5. A renda virtual pode liquidar uma obrigação salarial e pode ser reinvestida em contratar um trabalhador diferente. O cliente mostra disponibilidade e condições atuais; sem obrigação definida não deduz salário arbitrariamente. Escolher upgrade não exige que cada jogador adquira empregado específico para terminar incursão solo.
6. O jogador volta às incursões com uma equipe que lhe oferece utilidade observável. Um contratado fictício mais veloz reduz o tempo da ordem comparável; um com atributo de qualidade pode alterar o nível do resultado (regra determinística ou probabilística, a definir); outro pode habilitar um benefício autorizado para aventura; outro pode aumentar o rendimento de uma atividade elegível. As alternativas devem ter trade-offs reais, não um multiplicador obrigatório em todo atributo.

Para representar benefícios sem fixar fórmulas: comparar os mesmos insumos, receita, versão e condições de execução. Alterar somente o perfil de NPC elegível. Medir diferença em duração, classe de qualidade, quantidade ou efeito autorizado de buff — cada dimensão isoladamente. Não adotar stacking, chance, teto ou garantias antes de validar a sensação do jogador, impacto de economia e acesso solo. Um benefício validado registra a origem e as condições e não pode ser autoatribuído pelo cliente.

## 4. Integridade do fluxo de valor

- **Autoridade:** trocar de personagem não cria outra guilda, não duplica progresso, nem elimina contratos/obrigações. Autorizar a gestão pela identidade da conta e personagem elegível vinculados à mesma guilda; vínculo à guilda não concede acesso a dados de outra conta. Qualquer contratação, ordem, salário, transferência, venda ou concessão é intenção do cliente; a autoridade resolve titularidade e versão, valida estado, saldo/disponibilidade e regras autorizadas. IDs de casa, NPC ou ordem não conferem acesso. Nem site nem cliente editam saldo/estoque diretamente; operação privada não aparece em sessão de terceiro.
- **Estados de ordem ilustrativos:** proposta → aceita/reservada → executável → conclusão registrada → entrega. Rejeição, bloqueio e cancelamento são transições explícitas; indicar o que foi consumido ou liberado. As escolhas de quando consumir insumo, cobrar remuneração e permitir cancelamento ficam em design, não implícitas na sequência. Não conceder resultado de ordem sem insumos/execução autorizados; criar resultado apenas uma vez.
- **Contabilidade virtual:** estágios de oferta e ordem reservam itens para impedir uso incompatível simultâneo. O fechamento de venda confirma transferência do item, débito do comprador, crédito do vendedor e eventual destino de taxa aprovada como uma unidade lógica reconciliável; não aceitar crédito sem o débito correspondente, nem dupla venda por concorrência. O pagamento salarial se liga à obrigação exata; remunerar duas vezes a mesma obrigação requer regra adicional deliberada, nunca retentativa acidental. Uma obrigação pendente não se confunde com saldo disponível.
- **Conservação e auditoria:** distinguir transferência entre jogadores (não cria moeda agregada), fonte aprovada (entrada de moeda virtual), sink aprovado (retirada de moeda virtual) e reserva que não movimenta valor definitivo. Produção assim como loot altera a quantidade de itens por eventos explícitos de insumo e resultado. Comparar inventário/saldo inicial + entradas – saídas = final, incluindo reservas, destinos e tipo de operação. Não criar saldo negativo, inventário negativo ou dívida não autorizada; se insuficiente, informar estado e aplicar somente política aprovada.
- **Efeito único:** chave da solicitação vinculada à identidade autorizada, tipo e parâmetros. Repetir mesmo pedido conhecido retorna seu resultado; reutilizar chave com parâmetros diferentes é rejeitado. Identidades próprias de contrato, obrigação, resultado de ordem, oferta ou evento de incursão impedem efeitos duplicados também com chave nova. Concorrência sobre mesma vaga, item, ordem, obrigação ou saldo é resolvida contra estado autorizado e condições de versão. Em futura persistência, registrar efeito e deduplicação atomicamente ou por reconciliação durável equivalente. Uma resposta perdida não prova falha: reconciliar antes de repetir.
- **Saída/reconexão:** mudança de sessão não autoriza encerrar/rodar novamente uma ordem, receber duas vezes ou recriar contrato. Retomar consultas ao estado autorizado; distinguir perda de conexão (autoridade ainda viva) de reinício/falha do serviço (durabilidade/recuperação a projetar). Prova local pode usar memória e relógio/etapas controláveis, mas isso não prova recuperação de produção.

## 5. Decisões críticas de design

Estas alternativas ajudam André a escolher o objetivo antes da tecnologia. Nenhuma alternativa está aprovada pelo documento.

| Decisão | Opções e trade-offs concretos | Pergunta/primeiro teste |
|---|---|---|
| Escopo da progressão compartilhada | Guilda pessoal e sede comuns a todos os personagens da conta: confirmado. Distinguir o avanço canônico compartilhado de equipamentos, atributos específicos, saldo/estoque e estado de sessão potencialmente individuais; compartilhamento desses detalhes permanece aberto. | Quem pode gastar, contratar, produzir e usar benefícios ao escolher outro personagem? Testar A1 e A2 sobre a mesma guilda, mantendo B isolado, e discutir granularidade de saldo, inventário e níveis. |
| Recrutar e evoluir | Candidatos em cidade/descobertas de exploração tornam mundo relevante; contratar de catálogo simples reduz fricção; treinamento do mesmo NPC cria vínculo, substituição torna a procura interessante; recrutamento aleatório exige clareza e proteção de equilíbrio. | Qual sensação: construir equipe duradoura ou comparar talentos que aparecem? Definir oportunidade de acesso sem exigir profissão ou grupo específico. |
| Salário e disponibilidade | Por ordem/trabalho concluído: custo evidente, fácil pausar, menos sensação de folha contínua. Por ciclo ativo: torna gestão recorrente, exige definição de atividade. Por calendário do mundo: sensação de emprego persistente, potencial pressão em quem se ausenta. | Para o ensaio, evento salarial explícito com obrigação identificada, sem assumir timer. Comparar cenários de ausência e saldo insuficiente antes de definir periodicidade. |
| Ausência/offline | Congelar ordens e salário durante ausência reduz pressão, mas elimina fantasia de equipe trabalhando. Executar somente ordens autorizadas até completar/reserva acaba cria retorno útil sem crescimento ilimitado. Execução contínua requer controle rigoroso de insumos, capacidade, orçamento, crescimento e pressão de login; atraso também exige regra de consequência. | André deve escolher se a casa trabalha durante ausência, quando salário nasce, possibilidade de pausa e o que acontece se ficar ausente/sem fundos. Até aprovação: nenhuma dívida acumulada, perda automática de NPC/itens ou punição por ausência. Usar estados de teste para comparar. |
| Capacidade | Vagas/instalações, disponibilidade do empregado ou estoque limitado mudam gargalo e reinvestimento. Capacidade ilimitada tende a saturar produção e mercado. | Medir ordens simultâneas/recurso indisponível no cenário fictício; escolher progressão de capacidade que gera decisões, não espera artificial. |
| Insumos/qualidade | Receitas exatas simplificam previsão; substitutos permitem especialização e resposta a preços. Qualidade previsível torna escolha clara; probabilística cria risco/variância e exige comunicar odds e evitar armadilhas; benefícios de velocidade, rendimento e qualidade podem competir. | Comparar perfis sob o mesmo material e receita, medir resultado e custo de oportunidade; decidir qual atributo incentiva rodadas. |
| Mercado | Venda a NPC cria liquidez, pode ser fonte de moeda se sistema paga; comércio jogador–jogador transfere valor, exige liquidez e prevenção de abuso. Mercados por hub valorizam localização, mercado compartilhado amplia oferta e reduz fragmentação. Taxas podem remover moeda, mas não são mandatórias. | Queremos que o ciclo dependa de achar comprador? Testar venda sintética entre dois titulares e levantar políticas de taxa, cancelamento, preço e vinculação de itens antes de lançar. |
| Fontes e sinks | Recompensas em moeda e vendas a NPC podem gerar moeda; comércio entre usuários redistribui. Salário a NPC pode ser sink se sai de circulação; se o NPC gasta e devolve, é fluxo, não sink. Insumos/consumíveis têm dinâmica de itens, não removem moeda automaticamente. | Definir destino de cada crédito/débito e criação/consumo de item antes dos números. Não forçar aumento de salário para corrigir inflação sem evidência. |
| Progressão, benefícios e economia | Especialistas realmente complementares incentivam escolha; um melhor em tudo cria caminho obrigatório e concentração de riqueza. Benefícios de casa podem virar requisito implícito de incursão ou quebrar equilíbrio PvE; não bloquear solo. | Avaliar alternativa acessível ao jogador sem a equipe otimizada. Medir diferença de desempenho, custo e renda líquida, não só produção bruta. |

## 6. Balanceamento orientado a evidência

Primeiro acompanhar saldo líquido por ciclo (renda efetivamente recebida menos custos efetivamente liquidados), variação da oferta de itens, valor de estoque reservado, tempo ativo de jogador versus tempo de ordem, alternativas descartadas e quanto do progresso deriva de recursos da incursão vs renda da casa. Distinguir custos de materiais comprados de materiais próprios: estes têm custo de oportunidade de venda/utilização. Medir preço de venda realizado, não apenas anúncio; comparar capacidade e retorno entre perfis de NPC e observar se alguém domina em todas as dimensões. Separar custo do recorte de jogo de uma economia ampla com milhares de jogadores.

Testar cenário de baixa demanda: renda de mercado pode não se concretizar mesmo havendo produção. Testar jogador que viaja/ausenta-se: ausência não deve introduzir punição automática não aprovada. Simulações posteriores devem comparar cenários de renda/inflação, reservas, criação e retirada de moeda e itens, experiência do jogador casual vs ativo e risco de espiral de vantagem. Valores, metas e faixas de tolerância serão definidos em revisão com André, não neste desenho.

A próxima etapa é [prova incremental](PROVA-ECONOMIA.md), não banco ou servidor de produção. Ao fim da primeira experiência jogável, André compara a sensação de escolher contratado, delegar, retornar, gastar/reinvestir e entender por que sua decisão importou. Um teste de integridade bem-sucedido não substitui a validação de diversão.
