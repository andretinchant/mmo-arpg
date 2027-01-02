# #25 — Extração protegida integrada ao Cais (baseline local)

**Mudança jogável em C++ Unreal, aguardando build e playtest nativos.** Este recorte é parte do mapa real existente e não uma nova tela/modo experimental. A derrota do guardião-polvo, no percurso normal A ou contextual H, abre a janela. Preserva os ataques, módulo, elevadores, coordenadas e regras do encontro H. O material tintável já integrado em #46 não é alterado.

## O que muda no jogo

1. Jogue o Cais como antes. Corpos abatidos permanecem visíveis no ponto da derrota, achatados a título de placeholder, sem colisão ou influência na navegação. O contador e HP de inimigos vivos continuam funcionando. O duelo isolado não cria corpos/recursos adicionais.
2. Derrote o guardião na eclusa superior. O HUD avisa que há **40 s** de extração e indica um ponto turquesa de despacho ao lado do corpo. O retorno pela eclusa continua disponível. Pode ir direto e sair sem coletar.
3. Se quiser, aproxime-se do ponto de despacho e pressione **E**. Um sushiman de teste aparece e caminha até o corpo. O HUD mostra vida e tempo de coleta. Proteja-o do respawn fraco, que nasce próximo e ataca o NPC com preparação circular vermelha. Use **J/clique**, **Q**, **F** e movimento como antes. O respawn é uma ocorrência temporária de ameaça, não outro cadáver/loot.
4. A coleta confirmada (uma ocorrência de tentáculo de teste) esgota aquele corpo. Vá à eclusa e pressione **E**, ou aguarde o fim da janela: o resumo mostra o crédito e o saldo local da guilda. Ameaças acabam após confirmação, morte do NPC ou fechamento. Caso o NPC morra durante a coleta, ele não volta a esta execução. Feche antes de confirmar e obtenha zero. Pressionar E repetidamente após retorno não altera o saldo.
5. **R** reinicia o percurso e preserva apenas os créditos já entregues no processo atual. É um reset de desenvolvimento: abandona a execução sem liquidar uma coleta pendente, mesmo confirmada. Não há tela de cidade, venda, contratação real, salários, persistência ou multiplayer neste recorte. A volta é o fechamento local e o demonstrativo de saldo tipado. O contador de tentáculos é o marcador fictício da guilda desta sessão, não o inventário de produção.

O fluxo não altera o mecanismo de dano/vida/mira do H nem cria outro modo no menu. A ameaça é um alvo adicional do martelo, rede e puxão existentes, com IA local dirigida ao coletor. Todos os demais corpos do trajeto são visíveis, mas apenas o cadáver do guardião é uma ocorrência de recurso neste baseline. O sushiman é opcional e só aparece se despachado. Cores/desenho dos placeholders não pretendem representar a arte de produção.

## Parâmetros e decisões ainda abertas

`ConfigExtracao` em `Source/CaisAmbar/ExtracaoCais.h` contém números de teste positivos: janela 40 s, coleta 12 s, primeiro respawn 1,7 s depois do despacho, próximo após 5 s de espera quando o anterior for abatido, vida sushiman 45, vida respawn 40, dano 12 por impacto; velocidade/cadência também configuráveis. A janela corre durante deslocamento ou pausa breve de impacto, mas a pausa explicitamente ativada e o mapa suspensos pelo cliente local pausam toda a simulação. A ameaça inicia preparo contra o coletor, pode ser interrompida por martelo ou puxão (a rede impede aproximação) e só acerta se o NPC ainda estiver na área.

O estado desta ocorrência é inativa → janela → fechamento; o trabalhador é disponível → em caminho → coletando → confirmado ou morto. Não confirmar ao morrer ou sair antecipadamente; não reentrar nesta execução. A política ilustrativa de #43 é mantida: um resultado já confirmado é reconciliado ao fechamento, inclusive timeout ou morte do jogador (se ocorrer), uma vez. Não define perda permanente ou política final fora da execução. No futuro um trabalhador real demandará autoridade autenticada e ledger durável por conta/instância/despacho. Não reutilizamos o laboratório de contas sintéticas #43 diretamente como serviço no cliente Unreal: ele prova autorização/retries de múltiplas guildas, enquanto este controlador tem uma ocorrência por execução e saldo local tipado. Não há promessa de transação, concorrência, contratação ou reconexão real. O reset R apenas cria outra ocorrência local; jamais duplica uma entrega anterior. Nenhum valor é preço, quantidade de loot final ou salário.

## Playtest solicitado para André — apenas depois de UBT/abertura UE

- Na build de revisão, percorra a rota H aprovada e mate o guardião. Compare somente a nova fase: consegue identificar o cadáver e o ponto de despacho? O cadáver bloqueia passagem? O HUD deixa claro a janela e a saída?
- Primeira tentativa: retorne pela eclusa sem coletor. O saldo deve ficar igual.
- Segunda tentativa: despache E, fique ao lado, mate o respawn e observe vida/tempo. Ao confirmar, retorne e verifique **+1 tentáculo (teste)**. R e novas tentativas não repetem entregas anteriores.
- Terceira tentativa: não proteja o NPC. A morte deve interromper a coleta e tornar impossível despachá-lo novamente naquela execução; retorne sem crédito novo. Se preferir, faça uma tentativa deixando a janela terminar.
- Perguntas: fez sentido proteger em vez de só encerrar? A ameaça era visível e evitável? O tempo e a possibilidade de sair criaram uma decisão real? Entendeu o saldo e quer usar recursos na sede no próximo incremento?
- Se falhar, registrar build/head, passo e HUD observado, sem trocar H, paleta ou parâmetros junto com a nova fase. Restaura um build anterior revertendo o PR e mantendo main intacta durante esta revisão.

## Evidência e limitações

`Testes/extracao_jogavel.cpp` exercita o golpe final, saída sem despachar/sem confirmação, morte e impossibilidade de novo despacho, timeout, duelo isolado, rota H completa em 24/60/144 FPS e A em 60 FPS, proteção usando comandos do jogo e crédito idempotente local. Testes portáteis não demonstram renderização/colisão efetiva, controle humano ou compilação UBT. O gate de publicação deste PR é compilar/abrir o recorte no Unreal 5.9 com a correção de cor de #46, verificar corpos/indicadores e obter retorno do jogador sobre a fase nova. Nenhuma captura de jogo inventada.
