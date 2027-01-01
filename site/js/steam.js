// Devolve o endereço da loja com a origem marcada, ou null se não for uma página de app da Steam.
function enderecoSteam(valor) {
  let url;
  try { url = new URL(String(valor || "").trim()); } catch { return null; }
  if (url.protocol !== "https:" || url.host !== "store.steampowered.com") return null;
  if (url.username || url.password) return null;
  if (!/^\/app\/[1-9]\d*(\/[\w%-]*)?\/?$/.test(url.pathname)) return null;
  const limpo = new URL(url.origin + url.pathname);
  limpo.searchParams.set("utm_source", "website");
  limpo.searchParams.set("utm_medium", "referral");
  limpo.searchParams.set("utm_campaign", "demo");
  return limpo.href;
}
