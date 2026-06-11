# Guardian Council — v3.105.0: REAL Claude Code prints its version on Amni-Core (2.1.112)

Question: the north star is running real Claude Code on Amni-Core. The 242 MB native `/usr/bin/claude` is a Bun-standalone binary with a known StandaloneModuleGraph/self-exe blocker on TCG. But the SAME package ships `/claude/cli.js` — the real 13.7 MB bundled Claude Code, a `#!/usr/bin/env node` program. node is now fully proven (runtime, crypto, verified TLS, correct clock, correct fs). Run the real Claude Code JS under node.

## Architect
`node /claude/cli.js --version` executes the actual Claude Code entrypoint under the proven node runtime — sidestepping the Bun-standalone blocker entirely. cli.js is self-contained (13.7 MB bundle). This is the smart path: the launcher arc + the node-primitive arc converge here. VERDICT: a baked-command single-probe (qclaudecli.ps1) running `linux /usr/bin/node /claude/cli.js --version`, big drain (~95 s for the 13.7 MB parse + startup).

## Sentinel
ZERO code change this iteration — the capability is the PAYOFF of v3.99-104 (node + crypto + verified TLS + RTC clock + the statx fs fix). The EFI binary is byte-identical to v3.104, so boot/node/qreg are unchanged-green (boot_smoke re-verified PASS). The only new file is the probe script. No regression surface.

## Scholar
`2.1.112 (Claude Code)` printed — reproducibly (two runs, at -m 2048 AND -m 4096). To print the version, node loaded the 13.7 MB bundle, ran Claude Code's startup, parsed argv, and emitted the version — a large amount of REAL Claude Code code executing on Amni-Core. After the version, node throws `WebAssembly.instantiate(): Out of memory: Cannot allocate Wasm memory` in undici's lazyllhttp (the http parser WASM). That is NOT a RAM-size issue (it OOMs at 4 GB too) — V8 reserves a huge virtual guard region (~多GB) per WASM memory for bounds-check elision, and the OS's mmap can't satisfy that sparse reservation. So the next gap is WASM-memory mmap (the http client needs it), not the launch or the runtime.

## Engineer
Surface: scripts/qclaudecli.ps1 only (port 55633, 95 s drain, regex `(\d+\.\d+\.\d+) (Claude Code)`). cli.js is staged by fetch_node.sh (/claude/cli.js, from the @anthropic-ai/claude-code js package). No kernel/program/JS edits.

## Pathfinder
This is THE north-star-in-view milestone: the REAL Claude Code prints its version on Amni-Core, executed by a from-scratch OS's node runtime. The remaining distance to the interactive CLI is the undici-WASM-memory gap (V8's large sparse mmap reservation) + then auth/network to api.anthropic.com (the transport + verified-TLS + clock are already proven). The hard parts (runtime, crypto, verified TLS, fs, clock) are DONE.

## Decision
UNANIMOUS: ship the milestone (no code change — the verified payoff of the arc). VERIFIED `linux /usr/bin/node /claude/cli.js --version` → `2.1.112 (Claude Code)` (reproducible). boot_smoke PASS (EFI unchanged). Document the undici-WASM-memory mmap-reservation gap as the precise next frontier. Shipped v3.105.0.
