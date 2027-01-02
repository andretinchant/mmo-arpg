# Véspera — Cais de Âmbar em Godot

**Comparação jogável**, não decisão de migrar. Projeto independente; o Unreal e seus assets não são alterados. Godot 4.8 oficial, GDScript, cena Node3D em tempo real, render Compatibility, câmera ortográfica elevada. Arte procedural autoral em paleta marinha, coral, marfim e metal; malhas, tentáculos, armaduras, conchas, luzes e materiais são placeholders editáveis, não reconstrução fiel nem aprovação artística da referência `docs/arte/`. Sem dependências externas.

## Jogar

No Godot 4.x, importe `project.godot` desta pasta e F6/F5 na cena principal (`main.tscn`). Ou, se `godot` estiver no PATH, execute `godot --path prototipos/godot-cais` na raiz do repo.

- WASD ou setas: movimento; J/clique esquerdo: martelo; Espaço: esquiva; Q: rede; F: puxão após ativar indutor.
- E: elevadores, indutor, salto, abrir entrada e despachar ou retornar. P: pausa, R: reiniciar; saldo somente durante este processo.
- Percorra o corredor até elevador leste, atravesse passarela no segundo piso, ative indutor e salte; elevador oeste leva ao chefe. Na luta, defesa → linha frontal sinalizada → vulnerabilidade: desloque-se lateralmente e ataque quando abrir.
- Após vitória, volte à entrada pelo elevador oeste, sem relógio de coleta; C compara coletor novato/experiente e E despacha. Siga e proteja durante os pisos 0/1/0/2. E na eclusa ou na saída local encerra; a janela de teste expira em 150 s.
- Cards mostram confirmações reais da mesma ocorrência, não depósitos extras. Novato coleta preservados, experiente também danificados; irrecuperáveis não rendem. Até 4 carcaças de respawns realmente mortos por execução (limite de teste), despawn não rende. Raridade distinta da condição. Resumo separa recursos por raridade e retorna apenas confirmados, uma vez; NPC morto não retorna nessa incidência.
- Sem servidor, login, mercado, contratação, salário, arte final, persistência, multiplayer ou publicação. Sem decisão econômica final. O desenho replica o ciclo, não igualdade matemática de combate, HP, animação, IA nem desempenho com Unreal. Não há edição de H/A; guardas direcionais fazem parte desta versão demonstrativa.

## Verificar com a engine instalada (Linux/Godot 4.8)

```sh
godot --headless --path prototipos/godot-cais --quit-after 30
godot --headless --path prototipos/godot-cais --script res://tests/input_smoke.gd
godot --headless --path prototipos/godot-cais --script res://tests/route.gd -- --logic-test
godot --headless --path prototipos/godot-cais --script res://tests/visual_smoke.gd
```

Evidência em execução cloud Godot 4.8.stable.official.6b1d9928d: partida da cena principal com nós de apresentação 30 frames ~0,775 s (processo inteiro); teste de entrada real D/P/R ~1,07 s; duas rotas completas com lógica da cena real mais testes de identidade, condição, raridade, ameaça, timeout e morte ~0,77 s. Novato: 6 tentáculos, 4 carcaças respawn; experiente: 9, 4 carcaças; ambos visitaram três pisos. A fixture visual headless valida nós e texto (não pixels). Medidas exploratórias, não benchmark de FPS nem compilação comparável (Unreal local compilou em dezenas de segundos em outra máquina), nem garantia de tempo de desenvolvimento do produto.

Captura de jogo gráfico ainda pendente: cloud sem DISPLAY/Xvfb, Xorg dummy instalado não conseguiu abrir sockets unix/local. Não se produziu screenshot artificial, não se instalou nada, PC de André não foi usado. Validar aparência/FPS e sensação na máquina autorizada antes de decidir engine. Revisar a jogabilidade e a qualidade do conceito artístico com André.
