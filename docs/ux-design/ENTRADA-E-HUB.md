# UX-DES-01 • Da entrada no jogo à primeira incursão

**Status:** wireflow e modelo de estados para revisão de André. Não é uma interface implementada, autenticação real ou mockup interativo entregue. Referência: [conceito actualizado no PR #13](https://github.com/andretinchant/mmo-arpg/pull/13), [rede PR #19](https://github.com/andretinchant/mmo-arpg/pull/19), [level PR #18](https://github.com/andretinchant/mmo-arpg/pull/18). Véspera é a cidade e Cais de Âmbar é a primeira incursão; o nome comercial segue em aberto. Atualizado pelas decisões de André de 01/01/2027 às 18h51, 19h12 e 19h21 BRT: guilda pessoal, sede e progressão compartilhada entre personagens da conta; janela de extração após vitória e infraestrutura de produção na sede.

## 1. Promessa da experiência

Entrar, reconhecer seu personagem e o lugar de onde veio, escolher o que deseja fazer na cidade e voltar de uma aventura com razões concretas para investir na sede da própria guilda. A cena da casa deve dar sensação de pertencimento antes de explicar todos os sistemas. A cidade compartilhada não é menu de lobbies: há pessoas circulando e destinos espacialmente identificáveis. As incursões são privadas, solo ou para o grupo formado de até quatro.

**Confirmado:** login; criação escolhendo uma de quatro profissões iniciais; seleção dos personagens em uma cena de casa; entrada na última cidade-hub em que estava logado; mercado e acesso à casa dentro do hub; a casa é a sede da guilda pessoal administrada pelo jogador; todos os personagens da mesma conta pertencem a essa guilda e compartilham toda a progressão; recrutamento/pagamento de NPCs membros ou funcionários da guilda; produção idle delegada, melhora de produção, qualidade, buffs ou obtenção de recursos conforme trabalhadores; renda derivada de incursões e comercialização. Após vencer o chefe, abre-se janela temporária de extração antes do fechamento; NPCs próprios especializados entram e coletam recursos locais enquanto o jogador circula e protege contra respawns ocasionais mais fracos. Ex.: sushiman coleta tentáculos de polvos derrotados para venda; minerador extrai minério. Manutenção tem custo, e o jogador escolhe quantos consegue proteger. NPC que morrer não retorna àquela execução para continuar a coleta, sem inferir morte permanente. A sede usa infraestrutura/mobílias produtivas (forja, fundição, bancadas de diferentes qualidades); o ferreiro usa estações para produzir equipamentos e dispositivos. PokéIdle é somente referência de dinâmica, sem copiar arte, regras ou ativos.

**Hipóteses de UX (a validar):** sequência das telas, navegação, conteúdos dos cartões, disposição dos destinos, tratamento de falhas, resumo de conclusão e sinalização de casa/mercado. Sem escolher tecnologia de autenticação, slots, cosméticos, regras de identidade, moeda, salários, mercado ou regras específicas de níveis/equipamento/progressão; não inventar cidades, NPCs canônicos ou profissões jogáveis adicionais.

## 2. Wireflow: jornada principal, primeiras entradas e retomada

```mermaid
flowchart TD
  L["01 • Entrada / login"] --> A{"Sessao validada?"}
  A -->|nao| ERR["Erro explicito / tentar de novo"] --> L
  A -->|sim| LOAD["Carregar personagens autorizados"]
  LOAD --> E{"Existem personagens?"}
  E -->|nenhum| S0["02 • Casa de selecao vazia / Criar personagem"]
  E -->|sim| S["03 • Casa de selecao com personagens"]
  S0 --> C["04 • Escolha de profissao"]
  S -->|criar| C
  C --> N["05 • Identidade e aparencia, se aprovadas"]
  N --> V{"Criacao confirmada?"}
  V -->|sim| S
  V -->|erro ou pendente| N
  N -->|cancelar| LOAD
  S -->|escolher personagem e Entrar| H["06 • Carregar ultimo hub autorizado"]
  H -->|confirmado| P["07 • Hub publico"]
  H -->|falha| R["Recuperar estado / voltar a selecao"] --> S
  P <-->|acessar e voltar| M["08 • Mercado"]
  P <-->|acessar e voltar| B["09 • Sede da guilda / equipe"]
  P <-->|deslocar-se| F["10 • Fronte e entrada"]
  F --> G{"Solo ou grupo 1–4 / validar"}
  G -->|rejeitado| F
  G -->|admitido| I["11 • Incursao privada"]
  I -->|vencer chefe| J["12 • Janela temporaria de extracao"]
  J -->|despachar especialidades e quantidade| D1["Despacho / comparar recursos e risco"]
  D1 -->|confirmar| J
  J -->|coletor morre: coleta interrompida| D2["Indisponivel nesta execucao"]
  D2 --> J
  J -->|encerrar ou janela terminar| T["13 • Resultado / retorno autorizado"]
  I -->|abandonar antes da vitoria| T
  T --> P
  P -->|sair voluntariamente| X["Confirmar saida / registrar hub"] --> S
  J -->|conexao perdida| Q
  I -->|conexao perdida| Q["Restabelecer sessao e verificar estado"]
  Q -->|retomavel em combate| I
  Q -->|retomavel em extracao| J
  Q -->|expirou| T
```

- Caminho virgem: autenticação válida e lista vazia **de fato** → criar → selecionar → hub inicial (Véspera proposta para o primeiro ensaio, não regra definitiva de spawn). Não confundir lista vazia com falha de carregamento.
- Caminho recorrente: autenticar → escolher personagem existente → carregar seu último hub autorizado. Se abrir seleção sem sessão ativa, logar novamente.
- Personagem não é o mesmo que conta/guilda. Seleção, profissão escolhida, avatar e último hub são contexto do personagem (último hub conforme proposta de prova de rede); política de mudança ainda depende de design. Toda progressão é compartilhada pela guilda pessoal da conta, incluindo sede, equipe e produção. Não presumir níveis individuais, equipamento exclusivo, inventário ou slots; regras específicas serão definidas em design. Não usar a última posição dentro da incursão como hub. Não mostrar nome de lugar falso enquanto aguarda resposta.
- Desconectar durante incursão não significa voltarmos automaticamente à seleção nem iniciarmos outra incursão. Primeiro recuperar a sessão/estado autorizado; retomar se elegível ou confirmar retorno ao hub. Ver PR #19 para a hipótese de tolerância e reconciliação; valor do ensaio não vira regra comercial.

## 3. Wireframes de baixa fidelidade

Diagramas abaixo descrevem hierarquia espacial e estados. Texto é ilustrativo e não conteúdo final. Arte futura mantém câmera elevada, desenho manual estilizado, cobre/marfim/petróleo, contraste e tecnologia de 2061. O primeiro mockup deve ser testado com caixas e textos antes de gastar com arte final.

### A. Login / entrada

```text
┌──────────────────────────────────────────────────────┐
│ [Marca provisória / nome ainda não escolhido]        │
│                                                      │
│        VISTA DE VÉSPERA À DISTÂNCIA                   │
│                                                      │
│              Bem-vindo(a)                            │
│             [ Entrar no jogo ]                       │
│                                                      │
│       [estado: verificando sessão…]                  │
│       [erro + ação Tentar novamente]                 │
│                                                      │
│ [Idioma*]  [Acessibilidade*]           [Sair]         │
└──────────────────────────────────────────────────────┘
```

Não desenhar um formulário de senha próprio como decisão já tomada. Steam é distribuição pretendida, não prova de provedor selecionado. A ação “Entrar” representa o fluxo de autenticação que será decidido; no mockup usar estado simulado, sem pedir senha/dados reais. Se falhar, distinguir conexão, acesso inválido e incompatibilidade de versão com frases acionáveis e sem revelar informações privadas. Idioma e opções de acessibilidade são propostas.

### B. Casa de seleção (conta sem personagens / com personagens)

```text
┌──────────────────────────────────────────────────────┐
│ Sede da guilda • seleção*               [Voltar]     │
│                                                      │
│  ┌──────────────┐  CENA DA SEDE* / personagem        │
│  │ Personagens  │                                    │
│  │ ◇ Ninguém    │        [lugar vazio]                │
│  │ [ + Criar ]  │         ou [avatar em foco]        │
│  └──────────────┘                                    │
│  [Pergunta: quem vai explorar Véspera?]               │
│                  [Criar personagem]                  │
└──────────────────────────────────────────────────────┘
```

```text
┌──────────────────────────────────────────────────────┐
│ Sede da guilda • seleção*               [Voltar]     │
│ ┌─────────────────┐   [avatar selecionado em cena]  │
│ │ > Personagem A  │                                 │
│ │   Personagem B  │    Nome ilustrativo              │
│ │   [ + Criar ]   │    Profissão / identidade       │
│ └─────────────────┘    Último hub: Véspera*          │
│                        [progressão da guilda]        │
│                        [ Entrar no jogo ]            │
│ [carregando lista… / recuperação, se necessário]     │
└──────────────────────────────────────────────────────┘
```

A lista deve crescer sem pressupor tamanho máximo, quantidade de slots pagos ou exclusão. *Véspera é exemplo no mockup; usar o nome retornado pela autoridade no jogo. Deixar criação disponível quando as regras de slots autorizarem; ausência dessa definição não implica capacidade ilimitada. *A casa é sede da guilda pessoal de todos os personagens da conta. A decisão ainda aberta é se a cena de seleção usa o espaço real da sede ou uma representação temática dela; a pré-visualização não é um mapa público. Mostrar a guilda compartilhada ao alternar avatares, sem conceder dados de outra conta. A criação do primeiro personagem e a inicialização da guilda/sede precisam ser coordenadas; não definir quando essa operação ocorre neste wireflow.

### C. Criação: profissão primeiro

```text
┌──────────────────────────────────────────────────────┐
│ Criar personagem  •  1 de 2*             [Voltar]     │
│ Escolha como deseja atuar nas incursões              │
│ ┌───────────────────┐ ┌───────────────────────────┐  │
│ │ Combatente        │ │ Químico                   │  │
│ │ contato / armas   │ │ reagentes / dispositivos  │  │
│ └───────────────────┘ └───────────────────────────┘  │
│ ┌───────────────────┐ ┌───────────────────────────┐  │
│ │ Engenheiro        │ │ Médico de nanomáquinas    │  │
│ │ drone / controle  │ │ apoio / nanomáquinas      │  │
│ └───────────────────┘ └───────────────────────────┘  │
│ [Prévia da profissão selecionada / conceito]         │
│         [Detalhes]             [Continuar]          │
└──────────────────────────────────────────────────────┘
```

| Profissão | Sinal de identidade no cartão (proposta) | Não prometer |
|---|---|---|
| Combatente | Contato direto, armas e presença no combate | Obrigação de ser tanque, armas/atributos finais. |
| Químico | Reagentes e dispositivos para alterar a situação | Receitas, funções finais, efeitos de frio garantidos. |
| Engenheiro | Drone, redes, armadilhas e magnetismo | Balanceamento, progressão e kit definitivo; apenas a engenheira local existe em protótipo. |
| Médico de nanomáquinas | Uso de nanomáquinas para apoio/proteção | Cura obrigatória ou profissão necessária a qualquer incursão. |

Selecionar um cartão realça a silhueta, nome e uma frase curta; “Continuar” somente com seleção válida. Incluir teclado/foco setorial, ícones com texto, rótulos sem depender da cor. A visualização usa arte original autorizada quando disponível ou formas neutras, nunca ativos de referência copiados. Não apresentar barras de estatísticas inventadas para comparar classe.

```text
┌──────────────────────────────────────────────────────┐
│ Criar personagem  •  2 de 2*            [Voltar]      │
│ Profissão escolhida: [nome]                          │
│ [prévia]                 Identidade                  │
│                          [campos a decidir]          │
│                          Aparência                   │
│                          [opções a decidir]          │
│                                                      │
│ [Cancelar]                   [Confirmar criação]     │
│ [validação / pedido pendente / erro recuperável]      │
└──────────────────────────────────────────────────────┘
```

*“1 de 2” e “2 de 2” são navegação proposta. O mockup pode testar apenas escolha e confirmação com identidade fictícia; a etapa de aparência/personalização vira formulário real somente após decisões. Voltar preserva dados da sessão de criação; cancelar explicitamente descarta os rascunhos, não personagens existentes. Enquanto a criação está pendente, impedir duplo envio; se resposta sumir, reconciliar lista/resultado autorizado antes de permitir outra tentativa. Ao confirmar, volta à seleção com o novo avatar em foco, em vez de jogar automaticamente sem revisão. Nome, raça/origem, gênero, aparência, identidade entre personagens e possibilidade de mudar profissão não são decisões tomadas.

### D. Entrar no último hub e descobrir o espaço

```text
┌──────────────────────────────────────────────────────┐
│ Entrando com [personagem]                            │
│ Destino: [último hub autorizado]                     │
│                                                      │
│ [indicador de carregamento]                          │
│ [ Dicas de leitura / opcional, sem bloquear acesso ] │
│                                                      │
│ Estado: verificando acesso → preparando mapa         │
│ [Se falhar: Recuperar / Voltar à seleção]             │
└──────────────────────────────────────────────────────┘
```

```text
                        HUB PÚBLICO (esquema, não mapa)
      ┌──────────────────────────────────────────────┐
      │ [SEDE]             [PRAÇA / outros jogadores]│
      │ acesso do         ← caminhos comuns →       │
      │ personagem             ↓                   │
      │                         ↓      [MERCADO]    │
      │   [ponto de chegada] ----+----   comércio    │
      │                         ↓                    │
      │             [FRONTE / entrada de incursão]   │
      └─────────────────────────┬────────────────────┘
                           confirmar destino
                                ↓
                    [Cais de Âmbar privado 1–4]
```

O hub tem um lugar identificável de chegada, câmera que mostra caminhos e pelo menos três marcos com silhueta/forma e legenda: sede da guilda, mercado e acesso ao fronte. O jogador pode explorar a praça e reconhecer outras pessoas; não precisa entrar em uma cadeia obrigatória de diálogos. Este esquema **não cria** ruas, NPCs, regras de PvP ou outra cidade canônica. Outras cidades são expansão em discussão; um hub é suficiente para a prova. A presença de outros jogadores não pode ser simulada como se a rede estivesse entregue; em mockup, usar fichas marcadas “exemplo”. Ocultar informações privadas de casa, salários e inventário de outros jogadores.

Proposta de contexto mínimo na primeira chegada: objetivo de aventura (“Explorar o cais”), acesso à sede (“Conheça a sua guilda”) e mercado (“Encontre formas de negociar”), cada um opcional, sem forçar comprar, contratar ou participar em grupo para sair à primeira incursão. Ícones sem cor como único sinal e opção de fechar ajuda; deslocamento livre. Primeira visita e recuperação de sessão são diferentes: quem retorna deve reconhecer onde chegou, não repetir a criação/tutorial.

### E. Casa / mercado / fronte (painéis de passagem, não sistemas completos)

```text
┌────────────── MERCADO ──────────────┐
│ [Explorar / itens obtidos]          │
│ [Comparar ofertas quando definidas] │
│ [Detalhes da transação]             │
│ [Sair para o hub]                   │
└─────────────────────────────────────┘
┌────────── SEDE DA GUILDA ───────────┐
│ [Membros/NPCs] [Produção idle]      │
│ [Infraestrutura / mobílias]         │
│ [Forja] [Fundição] [Bancadas]        │
│ [Recrutar] [Ver salário/condições]   │
│ [Voltar ao hub]                     │
└─────────────────────────────────────┘
┌────────────── FRONTE ───────────────┐
│ Incursão 01: Cais de Âmbar          │
│ Objetivo: fechar a incursão         │
│ Solo [ 1 ] ou grupo atual [ n/4 ]   │
│ [Ver preparo] [Entrar] [Voltar]      │
│ Estado: validação / transferência   │
└─────────────────────────────────────┘
```

**Mercado** conecta a expedição à renda; painel representa consulta, comparação e venda apenas quando regras econômicas existirem. Em protótipo usar cartões ilustrativos sem números econômicos ou botão de compra real. Não garantir preço, mercado NPC vs entre jogadores, taxa nem negociabilidade.

**Sede da guilda** representa progressão compartilhada, equipe de membros/funcionários NPC recrutados, produção delegada idle e manutenção; trocar de personagem não reinicia a guilda nem seus trabalhadores. O futuro painel precisa permitir compreender o que um trabalhador faz e por que pagar por outro melhor pode valer a pena, sem transformar folha de salários em pressão diária arbitrária. Botões de recrutar/ver salário no mockup levam a explicações de recurso futuro, não efetuam contratação/pagamento. Deixar origem do recrutamento, slots, efeitos, salários, inadimplência, buffs, relógio/ticks, operação durante ausência, limites de produção e regras específicas de progressão para a frente de design própria. A cena de seleção pode representar a sede, mas ainda não definimos se é o espaço real persistente ou uma visualização temática. A sede tem infraestrutura/mobílias produtivas e estações de diferentes qualidades: no mockup, selecionar uma estação mostra finalidade (forjar, fundir, bancada), trabalhador compatível, qualidade e estado de disponibilidade **quando definidos**, sem inventar fórmula. O ferreiro, por exemplo, usa estações adequadas para equipamentos e dispositivos. Mostrar relação entre recursos obtidos na extração, estação e trabalhador. Instalação/upgrade, quantidade, qualidade, receitas, duração, custo e efeitos precisam de design; não efetuar compra, construção, alocação ou contratação real.

**Fronte** informa destino e composição 1–4 antes de entrar; seleção solo explícita e entrada com grupo formado conforme ensaio de rede, sem prometer matchmaking ou exigir composição específica. A confirmação e a transferência são uma operação autorizada; rejeição/falha não cria outra incursão, não substitui membros silenciosamente nem deixa jogadores ativos em dois mapas. O jogador vê se ainda está no hub, transferindo ou já dentro da incursão. Se a rede falhar, apresentar recuperação, não convite para apertar o botão repetidamente.

### F. Vitória, janela de extração, conclusão e retorno

A vitória do chefe não é sinônimo de incursão já fechada. A UI destaca a nova fase e evita que o jogador saia sem perceber a possibilidade de coleta. Proposta de interação para validar:

```text
┌────────── JANELA DE EXTRAÇÃO ──────────┐
│ Guardião vencido • incursão aberta     │
│ Tempo restante: [estado autorizado]    │
│ [Mapa: recursos locais / trabalhadores]│
│ [Despachar coletores]                  │
│ NPC próprio: [coletando / ameaça]      │
│ [Indisponível nesta incursão, se cair]  │
│ Recursos confirmados: [resumo]         │
│ [Continuar / proteger]   [Encerrar*]    │
└────────────────────────────────────────┘
```

Antes do envio, apresentar lista de especialistas próprios (sushiman: tentáculos de polvos já derrotados para venda; minerador: minério), recursos locais compatíveis, custo de manutenção (somente quando definido) e posição/risco visível dos locais. Mostrar seleção de quantidade, sem declarar limite ou quantidade ótima; o jogador decide quantos consegue proteger. Mockup usa rótulos e recursos sintéticos sem valores. O jogador pode acompanhar os NPCs escolhidos, circular por áreas já conhecidas e defender de respawns ocasionais mais fracos, com sinais de ameaça e estado do coletor, sem depender apenas de cor. Se morrer, o NPC para de coletar: exibir aviso com nome/ícone/local, estado “indisponível nesta incursão” e impedir reenvio à mesma execução. Não insinuar morte permanente, perda do que já foi recolhido ou restituição de manutenção; esses efeitos não foram decididos. Exibir marcador de recurso e progresso confirmado, não total prometido. Se não possui coletor ou não quer participar, pode concluir solo sem extração adicional; não transformar o trabalho de guilda em requisito de vitória. *Testar opção de encerrar antecipadamente com confirmação e alternativa de deixar terminar; política de saída automática, retirada dos NPCs e resolução de grupo ficam em aberto. Não definir duração, quantidade, salários/valores de manutenção, morte permanente, destino de recursos já recolhidos, recompensas, regras de propriedade/coleta pessoal, admissão/reconexão na janela ou punições. Mockup usa tempo/estado simbólico e trabalhador fictício; não simular contagem real como regra.

Após término da fase, interface de conclusão e retorno:

```text
┌──────────────────────────────────────────────────────┐
│ Incursão encerrada: Cais de Âmbar                     │
│ [objetivo confirmado / resumo da sessão]             │
│ [recursos extraídos e itens confirmados*]            │
│ Destino de retorno: [último hub autorizado]          │
│ [ Voltar ao hub ]                                   │
│ [estado de retorno / recuperar, se necessário]      │
└──────────────────────────────────────────────────────┘
```

*Só mostrar progresso/loot confirmado pela futura autoridade. Durante prova de rede, um marcador de conclusão sintético; nenhuma moeda, valor de venda, item real ou duplicação de efeito. Uma saída antecipada precisa ser distinguível de conclusão. Depois de retornar, mercado e casa voltam a ser destinos claros: vender o que for negociável, levar recursos aos trabalhadores/estações produtivas quando compatíveis, escolher o próximo investimento da guilda compartilhada e preparar outra aventura com qualquer personagem da conta. Não tornar obrigatório visitar cada menu após cada incursão; o jogador decide. Uma dica curta sobre a relação entre ganhos, equipe, estações produtivas e novas aventuras basta para a primeira sessão. Exemplo ilustrativo: recurso extraído → fundição/forja ou bancada compatível → produção delegada pelo ferreiro; não declarar receita, qualidade, custo, tempo ou resultado específico. Resultado econômico, recompensas e regras persistentes ainda em modelagem.

## 4. Estados, controle e erros recuperáveis

| Estado | Entrada | Saída esperada / recuperação proposta |
|---|---|---|
| Sem sessão | Abrir jogo, sessão expirar | Entrar; em falha, indicar causa recuperável sem fabricar identidade. |
| Autenticando | Ação explícita | Sessão validada ou erro; não pedir de novo enquanto pendente. |
| Carregando personagens | Sessão validada | Lista vazia confirmada, lista disponível ou erro de leitura; não criar personagem por erro. |
| Seleção vazia/pronta | Dados autorizados | Criar ou destacar personagem próprio, entrar, sair. Sem alteração de conta. |
| Rascunho criação | Escolher profissão | Confirmar, voltar, cancelar. Validação de campos só conforme regras aprovadas. |
| Criação pendente | Confirmação | Sucesso e seleção do avatar; rejeição mantém rascunho; resposta ambígua exige reconciliação. Não duplicar. |
| Entrada pendente | Personagem selecionado/validado | Carregar último hub autorizado ou hub inicial decidido; erro permite recuperar ou voltar. Nunca conceder acesso por ID do cliente. |
| No hub | Presença pública efetivada | Caminhar, acessar casa/mercado/fronte ou sair. Só registrar hub confirmado; política de canais/fallback aberta. |
| Casa ou mercado | Transição/interação autorizada | Navegar e retornar ao hub. Falha mantém acesso válido/estado anterior; não presumir pagamento. |
| Preparar incursão | Pedido de solo/grupo | Validar destino, tamanho, integrantes e elegibilidade; falha volta ao fronte com explicação. |
| Transferindo | Reserva/admissão | Destino único confirmado ou recuperação consistente conforme PR #19. Exibir pendente sem duplo clique. |
| Incursão ativa | Entrada confirmada | Jogar, vencer chefe e iniciar janela, abandonar ou perder conexão. Nenhum estado de outra instância. |
| Despacho de coletores | Janela iniciada, especialistas próprios disponíveis | Mostrar recursos compatíveis, custo de manutenção quando definido, locais/ameaças, escolher quantidade e confirmar envio; também permitir nenhum. Revalidar autorização e disponibilidade antes do envio. |
| Extração temporária | Vitória sobre chefe / despacho | Exibir tempo/estado autorizado, recursos e NPC próprio quando disponível; defender, encerrar antecipadamente (proposta), aguardar término ou recuperar sessão. Sem coletor: concluir sem bônus. Se coletor morrer, cessa coleta e não retorna àquela execução, sem bloquear os demais. Política de fim em aberto; saída não equivale a recompensa duplicada. |
| Retomada | Perda de transporte | Validar sessão; retomar se elegível ou reconciliar retorno. Não definir morte/posição após desconexão. |
| Retorno pendente | Janela encerrada/conclusão/saída/expiração | Registrar efeito único quando elegível, transferir ao destino autorizado, recuperar resultado se resposta perdida. |
| Erro terminal | Incompatibilidade/sem acesso | Voltar a ponto seguro (login/seleção/hub) após confirmação; não afirmar progresso salvo sem prova. |

Requisitos transversais: não expor credenciais, identificadores de sessão ou dados privados em capturas/logs/erros; identidade e titularidade validadas pela autoridade e não pelo cliente. O site apenas consome definições públicas do catálogo. O mockup não promete segurança em produção. Estabelecer foco de teclado visível, tamanho legível, texto junto a indicadores, contraste e navegação sem depender apenas de cor ou ponteiro. Botões de retorno mostram onde levam e não destravam operação pendente; confirmação só para ação com consequência (criação, entrada/saída, futura compra/contratação), evitando janelas a cada clique.

## 5. Questões a decidir antes de implementar

| Decisão | Opções a comparar | Minha recomendação para o mockup |
|---|---|---|
| Identidade / login | Steam como provedor, conta própria ou outro modelo; vínculo/recuperação dependem de requisitos. | Botão neutro “Entrar”, estados fictícios. Não coletar credenciais nem prometer login. |
| Personagens e slots | Quantos por conta, nome/identidade, limites/exclusão, mudança de profissão? | Lista vazia e lista exemplificativa de dois, sem declarar máximo ou apagar. |
| Aparência | Seleção de modelos, personalização modular, raça/origem e outros campos; escopo altera custo de arte. | Apenas prévia e espaço reservado aos futuros campos; validar identidade das profissões antes de ampliar customização. |
| Casa na seleção | Confirmado: casa é sede da guilda pessoal da conta e todos personagens compartilham a progressão. Ainda decidir se a seleção mostra a sede real ou uma representação temática da sede. | Cena temática da sede, sem depender de carregamento do espaço de produção; acesso à sede durante jogo permanece distinto no wireflow. |
| Hub inicial e último hub | Primeiro local autorizado, mudança, fallback se indisponível, canal, acesso após desconexão. | Véspera como referência de teste, último hub retornado por autoridade; um hub único para prova não valida troca real. |
| Casa/economia | Confirmado: guilda pessoal e compartilhada, recrutamento e salários de membros/funcionários NPC e produção idle delegada. Confirmado também: infraestrutura/mobílias produtivas (forja, fundição e bancadas de qualidades diferentes), ferreiro usa estações para equipamentos/dispositivos. Pendentes: qualidade/upgrade, compatibilidade, regras de contratação, salários, tempo/limites, mercado, produção, níveis/equipamentos/inventário. | Placeholders ilustrativos comuns a todos personagens da conta, sem transação; discutir com economia e conteúdo antes de persistir. |
| Extração pós-chefe | Confirmada janela temporária com NPCs próprios especializados, custo de manutenção, escolha de quantidade, coleta/proteção, impossibilidade de reenvio à mesma execução após morte. Pendentes: tempo, quantidade, valores, regras de fim/retirada, recursos por guilda, reconexão, morte permanente ou destino do já recolhido. | Estados simbólicos antes de qualquer timer; encerrar cedo e aguardar término, opção sem coletor. |
| Grupo | Solo explícito, convite/grupo formado ou busca automática, entrada tardia, desistência. | Solo/grupo já constituído para ensaio de rede #19; formação/escala posteriores. |

## 6. Cortes incrementais para André

| Corte | Material verificável / condições | Perguntas concretas para André | Gate proposto |
|---|---|---|---|
| UX-A • revisão do documento | Este wireflow e esquemas estáticos do PR; sem engine. | A casa como cena de seleção representa o conceito que imaginou? Profissão antes da aparência faz sentido? Quer que ao criar retorne à seleção ou já entre no hub? | Decidir/registrar sequência e identidade da cena. |
| UX-B • mockup navegável | Futuro protótipo de caixas com login fictício, três estados da lista, quatro cartões, criação e retorno; sem dados reais. | Consegue achar “Criar” em uma conta vazia? Qual profissão você escolheria e por quê? Consegue voltar sem perder o rascunho, identificar qual personagem está ativo e perceber que a guilda é a mesma ao alternar personagens? | Realizar quatro jornadas (vazia, personagem existente, troca de personagem sem reiniciar progressão da guilda, falha) sem explicação; registrar cliques, confusão, leitura e comportamento de foco. Não expandir para economia antes disso. |
| UX-C • seleção/hub local | UE validado #1; cena simples de casa, avatar fictício e único hub com marcos; estado simulado sinalizado. | A cena parece uma casa ou uma tela de menu? Ao entrar, reconhece último hub? Encontra casa, mercado, fronte sem mapa explicativo? | Chegar ao fronte e voltar à casa por rotas compreensíveis; avaliar câmera e proporções antes de arte final. Ainda não é multiplayer/autenticação. |
| UX-D • ciclo expedição e volta | Integração de corte jogável do cais #18 após dependências; resultado sintético e retorno ao hub. | O que trouxe de útil da incursão? Mercado/sede parecem consequência natural e a progressão comum fica compreensível ao alternar personagem? Quer preparar outra incursão ou sente que está fazendo tarefas administrativas? | Percorrer entrada→incursão→retorno→casa/mercado sem obrigação de transação real. Iterar motivação e sinalização. |
| UX-D2 • extração e sede | Futuro mockup da fase pós-vitória + despacho de especialistas próprios sintéticos (sushiman, minerador) + recursos e estações de produção. | Ao vencer, percebeu que ainda há uma janela? Entre mandar nenhum, um ou vários especialistas, o que compensa o risco e a manutenção? Se um cair, sabe o que interrompeu e que não pode reenviá-lo nesta incursão? | Comparar escolhas de despacho com recursos/ameaças sintéticos iguais, registrar razão, risco percebido e proteção. Testar aviso de morte, status de indisponibilidade/rejeição do reenvio à mesma execução, saída cedo, término, retorno sem coletor e resumo idempotente. Não fixar duração, quantidade, custo ou morte permanente. | 
| UX-E • validação em mundo conectado | Futuro teste NET-DES-01; identidades sintéticas, hub público e duas instâncias. | Sabe quando ainda está na praça e quando entrou com o grupo? Após falha de conexão reconhece o que está recuperando? A entrada/saída mantém continuidade? | Só afirmar comportamento multiplayer após evidência autorizada de 1–4, isolamento e reconciliação; testar estados de erro antes de ampliar conteúdo. |

**Ficha da sessão:** SHA/versão do protótipo, tela inicial, objetivo declarado sem instruir o caminho, número de cliques/voltas, texto que gerou dúvida, tarefa concluída/abandonada, escolha de profissão e motivo, percepção de lugar e de continuidade, o que simplificaria. Capturar imagens apenas com consentimento, usando dados sintéticos. Em cada incremento futuro fornecer instrução específica de execução e limites da build; se não houver Unreal ou mockup navegável, dizer “não jogado” e não avançar com alegação de aceite.

## 7. Escopo e entrega

Este arquivo é somente documentação da experiência. Não altera código/arte/site, não cria serviços, tabelas, sessões, login Steam, mercado, NPCs, moedas, salários nem contatos externos. Dependências de UX, rede, conteúdo, casa/economia e level design devem virar issues de implementação isoladas com aceite e evidência próprios. No mockup futuro, usar no mínimo dois personagens fictícios da mesma conta e uma segunda conta sintética para confirmar que a sede e o progresso são comuns somente à guilda autorizada, com último hub contextual por personagem e sem reiniciar/reaplicar recompensas. A direção de André e os resultados dos playtests determinam quando evoluir do wireflow para layout final e jogo. Revisão cruzada e aprovação antes de merge.
