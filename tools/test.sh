#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for t in Testes/*.cpp; do
  g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all "$t" -o "$temp/run"
  "$temp/run"
done
# Cada protótipo isolado traz o próprio executor. Uma pasta nova com executar.sh entra sozinha.
for e in prototipos/*/executar.sh; do
  bash "$e" test
done
# As fichas do site e do jogo saem da mesma fonte. Sem Node, esta parte fica para o CI.
if command -v node >/dev/null; then
  node catalogo/gerar.mjs --conferir
  node catalogo/testes.mjs
  node site/testes/estatico.mjs
else
  echo "sem Node: catálogo e site não conferidos"
fi
