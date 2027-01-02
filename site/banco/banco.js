// Busca e filtro do banco de dados. Sem JS, a página mostra todas as fichas.
(() => {
  const campo = document.getElementById("busca");
  const fichas = [...document.querySelectorAll(".ficha")];
  const filtros = [...document.querySelectorAll(".filtros button")];
  const vazio = document.querySelector(".vazio");
  const textos = window.CAIS_TEXTOS;
  const plano = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();

  // Procura nos dois idiomas, para achar a ficha pelo nome que a pessoa conhece.
  const indice = new Map(fichas.map((f) => {
    const chaves = [...f.querySelectorAll(".tipo, h2, .corpo > p, dt")].map((e) => e.dataset.t);
    return [f, plano(Object.values(textos).flatMap((t) => chaves.map((c) => t[c])).join(" "))];
  }));
  let tipo = "";

  function mostrar({ endereco = true } = {}) {
    const termos = plano(campo.value).split(/\s+/).filter(Boolean);
    let n = 0;
    for (const f of fichas) {
      const ok = (!tipo || f.dataset.tipo === tipo) && termos.every((t) => indice.get(f).includes(t));
      f.hidden = !ok;
      n += ok;
    }
    for (const b of filtros) b.setAttribute("aria-pressed", String(b.dataset.tipo === tipo));
    document.querySelector("[data-contagem]").textContent = n;
    const t = textos[document.documentElement.lang], rotulo = document.querySelector('[data-t^="banco.contagem"]');
    rotulo.dataset.t = n === 1 ? "banco.contagem.uma" : "banco.contagem";
    rotulo.textContent = t[rotulo.dataset.t];
    vazio.hidden = n > 0;
    if (!endereco) return;
    const url = new URL(location.href);
    for (const [k, v] of [["q", campo.value.trim()], ["tipo", tipo]]) v ? url.searchParams.set(k, v) : url.searchParams.delete(k);
    if (url.hash && document.getElementById(url.hash.slice(1))?.hidden) url.hash = "";
    try { history.replaceState(null, "", url); } catch { /* file:// */ }
  }
  function limpar() { campo.value = ""; tipo = ""; mostrar(); }

  // Um endereço com #ficha sempre mostra a ficha, mesmo com um filtro que a esconderia.
  function irParaFicha() {
    const alvo = document.getElementById(decodeURIComponent(location.hash.slice(1)));
    if (!alvo?.classList.contains("ficha")) return;
    if (alvo.hidden) limpar();
    alvo.scrollIntoView();
    alvo.focus({ preventScroll: true });
  }

  const pedido = new URLSearchParams(location.search);
  campo.value = pedido.get("q") || "";
  if (filtros.some((b) => b.dataset.tipo === pedido.get("tipo"))) tipo = pedido.get("tipo");

  campo.form.addEventListener("submit", (e) => e.preventDefault());
  campo.addEventListener("input", () => mostrar());
  for (const b of filtros) b.addEventListener("click", () => { tipo = b.dataset.tipo; mostrar(); });
  document.querySelector("[data-limpar]").addEventListener("click", () => { limpar(); campo.focus(); });
  addEventListener("hashchange", irParaFicha);
  // Clicar de novo no mesmo endereço não gera hashchange.
  for (const a of document.querySelectorAll('.ver a')) a.addEventListener("click", () => { if (a.hash === location.hash) irParaFicha(); });
  mostrar({ endereco: false });
  irParaFicha();
})();
