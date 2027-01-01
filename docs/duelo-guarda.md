# COM-PROT-02 — Guarda, tentáculo e cansaço (ensaio #30)

**Hipótese de combate, não decisão final.** Após o relato de André (inimigos comuns fáceis; chefe interessante pelo dano), testar uma defesa temporária legível, compromisso de direção e resposta ativa. Este protótipo permanece separado do percurso, do netcode experimental #26 e da arte/animação final #5.

## Como jogar (após compilar a branch)

Use o Unreal 5.9 e `Iniciar.bat` conforme LEIA-ME, em clone **separado** da build #1 já validada. Esta alteração ainda não foi compilada ou aberta na engine; testes abaixo são somente C++ independente.

- **T**, a partir do cais: duelo original, que continua como controle. T a partir de qualquer duelo volta ao cais.
- **G**: inicia guarda experimental no ritmo 1 a partir do cais; alterna entre o duelo original e a guarda experimental, mantendo o ritmo selecionado. Reinicia o estado claramente.
- **1 / 2 / 3**: escolha do ritmo na variante atual. **R**: repetir a variante e o ritmo. **P**: pausa.
- **WASD/setas**, **J/clique esquerdo**, **Espaço** para esquiva e **Q** para rede permanecem. F continua reservado ao indutor no percurso.

## O ciclo experimental

| Fase | Hipótese / sinal | Resposta |
|---|---|---|
| Aproximação | O guardião se aproxima até 2,48 m; a rede do drone dificulta a aproximação | Atraia o inimigo, escolha lugar com espaço lateral |
| Defesa | 0,55 s de guarda fechada; anel e barra âmbar, HUD DEFESA | Não gaste golpes no bloqueio; encontre espaço para mover |
| Preparação | Direção determinada **ao terminar a defesa**, não perseguiu depois. Faixa vermelha à frente | Saia lateralmente, mova-se suficientemente longe, ou esquive na hora correta. Um ataque bloqueado ou a rede não interrompe o tentáculo |
| Impacto | O golpe é resolvido **uma vez** no fim do preparo. Uma faixa de 8 m de comprimento e 1,7 m de largura; bordas inclusivas. Pulso de tentáculo (placeholder) 0,14 s, sem dano adicional | Evite a faixa ou esteja invulnerável naquele instante |
| Recuperação | O polvo se cansa após atacar, mesmo se atingir o jogador. Anel turquesa, inclinação do corpo e HUD CANSADO. | Entre no alcance e acerte uma resposta de 20; golpe válido encerra recuperação, com pausa de 0,54 s |

O alvo tem 80 HP e o golpe inimigo tira 25, como no duelo original. A preparação é 1,45/1,05/0,78 s, recuperação 1,65/1,32/1,12 s, mesmos valores para os três ritmos já usados pela estocada/janela da baseline. Os quatro valores de configuração concentrados em `TrialConfig` (guarda, largura/comprimento, pausa após golpe) são hipóteses do ensaio e podem mudar após playtest. Não confundir esta guarda experimental com regra universal de todos os inimigos.

**C/D isolados:** `Trial::ShortPause` somente encurta a pausa após resposta da baseline; `Trial::Line` somente muda a estocada para trajetória frontal, preservando alternância de golpes/varredura. Não foram expostos como teclas distintas na interface; estão acessíveis ao teste C++ para medir causas sem misturá-las. `Trial::GuardCycle` é o pacote de experimentação G, não uma comparação causal de fator único.

## Medição reproduzível

```bash
bash tools/test.sh
g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all Testes/guarda.cpp -o guarda && ./guarda
```

G++ 14.2, C++20, UBSan: saída 0. O runner compila automaticamente o novo teste. Testes existentes de duelo, rota e tempo passaram sem mudança em seus arquivos; cobrem 24–240 FPS. Novos testes: entradas geométricas na fronteira interna/externa e diagonal, defesa/ataque bloqueado, direção congelada, rede não interrompe golpe, avanço antes/no/depois do impacto, HP e reação fora de alcance, invulnerabilidade antes/exatamente/no impacto, esquiva acionada, recuperação/acerto único, dano terminal e reset para baseline/mapa. A saída lista 48 execuções sintéticas (3 ritmos × 4 modos × 4 políticas), tempo, HP, golpes evitados, bloqueios e duração das fases.

Políticas a 120 passos/s: parado segurando ataque; recuar até 4,6 m após 0,25 s de sinal; ler o sinal e escolher resposta (0,25 s); recuar mais longe até 8,4 m. Todas tentam contra-atacar na abertura. O tempo é o timer interno (pausas de impacto não contabilizadas), não a percepção humana.

| Modo | Leitura: vitória/HP e segundos R1 / R2 / R3 | Recuo curto R1 / R2 / R3 |
|---|---|---|
| A baseline | 100 HP, 14,19 / 11,51 / 9,98 s | venceu sem dano nos três |
| C pausa | 100 HP, 10,36 / 8,83 / 7,29 s | venceu sem dano nos três |
| D linha | 100 HP, 14,19 / 11,51 / 9,98 s | perdeu nos três |
| G guarda + linha + cansaço | 100 HP, 10,74 / 9,21 / 8,06 s | perdeu nos três |

Recuar até 8,4 m **ainda vence G no ritmo 1** com 100 HP e 15,34 s, mas perde nos ritmos 2 e 3. Portanto a leitura lateral é uma opção mais eficiente nessa política, não uma prova de que todo recuo é impossível nem de que o combate está equilibrado. Em G, a leitura passa 4,65 s (todos os ritmos) na soma dos estados de defesa/pausa fechada e 4,20 / 2,60 / 1,50 s já fora da ameaça durante preparação. São proxies do tempo disponível à decisão, não prova de tédio. Todos os bots que ficaram parados morreram.

## Ensaio humano (André)

1. Antes de testar G, compare **T original** com o mesmo ritmo. Não misture combate do mapa, animação final ou diferenças de equipamento.
2. Escolha ritmo (2 sugerido primeiro), faça três tentativas em A e três em G, alternando a ordem para reduzir aprendizado. Registre por tentativa: vitória/derrota, HP final, tempo HUD, evitados/bloqueados e estratégia (lado, recuo, esquiva ou combinação).
3. Pergunte após cada tentativa: reconheceu DEFESA antes do ataque? Conseguiu prever para onde o tentáculo ia? A faixa parecia coincidir com o dano? Percebeu cansaço sem ler HUD? Precisou se mover/pensar ou só aguardar? Qual uso de Q/Espaço fez diferença?
4. Uma vez observado, teste deliberadamente recuar em linha versus sair de lado e aproximar de novo. Não exija que o jogador conheça os parâmetros. Em uma tentativa simule errar a esquiva e observar o resultado.
5. Capture HUD e sequência real só depois de build e aprovação. Se a janela parecer fácil demais ou o posicionamento parecer repetitivo, ajustar a configuração ou avaliar variação de sequência/flanco em outra issue; não introduzir HP artificial.

**Gates:** validar compilação Win64 no Unreal 5.9, abrir Iniciar.bat, conferir T/G/1–3/R, efetiva largura/pulso visual, HUD e ausência de marcadores no mapa e baseline. Verificar com André a sensação e a dificuldade. Não integrar ao mapa nem portar ao serviço multiplayer antes da decisão e revisão; #6 e #5 seguem separadas. Sem publicação ou merge automático.
