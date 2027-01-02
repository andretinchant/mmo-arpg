# Site de pré-lançamento (prévia privada)
Segue [BRIEF.md](BRIEF.md). HTML, CSS e JS sem rede externa e sem coleta de dados. As três páginas pedem para não entrar em buscadores. Não publicar sem decisão do André.

## Ver no computador
Na raiz do repositório, com Python 3:

```powershell
python -m http.server 8123 --bind 127.0.0.1 --directory site
```

Abra http://127.0.0.1:8123/. `?lang=pt` e `?lang=en` forçam o idioma.

## Onde mexer
- **Textos**: `js/textos/pt-BR.js` e `js/textos/en.js`, com as mesmas chaves. O português também está no HTML, para a página funcionar sem JS. O teste acusa se os dois ficarem diferentes.
- **Banco de dados**: `banco/index.html` e `js/textos/fichas.js` são gerados das fichas em `catalogo/`. Não edite os dois; veja [catalogo/LEIA-ME.md](../catalogo/LEIA-ME.md). A busca está em `banco/banco.js`.
- **Steam**: `js/config.js`. Vazio, o botão não existe na página. Com um endereço `https://store.steampowered.com/app/NUMERO`, ele aparece já com a origem marcada (utm_source=website, utm_medium=referral, utm_campaign=demo). Qualquer outro endereço é ignorado.
- **Imagens**: `imagens/` são cópias reduzidas e recortes de `docs/arte/combate.png` e `docs/arte/mapa.png`. O recorte `combate-retrato.webp` é centrado no impacto. As marcações vermelhas dos três quadros são SVG no HTML, por cima da arte.

## Testes
```bash
node site/testes/estatico.mjs
npm i --no-save playwright axe-core && npx playwright install chromium
node site/testes/navegador.mjs pasta-das-capturas
```

O primeiro não tem dependências: confere textos, links, arquivos e a regra da Steam. O segundo abre as páginas em 360, 768 e 1440 px nos dois idiomas e confere rolagem lateral, teclado, foco, contraste (axe), movimento reduzido, ausência de JS e se o ponto do impacto continua visível.

## Direitos
| Item | Origem | Situação |
|---|---|---|
| Artes | `docs/arte`, estudos de conceito do projeto | Origem, uso de IA e divulgação dependem do André (ver #8) |
| Big Shoulders Display e Stencil | The Big Shoulders Project Authors | SIL OFL 1.1, licença em `fontes/` |
| Alegreya Sans | The Alegreya Sans Project Authors | SIL OFL 1.1, licença em `fontes/` |
