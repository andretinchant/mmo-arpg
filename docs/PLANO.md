# Véspera • plano de produção
O nome é da cidade. O objetivo do primeiro trecho é fazer o jogador lembrar como venceu um inimigo comum. A visão de produto confirmada é um MMO ARPG em câmera elevada, inspirado na estrutura de Tree of Savior, com distribuição Steam e catálogo de conteúdo compartilhado entre jogo e site. Mapas públicos compartilhados e incursões instanciadas solo ou em grupos de até quatro. Ver [conceito canônico](CONCEITO.md). O protótipo local de duelo não é ainda multiplayer.

## Direção confirmada
2061. A fusão aproxima a humanidade do nível I de Kardashev. Linhas do tempo coincidem localmente e disputam matéria e território. Robôs contêm o avanço e jogadores encerram incursões. Os relatórios humanos podem errar. Não se sabe quantas realidades existem. Uma espécie inteligente pode domesticar outra. Preservar o mistério nos textos públicos.

ARPG de contato responsivo em câmera alta. Desenho manual estilizado, materiais tecnológicos, iluminação de alto contraste e reação específica por anatomia. Ver docs/arte. Os conceitos são referências de direção, não capturas. Cada incursão explora o mesmo espaço por cima e por baixo e libera novos usos de áreas vistas antes.

Combatente e armas variadas, químico combinando reagentes e dispositivos, engenheiro com drone, redes, armadilhas e magnetismo, médico com nanomáquinas. Armas e equipamentos originais. O primeiro teste usa só a engenheira. Observações internas: cefalópodes calcificam estruturas, hienas usam simbiose bacteriana. Metahumanos, vegetais e algas fazem parte do desenvolvimento. Bioeletricidade, morcegos e aves primitivas seguem como hipóteses de design.

## Loop de produto confirmado

Login, criação e seleção de personagens entre quatro profissões na cena de casa, retorno ao último hub público, mercado e sede da guilda pessoal como centro econômico. Uma guilda por conta, compartilhada por todos os personagens, com progressão comum; o jogador administra e recruta NPCs que produzem de forma delegada/idle e concedem vantagens; incursões e venda de itens geram renda para salários e melhorias da equipe. Modelar interfaces, estados, fluxo de renda, limites de atividade durante ausência e escolhas de produção antes de escolher persistência ou implementar regras de salários. Prototipar o percurso de entrada e a casa com UX e dados fictícios somente após critérios de aceite. Ver [conceito](CONCEITO.md).

## Hipótese do duelo
Um inimigo comum tem intenção visível, compromete a mira e deixa uma chance de resposta. No modo T, os únicos parâmetros que variam são os tempos. Vida 80, quatro acertos válidos. Cada golpe perdido pelo defensor abre uma única resposta. É uma experiência controlada. Se esperar a guarda abrir for tedioso, testar dano de postura para antecipar a abertura, deslocamento lateral do inimigo e quebra de guarda por magnetismo antes de aumentar vida. Alternar quem inicia. Não aplicar invulnerabilidade frontal universal ao jogo.

Ritmos 1 / 2 / 3 em segundos: estocada 1,45 / 1,05 / 0,78. Varredura 1,60 / 1,20 / 0,93. Resposta 1,65 / 1,32 / 1,12. O jogador se desloca a 5,7 m/s. Estocada fixa a posição do jogador, varredura usa o centro do inimigo. Na versão seguinte, substituir círculo da estocada por uma trajetória de lança. Permitir acessibilidade por contraste, intensidade de tremor e tempo adicional. Manter sinais consistentes ao introduzir fintas ou sequências.

### Ficha por tentativa
Registrar ritmo, tempo, HP, ataques recebidos, golpes evitados, ataques bloqueados, o que o jogador previu, se esperou sem poder agir e se entendeu a derrota. Três tentativas por ritmo. Em seguida testar com cinco pessoas sem explicação. Critério proposto: quatro identificam os dois sinais até a terceira tentativa. Separar percepção da dificuldade de execução. Rejeitar uma luta longa feita apenas de espera. Registrar vídeo apenas com consentimento.

## Marcos e dependências
1. Engenharia inicial. Build limpa 5.9, Play, entrada e saída de duelo, simulação em CI. Em paralelo, site privado e avaliação visual. Nenhuma publicidade antes da aprovação das imagens.
2. Combate. Iterar um inimigo até passar no teste de leitura. Reação de carapaça, áudio, pausa breve de impacto e resposta a cada martelada. Depois testar um pet e um condutor em dupla, com limite de um ataque comprometido por vez no primeiro ensaio.
3. Fundação multiplayer e catálogo compartilhado. Antes de escalar conteúdo, modelar o loop central, as zonas públicas e instâncias privadas para 1–4 jogadores, a entrada/saída, a retomada e a progressão; validar conexão, autoridade do servidor, sincronização de combate, persistência mínima e a publicação de uma definição de conteúdo consumida pelo jogo e pelo site. Não selecionar banco ou protocolo antes de conhecer os requisitos. Validar em ambiente de teste sem expor informações privadas.
4. Trecho representativo do jogo. Proposta de 15–25 min. Fronte, encontro, estação, habilidade, retorno com queda, encontro em dupla e eclusa. Validar uma cadeia coerente de objetivo, obstáculo visível, desbloqueio, retorno/atalho e encerramento, com alternativa solo e fluxo cooperativo de até quatro. Entregar incrementos jogáveis a André com perguntas de playtest; usar evidências e feedback para iterar antes do trailer. Um trecho com arte, animação e áudio na qualidade alvo. UI, controle, teclado, acessibilidade básica, save e retomada. Usar o tempo e custo reais desse trecho para estimar a campanha.
5. Pré-produção comercial. MMO é a direção confirmada; definir capacidade e regras de mapas compartilhados, grupos de 1–4 em instâncias, retorno e persistência antes de consolidar arquitetura e escopo. Até a validação multiplayer, o protótipo permanece solo local, Windows, PT-BR e EN propostos. Decidir nome, orçamento, classificação, preço e idiomas. Avaliar riscos de escala do MMO, comunidade, licenças, infraestrutura e custos. Manter inventário de ativos, origem e uso de IA.
6. Distribuição. Abrir onboarding Steamworks em paralelo quando a identidade comercial estiver definida. Preparar cápsulas, trailer com combate real nos primeiros segundos, capturas reais, descrições e questionários atuais de conteúdo. Revisão de André antes de publicar Em breve. Usar site com UTMs e medir origem das listas de desejos. Testar builds privadas via Steam Playtest. Avaliar demo pública e festival apenas quando houver retenção e estabilidade. Checar calendário e regras vigentes.
7. Produção. Organizar por incursões jogáveis de ponta a ponta. Cada uma precisa de silhueta, ecologia, novo uso de deslocamento, interação entre profissões e custo estimado. Planejar conteúdo de 1.0 com base na produtividade medida. Cortar quantidade de áreas antes de reduzir qualidade de combate.
8. Alfa, beta e lançamento. Completar campanha, congelar recursos, validar save antigo, controles, ritmo, traduções, lista de direitos, desempenho em hardware mínimo e instalação limpa. Definir branches privadas e build anterior para reversão. Submeter à revisão com folga. André autoriza loja, pagamentos, alterações de acesso e lançamento.
9. Operação. Triagem diária inicial de travamentos, perda de save e bloqueios. Reproduzir antes do patch, testar regressão, publicar notas e medir resultado. Próximo conteúdo após estabilizar o jogo base.

## Organização técnica proposta
Manter simulação independente enquanto for útil. Separar apresentação, IA, dados de golpe e arena após a primeira validação. Usar ativos de dados de ataque para iteração local e testes de duração. Antes de escalar, migrar geometria procedural para mapas editáveis e testar colisão, oclusão e câmera em diferentes proporções. A prévia de site não depende do build. Para o produto, o jogo e a enciclopédia consomem um catálogo versionado comum; o estado dos jogadores e a operação são privados. Projetar infraestrutura, autoridade, persistência e identidade conforme os requisitos confirmados. Não ligar serviço público nem login antes de validação e aprovação.

## Páginas oficiais para revisão
- https://dev.epicgames.com/documentation/en-us/unreal-engine/run-external-ai-agents-in-the-unreal-assistant-panel-in-unreal-engine
- https://partner.steamgames.com/steamdirect/
- https://partner.steamgames.com/doc/features/playtest
- https://partner.steamgames.com/doc/marketing/utm_analytics
- https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest
