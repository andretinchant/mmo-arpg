// Verificações sem dependências. Uso, na raiz do repositório: node site/testes/estatico.mjs
import { readFileSync, existsSync, readdirSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import vm from "node:vm";

const site = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const ler = (f) => readFileSync(join(site, f), "utf8");
let falhas = 0;
const confere = (nome, ok, detalhe = "") => { if (!ok) falhas++; console.log(`${ok ? "ok   " : "FALHA"} ${nome}${ok ? "" : "  " + detalhe}`); };

const caixa = vm.createContext({ window: {}, URL });
for (const f of ["js/textos/pt-BR.js", "js/textos/en.js", "js/textos/fichas.js", "js/config.js", "js/steam.js"]) vm.runInContext(ler(f), caixa);
const { CAIS_TEXTOS: textos, CAIS_CONFIG: config } = caixa.window;
const steam = vm.runInContext("enderecoSteam", caixa);
const pt = textos["pt-BR"], en = textos.en;

// Idiomas
const falta = Object.keys(pt).filter((k) => !(k in en)).concat(Object.keys(en).filter((k) => !(k in pt)));
confere("PT e EN têm as mesmas chaves", !falta.length, falta.join(", "));
const vazias = Object.entries({ ...pt }).concat(Object.entries(en)).filter(([, v]) => !v.trim()).map(([k]) => k);
confere("nenhum texto vazio", !vazias.length, vazias.join(", "));

const paginas = ["index.html", "press/index.html", "banco/index.html"];
const usadas = new Set(["steam", "banco.contagem.uma"]); // entram na página por JS
const soltar = (s) => s.replace(/&amp;/g, "&").replace(/&lt;/g, "<").replace(/&quot;/g, '"');
for (const p of paginas) {
  const html = ler(p);
  const erros = [];
  for (const m of html.matchAll(/<(\w+)([^>]*\bdata-t="([^"]+)"[^>]*)>([^<]*)/g)) {
    usadas.add(m[3]);
    if (soltar(m[4]) !== pt[m[3]]) erros.push(m[3]);
  }
  for (const [dado, attr] of [["alt", "alt"], ["aria", "aria-label"], ["content", "content"]])
    for (const m of html.matchAll(new RegExp(`<[^>]*\\bdata-t-${dado}="([^"]+)"[^>]*>`, "g"))) {
      usadas.add(m[1]);
      const valor = m[0].match(new RegExp(`\\s${attr}="([^"]*)"`))?.[1];
      if (soltar(valor ?? "") !== pt[m[1]]) erros.push(m[1]);
    }
  confere(`${p}: o HTML em português bate com js/textos/pt-BR.js`, !erros.length, erros.join(", "));

  // Endereços
  const base = dirname(join(site, p));
  const quebrados = [], externos = [];
  for (const m of html.matchAll(/\s(?:href|src|srcset)="([^"]*)"/g))
    for (const parte of m[0].includes("srcset") ? m[1].split(",") : [m[1]]) {
      const alvo = parte.trim().split(/\s+/)[0];
      if (/^(https?:)?\/\//.test(alvo) || alvo.startsWith("/")) externos.push(alvo);
      else if (alvo.startsWith("#")) { if (alvo === "#" || !html.includes(`id="${alvo.slice(1)}"`)) quebrados.push(alvo); }
      else if (!alvo || !existsSync(join(base, alvo.split(/[?#]/)[0]))) quebrados.push(alvo || "(vazio)");
    }
  confere(`${p}: todo link e arquivo existe`, !quebrados.length, quebrados.join(", "));
  confere(`${p}: só caminhos relativos, nada de terceiros`, !externos.length, externos.join(", "));
  confere(`${p}: fora de buscadores enquanto é prévia`, /name="robots" content="noindex, nofollow"/.test(html));
  const semAlt = [...html.matchAll(/<img\b[^>]*>/g)].filter((m) => !/\salt="/.test(m[0]));
  confere(`${p}: toda imagem tem alt`, !semAlt.length);
}
const sobras = Object.keys(pt).filter((k) => !usadas.has(k));
confere("nenhum texto sobrando", !sobras.length, sobras.join(", "));
const css = ler("estilo.css");
confere("o site não cita fichas que não existem na página", [...ler("banco/index.html").matchAll(/href="#([a-z0-9-]+)"/g)].every((m) => ler("banco/index.html").includes(`class="ficha" id="${m[1]}"`) || m[1] === "conteudo"));
const fontes = [...css.matchAll(/url\(([^)]+)\)/g)].map((m) => m[1]).filter((f) => !existsSync(join(site, f)));
confere("fontes locais existem", !fontes.length, fontes.join(", "));

// Steam
confere("config.js está vazio ou traz uma página de app válida", config.steam === "" || steam(config.steam) !== null, config.steam);
for (const ruim of ["", "#", "https://store.steampowered.com/", "https://store.steampowered.com/app/", "https://store.steampowered.com/app/0",
  "http://store.steampowered.com/app/10", "https://store.steampowered.com.exemplo.org/app/10", "https://exemplo.org/app/10",
  "https://a:b@store.steampowered.com/app/10", "javascript:alert(1)", undefined])
  confere(`Steam recusa ${JSON.stringify(ruim)}`, steam(ruim) === null);
confere("Steam aceita página de app e marca a origem", steam("https://store.steampowered.com/app/10/Nome/?l=x") ===
  "https://store.steampowered.com/app/10/Nome/?utm_source=website&utm_medium=referral&utm_campaign=demo");
const tudo = [...paginas, "js/textos/pt-BR.js", "js/textos/en.js", "js/textos/fichas.js", "js/site.js", "banco/banco.js"].map(ler).join("\n");
confere("nenhum AppID escrito nas páginas", !/store\.steampowered\.com|appid/i.test(tudo));

// Peso
const peso = readdirSync(join(site, "imagens")).filter((f) => f.startsWith("combate-1672") || f.startsWith("combate-1100"));
confere("imagem da abertura em duas larguras", peso.length === 2);

console.log(falhas ? `\n${falhas} falha(s)` : "\nTudo certo");
process.exit(falhas ? 1 : 0);
