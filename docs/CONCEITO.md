# Conceito do produto — ARPG de Véspera

**Direção confirmada por André em 01/01/2027.** Documento vivo de produto; o plano técnico e o backlog derivam dele. Nome comercial ainda em aberto. Véspera é a cidade, Cais de Âmbar é a primeira incursão. Steam é a distribuição pretendida; o cliente jogável é Unreal, conectado a uma base online. Protótipos/simulações locais servem apenas para validar componentes, não constituem uma versão solo comercial nem um jogo de navegador. Nenhuma data de lançamento anunciada.

## 1. Visão e diferenciação

Um **MMORPG de ação (MMO ARPG)** de ficção científica, com câmera elevada e referência de estrutura e leitura visual em Tree of Savior, mantendo a arte original do projeto. A experiência deve combinar um mundo persistente e social, a administração de uma guilda pessoal com trabalho delegado de estilo idle e incursões exploráveis, caminhos que se cruzam em diferentes alturas e combate de contato em que cada inimigo importa. Não copiar personagens, cenários, marcas, música ou outros ativos de referências.

- **Combate:** poucos inimigos por encontro, inclusive os comuns com intenção legível, deslocamento necessário, impacto perceptível e possibilidade de reação. Desafios avançados reduzem janelas de resposta e variam padrões; não se resumem a vida inflada, enxames ou espera passiva. Teste de André no percurso real (01/01): polvos comuns fáceis, chefe já causou dano. Direção para o polvo: ciclo perceptível de defesa temporária, posicionamento/afastamento, saída da guarda com ataque de tentáculo em linha reta anunciado, recuperação/cansaço e oportunidade para contra-atacar. A variante #30/PR #31 foi integrada após build/abertura real e teste de André (01/01/2027, 21h54 BRT), que relatou “melhorou muito e agora tem motivo pra se movimentar”. É evidência qualitativa, não validação de todos os ritmos, métricas, balanceamento ou substituição automática do percurso; continuar testando legibilidade, estratégias e tempo ocioso.
- **Exploração:** verticalidade, atalhos e novos acessos ao reencontrar áreas anteriores. Cada incursão tem identidade e estrutura inspirada em metroidvania.
- **Mundo compartilhado:** mapas públicos com vários jogadores coexistindo, como na referência estrutural de Tree of Savior. Ao entrar em uma incursão instanciada, apenas o jogador solo ou seu grupo de até quatro pessoas participa. Essa é a direção confirmada; capacidade de cada mapa público, topologia, matchmaking, regras de reconexão, PvP e escala ainda serão definidos. O multiplayer ainda não está implementado.
- **Guilda pessoal e idle:** cada conta administra uma única guilda própria; todos os personagens da conta fazem parte dela e compartilham a progressão. A pessoa joga ativamente nas incursões e dirige os NPCs recrutados, responsáveis por trabalho/produção em paralelo. A referência conceitual é PokéIdle, em que o jogador organiza uma equipe que trabalha enquanto ele direciona a progressão. Não copiar IP, criaturas, interfaces ou regras específicas. A duração e os limites de atividade offline ainda são decisões de design.
- **Identidade:** arte estilizada de desenho manual, tecnologia de 2061, iluminação de alto contraste, silhuetas e efeitos legíveis. Ações e recursos visuais devem permanecer reconhecíveis na câmera elevada.

### Fluxo das incursões (direção confirmada)

Cada level tem um motivo narrativo e mecânico para existir. O jogador identifica um objetivo, encontra uma passagem ainda inacessível, investiga ou enfrenta um obstáculo, adquire uma habilidade/estado/recurso que muda a navegação, retorna por um atalho ou rota alterada e progride em direção ao encerramento da incursão. A sequência não é uma receita rígida: caminhos alternativos e descobertas devem fazer sentido espacial e narrativo, incluindo a verticalidade. Cada incursão precisa ser concluível solo e em grupo de até quatro; a presença de uma profissão ou de quatro jogadores não pode ser requisito de acesso sem uma alternativa solo. Após o chefe há uma fase de extração protegida, descrita no loop central. Balanceamento e regras de partilha de recompensas entre participantes de uma incursão são decisões pendentes.

**Validação com André por incrementos jogáveis:** cada entrega com sensação de jogo deve oferecer uma build verificável no Unreal, instruções de execução, objetivo da sessão, trecho exato a testar e perguntas sobre legibilidade, prazer, exploração, desbloqueios e retorno. Usar os resultados para decidir a próxima iteração. Capturar material real de gameplay para um futuro trailer (sem fingir conceitos como gameplay); o trailer deve demonstrar a personalidade da luta e a descoberta de novos caminhos. Nenhum trailer ou lançamento público sem aprovação.

## 2. Mundo e narrativa

Em 2061, a fusão nuclear aproxima a humanidade do nível I de Kardashev; realidades paralelas colapsam em regiões localizadas e entram em disputa. Robôs militares contêm as incursões no fronte, enquanto jogadores entram nas regiões para encerrá-las.

A humanidade não sabe quantas realidades existem, nem conhece totalmente sua origem, habitantes ou intenções. Um mundo completo pode conter civilizações, animais domesticados, espécies companheiras, flora e ecossistemas próprios. Relatórios e classificações humanas são hipóteses, não verdades absolutas.

As linhas de design incluem cefalópodes calcificadores, hienas com simbiose bacteriana, metahumanos, linhagens vegetais e algas, outras espécies inteligentes e mundos primitivos. A evolução, a ecologia e as relações entre elas serão detalhadas em sessões de design. Não antecipar revelações da narrativa no site ou em material público.

## 3. Personagens e profissões

Quatro profissões iniciais já discutidas: combatente, químico, engenheiro e médico de nanomáquinas. Devem ter identidades mecânicas distintas e combinações entre si, inclusive para exploração e controle de espaço. Os exemplos discutidos (efeitos de frio, redes metálicas, magnetismo, drones, armadilhas e nanomáquinas) são conceitos ficcionais de gameplay, sujeitos ao teste e ao balanceamento. O protótipo atual experimenta apenas a engenheira.

Ainda não foram definidos: aparência/criação detalhada de personagem, raça/origem jogável, especializações, divisão entre progresso compartilhado e estado individual de personagem (equipamento e sessão, por exemplo), habilidades, composição dos grupos, parâmetros econômicos e regras de aquisição. Essas decisões serão documentadas antes de expandir conteúdo.

## Loop central confirmado — personagem, hub, sede da guilda e incursões

1. **Entrada no jogo:** tela de login; opção de criar personagem escolhendo entre as quatro profissões iniciais (combatente, químico, engenheiro e médico de nanomáquinas). Seleção dos personagens criados numa cena de casa, como referência de experiência. Ao escolher e entrar, carregar o personagem na cidade-hub em que estava logado por último. Identidade, aparência, quantidade de slots e recuperação de sessão ficam para modelagem.
2. **Cidade-hub compartilhada:** o jogador circula pela cidade junto de outros jogadores, acessa o mercado e os pontos de interesse, e tem acesso à sua casa. A cidade conecta o mundo público, a economia, a base e as incursões privadas.
3. **Guilda pessoal como centro de progressão:** a casa é a sede da guilda, não apenas cosmética. O jogador é seu administrador; todos os seus personagens pertencem à mesma guilda, com toda a progressão compartilhada na conta. O jogador recruta NPCs para integrar/trabalhar na guilda e assume o pagamento de seus salários. Em vez de executar pessoalmente toda produção, desenvolve uma equipe. NPCs melhores podem produzir mais rápido, gerar qualidade superior, conceder buffs ou ampliar o que o jogador obtém, conforme o tipo e as características do contratado. A qualidade e capacidade da infraestrutura da sede também determinam a produção: mobílias e estações especializadas, como forja, fundição e bancadas, evoluem junto da equipe. Um ferreiro contratado utiliza essas estações para fabricar equipamentos e dispositivos de uso em aventura. Melhorar o empregado sem melhorar as instalações pode limitar o seu potencial. Os requisitos, receitas e efeitos exatos serão definidos e testados.
4. **Expedição, chefe e extração:** sair do hub para incursões solo ou em grupo de até quatro. Derrotar o chefe abre uma janela temporária antes do fechamento da incursão. NPCs coletores especializados recrutados da guilda entram na região e trabalham nos recursos locais (ex.: minerador extrai minérios; sushiman recolhe tentáculos dos polvos derrotados para comercialização). O jogador continua circulando pelo mapa, protegendo os NPCs contra respawns ocasionais de inimigos mais fracos. A fase de extração recompensa conhecimento de rotas, composição e quantidade de NPCs que se consegue proteger. André confirmou cadáveres de inimigos recém-derrotados preservados e visíveis no cenário, além de conchas, veios minerais e objetos aproveitáveis (por exemplo, estantes). Corpos e ocorrências ambientais precisam ser identificáveis durante a mesma execução da incursão; somente objetos explicitamente definidos como recursos são extraíveis, não toda decoração. Um cadáver só fica disponível após derrota confirmada. A coleta deve distinguir reserva, extração confirmada, esgotamento e entrega única à guilda; definições finais de despojos, coleta direta pelo jogador, quantidades, partilha, reaparecimento e persistência permanecem em aberto. #39 trata a representação visual; #40 prova o ciclo de estados portátil, sem substituir a integração jogável #25. Cada contratado tem custo de manutenção; enviar mais pessoas amplia o potencial de recursos, mas exige mais proteção. Se um coletor morrer, ele não retorna àquela instância para continuar coletando recursos, reduzindo a chance de recuperar seu custo. Esta é uma consequência confirmada naquela incursão, não uma definição de perda permanente da pessoa/contrato. Ao finalizar, os recursos e itens obtidos voltam ao ciclo de produção e venda no hub. A renda sustenta a equipe, melhora as instalações e permite novas contratações. Duração, capacidade, efeitos de interrupção e regras de coleta/saída serão modelados; não assumir morte permanente de NPCs, ausência de alternativa ou reinício de chefe.
5. **Reinvestimento e atividade idle:** escolher entre contratar, pagar, organizar e melhorar a equipe, adquirir/melhorar as estações produtivas e aplicar os recursos recuperados nas novas receitas e dispositivos. Os NPCs executam trabalho delegado enquanto o jogador se ocupa de outras atividades; definir regras de funcionamento offline, capacidade e limites. A decisão econômica e a construção pessoal são parte da identidade do jogador.

```text
Login → criar/escolher personagem → último hub público
        ↓
  Sede / recrutar e pagar NPCs ↔ mercado
        ↑                       ↓
    melhorias, buffs, produção ← recursos e renda
        ↑                       ↓
        └─ retorno ← extração protegida ← chefe ← incursão (1–4)
```

### Decisões ainda abertas (não assumir)

- Confirmado: uma guilda pessoal e sua sede/equipe por conta; progressão compartilhada entre todos os personagens. Detalhar se a seleção mostra a própria sede ou sua representação visual e quais estados individuais existem (posição/hub, configuração de combate, equipamento). Não inventar regras de nível ou inventário.
- Onde e como descobrir/contratar NPCs, especialidades, qualidade/raridade, slots/equipe e evolução? Mercado de NPCs ou recrutamento só por gameplay? Como o jogador troca uma pessoa?
- Salários: moeda, periodicidade, tempo online/offline, aviso, carência e consequência da inadimplência. Evitar transformar ausência ocasional em punição arbitrária; testar se a manutenção incentiva, e não obriga, a jogar. Não implementar dívida, demissão ou pagamento automático antes de decidir regras.
- Produção e infraestrutura: receitas, insumos, duração, qualidade, capacidade, entrega, efeitos de NPCs, tipos de estações (forja, fundição, mesas), compatibilidade equipe/estação, aquisição, melhoria e eventual disposição física; definir limites de buffs e contribuição para economia e combate.
- Extração pós-chefe: duração/aviso do fechamento, acesso e número de NPCs coletores, tipos e localização dos recursos, frequência/pressão dos respawns, proteção, sinalização do risco/recrutamento de especialidades, tratamento do que já foi coletado por um NPC derrotado, retorno fora da instância, saída voluntária, falhas/reconexão, liquidação única dos recursos e alternativa para quem ainda não tem coletor. Definir o que acontece em grupo sem confundir guilda pessoal com party; não assumir penalidades ou loot automático.
- Mercado: preço de NPC, comércio entre jogadores ou venda ao NPC, taxas, oferta/demanda, mecanismos contra inflação/abuso e o que será negociável.
- A sede e a equipe integram o progresso compartilhado da guilda; definir recuperação, troca de personagem e transações concorrentes antes de consolidar persistência.

### Referência de mecânica idle

O [guia de Poké Idle](https://pokeidle.live/en/how-to-play) descreve uma equipe que luta automaticamente e o jogador decide a composição e os destinos; a [página do projeto](https://pokeidle.live/en/about) descreve continuidade mesmo com o navegador fechado. Há vários jogos chamados PokéIdle; estes são exemplos verificáveis do princípio de delegação. Nosso diferencial proposto é aplicar esse princípio a uma guilda pessoal de NPCs, com custos, capacidade produtiva e economia ligada às incursões ativas, não ao combate automático do personagem jogável. Tempo offline e modalidades futuras de delegação não estão fechados.

## 4. Jogo, site e database: uma fonte de verdade

O site será parte do produto, não apenas uma landing page, mas não é um cliente jogável. O catálogo/enciclopédia deverá apresentar informações do jogo que também existem e são usadas no jogo. **Não manter duas fichas divergentes do mesmo item, profissão ou criatura.**

Proposta de organização lógica (não é escolha de tecnologia, esquema físico ou implementação final):

| Camada | Responsabilidade |
|---|---|
| Catálogo de conteúdo | Identidade estável, definições, relações, versões, traduções, referências a arte e regras de divulgação de conteúdo. Ex.: itens, profissões, habilidades, criaturas, regiões, incursões, recursos, receitas, missões, definições públicas de trabalhadores NPC, estações produtivas e recursos de extração; categorias finais dependem de design. |
| Estado persistente dos jogadores | Conta, guilda pessoal, personagens membros, último hub, inventários, progresso compartilhado, sede, estações instaladas/melhorias, trabalhadores NPC contratados, ordens de produção, extrações confirmadas, salários e transações quando essas regras forem definidas. Acesso autenticado, autoridade do servidor; não publicar esse banco no site. |
| Operação do MMO | Sessões, instâncias, telemetria, moderação, auditoria, segurança e observabilidade. Dados operacionais e pessoais não pertencem à enciclopédia pública. |
| Cliente Unreal | Apresentação, controles, animação, consulta de conteúdo e resposta ao estado autorizado pelo servidor. Catálogo/versionamento compatível com a build. |
| Site | Apresentação do jogo, diário, enciclopédia/pesquisa, guias e página Steam quando disponível. Consultar apenas conteúdo público aprovado por interface própria. |

### Fluxo conceitual dos dados

```
Autoria de conteúdo → revisão e validação → catálogo publicado versionado
                                              ├─→ cliente/servidor do jogo
                                              └─→ API/visão pública → site/enciclopédia

Cliente do jogo ↔ serviços autorizados do MMO ↔ estado persistente privado
```

A fonte canônica pode ser mantida pelo fluxo de conteúdo do projeto, com publicação de versões coerentes para os consumidores; não exige que cada cliente consulte diretamente a mesma tabela em tempo real. API, cache, indexação de busca e tecnologia de armazenamento serão definidos depois com base nas necessidades. O site nunca deve conectar diretamente ao banco privado de jogadores. Separar material divulgado de conteúdo inédito, spoilers ou dados de administração. No MVP, demonstrar que uma alteração aprovada em uma definição aparece de maneira coerente no jogo e na enciclopédia, com identificação da versão. Não expor dados pessoais, credenciais ou detalhes de infraestrutura.

## 5. Evolução do produto por evidência

O projeto atual UE 5.9 é um **laboratório local de combate e percurso**, não ainda uma implementação multiplayer. O build e abertura do percurso no Unreal estão evidenciados em #29; #1 ainda deve completar a verificação visual/controles e capturas. A simulação de limites #4/PR #15 e o duelo de guarda #30/PR #31 foram integrados; #3 continua reservada à validação de ritmo/sensação. A prova da sede #24/PR #32 integrou lógica C++20 portátil sem interface Unreal, banco ou regras econômicas definitivas. A prévia de site (#2) não foi publicada. A simulação de rede #26/PR #28 foi integrada em 4ad4ea4, sem transporte real. A seguir, antes do primeiro trecho representativo completo e de multiplicar mapas, validar um recorte online real com processos separados, autoridade do servidor, conexão, sincronização de combate, hub compartilhado/instância privada e persistência mínima em ambiente de teste. Simulação de latência em C++ isolado (como #26) é útil para preparar a prova, mas não a substitui. Em paralelo evoluir o modelo de conteúdo e demonstrar uma definição compartilhada pela aplicação web e pelo jogo. O trecho vertical (#7) deverá representar essa direção; o escopo exato depende dos resultados e das decisões de André. Steam Playtest, demo, operação e lançamento são marcos posteriores, não promessas de data.

## 6. Decisões a modelar com André

1. **Loop central:** o que um jogador faz nos primeiros 10–30 minutos, como ganha progresso, retorna ao mundo e inicia outra incursão? Qual papel da cidade/fronte?
2. **Estrutura do MMO:** mapas públicos compartilhados e incursões solo/grupo até quatro confirmados; decidir capacidade, regras de entrada/saída, formação de grupos, reconexão, progressão compartilhada e escala alvo inicial.
3. **Sistemas de personagem:** profissões/especializações, atributos, habilidades e seus combos; progressão horizontal/vertical.
4. **Conteúdo:** taxonomia de criaturas, ecossistemas, itens, regiões, missões, exploração; regras de divulgação e localização PT-BR/EN.
5. **Economia e serviços:** recursos, loot, crafting, moedas, comércio, limites e prevenção de abuso; distinguir dados públicos e privados.
6. **Arquitetura e operação:** escolher tecnologias e interfaces a partir desses requisitos; autoridade, persistência, rede, testes de carga, recuperação, segurança, custos e suporte.
7. **Produto/Steam:** nome, escopo de lançamento, monetização, preço, classificação, idiomas, acessibilidade e distribuição; decisões dependentes de validação e aprovação.

## 7. Organização entre agentes

GitHub é a fonte central de decisões e execução. Jarvis coordena e mantém o conceito/backlog. A partir da delegação de André em 01/01/2027 às 21h55 BRT, Jarvis também revisa e integra as PRs técnicas deste repositório, sem aprovação por PR, após confirmar escopo/dependências, revisão independente, testes/CI aplicáveis e resolver bloqueios, conforme [AGENTS.md](../AGENTS.md). André decide direção/escopo do produto, arte, gameplay e playtest, publicação/deploy de produção, gastos e mudanças de acesso. Codex e Claude implementam e revisam tarefas reservadas em branches independentes, com critérios de aceite, evidências e PR. Nenhuma sessão ou merge é disparado automaticamente por uma issue. Preservar o trabalho atual em site, protótipo e ativos; qualquer mudança de contrato deve ser discutida antes de implementar.

Ver [plano](PLANO.md), [contrato de trabalho](../AGENTS.md), [handover](HANDOVER-Jarvis.md) e [fila](https://github.com/andretinchant/mmo-arpg/issues).
