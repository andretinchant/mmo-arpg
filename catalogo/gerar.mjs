// Lê catalogo/fichas e escreve a página do site, os textos dela e o cabeçalho do jogo.
//   node catalogo/gerar.mjs              escreve
//   node catalogo/gerar.mjs --conferir   só confere se os arquivos gerados estão em dia
//   SAIDA=pasta node catalogo/gerar.mjs --publico    só as fichas "publica", numa pasta nova ou vazia fora do repositório
// Sem dependências. SAIDA troca a pasta de destino, e FICHAS a de origem, para os testes.
import { createHash } from "node:crypto";
import { existsSync, lstatSync, mkdirSync, readFileSync, readdirSync, realpathSync, writeFileSync } from "node:fs";
import { basename, dirname, join, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const aqui = dirname(fileURLToPath(import.meta.url));
const saida = resolve(process.env.SAIDA || join(aqui, ".."));
const pasta = resolve(process.env.FICHAS || join(aqui, "fichas"));
const conferir = process.argv.includes("--conferir"), publico = process.argv.includes("--publico");
if (publico) {
  // A versão do repositório é a de prévia. Gerar a pública por cima trocaria o que os testes conferem.
  const raiz = realpathSync(join(aqui, "..")), real = (p) => existsSync(p) ? realpathSync(p) : join(real(dirname(p)), basename(p));
  const destino = process.env.SAIDA && real(saida);
  if (!destino || destino === raiz || destino.startsWith(raiz + sep)) { console.error("--publico precisa de SAIDA com uma pasta fora do repositório"); process.exit(1); }
  // Numa pasta já usada, um atalho levaria a escrita para outro lugar, e arquivos antigos sairiam junto com os públicos.
  const ja = lstatSync(saida, { throwIfNoEntry: false });
  if (ja && (!ja.isDirectory() || readdirSync(saida).length)) { console.error("--publico precisa de uma pasta nova ou vazia em SAIDA, sem atalhos"); process.exit(1); }
}
const json = (f) => JSON.parse(readFileSync(f, "utf8"));

const rotulos = json(join(aqui, "rotulos.json"));
const IDIOMAS = ["pt", "en"], DIVULGACAO = ["interna", "previa", "publica"];
const CAMPOS = ["id", "tipo", "divulgacao", "nome", "texto", "numeros", "ver"];
const erros = [];
const fichas = readdirSync(pasta).filter((f) => f.endsWith(".json")).sort().map((arquivo) => {
  const f = json(join(pasta, arquivo)), erro = (m) => erros.push(`${arquivo}: ${m}`);
  if (arquivo !== f.id + ".json" || !/^[a-z0-9]+(-[a-z0-9]+)*$/.test(f.id)) erro("o id tem que ser o nome do arquivo, em minúsculas e com hífens");
  for (const c of CAMPOS) if (!(c in f)) erro(`falta "${c}"`);
  for (const c of Object.keys(f)) if (!CAMPOS.includes(c)) erro(`campo desconhecido "${c}"`);
  if (!rotulos.tipos[f.tipo]) erro(`tipo desconhecido "${f.tipo}"`);
  if (!DIVULGACAO.includes(f.divulgacao)) erro(`divulgacao tem que ser ${DIVULGACAO.join(", ")}`);
  for (const c of ["nome", "texto"]) for (const i of IDIOMAS) if (typeof f[c]?.[i] !== "string" || !f[c][i].trim()) erro(`falta ${c} em ${i}`);
  for (const [k, v] of Object.entries(f.numeros || {})) {
    if (!rotulos.numeros[k]) erro(`número sem rótulo "${k}"`);
    const par = [v].flat();
    if (!par.length || par.length > 2 || !par.every(Number.isFinite) || (par.length === 2 && par[0] >= par[1])) erro(`"${k}" tem que ser um número ou [menor, maior]`);
  }
  return f;
});
const porId = new Map(fichas.map((f) => [f.id, f]));
for (const f of fichas) for (const v of f.ver || []) {
  if (!porId.has(v) || v === f.id) erros.push(`${f.id}.json: "ver" aponta para "${v}", que não existe`);
  else if (f.divulgacao !== "interna" && porId.get(v).divulgacao === "interna") erros.push(`${f.id}.json: "ver" revela a ficha interna "${v}"`);
}
if (erros.length) { console.error(erros.join("\n")); process.exit(1); }

// A versão muda sozinha com o conteúdo. O site e o jogo mostram a mesma quando foram gerados juntos.
// Conta só o que vai para o site, para a existência de uma ficha interna não aparecer.
const ordem = Object.keys(rotulos.tipos);
const noSite = fichas.filter((f) => f.divulgacao === "publica" || (!publico && f.divulgacao === "previa"))
  .sort((a, b) => ordem.indexOf(a.tipo) - ordem.indexOf(b.tipo) || (a.id < b.id ? -1 : 1));
const versao = `${rotulos.versao}.${createHash("sha256").update(JSON.stringify([rotulos, noSite])).digest("hex").slice(0, 8)}`;

// ---- Site
const html = (s) => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
const numero = (v, idioma) => String(v).replace(".", idioma === "pt" ? "," : ".");
function valor(chave, v, idioma) {
  const u = rotulos.numeros[chave].unidade, [a, b] = [v].flat();
  return numero(a, idioma) + (b === undefined ? "" : (idioma === "pt" ? " a " : " to ") + numero(b, idioma)) + (u ? " " + u : "");
}
const textos = { pt: {}, en: {} };
const diz = (chave, por) => { for (const i of IDIOMAS) textos[i][chave] = typeof por === "function" ? por(i) : por[i]; return `data-t="${chave}">${html(textos.pt[chave])}`; };

const tipos = ordem.filter((t) => noSite.some((f) => f.tipo === t));
const filtros = tipos.map((t) => `        <button type="button" data-tipo="${t}" aria-pressed="false" ${diz("tipo." + t, rotulos.tipos[t])}</button>`).join("\n");
const visivel = new Set(noSite.map((f) => f.id));
const artigos = noSite.map((f) => {
  const n = Object.entries(f.numeros).map(([k, v]) =>
    `          <div><dt ${diz("num." + k, rotulos.numeros[k])}</dt><dd ${diz(`f.${f.id}.${k}`, (i) => valor(k, v, i))}</dd></div>`);
  const ver = f.ver.filter((v) => visivel.has(v)).map((v) => `<li><a href="#${v}" ${diz(`f.${v}.nome`, porId.get(v).nome)}</a></li>`);
  return `      <article class="ficha" id="${f.id}" data-tipo="${f.tipo}" tabindex="-1" aria-labelledby="n-${f.id}">
        <header>
          <p class="tipo" ${diz("tipo." + f.tipo, rotulos.tipos[f.tipo])}</p>
          <h2 id="n-${f.id}" ${diz(`f.${f.id}.nome`, f.nome)}</h2>
        </header>
        <div class="corpo">
          <p ${diz(`f.${f.id}.texto`, f.texto)}</p>${n.length ? `\n          <dl class="numeros">\n${n.join("\n")}\n          </dl>` : ""}${ver.length ? `
          <div class="ver"><h3 data-t="banco.ver">Veja também</h3><ul>${ver.join("")}</ul></div>` : ""}
        </div>
      </article>`;
}).join("\n");
const pagina = readFileSync(join(aqui, "modelo.html"), "utf8")
  .replace("{{filtros}}", () => filtros).replace("{{fichas}}", () => artigos).replaceAll("{{versao}}", versao).replaceAll("{{total}}", noSite.length);
const aviso = "Gerado por catalogo/gerar.mjs. Não edite: mude a ficha em catalogo/fichas e gere de novo.";
const js = `// ${aviso}
Object.assign(window.CAIS_TEXTOS["pt-BR"], ${JSON.stringify(textos.pt, null, 2)});
Object.assign(window.CAIS_TEXTOS["en"], ${JSON.stringify(textos.en, null, 2)});
`;

// ---- Jogo
const c = (s) => JSON.stringify(s); // as regras de escape usadas aqui valem para C++
const linhasFichas = noSite.map((f) => ` {${[f.id, f.tipo, f.nome.pt, f.nome.en, f.texto.pt, f.texto.en].map(c).join(",")}},`);
const linhasNumeros = noSite.flatMap((f) => Object.entries(f.numeros).map(([k, v]) => { const [a, b] = [v].flat(); return ` {${c(f.id)},${c(k)},${a},${b ?? a}},`; }));
// std::array aceita zero itens, o que acontece com --publico enquanto nada foi liberado.
const lista = (tipo, nome, linhas) => `inline constexpr std::array<${tipo},${linhas.length}> ${nome}${linhas.length ? `{{\n${linhas.join("\n")}\n}}` : "{}"};`;
const cabecalho = `#pragma once
// ${aviso}
// As mesmas fichas do banco de dados do site, com a mesma versão. Testes/catalogo.cpp mede cada número nas regras de Porto.h.
#include <array>
#include <string_view>

namespace Catalogo {
struct Ficha {std::string_view id,tipo,nomePt,nomeEn,textoPt,textoEn;};
struct Numero {std::string_view ficha,chave;double menor,maior;}; // menor e maior só diferem quando a ficha traz um intervalo
inline constexpr std::string_view Versao=${c(versao)};
${lista("Ficha", "Fichas", linhasFichas)}
${lista("Numero", "Numeros", linhasNumeros)}
constexpr const Ficha* ficha(std::string_view id){
 for(const auto& f:Fichas)if(f.id==id)return &f;
 return nullptr;
}
constexpr const Numero* numero(std::string_view id,std::string_view chave){
 for(const auto& n:Numeros)if(n.ficha==id&&n.chave==chave)return &n;
 return nullptr;
}
}
`;

const arquivos = [["site/banco/index.html", pagina], ["site/js/textos/fichas.js", js], ["Source/CaisAmbar/Catalogo.h", cabecalho]];
let velhos = 0;
for (const [nome, texto] of arquivos) {
  const destino = join(saida, nome);
  if (conferir) {
    // O Git pode trocar o fim de linha no Windows.
    if (!existsSync(destino) || readFileSync(destino, "utf8").replace(/\r\n/g, "\n") !== texto) { velhos++; console.error(`${nome} está desatualizado. Rode: node catalogo/gerar.mjs`); }
  } else { mkdirSync(dirname(destino), { recursive: true }); writeFileSync(destino, texto, { flag: publico ? "wx" : "w" }); }
}
if (!velhos) console.log(`Catálogo ${versao}: ${noSite.length} fichas ${conferir ? "em dia no site e no jogo" : "escritas"}`);
process.exit(velhos ? 1 : 0);
