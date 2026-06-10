# Guardian Council — v3.42.0: JS-era Claude Code first breath (cli.js on our Node)

## The move
v3.41 found the native Claude Code (2.1.170) is ET_EXEC linked into a range OVMF occupies — blocked on paging. The registry bisect found **2.1.112 = the last pure-JS version** (`bin: {claude: cli.js}`, 49MB unpacked; the native switch happened between 2.1.112 and 2.1.140). cli.js is a single 13.7MB bundled JS file — it runs on the Node we've verified (fs+timers+threads+HTTP).

## Guardians
- **Architect:** Run the REAL product (an official release, unmodified) on the verified runtime. Staging cli.js + package.json only (vendor/ripgrep per-platform binaries not needed for --version; stage the musl ripgrep later for actual search usage).
- **Sentinel:** Zero kernel changes for the first attempt — staging only; if --version needs syscalls we lack, the radar/trace names them and we implement honestly. Regressions can't move (no code change) but suite + boot_smoke still run per workflow.
- **Scholar:** cli.js --version path is light (prints version, exits). First-launch (the OAuth flow) needs https + TTY raw-mode — scoped separately, honestly.
- **Engineer:** fetch_node.sh stages from the cached tarball (build/claude_code_stage/js, gitignored). qclaude.ps1 -Cmd runs it (-m 2048).
- **Pathfinder:** Version print = Claude Code's first breath on Amni-Core. Then --help, then first-launch toward the device-code URL (the subscription unlock) — with https.get as the gating dependency to schedule next.

## Verdict (5–0)
Stage + run + report honestly; implement what the radar surfaces.
