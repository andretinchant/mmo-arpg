// O que o gerador aceita e o que ele deixa sair. Uso, na raiz do repositório: node catalogo/testes.mjs
import { spawnSync } from "node:child_process";
import { cpSync, existsSync, lstatSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const aqui = dirname(fileURLToPath(import.meta.url));
const temp = mkdtempSync(join(tmpdir(), "catalogo-"));
let falhas = 0, feitos = 0;
const confere = (nome, ok, detalhe = "") => { feitos++; if (!ok) { falhas++; console.log(`FALHA ${nome}  ${detalhe}`); } };

let n = 0;
// Gera em uma pasta à parte, com uma mudança nas fichas.
function gera(muda = () => {}, args = []) {
  const fichas = join(temp, `f${n}`), saida = join(temp, `s${n++}`);
  cpSync(join(aqui, "fichas"), fichas, { recursive: true });
  muda({
    edita: (id, f) => { const p = join(fichas, id + ".json"), o = JSON.parse(readFileSync(p, "utf8")); f(o); writeFileSync(p, JSON.stringify(o)); },
    cria: (o) => writeFileSync(join(fichas, o.id + ".json"), JSON.stringify(o)),
  });
  const r = spawnSync(process.execPath, [join(aqui, "gerar.mjs"), ...args], { env: { ...process.env, FICHAS: fichas, SAIDA: saida }, encoding: "utf8" });
  const le = (f) => { try { return readFileSync(join(saida, f), "utf8"); } catch { return ""; } };
  const site = le("site/banco/index.html") + le("site/js/textos/fichas.js"), jogo = le("Source/CaisAmbar/Catalogo.h");
  return { ok: r.status === 0, erro: r.stderr, site, jogo, versao: jogo.match(/Versao="([^"]+)"/)?.[1] };
}
const nova = (x) => ({ id: "ficha-de-teste", tipo: "item", divulgacao: "previa", nome: { pt: "Nome em teste", en: "Test name" }, texto: { pt: "Texto secreto", en: "Secret text" }, numeros: {}, ver: [], ...x });

const base = gera();
confere("gera as fichas do repositório", base.ok, base.erro);
confere("site e jogo mostram a mesma versão", base.versao && base.site.includes(`data-versao>${base.versao}<`));
confere("o mesmo conteúdo dá a mesma versão", gera().versao === base.versao);

const mudou = gera(({ edita }) => edita("martelo", (f) => { f.numeros.dano = 31; f.nome.pt = "Marreta"; }));
confere("uma mudança na ficha chega aos dois lados", mudou.site.includes(">31<") && mudou.site.includes("Marreta") && /"martelo","dano",31,31/.test(mudou.jogo) && mudou.jogo.includes("Marreta"));
confere("e muda a versão", mudou.versao !== base.versao);

const interna = gera(({ cria }) => cria(nova({ divulgacao: "interna" })));
confere("ficha interna não sai em nenhum arquivo", interna.ok && !/ficha-de-teste|Nome em teste|Texto secreto/.test(interna.site + interna.jogo));
confere("nem muda a versão, que revelaria que ela existe", interna.versao === base.versao);
const vazou = gera(({ cria, edita }) => { cria(nova({ divulgacao: "interna" })); edita("martelo", (f) => f.ver.push("ficha-de-teste")); });
confere("ficha visível não pode apontar para uma interna", !vazou.ok && /revela a ficha interna/.test(vazou.erro), vazou.erro);
const publico = gera(({ edita }) => edita("martelo", (f) => { f.divulgacao = "publica"; }), ["--publico"]);
confere("--publico leva só as fichas liberadas", publico.ok && (publico.site.match(/<article /g) || []).length === 1 && !publico.site.includes('href="#engenheira"'), publico.erro);

const nada = gera(undefined, ["--publico"]);
confere("--publico sem nada liberado gera um site sem fichas", nada.ok && !nada.site.includes("<article ") && nada.site.includes("data-contagem>0<"), nada.erro);
for (const [onde, destino] of [["sem SAIDA", undefined], ["com SAIDA na raiz", join(aqui, "..")], ["com SAIDA dentro do repositório", join(aqui, "..", "site", "nova")]]) {
  const env = { ...process.env, SAIDA: destino }; if (!destino) delete env.SAIDA;
  const antes = readFileSync(join(aqui, "../Source/CaisAmbar/Catalogo.h"), "utf8");
  const r = spawnSync(process.execPath, [join(aqui, "gerar.mjs"), "--publico"], { env, encoding: "utf8" });
  confere(`--publico recusa escrever no repositório, ${onde}`, r.status === 1 && /fora do repositório/.test(r.stderr) && readFileSync(join(aqui, "../Source/CaisAmbar/Catalogo.h"), "utf8") === antes && !existsSync(join(aqui, "../site/nova")), r.stderr);
}

// Estes casos rodam numa cópia do repositório: se a proteção falhar, quem se estraga é a cópia.
const copia = join(temp, "copia"), ARQUIVOS = ["Source/CaisAmbar/Catalogo.h", "site/banco/index.html", "site/js/textos/fichas.js"];
cpSync(aqui, join(copia, "catalogo"), { recursive: true });
for (const f of ARQUIVOS) cpSync(join(aqui, "..", f), join(copia, f));
const atalho = (alvo, onde) => { mkdirSync(dirname(onde), { recursive: true }); symlinkSync(alvo, onde, existsSync(alvo) && lstatSync(alvo).isFile() ? "file" : "junction"); };
const arvore = (p) => lstatSync(p, { throwIfNoEntry: false })?.isFile() ? readFileSync(p, "utf8") : existsSync(p) ? readdirSync(p, { recursive: true }).sort().join("\n") : "";
const casos = {
  "pasta de dentro é atalho para o repositório": (d) => atalho(join(copia, "Source"), join(d, "Source")),
  "arquivo de dentro é atalho para o do repositório": (d) => atalho(join(copia, ARQUIVOS[0]), join(d, ARQUIVOS[0])),
  "SAIDA é atalho para uma pasta vazia": (d) => { mkdirSync(d + "-alvo"); atalho(d + "-alvo", d); },
  "SAIDA é atalho para uma pasta que não existe": (d) => atalho(join(copia, "nova"), d),
  "SAIDA fica dentro de um atalho quebrado": (d) => { atalho(join(copia, "nova"), d); return join(d, "dentro"); },
  "pasta com arquivos de uma prévia anterior": (d) => { mkdirSync(join(d, "site"), { recursive: true }); writeFileSync(join(d, "site/captura.png"), "previa"); },
  "SAIDA é um arquivo": (d) => writeFileSync(d, "x"),
};
const original = ARQUIVOS.map((f) => readFileSync(join(copia, f), "utf8")), copiaAntes = arvore(copia);
let i = 0;
for (const [caso, prepara] of Object.entries(casos)) {
  const d = join(temp, `p${i++}`);
  let saida;
  try { saida = prepara(d) || d; } catch (e) { if (e.code !== "EPERM") throw e; console.log(`sem permissão para criar atalhos: "${caso}" não testado`); continue; }
  const antes = arvore(d), r = spawnSync(process.execPath, [join(copia, "catalogo/gerar.mjs"), "--publico"], { env: { ...process.env, SAIDA: saida }, encoding: "utf8" });
  confere(`--publico recusa: ${caso}`, r.status !== 0 && arvore(d) === antes, r.stderr);
  confere(`e o repositório fica igual: ${caso}`, arvore(copia) === copiaAntes && ARQUIVOS.every((f, j) => readFileSync(join(copia, f), "utf8") === original[j]));
}
mkdirSync(join(temp, "vazia"));
const limpo = spawnSync(process.execPath, [join(copia, "catalogo/gerar.mjs"), "--publico"], { env: { ...process.env, SAIDA: join(temp, "vazia") }, encoding: "utf8" });
confere("--publico aceita uma pasta vazia e escreve só os três arquivos", limpo.status === 0 && readdirSync(join(temp, "vazia"), { recursive: true, withFileTypes: true }).filter((e) => e.isFile()).length === 3, limpo.stderr);

// O cabeçalho tem que valer em C++20 estrito com nenhuma, uma ou todas as fichas.
const gpp = spawnSync("g++", ["--version"]).status === 0;
if (!gpp) console.log("sem g++: cabeçalho gerado não compilado");
else for (const [r, fichas, numeros] of [[nada, 0, 0], [publico, 1, 4], [base, 15, 40]]) {
  const pasta = mkdtempSync(join(temp, "cpp-"));
  writeFileSync(join(pasta, "Catalogo.h"), r.jogo);
  writeFileSync(join(pasta, "t.cpp"), `#include "Catalogo.h"
static_assert(Catalogo::Fichas.size()==${fichas}&&Catalogo::Numeros.size()==${numeros});
static_assert((Catalogo::ficha("martelo")!=nullptr)==${fichas > 0}&&(Catalogo::numero("martelo","dano")!=nullptr)==${fichas > 0});
static_assert(!Catalogo::ficha("nada")&&!Catalogo::numero("martelo","nada"));
int main(){}
`);
  const c = spawnSync("g++", ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-pedantic-errors", "-fsyntax-only", "t.cpp"], { cwd: pasta, encoding: "utf8" });
  confere(`cabeçalho com ${fichas} fichas e ${numeros} números compila em C++20 estrito`, c.status === 0, c.stderr);
}

const html = gera(({ cria }) => cria(nova({ nome: { pt: '<img src=x onerror="a">', en: "a \"b\" \\ c" } })));
confere("texto com sinais de HTML não vira marcação", html.ok && !html.site.split("window.CAIS_TEXTOS")[0].includes("<img src=x"));

for (const [nome, ficha, esperado] of [
  ["sem inglês", { nome: { pt: "a" } }, /falta nome em en/],
  ["tipo desconhecido", { tipo: "montaria" }, /tipo desconhecido/],
  ["número sem rótulo", { numeros: { sorte: 1 } }, /sem rótulo/],
  ["número em texto", { numeros: { dano: "12" } }, /tem que ser um número/],
  ["intervalo invertido", { numeros: { vida: [9, 2] } }, /tem que ser um número/],
  ["link quebrado", { ver: ["nada"] }, /não existe/],
  ["divulgação desconhecida", { divulgacao: "talvez" }, /divulgacao tem que ser/],
  ["campo a mais", { raridade: 3 }, /campo desconhecido/],
]) { const r = gera(({ cria }) => cria(nova(ficha))); confere(`recusa ficha: ${nome}`, !r.ok && esperado.test(r.erro), r.erro); }

rmSync(temp, { recursive: true, force: true });
console.log(falhas ? `Catálogo: ${falhas} falha(s)` : `Catálogo: ${feitos} verificações do gerador`);
process.exit(falhas ? 1 : 0);
