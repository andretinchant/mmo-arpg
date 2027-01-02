# ART-ASSET-01 — Estudo de polvo comum em malha editável

**Estudo autoral para revisão, não arte aprovada nem asset de produção.** Issue [#48](https://github.com/andretinchant/mmo-arpg/issues/48). Referências originais: [guerreiros](../../docs/arte/guerreiros.png), [combate](../../docs/arte/combate.png), [equipe](../../docs/arte/equipe.png) e [mapa](../../docs/arte/mapa.png). A figura guerreira é referência de linguagem visual, não uma prescrição de equipamento para o inimigo comum.

![Comparação da referência de linguagem visual com o estudo em duas vistas](comparacao.webp)

| Estúdio / câmera elevada | Estúdio / vista mais próxima |
|---|---|
| ![Vista elevada](elevada.webp) | ![Vista próxima](proxima.webp) |

## O que existe
- Malha de manto e oito tentáculos curvados com perfis variados, unidos por remesh voxel e suavizados; 192 ventosas concavas em duas fileiras, com lábio e cavidade, placas calcificadas fechadas de contorno irregular, olhos âmbar e pigmento de vértice mapeado a material. Não depende de primitivas exibidas na composição, de modelo generativo ou de asset externo. O script é o meio de autoria reproduzível; a saída é geometria editável no Blender, não um conjunto de formas em tempo real.
- Orientação Z cima, frente −Y, origem central no chão; escala ilustrativa em metros. A coleção POLVO contém a geometria e é exportada sem chão/luzes/câmeras. A coleção ESTÚDIO é só enquadramento. A vista elevada é uma aproximação de câmera, não a câmera efetiva do Unreal.
- Fonte visual própria; o script que utiliza bpy está identificado GPL-3.0-or-later (conforme [licença/FAQ do Blender](https://www.blender.org/support/faq/)). A arte produzida não incorpora modelos ou texturas externas e não herda automaticamente a licença GPL do Blender. Referência do repositório não foi copiada na malha; o recorte aparece somente na comparação de revisão. Sem serviços externos, pesos, instalação ou compra.

## Reproduzir (Blender 4.3.2)
Execute a partir da pasta deste estudo, indicando uma pasta de saída **fora do checkout**:

    blender -b -t 6 --python-exit-code 1 -P estudo_polvo.py -- /tmp/polvo-estudo
    blender -b -t 4 --python-exit-code 1 -P verificar.py -- /tmp/polvo-estudo

Em outro sistema, substituir o executável e a pasta de saída conforme apropriado. O script inicia a cena de estudo vazia; execute em background como indicado, não sobre um arquivo de trabalho aberto. Produz polvo_estudo.blend, polvo_estudo.glb, elevada.png, proxima.png, stats.json. Abra o .blend para editar. A build usada não dispõe de OpenImageDenoise: CPU Cycles, 96 amostras, sem denoiser. Os WebP nesta pasta são apenas capturas reduzidas de revisão (não binários de asset), não entrada da geração.

Os binários de fonte/exportáveis são gerados localmente e não comitados: aproximadamente 15 MB .blend/8,2 MB GLB nessa execução. Para versionar o arquivo-mestre binário, usar LFS conforme AGENTS.md; não fingir que um pointer é um modelo entregue. Não houve upload desses binários nem alteração de .gitattributes.

## Evidência verificada — versão revisada
Blender 4.3.2 em cloud, geração exit 0, renderizou duas vistas inspecionadas. Dados medidos: 20 objetos de malha, 114.656 vértices, 228.468 triângulos de fonte (não orçamento de runtime), 3,042 × 3,062 × 1,486 m, 192 ventosas. O verificador executou com sucesso: corpo de componente único e arestas manifold; malhas válidas, UV, parent e coordenadas finitas; reimportação GLB: 20 objetos, UV, material e atributos de cor, limites nas dimensões esperadas. A aproximação da base penetra o plano em ~0,03 m, a corrigir na integração; não é colisão validada.

## Revisão visual e lacunas
A primeira versão foi rejeitada na auto-inspeção: pele muito clara, placas exageradamente onduladas, aspecto de brinquedo. O segundo estudo reduziu as ondulações e saturou/escureceu o coral, diversificou placas e pigmentos e ajustou pálpebras e iluminação. O resultado atual tem leitura de criatura marinha orgânica e guarda semelhança de materiais/cores, suficiente para revisar a direção de superfície/volume como **estudo, não para entrega final**. Ainda destoa da riqueza pictórica, anatomia e detalhe nacarado da referência; olhos e ventosas são estilizados, alguns excessivamente visíveis no dorso; a mineralização precisa de desenho mais integrado e complexo. Não substituir o placeholder no Cais até aprovação artística. Não há rig, movimento, colisão ou performance; a malha-fonte é pesada e deve ser retopologizada/LOD e UV revisada. Não estabelecemos escala/contagem de triângulos para produção. Importação GLB em Blender não é importação Unreal; textura, materiais, pivô, rig/animação, leitura com luz/câmera reais e número de criaturas ainda precisam de validação. Nenhuma regra de gameplay, mapa, catálogo, site ou concha #41 foi modificada.

**Próximo gate:** revisão independente da comparação e escolha de André da silhueta/linguagem; se a direção não for aceita, manter este estudo isolado como prova técnica e usar escultura manual mais refinada, sem instalar ferramentas ou comprometer novos custos. O PR permanece draft e reversível (pasta isolada).
