# Incursão 01 • Cais de Âmbar — desenho de level v0.1

**Status:** proposta para revisão de André e prototipagem incremental (#16 → #7). Não é mapa final, build validada nem promessa de conteúdo comercial. Véspera é a cidade, não o nome do jogo. O objetivo do primeiro trecho é o jogador lembrar **como venceu um inimigo comum e por que voltou a um lugar que já conhecia**.

## 1. Hipótese de experiência

Em 2061, duas realidades se sobrepõem no cais. Robôs militares seguram o fronte, mas uma eclusa continua aberta e as máquinas não conseguem recuperar o controle do acesso. O jogador vê o destino logo no início, aprende a percorrer as três alturas, recupera um módulo na estação e muda o significado da praça que atravessou. Vence o guardião, abre uma janela temporária de extração e depois fecha a incursão pela eclusa, em vez de simplesmente limpar a sala. A causa exata da interferência e a intenção das criaturas permanecem desconhecidas.

**Diferencial:** caminhos que se vêem de cima/baixo antes de poder utilizá-los, combate de contato que exige leitura, retorno que recompensa conhecimento espacial e uma mudança visível do ambiente. Não é necessário fazer um mapa grande, inflar HP ou transformar cada passo numa fila de monstros.

**Fronteira MMO:** cidade-hub pública compartilhada (último hub autorizado do personagem); a partir dela, mercado, sede da guilda pessoal e caminho ao fronte com outros jogadores visíveis. O jogador escolhe sair do hub para ingressar deliberadamente na incursão privada de 1–4 jogadores. O mapa público não se esvazia/fecha quando um grupo termina a instância. Após vitória sobre o chefe, por decisão de André às 19h12 BRT (01/01/2027), abre-se uma janela temporária de extração antes do fechamento: NPCs próprios entram, coletam recursos locais e o jogador circula para protegê-los de respawns ocasionais mais fracos. Decisão de André às 19h21 BRT: coletores especializados (ex.: sushiman aproveita tentáculos de polvos derrotados para venda; minerador extrai minério), com custo de manutenção. O jogador decide quantos consegue proteger. Se um NPC morrer, não retorna àquela execução da incursão para continuar a extração; não implica morte permanente. Ao selar, a interface indica conclusão, recursos/itens obtidos (quando houver regras aprovadas; por enquanto marcador sintético) e retorno ao hub. O jogador pode comercializar seus achados no mercado, levar à sede recursos compatíveis e reinvestir a renda na equipe de NPCs membros/funcionários que trabalha para sua guilda pessoal. Por decisão de André às 18h51 BRT (01/01/2027), todos os personagens da conta pertencem à mesma guilda administrada pelo jogador e compartilham toda a progressão; a casa é sua sede e a produção idle é delegada aos NPCs recrutados e remunerados. A sede precisa também de infraestrutura/mobílias produtivas, como forja, fundição e bancadas de diferentes qualidades; um ferreiro usa as estações para produzir equipamentos e dispositivos. A progressão comum da guilda liga o resultado de incursões de qualquer personagem à próxima aventura; não pressupor equipamento, níveis ou regras de inventário/slots por personagem; não definir custo, salários, slots, preços, loot ou políticas de comércio neste documento. Protótipo atual é apenas solo local. Para o primeiro ensaio, testar a rota solo em UE; depois testar a mesma sequência em instância de 2 e 4 clientes quando a fundação de rede existir. Não simular outros jogadores como se multiplayer estivesse pronto.

## 2. Referência visual e topologia

![Estudo de mapa existente — não gameplay](../arte/mapa.png)

A leitura proposta dos números da arte (também adotada na prévia web do PR #14): **1** fronte (robôs e trem), **2** praça da ponte (ponte levantada diante do porto), **3** pátio dos contêineres (guindaste), **4** estação (estrutura circular turquesa), **5** eclusa (arco monumental). Os números identificam marcos, não ordem de visita nem coordenadas definitivas. A arte é o estudo de atmosfera; a geometria atual é procedural e abstrata. Preservar as silhuetas.

### Fluxo espacial proposto, não escala métrica

```mermaid
flowchart TD
  P["Último hub público / sede e mercado"] <-->|"caminho ao fronte"| O["Fronte público"]
  O --> I["Ingresso explícito / instância 1–4"]
  subgraph H0["0 m • cais inferior (marcos 1–3)"]
    A["1. Fronte privado / marco de retorno"] <--> B["2. Praça da ponte / caminho conhecido"]
    B <--> C["3. Pátio dos contêineres / primeiro duelo"]
    B -. "ponte levantada: visão de 5, não passagem" .-> Z
    R["Ponto de aterrissagem / praça recontextualizada"] --> B
    B --> W["Elevador oeste, sem indução"]
  end
  I --> A
  subgraph H1["+6 m • passarela e estação (marco 4)"]
    D["Mirante leste / guindaste"] --> E["Passarela sobre a rota já visitada"]
    E --> F["4. Estação: recuperar indutor"]
    F --> G["Abertura para salto de retorno"]
  end
  C <-->|"elevador leste, livre"| D
  G -->|"queda sinalizada, 6 m; atalho"| R
  F -.->|"volta segura pelo elevador"| D
  subgraph H2["+12 m • eclusa (marco 5)"]
    Y["Patamar superior / dupla"] --> Z["5. Guardião e controle da eclusa"]
    Z -->|"guardião vencido"| X["Janela temporária de extração"]
    X -->|"escolher especialistas e quantidade"| DX["Despacho: ganho potencial vs manutenção e proteção"]
    DX -->|"NPCs próprios: coleta e proteção"| XR["Praça / pátio / passarela revisitados"]
    XR -. "se coletor morrer: cessar trabalho nesta execução" .-> LOSS["Coletor indisponível nesta incursão"]
    LOSS --> X
    XR -->|"retorno ao ponto de fechamento ou extração encerrada"| X
    X -->|"fechar / janela encerrada"| K["Incursão selada / saída"]
  end
  W -->|"somente após recuperar indutor"| Y
  K -->|"retorno explícito / resultado da incursão"| O
```

Corte espacial simplificado (os caminhos se cruzam em projeção, não em colisão; setas verticais mostram transições):

```text
 +12 m   [patamar OESTE: dupla] ---------------- [5 ECLUSA: guardião]
                    ^                             [ponte alta à vista]
                    | elevador O, bloqueado antes do indutor
  +6 m              |        [4 ESTAÇÃO]<-- passarela <--[mirante LESTE]
                    |            | queda opcional                 ^
                    |            v 6 m                           | elevador L
   0 m    [1 FRONTE]---[2 PRAÇA / aterrisagem]---[3 CONTÊINERES]--+
           caminho inicial →→→→→→→→→→→→→→→→→→→→
           retorno conhecido ←←←←←← (atalho muda este lugar)
```

**Gate físico:** a ponte levantada enquadra a eclusa desde a praça. Não se tenta saltar água ou uma altura arbitrária para chegar lá. O elevador oeste próximo ao fronte apresenta a informação de falta de indução antes da necessidade de voltar. A estação recupera essa função; a travessia por cima permite reconhecer a praça de um segundo ângulo e enxergar de onde descer. O retorno pelo elevador leste permanece como rota segura. A mudança física da ponte no fechamento é proposta visual, não uma segunda rota obrigatória ou promessa de simulação de água.

## 3. Batidas jogáveis e motivos

Meta provisória de primeira visita antes da nova janela de extração: 15–25 min para o fluxo de exploração, combate e fechamento (faixas abaixo, sem a extração, somam 15–25). Medir a extração à parte e revisar tempo total com André; duração da janela não definida. Não usar cronômetro para penalizar curiosidade durante exploração anterior. Em cada segmento a escolha precisa ser reconhecível mesmo sem texto explicativo; textos curtos confirmam o que o espaço ensina.

| Etapa / alvo | Motivo e ação | Acesso/decisão | Feedback e o que observar |
|---|---|---|---|
| 1. Fronte e praça (2–3 min) | Robôs contêm o perímetro. O jogador entende o que precisa fechar vendo a eclusa distante e a ponte levantada. Uma luz/conduíte no chão liga elevador oeste à estação. | Escolher examinar elevador bloqueado ou seguir para leste; retorno sempre possível. Entrada privada explícita, sem transição invisível. | Silhueta da eclusa, marca de objetivo, painel "sem indução", cor + forma + ícone/áudio; ao olhar para leste vê-se o caminho disponível. |
| 2. Contêineres (3–5 min) | A rota de serviço passa entre carga e guindaste. Um guardião comum protege a passagem; a área ensina o que será necessário em cima. | Encontro de leitura de estocada/varredura; esquivar, responder ou reposicionar-se. Sem exigir uma arma/profissão. Evitar aggro simultâneo acidental. | Sinal, compromisso, impacto e reação coerentes. O caminho ao elevador leste fica visível. Proposta: acesso após superar o encontro; sem travar o jogador invisivelmente. |
| 3. Passarela e estação (3–5 min) | Subida revela a praça já visitada e a estrutura invasora sobre o porto. A estação contém o indutor recuperável, que restabelece acesso ao equipamento de serviço local. | Subir pelo elevador leste; andar norte/oeste/sul sobre a rota vista antes. Recuperar o módulo mediante interação; ver saída de retorno antes de ativá-la. | Marco visual de estação, rótulo/forma do indutor, mensagem "elevador oeste disponível" e mudança de sinal. Um alvo de treino opcional explica efeito da engenheira sem tutorial longo. |
| 4. Retorno (2–3 min) | O local conhecido deixa de ser obstáculo. A praça recebe o jogador por via mais rápida, com nova perspectiva e uso do módulo. | Escolher a descida de 6 m (atalho sinalizado) ou descer pelo elevador leste; ambas chegam ao oeste. Proposta de queda com impacto como recompensa, não requisito de dano. | Ver aterrissagem antes de confirmar, silhueta da praça reconhecível, resposta sonora/visual ao pouso. Ao passar pelo elevador oeste, ícone de indução ativo. Sem respawn artificial só para alongar caminho. |
| 5. Patamar superior e eclusa (4–7 min) | A eclusa é o objetivo que se viu de baixo; um condutor e criatura companheira testam leitura em dupla, depois o guardião exige usar conhecimento adquirido. | Subir oeste após indutor. Posicionamento e prioridade de ameaças mudam; primeiro ensaio da dupla com no máximo um ataque comprometido por vez. Rota acessível com uma profissão. Guardião antes do controle, não por vida inflada. | Sinais distinguíveis da dupla, espaço para recuar, abertura perceptível. O feedback de "guardião em combate" explica o acesso bloqueado ao fechamento. Depois de vencer, anunciar a janela temporária e liberar a fase de extração, sem recriar o guardião. |
| 6. Extração (duração em aberto) | Vitória temporariamente reduz a ameaça e permite aproveitar o território antes de fechá-lo. Reusar praça, pátio e passarela como espaços de recursos locais identificáveis, sem declarar quais recursos existem definitivamente. | Jogador escolhe especialidades/quantidade de NPCs próprios considerando custo de manutenção, recursos e proteção; sushiman aproveita tentáculos de polvos derrotados para venda, minerador extrai minério. NPCs entram e coletam; jogador escolhe o percurso e protege contra respawns ocasionais mais fracos. Sem coletor disponível: alternativa solo de ver a janela e concluir sem coleta; não obrigar NPC ou grupo para avançar. | Aviso explícito de fase/tempo restante, marca de nó, status do trabalhador e recurso confirmado; sinais de respawn coerentes, menos intensos que antes do chefe. Se NPC morrer, mostrar cessação e indisponibilidade naquela execução, sem presumir perda permanente ou do já coletado. Mostrar opção de encerrar e destino do retorno. |
| 7. Fechamento (1–2 min) | Jogador encerra o problema local; a consequência representa seu feito, sem explicar tudo sobre as realidades. | Interação deliberada com controle e saída, alternativa de revisar a vista antes de sair. Proposta para testar: encerrar mais cedo ou deixar a janela terminar; política de encerramento automático/retorno do grupo ainda aberta. Exibir resumo do que foi obtido e opções de retorno, sem definir loot/recompensa persistente neste documento. | Silêncio após luta, efeito local de estabilização e indicação de conclusão; olhar para trás permite reconhecer o cais e ponte. Retorno pelo fronte ao hub público, com mercado e sede comuns à guilda acessíveis; não creditar recompensa duas vezes, inclusive ao alternar personagens. |

**Regra narrativa:** as estruturas calcificadas, animais e possíveis condutores sugerem ecologia sem declarar sua origem ou domínio sobre outras espécies. Hipóteses humanas podem estar erradas; evitar legendas definitivas. A narrativa do portão é legível pelo ambiente antes de depender de diálogo.

## 4. Estado do protótipo vs hipótese

Referência inspecionada: commit [5cf97d8](https://github.com/andretinchant/mmo-arpg/commit/5cf97d802b10a16e8b168573ae76dc06ff67cd39), [Porto.h](../../Source/CaisAmbar/Porto.h), [Cais.cpp](../../Source/CaisAmbar/Cais.cpp), [teste de rota](../../Testes/rota.cpp), [PLANO](../PLANO.md), conceito revisado no [PR #13](https://github.com/andretinchant/mmo-arpg/pull/13), [BRIEF do site](../../site/BRIEF.md) e arte do mapa acima.

| Já representado no código atual | Proposto, não implementado/validado |
|---|---|
| Três pisos 0/6/12 m; entrada em (6,5), oeste (7,11.8), leste (41,14), indutor (23.5,7) no piso 1 e eclusa (8,25) no piso 2. | Geometria final, praça reconhecível, ponte visível/alterada, rota alternativa com identidade visual, instância compartilhada por grupo. |
| Elevador leste livre ida/volta; oeste bloqueado por módulo; recuperar indutor restaura HP, habilita magnetismo e salto de 6 m. O caminho de volta pelo leste existe. | Separação entre ferramenta de acesso ambiental (comum às profissões) e habilidade específica de combate. Comunicação visual/sonora, fluxo de passagem, não depender de restaurar HP como regra final. |
| Queda causa efeito em inimigos próximos no piso 0. Rede + atração têm comportamento funcional local. | Pouso opcional legível, decisão de alvos, feedback de atalho que evita repetição sem impedir rota segura. |
| Não existe fase de extração, NPC recrutável, recurso, coleta ou produção neste código; fechamento atual é imediato quando ação válida após guardião. | Janela pós-chefe, coleta delegada local, respawns ocasionais mais fracos, proteção, retorno com recursos; tudo depende de implementação/design. |
| Rota legada de sete inimigos, dois na passarela, um guardião de 300 HP no piso 2; interação de fechamento exige apenas guardião final derrotado. | Integrar combate aprovado, condutor + companheiro (dupla não é fato implementado), rever guardião antes de travar metas/vida. Não adicionar enxames ou rotas que só exigem dano maior. |
| Duelo separado (T/1/2/3), leitura/testes sintéticos; estado local e reinício R. Teste de rota verifica bloqueio, subida, módulo, salto, subida oeste e fechamento. | Playtest de sensação humana no Unreal, save/retomada, oclusão/colisão, instanciação, sincronização, acesso universal e balanceamento 1–4. |

### Janela de extração — proposta de desenho espacial e de feedback

A extração dá um terceiro significado ao lugar: primeiro conhecer, depois desbloquear, por fim aproveitar temporariamente. Ensaiar nós sintéticos de recurso no pátio e na praça, visíveis do mirante; não criar uma nova área só para colher. Trabalhadores entram pela via já conhecida e têm identificação do próprio jogador/guilda, estado "coletando", "a caminho" ou "ameaça próxima" como rótulos de ensaio. O jogador decide quantos e quais coletores despachar e circula entre locais para defendê-los, sem quantidade/limite de NPCs ou recursos definidos. Exemplo de ensaio: dois locais visualmente distintos, restos de polvo derrotado e veio de minério (não confirmação de sua colocação no mapa final); especialistas correspondentes. A ameaça ocasional fraca deve ser legível; não gerar ondas incessantes ou tornar a coleta um novo encontro obrigatório.

- Antes do despacho: mostrar especialidade de cada NPC, recursos compatíveis disponíveis/conhecidos, manutenção (quando valores decididos) e distância entre pontos de coleta/sinais de ameaça. Comparar ganho potencial com capacidade de proteger. Sem número mágico de grupo ideal, sem revelar recompensa garantida. Escolher menos coletores, uma especialidade ou nenhum pode ser melhor que espalhar a defesa.
- Risco: se um coletor morrer, ele para de coletar e não pode retornar àquela execução mesmo se o jogador tentar reenviar. Exibir nome/ícone, local, estado de perigo e aviso inequívoco de interrupção de coleta; não afirmar morte permanente, custo de reposição, destino de recursos já recolhidos ou penalidade de salário. NPC indisponível nesta execução não bloqueia conclusão ou outros coletores.
- Clareza: aviso de vitória que distingue janela de extração de incursão fechada; indicador de tempo restante e de destino, ícone + texto para cada recurso, status de atividade do NPC, resumo de recursos efetivamente autorizados. Sem sugerir recompensa total antes de confirmada.
- Término: testar opção de encerrar antecipadamente com confirmação, alternativa de esperar o fim da janela e retorno pelo fluxo autorizado. Discutir quando/como retirar trabalhadores, se término é automático, como resolver grupo dividido e queda de conexão. Não definir loot, duração, quantidade, custo/salário, morte permanente, destino do já recolhido, penalidade de tempo, regra de disputa de recursos ou recompensa sem decisão.
- Sem coletor disponível: ainda pode vencer e encerrar a incursão solo, sem promessa de ganhos adicionais. Se houver coleta pessoal, deve ser uma hipótese em issue própria, não requisito implícito. Em coop, não assumir que membros de outras guildas compartilham trabalhadores ou recursos.
- Após retorno, mostrar recursos sintéticos confirmados e indicar possíveis usos na sede (por exemplo estação de fundição/forja/ bancada para futuro ferreiro) e mercado, sem impor custo, receita, qualidade ou escolha de mobiliário.

O diamante/objetivo atual aponta a rota; para a avaliação de exploração, propor também versão sem navegação imperativa (mantendo mapa, sinalização ambiental e objetivo). O teste atual pode usar input sintético com ataque contínuo; isso não valida diversão, leitura nem duração. Não transportar os valores de HP, alcance, duração ou dano do guardião legado para o design final automaticamente.

## 5. Solo e grupo, sem travar profissão

**Proposta para prototipar:** adquirir o indutor como estado da incursão que restaura o elevador/permite retorno ambiental; o impulso ofensivo da engenheira é uma especialização adicional. Todos podem operar elevadores, recuperar o indutor e fechar a eclusa pelo mesmo tipo de interação. Acessos alternativos não dependem de duas pessoas acionarem botões, cura obrigatória, rede magnética, salto específico de classe ou número mínimo de participantes.

| Participantes | Mesmo percurso | Diferença a testar (não é balanceamento confirmado) |
|---|---|---|
| 1 | Passa o duelo, indutor, oeste, dupla e guardião. Pode escolher elevador seguro em vez da queda. | Um ataque comprometido na dupla; espaços de saída; sem condição cooperativa. |
| 2 | Ambos podem acompanhar a rota ou escolher retorno seguro, reagrupando no oeste. | Leitura de alvos/telegráficos, um jogador reposiciona enquanto o outro responde. |
| 3–4 | Mesma sequência com patamares, passarela, elevador e zona de luta dimensionados para todos. Não exigir composição de profissões. | Testar colisão/oclusão da câmera, telegráficos simultâneos, espaço de esquiva e efeito de concentração de dano. Evitar que a luta desapareça em um único ataque ou dure só por HP escalado. |

Modelo a validar: desbloqueio ambiental compartilhado **dentro da instância** após interação de um integrante; confirmar que todos podem atravessar portões mesmo se usarem rotas distintas. Se grupo dividido, não forçar teleporte ou trancar a rota inferior. A primeira versão joga sem drops obrigatórios; não decidir regras específicas da progressão permanente compartilhada da guilda, entrada atrasada, reconexão, liderança/convite, morte/retorno, prêmio individual/grupo, persistência ou escalonamento sem as decisões de produto e multiplayer. Para protótipo testável, R reinicia localmente; não transportar esse comportamento à produção.

### Riscos espaciais e condições de desenho

- Ao ver pisos sobrepostos, esconder/atenuar geometria que encobre o personagem e preservar rótulos de altura; bloqueios também com forma/texto, não apenas cor.
- Testar descer/subir por leste e oeste após desbloqueio, saltar somente em zona definida, tentar acesso cedo, recuar sem travar, atravessar sem teleportar. Sem buraco de colisão entre pisos nem caminho acidental até eclusa.
- Reservar área livre para recuar/esquivar no pátio e no topo; nem todo encontro necessita corredor. Dimensões de 1–4 são hipótese e devem ser verificadas com personagens reais.
- Não transformar volta em repetição de luta: o retorno deve economizar percurso, oferecer ponto de vista novo e reusar um marco. Se ninguém reconhecer a praça, redesenhar câmera/visada antes de adicionar conteúdo.
- A UI, o mapa e o ambiente devem comunicar o mesmo estado. O mapa conceitual não é prova de que uma rota existe.

## 6. Cortes jogáveis e portões de aprovação

André testa cada incremento com build identificada por SHA, instruções, 3 perguntas e resultado. Se UE não estiver disponível (#1), entregar maquete/documento e registrar **não jogado**; não avançar alegando validação. Mudanças de combate dependem da discussão #11, #3 e #6. Implementação do trecho definitivo #7 e rede em marcos próprios. Reusar a rota local atual ao testar o que já existe antes de reconstruir.

| Corte | Entrega/condição | O que André faz e responde | Critério proposto antes de seguir |
|---|---|---|---|
| A. Referência jogável atual | UE 5.9 validado (#1); rota legada, sem arte final. | 1) Ande até oeste antes do módulo; o bloqueio foi compreensível? 2) Vá por leste à estação; reconhece o caminho de baixo? 3) Após indutor, volte a oeste; entendeu por que o acesso abriu? | Registrar a rota real, pontos de confusão, tempo e eventual bloqueio. Não medir combate legado como definitivo. |
| B. Graybox de exploração | Fronte/praça/pátio/estação conforme mapa; visão do destino, dois retornos (elevador e queda), sinais de gate. Sem necessidade de combate novo. | 1) Sem explicação, diga destino e por que ponte/elevador estão bloqueados. 2) Chegue à estação e retorne pela queda; o atalho parece escolha sua? 3) Reinicie e volte pelo elevador; percebe diferença de tempo/risco? | André consegue fechar o ciclo pelos dois retornos sem ficar preso, identifica praça e gate e prefere ao menos uma rota por motivo claro. Se falhar, ajustar marcos e caminho; não preencher com quests. |
| C. Leitura e impacto | Após duelo aprovado, um inimigo comum no pátio com sinais e resposta; integração controlada. | 1) Qual ataque o inimigo anunciou? 2) Depois de uma esquiva, quando você atacou? 3) Houve espera sem ação ou a luta teve peso? | Iterar como ficha do PLANO, três tentativas por ritmo; preservar sinais. Não aprovar se cansativo, se acerto invisível, ou se só atacar indefinidamente resolve. |
| D. Fechamento solo | Retorno significativo + dupla e guardião com sinal de fase pós-vitória e fechamento; testar inicialmente sem economia ou NPC. | 1) Qual a utilidade mais interessante do indutor? 2) O segundo encontro exigiu aprendizado diferente do primeiro? 3) Ao selar a eclusa, o que mudou no cais? | Rota inteira sem softlock, desafio compreendido e fechamento percebido. Alvo 15–25 min de exploração/combate/fechamento, medir eventual extração separado; se maior, distinguir exploração desejada de repetição. Medir antes de polir ou expandir. |
| D2. Extração temporária | Dois recursos sintéticos com especialistas (sushiman/minerador) simulados/rotulados, aviso de janela, respawn ocasional fraco, opção de escolher quem/quantos enviar, sair cedo/esperar e alternativa sem coletor. | 1) Entendeu que vitória não fechou ainda a incursão? 2) Entre mandar um especialista ou distribuir coletores, qual ganho potencial você julgou compensar a manutenção e a proteção? 3) Se um coletor cair, entende que aquela coleta parou e ele não pode voltar à mesma execução? | Comparar tentativas sem NPC, com um especialista e com múltiplos coletores (quantidade exclusivamente de teste) nas mesmas condições; anotar escolha, percurso, ameaças, tempo/progresso de coleta e interrupções. Forçar falha de proteção em teste: NPC morto para, reenvio à mesma execução é rejeitado, demais continuam e fechamento funciona. Testar aviso/expiração, saída cedo e resumo único. Não fixar duração, ganhos ou perda permanente antes do feedback. |
| E. Fundação MMO e ensaio 1–4 | Só após infraestrutura disponível: mesma incursão em solo, dupla, quatro, com outro grupo na própria instância e teste de retorno ao mapa público. | 1) O portão desbloqueou para todos? 2) Os sinais continuam legíveis com quatro? 3) Ao sair, o grupo encontrou o mundo público sem afetar outras instâncias? | Em 1, 2 e 4, fechar rota sem exigir profissão específica; um grupo não muda a instância alheia; testar rota segura, recuperação de divisão e reentrada apenas conforme regras aprovadas. Nenhum sucesso presumido da simulação local. |

### Roteiro de execução para o corte A (o único que corresponde ao código atual)

1. Clone limpo da referência ou build aprovada, no Windows com Unreal 5.9: `Iniciar.bat "CAMINHO_DO_UE_5.9"` (compila e inicia em janela; se faltar motor/compilação, registre erro e pare). Alternativa: abrir `CaisAmbar.uproject` no editor e entrar em Play.
2. Se estiver no duelo, T alterna para a rota e reinicia; R reinicia rota. WASD/setas movem; J/clique é martelo; Espaço esquiva; Q rede; E interação; M mapa; F atração só após módulo. P pausa. Não usar 1/2/3 durante a rota (muda para duelo).
3. Procure oeste primeiro (bloqueado). Siga leste, suba com E, ande norte/oeste/sul ao indutor, E para recuperar. E novamente para descer por queda. Retorne a oeste, suba com E, derrote guardião, E para fechar. Segunda tentativa, em vez da queda, volte pelo elevador leste.
4. Registrar sem dizer onde ir no primeiro ensaio: build SHA, tempo de cada etapa, tentativas de gate, rota usada, desvios voluntários, mortes/reinícios, momentos sem saber para onde ir, ações identificadas, falha de colisão/câmera, nota qualitativa de diversão e uma mudança preferida. Captura somente com consentimento.

**Ficha para a sessão de André:** “O que você esperava acontecer? O que aconteceu? Onde parou por não saber o que fazer? Qual parte gostaria de repetir? Qual cortaria?” Usar as respostas como trabalho de design, não mero aceite de ticket. Cada novo corte deve substituir o roteiro acima por seus controles e condições reais.

## 7. Trailer — momentos que temos de conquistar no jogo

Não usar imagem conceitual ou montagem como prova de gameplay. Depois de cada corte aprovado, capturar a build real (permissão, assets aprovados, UI e câmera representativas), guardar versão e anotação do momento. Prioridades de captura para edição futura:

1. **0–3 s:** inimigo anuncia estocada, jogador se desloca e martelo acerta a abertura (corte C). Mostrar reação e impacto, não apenas partículas.
2. **3–6 s:** primeiro olhar sobre o cais e a ponte levantada, eclusa já visível (B). Corte contínuo que preserve geografia.
3. **6–10 s:** elevador leste, olhar pela passarela abaixo, recuperação do indutor (B/D). A mesma praça se reconhece pelo marco.
4. **10–14 s:** queda de 6 m e aterrissagem na praça, retorno mais rápido e ativação do elevador oeste (D). Não cortar de modo que pareça teleporte.
5. **14–20 s:** dupla, guardião vencido, início da extração, NPC próprio coletando enquanto jogador protege e fechamento da eclusa (D/D2). Mostrar causa e consequência; fragmentos de extração apenas quando a fase estiver implementada e aprovada.
6. **Somente após E:** jogadores distintos no mundo público, depois entrada/ação em grupo de até quatro na instância; capturas reais de 1 e 4 para não vender coop ainda não entregue.

Esses tempos são uma ideia de montagem, não duração comprometida do trailer. Sem antecipar revelações de espécies, anunciar data ou publicar na Steam/site sem autorização.

## 8. Próximos passos e decisões abertas

- #1 UE/build é o primeiro bloqueio do teste A; não reabrir ou antecipar a implementação #7 sem coordenar dependências.
- André decide se o retorno pela queda realmente dá prazer, se a praça precisa ampliar a verticalidade, se o objetivo está claro sem diamante e se duplas tornam o combate interessante. Registrar resultado antes de subdividir implementação da etapa B/C/D.
- Validar regra de acesso comum (indutor ambiental vs poder profissional), tamanho de espaços, progressão/recompensas, grupo e entrada/saída/reconexão; alinhados ao conceito de produto. Evitar consolidar topologia de rede ou esquema persistente nesta issue.
- O documento é um contrato de design experimental; não alterar mapa, código, catálogo público ou texto comercial aqui. Ao implementar, criar issues pequenas com dependências, limite de arquivo/mapa por agente e testes verificáveis. Não mesclar PR sem revisão cruzada e aprovação de André.
