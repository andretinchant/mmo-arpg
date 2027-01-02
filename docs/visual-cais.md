# ART-PROT-02 — Cais visual jogável (#39)

**Recorte procedural original, ainda não arte final.** Esta revisão aplica uma direção visual ao protótipo jogável, sem mudar mapa, regras ou colisão. A aparência precisa ser confirmada no UE 5.9 e por André antes de ampliar o recorte.

## Direção e inventário de origem

Foi consultada visualmente a arte original já versionada: [equipe](arte/equipe.png) (engenheira de armadura grafite, trança escura e martelo industrial, cobre/âmbar), [combate](arte/combate.png) (calcificação marfim, coral, azul-petróleo e alto contraste) e [mapa](arte/mapa.png) (cais industrial com arquitetura marinha). As imagens orientam forma/cor, não são texturas aplicadas nem modelos de terceiros.

Os novos modelos são composições originais de geometria procedural C++, usando exclusivamente Cube/Sphere/Cylinder de `/Engine/BasicShapes/` e instâncias de material do motor. O protótipo anterior pegava o material do slot 0 do cubo, que no UE 5.9 instalado referencia WorldGridMaterial, não o material tintável. André reportou tudo cinza na primeira abertura. O parent passa a ser explicitamente `/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial`, asset instalado cuja leitura revelou o parâmetro Color e BaseColor. `BeginPlay` confere a lista de parâmetros e `Part` valida/loga o valor de cada MID por cor, além de contar componentes que efetivamente receberam o MID no slot 0 e os que ficaram no material padrão. O log confirma configuração do parâmetro, não a aparência final do shader/tela; verificar visualmente pelo menos água azul-petróleo, placas marfim/coral e âmbar/turquesa/vermelho dos avisos em câmera normal. Falha de parent/cor é registrada como erro, não sucesso silencioso; nenhum arquivo do motor foi alterado. Estes recursos fazem parte do Unreal, sujeitos aos termos do Unreal Engine usados pelo projeto; geometria, composição, cores e código novos pertencem a este projeto. Sem import, download, plugin, modelo comprado, imagens externas, música ou assets de outro jogo. Não afirmar licença comercial definitiva de conteúdo de terceiros: esta prova não adiciona um pacote novo.

- Engenheira: ombros reforçados, rosto/visor parcial, trança, botas e bolsas; martelo de corpo metálico, empunhadura segmentada e núcleo âmbar. Caminhada alterna pernas e rolagem contrai silhueta. Drone existente.
- Primeiro polvo: corpo coral com placas marfim, olhos próprios, oito tentáculos em duas articulações e ventosas. Resto dos inimigos/chefe mantém modelo anterior.
- Encontro: perímetro H, linha vermelha e marcadores continuam como antes; pulso de impacto com forma de tentáculo afunilado e ventosas (não prolonga janela de dano).
- Cadáver visível do primeiro polvo derrotado em percurso A/H, forma baixa e dessaturada exatamente na posição final da simulação / piso; sem olhos ativos, net, colisão, dano, coleta ou obstáculo. Permanece até reset da rota/modo; não persiste fora de uma instância. Duelo continua sem cadáver. Não altera drop nem adiciona uma entidade simulada.
- Elementos ambientais decorativos na borda do primeiro encontro: estante industrial com caixas, concha calcificada e algas, veio mineral esverdeado, placas de piso e rebites discretos. Não existem interação, prompt, item, mineração, recompensa, bloqueio ou coleta nesta revisão. #25 tratará funcionalidade.

## Estados e sinais

`CaisVisualPose.h` faz uma projeção **somente leitura** do estado existente. `CaisVisual.cpp` monta componentes visuais sem colisão pelo mesmo helper Part, e aplica poses. Parâmetros abaixo são amplitudes artísticas (cm/graus), não dimensões de acerto nem segundos adicionais.

| Estado existente | Corpo/placas/armas |
|---|---|
| Aproximação | ondulação pequena do corpo e articulação radial |
| Defesa fechada / pausa | placas inclinadas para baixo, corpo agachado e tentáculos recolhidos; breve compressão adicional enquanto shield (bloqueio) está ativo; marcador dourado e texto H preservados |
| `Tell` | inclinação/elevação cresce segundo o progresso `1 - wind/signal()`; mira travada segue o código existente, borda da linha permanece no chão |
| Impacto | pulso existente `lineImpact` exibe tentáculo alongado, comprimento oriundo de `lineLength`; sem novo relógio |
| Recuperação | corpo baixo, placas abertas e tentáculos caídos; indicação turquesa original |
| Morte | forma estática de cadáver somente na rota, sem indicadores vivos; R/H/T/G reinicializam estado da rota/modo |

Fora de H, A continua usando seu aviso radial e sua preparação original; no duelo G a mesma leitura de guarda é reaproveitada. Não se atribui ao chefe nenhum comportamento visual ou lógica novos. Sem mudança em `Porto.h`, `Arena.h`, `Rede.h`, assets, mapa lógico, dados de catálogo, site, progressão ou parâmetros de combate.

## Testar

```bash
bash tools/test.sh
bash prototipos/sede/executar.sh test
```

`Testes/visual.cpp` valida seleção determinística de poses, proteção durante cancelamento/leash, progressão do aviso, pulso, recuperação, cadáver após derrota e viagem de piso, reset, modo A/G, limites da passada e ausência de mutação simulada. Os testes já existentes validam G e doze percursos A/H, além de paridade e limites. São testes de modelo C++ e não verificam renderização, FPS real, oclusão, clareza ou percepção. Sem Unreal neste ambiente cloud.

Para validar a integração renderizada, em clone **separado** build Win64 UE 5.9 e abrir pelo `Iniciar.bat` apenas sob autorização. No começo do cais normal, aproximar e derrotar o polvo; verificar movimento e martelo, cadáver visível e passagem sem bloqueio. R, H; repetir sem explicar o padrão, perguntar se defesa/antecipação/estocada/recuperação são legíveis antes de explicar os sinais. Voltar ao cadáver após afastar-se; H/R deve limpar; G e T devem continuar funcionais. Observar estante, concha, veio sem sugerir que já são coletáveis. Confirmar enquadramento elevado: placas não ocultam personagem, linha/perímetro/pausa ainda visíveis, nenhum objeto atrapalha câmera, nenhum indicador falso, boss como antes. Comparar à arte acima: qual silhueta, material ou elemento visual está mais/menos próximo? Manter o mesmo cenário/câmera para comparação. Se houver gravação/captura, somente jogo e sob autorização, sem tela privada.

**Pendente:** build UE real, imagem/captura interna autorizada, teste visual de André e avaliação de desempenho/qualidade. Procedural é prova de direção, não substitui malhas esculpidas, materiais autorais ou animação completa em editor. #1/#3/#5/#6 não se encerram por esta prova. Reverter o commit remove os módulos de apresentação, chamadas, props, cadáver e testes visuais, sem migração nem estado persistente.
