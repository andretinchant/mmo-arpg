# Véspera — Cais de Âmbar em Godot

**Comparação jogável**, não decisão de migrar. Projeto independente; o Unreal e seus assets não são alterados. Godot 4.8 oficial, GDScript, cena Node3D em tempo real, render Compatibility, câmera ortográfica elevada. Arte procedural autoral em paleta marinha, coral, marfim e metal; malhas, tentáculos, armaduras, conchas, luzes e materiais são placeholders editáveis, não reconstrução fiel nem aprovação artística da referência `docs/arte/`. Sem dependências externas.

## Jogar — sede + Cais (#67)

No Godot 4.x, importe `project.godot` desta pasta e F6/F5 na cena principal (`main.tscn`). Ou, se `godot` estiver no PATH, execute `godot --path prototipos/godot-cais` na raiz do repo.

- Comece na **sede pessoal da guilda**, caminhe pelas estações: C junto ao sushiman alterna novato/experiente (não contrata); E junto ao armazém consulta estoque; E no portal entra em uma nova incursão. Ferreiro, forja e bancada são mobiliário contextual, ainda não produzem itens. As estações não têm colisão de mobiliário neste recorte.
- WASD ou setas: movimento; J/clique esquerdo: martelo; Espaço: esquiva; Q: rede; F: puxão após ativar indutor.
- E: elevadores, indutor, salto, abrir entrada e despachar ou retornar. P: pausa. R na sede recoloca o avatar no ponto inicial; R no Cais abandona explicitamente sem depósito (regra de reset da #66), não reinicia em silêncio. Saldo somente durante este processo.
- Percorra o corredor até elevador leste, atravesse passarela no segundo piso, ative indutor e salte; elevador oeste leva ao chefe. Na luta, defesa → linha frontal sinalizada → vulnerabilidade: desloque-se lateralmente e ataque quando abrir.
- Após vitória, permaneça no Cais e volte à entrada pelo elevador oeste, sem relógio de coleta; C ainda compara coletor novato/experiente (a escolha feita na sede permanece) e E despacha. Siga e proteja durante os pisos 0/1/0/2. E na eclusa ou na saída local encerra e retorna à sede; a janela de teste expira em 150 s e também retorna. Morte antes do chefe retorna sem recursos; pós-chefe entrega só confirmados. Morte do sushiman interrompe coleta, mas o jogador continua na incursão até encerrar/expirar. No retorno, veja o resumo completo por raridade, últimos três cards e estoque atualizado; portal abre novo ciclo de ocorrências, sem reciclar a mesma incursão.
- Cards mostram confirmações reais da mesma ocorrência, não depósitos extras. Novato coleta preservados, experiente também danificados; irrecuperáveis não rendem. Até 4 carcaças de respawns realmente mortos por execução (limite de teste), despawn não rende. Raridade distinta da condição. Resumo separa recursos por raridade e retorna apenas confirmados, uma vez; NPC morto não retorna nessa incidência.
- Saldo e seleção pertencem ao estado da guilda local, não há seleção de outros jogadores/personagens implementada. Identidade de ocorrência é par (run_id, corpo); estoque soma cada evento uma vez na saída. Sem servidor, login, mercado, contratação, salário, arte final, persistência, multiplayer ou publicação. Sem decisão econômica final. O desenho replica o ciclo, não igualdade matemática de combate, HP, animação, IA nem desempenho com Unreal. Não há edição de H/A; guardas direcionais fazem parte desta versão demonstrativa.

## Verificar com a engine instalada (Linux/Godot 4.8)

```sh
godot --headless --path prototipos/godot-cais --quit-after 30
godot --headless --path prototipos/godot-cais --script res://tests/input_smoke.gd
godot --headless --path prototipos/godot-cais --script res://tests/route.gd -- --logic-test
godot --headless --path prototipos/godot-cais --script res://tests/visual_smoke.gd
```

Evidência em execução cloud Godot 4.8.stable.official.6b1d9928d: partida da cena principal com nós de apresentação 30 frames ~0,775 s (processo inteiro); teste de entrada real D/P/R ~1,07 s; duas rotas completas com lógica da cena real mais testes de identidade, condição, raridade, ameaça, timeout e morte ~0,77 s. Novato: 6 tentáculos, 4 carcaças respawn; experiente: 9, 4 carcaças; ambos visitaram três pisos. A fixture visual headless valida nós e texto (não pixels). Medidas exploratórias, não benchmark de FPS nem compilação comparável (Unreal local compilou em dezenas de segundos em outra máquina), nem garantia de tempo de desenvolvimento do produto.

Captura de jogo gráfico ainda pendente: cloud sem DISPLAY/Xvfb, Xorg dummy instalado não conseguiu abrir sockets unix/local. Não se produziu screenshot artificial, não se instalou nada, PC de André não foi usado. Validar aparência/FPS e sensação na máquina autorizada antes de decidir engine. Revisar a jogabilidade e a qualidade do conceito artístico com André.

### Evolução #67: sede e dois ciclos

Evidência Godot 4.8 real, headless: teste de entrada usa eventos físicos D/P/R, caminha até sushiman, pressiona C, caminha ao portal e pressiona E; câmera e HUD exclusivos em cada zona; R retorna à sede sem depósito. Execução inteiramente local em ~4,19 s. Duas rotas pela mesma cena principal e mesma lógica (sem atalhos de cenário no percurso): sede → seleção novato → Cais → chefe → entrada → escolta → sede (+6); segundo ciclo escolhe experiente na sede (+9). Saldo acumulado final 8 comuns, 4 incomuns, 3 raros; 4 carcaças de respawn por ciclo. Casos dirigidos adicionais: morte de jogador antes do chefe, morte de coletor, timeout e morte após confirmação, abandono sem depósito, repetição de encerramento e reentrada. Fixture dos nós visuais testa duas câmeras e HUDs alternados, cards/estoque ao retornar, limpeza dos cards na nova incursão (~0,57 s). A apresentação do retorno agora é a sede, sem overlay concorrente do Cais. Não confundir fixture com rota ou qualidade de pixels. Nesta rodada não se repetiu tentativa de display/export Web, ambos bloqueados no ambiente anterior.

No playtest humano, observe se a sede parece um lugar e não um menu, se o sushiman/armário/porta são reconhecíveis, se vale escolher outro coletor, se o retorno torna a recompensa legível e se a vontade de entrar de novo existe. Próximos sistemas permanecem em aberto; visual da forja não significa produção.
