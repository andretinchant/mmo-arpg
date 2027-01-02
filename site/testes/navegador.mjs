// Verificações em navegador. Não entra na página e não instala nada.
// Requer Playwright com Chromium e, se houver, axe-core. Uso, na raiz do repositório:
//   npm i --no-save playwright axe-core && npx playwright install chromium
//   node site/testes/navegador.mjs [pasta-das-capturas]
// CHROMIUM=/caminho usa um Chromium já instalado. MODULOS=/pasta/ procura os pacotes em outro lugar.
import { createRequire } from "node:module";
import { createServer } from "node:http";
import { readFileSync, mkdirSync } from "node:fs";
import { dirname, extname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const site = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const pedir = createRequire(process.env.MODULOS || import.meta.url);
const { chromium } = pedir("playwright");
let axe = null; try { axe = readFileSync(pedir.resolve("axe-core/axe.min.js"), "utf8"); } catch { console.log("sem axe-core: auditoria automática pulada"); }
const capturas = process.argv[2] && resolve(process.argv[2]);
if (capturas) mkdirSync(capturas, { recursive: true });

const tipos = { ".html": "text/html; charset=utf-8", ".css": "text/css", ".js": "text/javascript; charset=utf-8", ".webp": "image/webp", ".svg": "image/svg+xml", ".woff2": "font/woff2" };
let configTeste = null;
const servidor = createServer((req, res) => {
  const caminho = decodeURIComponent(new URL(req.url, "http://x").pathname).replace(/\/$/, "/index.html");
  const arquivo = resolve(site, "." + caminho);
  if (!arquivo.startsWith(site)) return res.writeHead(403).end();
  try {
    const corpo = configTeste && caminho === "/js/config.js" ? configTeste : readFileSync(arquivo);
    res.writeHead(200, { "content-type": tipos[extname(arquivo)] || "application/octet-stream" }).end(corpo);
  } catch { res.writeHead(404).end(); }
});
await new Promise((ok) => servidor.listen(0, "127.0.0.1", ok));
const base = `http://127.0.0.1:${servidor.address().port}/`;

let falhas = 0;
const confere = (nome, ok, detalhe = "") => { if (!ok) falhas++; console.log(`${ok ? "ok   " : "FALHA"} ${nome}${ok ? "" : "  " + detalhe}`); };
const nav = await chromium.launch({ executablePath: process.env.CHROMIUM || undefined, args: ["--no-sandbox"] });

async function abrir(rota, { largura = 1440, altura = 900, locale = "pt-BR", movimento = "reduce", js = true } = {}) {
  const ctx = await nav.newContext({ viewport: { width: largura, height: altura }, locale, reducedMotion: movimento, javaScriptEnabled: js });
  const p = await ctx.newPage();
  p.problemas = [];
  p.on("pageerror", (e) => p.problemas.push(String(e)));
  p.on("console", (m) => m.type() === "error" && p.problemas.push(m.text()));
  p.on("request", (r) => r.url().startsWith(base) || r.url().startsWith("data:") || p.problemas.push("externo " + r.url()));
  p.on("response", (r) => r.status() >= 400 && p.problemas.push(r.status() + " " + r.url()));
  await p.goto(base + rota);
  if (js) await p.evaluate(async () => { for (const i of document.images) { i.loading = "eager"; await i.decode(); } await document.fonts.ready; });
  return p;
}

for (const [nome, rota] of [["inicio", "index.html"], ["imprensa", "press/index.html"], ["banco", "banco/index.html"]])
  for (const largura of [360, 768, 1440])
    for (const [locale, codigo] of [["pt-BR", "pt"], ["en-US", "en"]]) {
      const p = await abrir(rota, { largura, altura: largura < 500 ? 740 : 900, locale });
      const r = `${nome} ${largura} ${codigo}`;
      confere(`${r}: sem erro nem pedido externo`, !p.problemas.length, p.problemas.join(" | "));
      const sobra = await p.evaluate(() => document.documentElement.scrollWidth - innerWidth);
      confere(`${r}: sem rolagem lateral`, sobra <= 0, `${sobra}px`);
      confere(`${r}: idioma do navegador`, (await p.evaluate(() => document.documentElement.lang)).startsWith(codigo));
      const pequenos = await p.$$eval("a:not(.pular), button", (es) => es.filter((e) => e.checkVisibility() && e.getBoundingClientRect().height < 24).map((e) => e.textContent));
      confere(`${r}: alvos de toque com 24 px ou mais`, !pequenos.length, pequenos.join(", "));
      if (axe) {
        await p.evaluate(axe);
        const v = await p.evaluate(async () => (await axe.run(document, { runOnly: ["wcag2a", "wcag2aa", "wcag21a", "wcag21aa", "wcag22aa", "best-practice"] })).violations.map((x) => `${x.id}: ${x.nodes.map((n) => n.target).join(" ")}`));
        confere(`${r}: axe sem violações`, !v.length, v.join(" | "));
      }
      if (capturas) await p.screenshot({ path: join(capturas, `${nome}-${largura}-${codigo}.png`), fullPage: true });
      await p.context().close();
    }

{ // O ponto do impacto fica visível no recorte e fora do texto
  for (const [largura, altura] of [[360, 740], [768, 1024], [1024, 768], [1440, 900], [1920, 1080]]) {
    const p = await abrir("index.html", { largura, altura });
    const r = await p.evaluate(() => {
      const img = document.querySelector(".cena img"), c = img.getBoundingClientRect(), retrato = img.currentSrc.includes("retrato");
      const [nw, nh, x, y] = retrato ? [740, 740, 370, 370] : [1672, 941, 840, 440];
      const k = Math.max(c.width / nw, c.height / nh), pos = getComputedStyle(img).objectPosition.split(" ").map((v) => parseFloat(v) / 100);
      const px = c.left + (c.width - nw * k) * pos[0] + x * k, py = c.top + (c.height - nh * k) * pos[1] + y * k;
      const em = [...document.querySelectorAll(".lugar, h1, .convite, .topo")].filter((e) => { const b = e.getBoundingClientRect(); return px > b.left - 60 && px < b.right + 60 && py > b.top - 40 && py < b.bottom + 40; });
      return { px, py, c: [c.left, c.top, c.right, c.bottom], em: em.map((e) => e.className || e.tagName) };
    });
    confere(`impacto visível em ${largura}x${altura}`, r.px > r.c[0] + 40 && r.px < r.c[2] - 40 && r.py > r.c[1] + 40 && r.py < r.c[3] - 40 && r.py < altura && !r.em.length, JSON.stringify(r));
    await p.context().close();
  }
}
{ // Teclado e idioma
  const p = await abrir("index.html");
  const foco = () => p.evaluate(() => document.activeElement.textContent.trim());
  await p.keyboard.press("Tab"); confere("Tab 1: pular para o conteúdo", (await foco()).startsWith("Pular"));
  confere("o atalho aparece ao receber foco", await p.evaluate(() => document.activeElement.getBoundingClientRect().top >= 0));
  await p.keyboard.press("Enter"); confere("o atalho leva ao conteúdo", await p.evaluate(() => document.activeElement.id === "conteudo"));
  await p.keyboard.press("Tab"); confere("depois do atalho vem o botão do cais", (await foco()) === "Explorar o cais");
  confere("o foco é visível", await p.evaluate(() => getComputedStyle(document.activeElement).outlineStyle === "solid"));
  await p.keyboard.press("Enter");
  await p.waitForFunction(() => Math.abs(document.querySelector("#alturas").getBoundingClientRect().top) < 4);
  confere("o botão leva às três alturas", new URL(p.url()).hash === "#alturas");
  await p.focus('[data-idioma="en"]'); await p.keyboard.press("Space");
  confere("troca para inglês pelo teclado", (await p.textContent("h1")) === "Two cities occupy the same street." && (await p.evaluate(() => document.documentElement.lang)) === "en" && (await p.title()) === "Incursion 01 • Amber Docks");
  const resto = await p.evaluate(() => [...document.querySelectorAll("[data-t]")].filter((e) => /[ãõçêô]/i.test(e.textContent)).map((e) => e.dataset.t));
  confere("não sobra português na versão em inglês", !resto.length, resto.join(", "));
  await p.click('a[href="press/index.html"]'); await p.waitForURL(/press/);
  confere("o idioma segue para a página de imprensa", (await p.textContent("h1")) === "Press material");
  await p.goto(base + "index.html?lang=pt"); confere("?lang=pt vence a escolha guardada", (await p.evaluate(() => document.documentElement.lang)) === "pt-BR");
  await p.click('[data-idioma="en"]'); await p.reload();
  confere("depois de trocar, a recarga mantém a escolha", (await p.evaluate(() => document.documentElement.lang)) === "en" && !p.url().includes("lang="));
  await p.context().close();
}
{ // Primeira visita por um endereço com idioma, em navegador no outro idioma
  for (const [pedido, locale, lang, imprensa, inicio] of [["en", "pt-BR", "en", "Press material", "Two cities occupy the same street."], ["pt", "en-US", "pt-BR", "Material de imprensa", "Duas cidades ocupam a mesma rua."]]) {
    const p = await abrir(`index.html?lang=${pedido}`, { locale });
    await p.click('a[href="press/index.html"]'); await p.waitForURL(/press/);
    confere(`?lang=${pedido} segue para a imprensa na primeira visita`, (await p.textContent("h1")) === imprensa && (await p.evaluate(() => document.documentElement.lang)) === lang);
    await p.click('a.marca'); await p.waitForURL(/\/index\.html$/);
    confere(`?lang=${pedido} continua na volta ao início`, (await p.textContent("h1")) === inicio);
    await p.context().close();
  }
}
{ // Banco de dados
  const p = await abrir("banco/index.html");
  const visiveis = () => p.$$eval(".ficha:not([hidden])", (es) => es.map((e) => e.id));
  const contagem = async () => (await p.textContent(".contagem")).trim();
  const total = (await visiveis()).length;
  confere("banco: começa com todas as fichas", total > 10 && (await contagem()) === `${total} fichas`, await contagem());
  await p.fill("#busca", "GUARDIAO");
  confere("banco: busca sem acento nem maiúscula", (await visiveis()).includes("guardiao-da-eclusa") && !(await visiveis()).includes("esquiva"), (await visiveis()).join(" "));
  await p.fill("#busca", "drone net");
  confere("banco: acha pelo nome em inglês na versão em português, e conta no singular ou plural", (await visiveis()).includes("rede-do-drone") && (await contagem()).startsWith(String((await visiveis()).length)));
  await p.fill("#busca", "engenheira luta perto");
  confere("banco: uma ficha só fica no singular", (await contagem()) === "1 ficha", await contagem());
  await p.fill("#busca", "zzz");
  confere("banco: busca sem resultado oferece limpar", await p.isVisible(".vazio") && (await contagem()) === "0 fichas");
  await p.click("[data-limpar]");
  confere("banco: limpar devolve tudo e o foco ao campo", (await visiveis()).length === total && await p.evaluate(() => document.activeElement.id === "busca"));
  await p.focus('[data-tipo="criatura"]'); await p.keyboard.press("Enter");
  confere("banco: filtro por tipo pelo teclado", (await p.$$eval(".ficha:not([hidden])", (es) => es.every((e) => e.dataset.tipo === "criatura"))) && p.url().includes("tipo=criatura"));
  await p.click('#guerreiro-polvo .ver a[href="#martelo"]');
  await p.waitForFunction(() => document.activeElement.id === "martelo");
  confere("banco: link para ficha escondida pelo filtro mostra a ficha", (await visiveis()).includes("martelo") && Math.abs(await p.$eval("#martelo", (e) => e.getBoundingClientRect().top)) < 60);
  await p.click('[data-idioma="en"]');
  confere("banco: troca de idioma nas fichas e nos números", (await p.textContent("#martelo h2")) === "Hammer" && (await p.textContent('#engenheira [data-t="f.engenheira.velocidade"]')) === "5.7 m/s" && (await contagem()).endsWith("entries"));
  const resto = await p.evaluate(() => [...document.querySelectorAll("[data-t]")].filter((e) => /[ãõçêô]/i.test(e.textContent)).map((e) => e.dataset.t));
  confere("banco: não sobra português na versão em inglês", !resto.length, resto.join(", "));
  await p.goto(base + "banco/index.html?q=rede&tipo=habilidade&lang=pt");
  confere("banco: endereço com busca e tipo abre igual", (await p.inputValue("#busca")) === "rede" && (await p.getAttribute('[data-tipo="habilidade"]', "aria-pressed")) === "true" && (await visiveis()).includes("rede-do-drone"));
  await p.goto(base + "banco/index.html?tipo=lugar#indutor"); await p.waitForFunction(() => document.activeElement.id === "indutor");
  confere("banco: endereço de uma ficha vence o filtro", (await visiveis()).includes("indutor"));
  await p.context().close();
  const s = await abrir("banco/index.html", { js: false });
  confere("banco sem JS: todas as fichas legíveis, sem busca morta", (await s.$$(".ficha")).length === total && !(await s.isVisible("#busca")) && !(await s.isVisible(".contagem")) && !(await s.isVisible(".vazio")));
  await s.context().close();
}
{ // Steam
  let p = await abrir("index.html");
  confere("sem endereço, o botão da Steam não existe", !(await p.$('a[href*="steam"]')) && !(await p.content()).includes("lista de desejos</a>"));
  await p.context().close();
  configTeste = 'window.CAIS_CONFIG={steam:"https://store.steampowered.com/app/10/"}';
  p = await abrir("index.html", { largura: 360, altura: 740 });
  confere("com endereço de teste, o botão aparece com a origem", (await p.getAttribute('a[href*="steam"]', "href"))?.endsWith("?utm_source=website&utm_medium=referral&utm_campaign=demo") && (await p.textContent('a[href*="steam"]')) === "Adicionar à lista de desejos");
  await p.context().close();
  configTeste = 'window.CAIS_CONFIG={steam:"https://exemplo.org/app/10/"}';
  p = await abrir("index.html"); confere("endereço fora da Steam é ignorado", !(await p.$(".vazado"))); await p.context().close();
  configTeste = null;
}
{ // Movimento e ausência de JS
  let p = await abrir("index.html"); confere("movimento reduzido: nada é animado", !(await p.$(".tracar"))); await p.context().close();
  p = await abrir("index.html", { movimento: "no-preference" });
  await p.evaluate(() => document.querySelector(".quadros").scrollIntoView({ block: "center", behavior: "instant" }));
  await p.waitForFunction(() => document.querySelectorAll(".quadro.visto").length === 3); await p.waitForTimeout(900);
  confere("com movimento: as marcações terminam visíveis", await p.evaluate(() => getComputedStyle(document.querySelector(".abertura-guarda")).opacity === "1" && parseFloat(getComputedStyle(document.querySelector("path.perigo")).strokeDashoffset) === 0));
  await p.context().close();
  p = await abrir("index.html", { js: false });
  confere("sem JS: texto em português e nenhum controle morto", (await p.textContent("h1")).startsWith("Duas cidades") && !(await p.isVisible(".idiomas"))); await p.context().close();
}
await nav.close(); servidor.close();
console.log(falhas ? `\n${falhas} falha(s)` : "\nTudo certo");
process.exit(falhas ? 1 : 0);
