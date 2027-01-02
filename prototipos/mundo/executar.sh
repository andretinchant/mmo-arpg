#!/usr/bin/env bash
# Uso, na raiz do repositório: bash prototipos/mundo/executar.sh [test|tabela]
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all teste.cpp -o "$temp/teste"
case "${1:-test}" in
  test) "$temp/teste" ;;
  tabela) "$temp/teste" tabela ;;
  *) echo "Uso: bash executar.sh [test|tabela]" >&2; exit 2 ;;
esac
