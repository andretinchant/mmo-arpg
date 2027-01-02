# Catálogo: uma ficha para o jogo e para o site
Prova da issue #35, seguindo a seção 4 de [docs/CONCEITO.md](../docs/CONCEITO.md). O formato ainda não é escolha definitiva de tecnologia.

```
catalogo/fichas/*.json ──> gerar.mjs ──┬─> site/banco/index.html e site/js/textos/fichas.js
      (o que se edita)                 └─> Source/CaisAmbar/Catalogo.h
```

Os três arquivos da direita são gerados. Não edite à mão.

## Mudar ou criar uma ficha
1. Edite `fichas/<id>.json`, ou copie uma existente. O `id` é o nome do arquivo e não muda depois, porque é o endereço da ficha no site.
2. Rode `node catalogo/gerar.mjs`.
3. Rode `bash tools/test.sh`.

| Campo | Regra |
|---|---|
| `tipo` | um dos tipos de `rotulos.json` |
| `divulgacao` | `interna` não sai para o site nem para o jogo. `previa` sai na prévia privada. `publica` é a única que sai com `--publico`. Só o André libera; hoje nenhuma está liberada |
| `nome`, `texto` | sempre em `pt` e `en` |
| `numeros` | chaves de `rotulos.json`. Um valor ou `[menor, maior]` |
| `ver` | ids de outras fichas. Uma ficha visível não pode apontar para uma interna |

O repositório é público: não escreva aqui uma história que ainda não pode ser lida, nem como `interna`.

## Gerar só o que foi liberado
```bash
SAIDA=/tmp/catalogo-publico node catalogo/gerar.mjs --publico
```
O destino precisa ser uma pasta nova ou vazia, fora do repositório e sem atalhos, para não trocar a versão de prévia nem levar arquivos antigos junto. Saem só os três arquivos gerados, e não um site pronto: as artes de prévia em `site/imagens` e as capturas em `site/testes/capturas` não fazem parte de nenhum pacote público. Nada disto autoriza publicar.

## Quando o jogo muda
`Testes/catalogo.cpp` joga as regras de `Porto.h` e mede cada número das fichas. Se o dano do martelo mudar no jogo, a suíte falha com a ficha e os dois valores:

```text
catalogo/fichas/martelo.json: "dano" diz 25 a 25, o jogo faz 24 a 24
```

Corrija a ficha, ou o jogo se foi engano. Número novo em ficha pede uma medida nova nesse teste.

## Versão
O primeiro número é `versao` em `rotulos.json`. O resto vem do conteúdo e muda sozinho. Site e jogo trazem a mesma versão quando saíram da mesma geração.

## O que ainda não faz
- O jogo no Unreal não lê `Catalogo.h`. O cabeçalho está pronto para ser incluído, mas nenhuma tela usa as fichas.
- As regras continuam em `Porto.h`. As fichas conferem os números, não os comandam.
- As fichas descrevem o percurso padrão. O duelo G (`docs/duelo-guarda.md`) e o encontro H (`docs/duelo-rota.md`) ficam de fora enquanto forem ensaio, e o teste falha se H passar a vir ligado.
