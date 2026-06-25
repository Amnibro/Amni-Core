#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
CC="${CC:-zig cc}"
echo "[build] using CC=$CC"
$CC -O2 -std=c11 -g \
  -Wall -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable \
  wasm_engine.c test_host.c -lm -o test_host
echo "[build] ok -> ./test_host"
echo "[run]"
./test_host
