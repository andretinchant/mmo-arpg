(() => {
  const textos = window.CAIS_TEXTOS;
  const CHAVE = "cais-idioma";
  const raiz = document.documentElement;

  const guardado = () => { try { return localStorage.getItem(CHAVE); } catch { return null; } };
  const guardar = (v) => { try { localStorage.setItem(CHAVE, v); } catch { /* navegação privada */ } };

  // Ordem: endereço (?lang=en), escolha anterior, idioma do navegador.
  // O idioma pedido no endereço fica guardado para valer também nas outras páginas.
  function inicial() {
    const pedido = new URLSearchParams(location.search).get("lang");
    if (pedido) {
      const achado = Object.keys(textos).find((c) => c.slice(0, 2) === pedido.slice(0, 2).toLowerCase());
      if (achado) { guardar(achado); return achado; }
    }
    if (textos[guardado()]) return guardado();
    return (navigator.language || "pt").toLowerCase().startsWith("pt") ? "pt-BR" : "en";
  }

  // Botão da loja: só é criado quando config.js traz um endereço válido.
  const loja = typeof enderecoSteam === "function" ? enderecoSteam(window.CAIS_CONFIG?.steam) : null;
  if (loja) {
    for (const vaga of document.querySelectorAll("[data-steam]")) {
      const a = document.createElement("a");
      a.className = "botao vazado";
      a.href = loja;
      a.dataset.t = "steam";
      vaga.replaceWith(a);
    }
  }

  function aplicar(codigo) {
    const t = textos[codigo];
    raiz.lang = codigo;
    for (const e of document.querySelectorAll("[data-t]")) e.textContent = t[e.dataset.t];
    for (const e of document.querySelectorAll("[data-t-alt]")) e.alt = t[e.dataset.tAlt];
    for (const e of document.querySelectorAll("[data-t-aria]")) e.setAttribute("aria-label", t[e.dataset.tAria]);
    for (const e of document.querySelectorAll("[data-t-content]")) e.content = t[e.dataset.tContent];
    for (const b of document.querySelectorAll("[data-idioma]")) b.setAttribute("aria-pressed", String(b.dataset.idioma === codigo));
  }

  for (const b of document.querySelectorAll("[data-idioma]")) {
    b.addEventListener("click", () => {
      guardar(b.dataset.idioma);
      // Um ?lang= antigo no endereço não pode vencer a escolha em uma recarga.
      const url = new URL(location.href);
      if (url.searchParams.has("lang")) {
        url.searchParams.delete("lang");
        try { history.replaceState(null, "", url); } catch { /* file:// */ }
      }
      aplicar(b.dataset.idioma);
    });
  }
  aplicar(inicial());

  // As marcações dos três quadros e a rota são traçadas quando aparecem. Sem movimento, já nascem prontas.
  const calma = matchMedia("(prefers-reduced-motion: reduce)").matches;
  const alvos = document.querySelectorAll(".quadro, .corte");
  if (!calma && "IntersectionObserver" in window && alvos.length) {
    const olho = new IntersectionObserver((vistos) => {
      for (const v of vistos) if (v.isIntersecting) { v.target.classList.add("visto"); olho.unobserve(v.target); }
    }, { threshold: 0.35 });
    for (const a of alvos) { a.classList.add("tracar"); olho.observe(a); }
  }
})();
