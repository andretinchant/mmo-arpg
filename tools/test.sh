#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for t in Testes/*.cpp; do
  g++ -std=c++20 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all "$t" -o "$temp/run"
  "$temp/run"
done
