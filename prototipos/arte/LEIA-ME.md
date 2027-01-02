# Prova de arte: concha mineral do Cais
Issue #41. Primeiro objeto original em 3D, para testar o caminho da arte até o jogo. **É prova técnica, não a identidade visual do jogo.** Forma, cor e acabamento dependem do André.

![Referência e modelo](concha/comparacao.webp)

À esquerda, um recorte de `docs/arte/combate.png`. O resto é o modelo, desenhado a partir do arquivo exportado. Nenhuma dessas imagens é captura do jogo.

## Comparação honesta com a arte
**Chega perto:** valvas onduladas em leque, com beira clara e reflexo de nácar; âmbar aceso, água verde e algas vermelhas; os dois estados se distinguem na distância real do jogo.

**Ainda longe:**
- A pintura de `docs/arte` tem dezenas de detalhes pequenos (plantas, cordas, respingos, musgo). Aqui há formas lisas.
- As valvas parecem lâminas finas. Na referência são grossas, pesadas e gastas.
- A rocha e a água são simples demais. Falta queda d'água, espuma e pedra quebrada.
- Forma por fórmula não substitui escultura. Serve para provar o caminho; personagem e peça principal pedem malha esculpida, o estudo da #45.

**O que se aproveita** mesmo trocando a malha: a montagem do arquivo, os nomes de partes e encaixes, a conferência automática e a vista na câmera do jogo.

## O que tem no arquivo
`concha/concha-do-cais.glb` é um glTF binário com tudo dentro.

| Parte | Triângulos | Material | Para quê |
|---|---:|---|---|
| `Concha` | 23.412 | `M_Concha` | base de calcário em terraços, água, valvas e algas |
| `Ambar_Disponivel` | 616 | `M_Ambar`, com luz própria | recurso disponível |
| `Ambar_Esgotado` | 494 | `M_Concha` | o mesmo lugar, com os cristais quebrados e sem luz |

- **Escala:** em metros, com cerca de 1,9 m de largura e 1 m de altura. A engenheira do protótipo tem perto de 1,8 m.
- **Pivô:** no chão, no centro. A base desce 3 cm abaixo de zero, para assentar em piso irregular. A boca aponta para +Z do glTF.
- **Texturas:** cor em 2048 px; relevo, superfície (oclusão no vermelho, aspereza no verde) e brilho em 1024 px. Um atlas para tudo.
- **Orçamento:** até 25 mil triângulos por estado. É alto para um objeto de 100 px na tela. Serve para avaliar a forma de perto; no jogo, pede Nanite ou níveis de detalhe.

## Encaixes de apresentação
Nós vazios, sem regra de coleta. Trocar de estado é mostrar uma malha de âmbar e esconder a outra.

| Nó | Uso previsto |
|---|---|
| `SOCKET_Brilho` | luz e partículas do âmbar, desligadas no estado esgotado |
| `SOCKET_Interacao` | onde o jogador para |
| `SOCKET_Coletor` | onde o NPC coletor trabalha |
| `SOCKET_Rotulo` | nome ou ícone sobre o objeto |

Os estados são os de `prototipos/extracao/extracao.h`. Sugestão de uso, a confirmar na integração:

| Estado | Aparência |
|---|---|
| `Latente` | concha sem âmbar |
| `Disponivel` | `Ambar_Disponivel` |
| `EmExtracao` | `Ambar_Disponivel`, com o NPC em `SOCKET_Coletor`; ainda sem forma própria |
| `Esgotado` | `Ambar_Esgotado` |

## Gerar, conferir e ver
Precisa de Python 3 com numpy e Pillow, e de g++.

```bash
python3 prototipos/arte/concha/gerar.py        # escreve o .glb, em cerca de 1 min
python3 prototipos/arte/concha/conferir.py     # malha, escala, pivô, texturas e orçamento
python3 prototipos/arte/concha/ver.py prototipos/arte/concha/concha-do-cais.glb saida.jpg perto disponivel
```

`ver.py` também aceita `jogo` (a câmera do protótipo: 56° para baixo, abertura 36°, 37,5 m), `estudio`, `atras` e o estado `esgotado`.

O modelo inteiro sai de `gerar.py`. Duas gerações seguidas aqui deram o mesmo arquivo, byte a byte. Outra versão do Pillow pode mudar a compressão das imagens.

## Origem e licença
- Forma, texturas e código feitos do zero para este projeto, com IA (Claude Code). Nenhum modelo, textura, foto ou pincel de terceiros.
- A referência foi a arte do próprio projeto em `docs/arte`: valvas em camadas com beira clara, nácar, âmbar aceso, água verde e algas vermelhas. Nenhum pixel dela foi usado no modelo.
- Uso e crédito seguem a decisão do André para as artes do projeto.

## O que não foi testado
- **Importação no Unreal 5.9.** Não há engine nem Blender aqui. O arquivo foi lido e desenhado por um leitor próprio (`ver.py`), não pelo validador oficial do glTF.
- **`SOCKET_` em glTF.** O prefixo é o que o Unreal usa em FBX. Se a importação não criar os encaixes, os nós continuam valendo como posições.
- Colisão, níveis de detalhe, material de água com movimento, iluminação do jogo e desempenho.

## Ao importar, confira
1. Largura perto de 190 cm e pivô no chão.
2. Relevo para fora: as linhas de crescimento devem parecer degraus, não valas. Se estiver invertido, troque o canal verde.
3. Três malhas separadas. Com "combinar malhas" ligado, os dois estados do âmbar viram um só.
4. `M_Ambar` com luz própria e `M_Concha` sem.

## Próximo estudo
Para a #5, o mesmo caminho vale para a casca do polvo, que é uma valva em camadas. Tentáculos precisam de esqueleto e pesos; isso este gerador ainda não faz.
