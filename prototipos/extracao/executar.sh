#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cxx="${CXX:-g++}"
flags=(-std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all)
case "${1:-test}" in
  test)
    "$cxx" "${flags[@]}" teste.cpp -o "$temp/teste"
    "$temp/teste"
    "$cxx" "${flags[@]}" demo.cpp -o "$temp/demo"
    "$temp/demo" > "$temp/demo.log"
    cat "$temp/demo.log"
    grep -Fq "morto nesta instância" "$temp/demo.log"
    grep -Fq "já entregue" "$temp/demo.log"
    grep -Fq "tentaculo-teste: 1" "$temp/demo.log"
    grep -Fq "acesso negado" "$temp/demo.log"
    echo "Demo: OK"
    ;;
  demo)
    "$cxx" "${flags[@]}" demo.cpp -o "$temp/demo"; "$temp/demo"
    ;;
  *) echo "Uso: bash executar.sh [test|demo]" >&2; exit 2 ;;
esac
