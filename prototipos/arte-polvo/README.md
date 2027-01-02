# ART-ASSET-01 — Estudo de polvo comum em malha editável

**Estudo autoral para revisão, não arte aprovada nem asset de produção.** **V4b: geometria ainda aquém; recomendação explícita de não integrar.** Issue [#48](https://github.com/andretinchant/mmo-arpg/issues/48). Referências originais: [guerreiros](../../docs/arte/guerreiros.png), [combate](../../docs/arte/combate.png), [equipe](../../docs/arte/equipe.png) e [mapa](../../docs/arte/mapa.png). A figura guerreira é referência de linguagem visual, não uma prescrição de equipamento para o inimigo comum.

## Revisão V4b — direção visual mais precisa, malha ainda abaixo da meta

![Folha de conceito nova, quatro vistas (imagem gerada; não é render da malha)](turnaround-conceito.png)

**A folha acima é uma ilustração de referência gerada pela ferramenta de imagem integrada do ChatGPT a partir de uma descrição textual original baseada no conceito do repositório (sem enviar nenhuma imagem existente).** Ela é proposta de direção visual, não mesh, não turnaround geometricamente exato, não captura de Unreal, nem arte aprovada. A imagem original gerada foi 1448 × 1086; a cópia de revisão acima, redimensionada para 768 × 576 e paleta de 256 cores, tem 443.822 bytes. Não é textura/asset runtime. Quatro vistas conceituais: frente, lado, costas, elevada. A geração é estocástica; o prompt abaixo permite nova tentativa, não reprodução pixel a pixel:

> Original professional creature-modeling turnaround, four consistent views (front, side, rear, elevated). Common amphibious octopus, roughly 3m footprint, raised tapered asymmetric mantle, weight-bearing low body and eight substantial tapering arms; ventral pairs of suction cups exposed only via curled, twisted ends. Oxblood/rust leather with mottling and creases, amber eyes recessed in worn brow sockets, overlapping natural shell-mineral growth conforming to the back/flanks, ivory-grey-lavender nacre, subtle radial growth ridges. Dark marine industrial fantasy, localized amber/teal reflections, low gloss; no weapons, clothes, humanoid limbs, cute toy, text, logos or other props. Neutral dark shale and no environment. Maintain the same design across angles; original from textual brief only.

![Quatro renders reais do Blender da revisão V4b, incluindo clay e dimensão de jogo aproximada](v4b-renders.webp)

**A folha acima, ao contrário da anterior, é render da malha efetivamente criada no Blender.** Quadro clay remove pigmentos para expor a forma; escala de jogo é um enquadramento aproximado de estúdio ortográfico (span 15,5 m), não câmera/iluminação efetivas do Cais.

### Alterações e paridade técnica
- Manto erguido, afilado e inclinado, corpo contínuo com base mais larga e sulcos esculpidos; os oito braços têm curvas diferentes e ventosas no padrão ventral com torções que as mostram lateralmente. Olhos em reentrâncias da própria superfície, placas conformadas ao manto com distribuição assimétrica posterior, cor mais escura e brilho moderado. Normal pré-calculada para remover processamento repetido; voxel 0,016 m.
- Blender 4.3.2 CPU gerou .blend/GLB e quatro renders, exit 0. Verificador existente executado novamente na V4b: 20 meshes, todas UV, coordenadas finitas, materiais, corpo com componente único/arestas manifold, reimportação GLB 20 meshes + cores e limites corretos. Dados medidos: 148.320 vértices, 295.796 triângulos, 192 ventosas; 3,158 × 3,115 × 1,838 m (escala ilustrativa, não requisito de jogo). Fonte .blend ~19 MB / GLB ~12 MB gerados localmente, NÃO comitados; se versionados futuramente, usar LFS. Penetração do piso de ~0,026 m ainda não corrigida. O script desta versão permanece separado do primeiro estudo; para regenerar em diretório externo ao checkout:

      blender -b -t 4 --python-exit-code 1 -P estudo_polvo_v4.py -- /tmp/polvo-v4
      blender -b -t 2 --python-exit-code 1 -P verificar.py -- /tmp/polvo-v4

- Renderiza elevada.png, proxima.png, jogo.png, clay.png; usa Cycles CPU 48 amostras sem denoiser, nenhum peso, imagem externa, instalação ou PC pessoal. A fonte salva conserva materiais coloridos; o script troca material apenas para o último render clay, sem sobrescrever o .blend. A licença completa dos scripts distribuídos está em [COPYING-GPL-3.0.txt](COPYING-GPL-3.0.txt).

### Autoavaliação e decisão recomendada
A revisão resolve parte do problema anatômico (ventosas deixam de cobrir o dorso; manto pesa mais, olhos estão rebaixados). O clay e o enquadramento pequeno expõem, porém, **a discrepância ainda substancial com o turnaround**: olhos ficaram pequenos demais e não têm expressão/volume da cavidade; as placas são estreitas, pouco visíveis e sem espessura/crescimento mineral convincente; tentáculos têm curvas uniformes e aparência menos pesada do que a proposta; sutis detalhes e contraste cromático do conceito não chegaram à superfície. A ponta do manto lembra uma forma cônica e não o volume orgânico complexo pretendido. A escala distante perde definição. O método paramétrico mostrou capacidade de gerar uma mesh verificável e exportável, não capacidade demonstrada de alcançar a qualidade gráfica pretendida. **Não integrar esta V4b nem a anterior; manter draft, não apresentar como arte final.**

Próximo passo: submeter a folha de conceito (não os renders como entrega artística) à escolha de André. Se aceita, passar à escultura manual detalhada em Blender com desenho de massas em frente/lado/costas, retopologia de membros, pigmentação/normal maps e validação frente ao conceito e câmera real. Se preferir explorar image-to-3D, usar apenas uma referência própria aprovada, com modelo local cuja licença de código/pesos/saída seja compatível (ver ART-PIPE-02), precedida de verificação/autorização específica do ambiente e instalações/pesos; resultado é ponto de partida, não rig/topologia final. Não prometemos fidelidade por geração de imagem nem assumimos autorização de instalação/compra ou acesso a PC. O processo só avança à integração depois do gate artístico, rig/performance e importação UE real.

---

## Histórico V3 (mantido para comparação; supersedido no estudo pela V4b)

![Histórico V3](comparacao.webp)

## O que existia no primeiro estudo
- Malha de manto e oito tentáculos curvados com perfis variados, unidos por remesh voxel e suavizados; 192 ventosas concavas em duas fileiras, com lábio e cavidade, placas calcificadas fechadas de contorno irregular, olhos âmbar e pigmento de vértice mapeado a material. Não depende de primitivas exibidas na composição, de modelo generativo ou de asset externo. O script é o meio de autoria reproduzível; a saída é geometria editável no Blender, não um conjunto de formas em tempo real.
- Orientação Z cima, frente −Y, origem central no chão; escala ilustrativa em metros. A coleção POLVO contém a geometria e é exportada sem chão/luzes/câmeras. A coleção ESTÚDIO é só enquadramento. A vista elevada é uma aproximação de câmera, não a câmera efetiva do Unreal.
- Fonte visual própria; o script que utiliza bpy está identificado GPL-3.0-or-later (conforme [licença/FAQ do Blender](https://www.blender.org/support/faq/)). A arte produzida não incorpora modelos ou texturas externas e não herda automaticamente a licença GPL do Blender. Referência do repositório não foi copiada na malha; o recorte aparece somente na comparação de revisão. Sem serviços externos, pesos, instalação ou compra.

## Reproduzir V3 (Blender 4.3.2)
Execute a partir da pasta deste estudo, indicando uma pasta de saída **fora do checkout**:

    blender -b -t 6 --python-exit-code 1 -P estudo_polvo.py -- /tmp/polvo-estudo
    blender -b -t 4 --python-exit-code 1 -P verificar.py -- /tmp/polvo-estudo

Em outro sistema, substituir o executável e a pasta de saída conforme apropriado. O script inicia a cena de estudo vazia; execute em background como indicado, não sobre um arquivo de trabalho aberto. Produz polvo_estudo.blend, polvo_estudo.glb, elevada.png, proxima.png, stats.json. Abra o .blend para editar. A build usada não dispõe de OpenImageDenoise: CPU Cycles, 96 amostras, sem denoiser. Os WebP nesta pasta são apenas capturas reduzidas de revisão (não binários de asset), não entrada da geração.

Os binários de fonte/exportáveis são gerados localmente e não comitados: aproximadamente 15 MB .blend/8,2 MB GLB nessa execução. Para versionar o arquivo-mestre binário, usar LFS conforme AGENTS.md; não fingir que um pointer é um modelo entregue. Não houve upload desses binários nem alteração de .gitattributes.

## Evidência verificada — V3 (histórica)
Blender 4.3.2 em cloud, geração exit 0, renderizou duas vistas inspecionadas. Dados medidos: 20 objetos de malha, 114.656 vértices, 228.468 triângulos de fonte (não orçamento de runtime), 3,042 × 3,062 × 1,486 m, 192 ventosas. O verificador executou com sucesso: corpo de componente único e arestas manifold; malhas válidas, UV, parent e coordenadas finitas; reimportação GLB: 20 objetos, UV, material e atributos de cor, limites nas dimensões esperadas. A aproximação da base penetra o plano em ~0,03 m, a corrigir na integração; não é colisão validada.

## Revisão visual e lacunas — V3 (histórico)
A primeira versão foi rejeitada na auto-inspeção: pele muito clara, placas exageradamente onduladas, aspecto de brinquedo. O segundo estudo reduziu as ondulações e saturou/escureceu o coral, diversificou placas e pigmentos e ajustou pálpebras e iluminação. O resultado atual tem leitura de criatura marinha orgânica e guarda semelhança de materiais/cores, suficiente para revisar a direção de superfície/volume como **estudo, não para entrega final**. Ainda destoa da riqueza pictórica, anatomia e detalhe nacarado da referência; olhos e ventosas são estilizados, alguns excessivamente visíveis no dorso; a mineralização precisa de desenho mais integrado e complexo. Não substituir o placeholder no Cais até aprovação artística. Não há rig, movimento, colisão ou performance; a malha-fonte é pesada e deve ser retopologizada/LOD e UV revisada. Não estabelecemos escala/contagem de triângulos para produção. Importação GLB em Blender não é importação Unreal; textura, materiais, pivô, rig/animação, leitura com luz/câmera reais e número de criaturas ainda precisam de validação. Nenhuma regra de gameplay, mapa, catálogo, site ou concha #41 foi modificada.

**Próximo gate:** revisão independente da comparação e escolha de André da silhueta/linguagem; se a direção não for aceita, manter este estudo isolado como prova técnica e usar escultura manual mais refinada, sem instalar ferramentas ou comprometer novos custos. O PR permanece draft e reversível (pasta isolada).
