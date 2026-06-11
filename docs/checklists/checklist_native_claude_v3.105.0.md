# Checklist — v3.105.0: REAL Claude Code prints its version on Amni-Core (2.1.112)

- [x] Scan node_plan.md (v3.104 verified TLS + statx fix; all node primitives proven)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.105.md)
- [x] Identify the path: the 242MB native /usr/bin/claude is Bun-standalone (TCG blocker), but /claude/cli.js is the REAL 13.7MB bundled Claude Code (`#!/usr/bin/env node`) -> run it under the proven node
- [x] scripts/qclaudecli.ps1: baked single-probe `linux /usr/bin/node /claude/cli.js --version` (port 55633, 95s drain, version regex)
- [x] VERIFIED: `2.1.112 (Claude Code)` printed -- REAL Claude Code runs under node on Amni-Core -- reproducible (two runs, -m 2048 AND 4096)
- [x] NEXT GAP captured: after the version, node throws WebAssembly.instantiate OOM in undici lazyllhttp (http parser WASM); NOT RAM-size (OOMs at 4GB) -> V8's large virtual WASM-memory guard-region reservation can't be satisfied by the OS mmap; the http client needs it
- [x] ZERO code change (the payoff of v3.99-104: node+crypto+verified-TLS+RTC-clock+statx-fs-fix); EFI byte-identical to v3.104
- [x] boot_smoke PASS (EFI unchanged); node + qreg unchanged-green from v3.104
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.104.0 -> 3.105.0
- [x] commit + push origin/master
