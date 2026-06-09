#!/usr/bin/env sh
set -eu
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
BIN="$ROOT_DIR/build/phase1_amd_bootstrap"
echo "[TEST] Amni-Core Phase1 AMD host-sim"
if [ ! -x "$BIN" ]; then
	echo "[INFO] Missing binary: $BIN"
	echo "[INFO] Run: make -C $ROOT_DIR phase1_host"
	exit 2
fi
"$BIN"