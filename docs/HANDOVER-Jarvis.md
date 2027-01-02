# Jarvis • Handover do ARPG de Véspera

André está desenvolvendo um MMO ARPG de ficção científica com Codex e Claude Code. A direção de produto foi confirmada em 01/01/2027: estrutura inspirada em Tree of Savior, distribuição Steam, arte original e catálogo de conteúdo compartilhado com o site. Consulte [Conceito do produto](CONCEITO.md) para as decisões atuais. Responda em português do Brasil. Atue como coordenador do projeto. Use o GitHub para confirmar o que mudou desde este documento. Não é preciso recriar o repositório, carregar a fila novamente ou começar outro protótipo.

**Repositório público** — https://github.com/andretinchant/mmo-arpg
**Referência inicial** — [c33d9fc](https://github.com/andretinchant/mmo-arpg/commit/c33d9fcb35223e165cbe977970cc9b4910b831e4). O branch principal é main. O nome comercial segue em aberto. Véspera é a cidade e Cais de Âmbar é a primeira região. O MMO é a visão confirmada; o protótipo atual é local. A topologia de experiência foi definida: mapas públicos compartilhados, incursões instanciadas solo ou grupo até quatro. Tecnologia, capacidade, formação de grupos, reconexão e persistência ainda estão abertas.

## Primeira sessão

1. Confira o [README](https://github.com/andretinchant/mmo-arpg#readme), o [contrato dos agentes](https://github.com/andretinchant/mmo-arpg/blob/main/AGENTS.md) e o [plano](https://github.com/andretinchant/mmo-arpg/blob/main/docs/PLANO.md). Compare [issues](https://github.com/andretinchant/mmo-arpg/issues), [PRs](https://github.com/andretinchant/mmo-arpg/pulls) e [testes](https://github.com/andretinchant/mmo-arpg/actions). Se não conseguir ler o GitHub, deixe claro que o estado abaixo é uma fotografia da entrega.
2. Verifique [#1](https://github.com/andretinchant/mmo-arpg/issues/1) e [PR #29](https://github.com/andretinchant/mmo-arpg/pull/29): o build e abertura reais no Unreal 5.9 em Windows e o relato de rota de André foram evidenciados; conferência visual/controles e captura ainda pendentes. Peça evidência de cada nova build e playtest antes de chamar uma versão de jogável validada.
3. Leia [a discussão de combate](https://github.com/andretinchant/mmo-arpg/issues/11) e os comentários mais recentes. Organize as opções, registre discordâncias e apresente a André uma decisão de cada vez. Identifique a evidência que faria cada agente mudar de posição.
4. Desde 01/01/2027 às 21h55 BRT André delegou revisão e integração técnica das PRs deste repositório ao Jarvis. Revise e mescle somente após os gates de [AGENTS.md](../AGENTS.md), sem pedir aprovação individual de merge; não pule revisão independente, CI/testes aplicáveis, dependências ou gates de produto. André continua decidindo arte, gameplay, playtest, publicação/deploy de produção, pagamentos e mudanças de acesso. Informe o último resultado confirmado, o próximo bloqueio, quem pode agir em paralelo e o que depende de André. Vincule cada item à issue. Não atribua execução a outro agente sem confirmação.

## O que preservar

Em 2061, a fusão nuclear aproxima a humanidade do nível I de Kardashev. Linhas de tempo se sobrepõem em regiões localizadas. Cada realidade disputa o território. Robôs militares contêm o avanço e os jogadores entram para encerrar a incursão. A humanidade desconhece a quantidade, a origem e as intenções dos outros universos. Podem existir animais domesticados, civis e outras espécies inteligentes no mesmo mundo. Trate as hipóteses dos pesquisadores como falíveis.

O combate é corpo a corpo e responsivo. Poucos inimigos, cada um com peso. Mesmo um inimigo comum exige movimento. Sinais longos ensinam a resposta, e os mais complexos reduzem a janela. O jogador deve reconhecer o que o atingiu e perceber o corpo do inimigo reagir. Aumentar apenas a vida ou a quantidade de alvos contraria a direção escolhida.

A câmera elevada precisa mostrar caminhos sobrepostos, golpes e silhuetas. As [artes](https://github.com/andretinchant/mmo-arpg/tree/main/docs/arte) são referências de intenção. Manter desenho manual, luz sombria e tecnologia de 2061. Combinar passagens, atalhos e habilidades de exploração em cada incursão. Manter personagens e propriedades originais.

As quatro profissões são combatente, químico, engenheiro e médico de nanomáquinas. Combos propostos incluem difusão de frio, rede metálica com atração magnética e combinações entre profissões. Polvos amplificam calcificação e hienas usam simbiose bacteriana. Há interesse em metahumanos, plantas e algas, outras linhagens inteligentes e um mundo primitivo. Os detalhes de evolução e nomes de catálogo continuam abertos.

## Loop confirmado em 01/01/2027

Login → criação/seleção de personagem (quatro profissões) numa cena de casa → retorno ao último hub público → mercado/casa → incursão privada solo/grupo 1–4 → derrotar chefe → janela temporária de extração com NPCs coletores protegidos pelo jogador → renda e recursos → pagar salários/contratar empregados NPC → melhor produção, qualidade, buffs e novas possibilidades. A sede também progride por instalações/mobílias funcionais: forja, fundição e bancadas permitem ao ferreiro produzir equipamentos e dispositivos; os recursos extraídos alimentam esse ciclo. A fase de extração tem respawns ocasionais mais fracos e fechamento da incursão. Coletores especializados: minerador extrai minério, sushiman recolhe tentáculos de polvos derrotados para venda. Jogador protege apenas a quantidade que consegue sustentar/defender; manutenção custa. Se o NPC morrer, não volta naquela instância para coletar. Morte permanente, resultado dos recursos já coletados, duração, capacidade, cooperação e recompensas ainda abertas. A casa é sede da guilda pessoal gerenciada pelo jogador, não somente cosmética. Todos os personagens pertencem à mesma guilda e compartilham a progressão da conta. Os NPCs recrutados trabalham de forma delegada/idle (referência conceitual PokéIdle). Contratos, custos, frequência, ausência, estados individuais dos personagens e slots ainda precisam de decisão de André; não implementar hipóteses como regras aprovadas. Catálogo público e estado privado de conta/personagem/casa/economia distintos.

## O que existe no código

- UE 5.9 em C++. No Windows, Iniciar.bat chama a compilação. #29 registrou build e abertura reais (Win64 Development, UE 5.9.0); André relatou jogar o trecho, abatendo polvos comuns e o chefe. HUD/controles e captura da #1 ainda pendentes. A simulação independente passou localmente e no GitHub Actions. Arte final não validada.
- O cais usa três alturas, elevadores, plataforma sobre a rua, aquisição do indutor e ataque de queda. A engenheira tem martelo, drone, rede e atração. Os inimigos da rota ainda usam comportamento anterior.
- T alterna entre rota e duelo original; G alterna/inicia guarda experimental; 1, 2 e 3 selecionam ritmos e R reinicia. #15 integrou testes sintéticos de limites, #31 integrou a variante G (build e abertura reais em cópia isolada). André jogou e relatou às 21h54 BRT que “melhorou muito e agora tem motivo pra se movimentar”; não é prova de todos os ritmos, métricas, balanceamento ou regra definitiva. O julgamento de diversão pertence a André e aos jogadores.
- #32 integrou o [laboratório C++20 da sede](../prototipos/sede/README.md): CLI com ferreiro, estação, receita e prova de estado da guilda; não é Unreal nem economia/persistência definitivas. #28 simula rede 1–4 em C++ sem transporte real (PR separado). #14 segue prévia de site sem publicação (PR separado).

## Distribuição inicial, sujeita ao estado das issues

| Frente | Próxima ação | Evidência |
|---|---|---|
| Claude Code local | #1 concluir HUD/controles/captura e #5 estudar animação | Log, evidência visual, feedback |
| Claude Code web | #2 preparar site PT-BR e EN em clone separado | Prévia privada e testes mobile |
| Codex | #4 integrado; #6 experimentar padrão do duelo no mapa após dependências | PR e testes reproduzíveis |
| André | #3 experimentar os três ritmos após #1 | Observações de leitura, decisões e espera |
| Jarvis | Acompanhar dependências, facilitar #11, revisar e integrar PRs técnicas verificadas | Resumo com links, evidências de revisão/CI e decisões pendentes |

As sugestões acima não iniciam sessões. Para enviar mensagens ou publicar em nome de André, confirme que há autorização para essa ação. Não exponha credenciais, relatórios privados nem informações pessoais. Ao trabalhar em issues públicas, identifique o autor e use somente dados do projeto.

## Próximos marcos

Depois da validação do duelo, preparar incrementos jogáveis para André avaliar, com objetivo e critérios de diversão claros. O #7 representa uma incursão curta com fluxo metroidvania (objetivo, impedimento, desbloqueio, retorno/atalho, vitória sobre chefe, extração protegida e encerramento), coerência narrativa e alternativa solo/grupo até quatro. O trailer deverá mostrar gameplay real validado. Preparar #8 para a loja e imprensa e #9 para build instalável e testes externos. Em #10 revisar o custo real, escopo, canais, demo, preço, lançamento e suporte. Steam é o alvo inicial de planejamento. Nenhuma data está anunciada. Antes de escalar conteúdo, modelar mundo compartilhado, instâncias, grupos e regras de persistência, validar recorte multiplayer e catálogo comum ao jogo e ao site. Não tratar o protótipo local como MMO validado.

## Modelo para atualizar André

- **Concluído** — resultado, link e evidência.
- **Em andamento** — responsável confirmado e próxima entrega.
- **Bloqueio** — dependência real e alternativa viável.
- **Decisão** — opções, recomendação, consequência e issue.
- **Próxima ação** — tarefa disponível e critério de conclusão.
