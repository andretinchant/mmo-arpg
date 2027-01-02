#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for t in Testes/*.cpp; do
  g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all "$t" -o "$temp/run"
  "$temp/run"
done
# As fichas do site e do jogo saem da mesma fonte. Sem Node, esta parte fica para o CI.
if command -v node >/dev/null; then
  node catalogo/gerar.mjs --conferir
  node catalogo/testes.mjs
else
  echo "sem Node: catálogo não conferido"
fi
