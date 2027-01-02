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
    "$cxx" "${flags[@]}" cli.cpp -o "$temp/sede"
    "$temp/sede" demo > "$temp/demo.log"
    cat "$temp/demo.log"
    grep -Fq "[qualidade 3: 1] [qualidade 4: 1]" "$temp/demo.log"
    grep -Fq "material insuficiente" "$temp/demo.log"
    grep -Fq "acesso negado" "$temp/demo.log"
    printf 'status\natribuir bancada b\natribuir forja f\navatar a2\natribuir forja f\nconcluir 1\nreceber 1 r\nreceber 1 r2\nmelhorar m\nalvo guilda-b\nstatus\nsair\n' | "$temp/sede" interativo > "$temp/interativo.log"
    cat "$temp/interativo.log"
    grep -Fq "estação incompatível" "$temp/interativo.log"
    grep -Fq "retry: resposta registrada" "$temp/interativo.log"
    grep -Fq "resultado já recebido" "$temp/interativo.log"
    grep -Fq "acesso negado" "$temp/interativo.log"
    echo "CLI: demo e ensaio interativo OK"
    ;;
  demo|interativo)
    "$cxx" "${flags[@]}" cli.cpp -o "$temp/sede"
    "$temp/sede" "$1"
    ;;
  *) echo "Uso: bash executar.sh [test|demo|interativo]" >&2; exit 2 ;;
esac
