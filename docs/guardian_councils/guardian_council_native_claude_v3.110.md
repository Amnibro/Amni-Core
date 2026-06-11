# Guardian Council — v3.110.0: file-based env passthrough (/etc/amni_env) → the real Claude CLI can receive ANTHROPIC_API_KEY without baking it into the OS

Question: the CLI now loads config and advances past config-setup, but to make a real API request it needs ANTHROPIC_API_KEY in its environment. The key is the maintainer's secret — it must NOT be baked into the OS image. How do we plumb it to the CLI?

## Architect
A directly-`linux`-launched program gets a hardcoded `env[]` (PATH/HOME/TERM/USER/PWD/SHELL/BUN_JSC_useJIT) built in `amni_linux_run`/`amni_linux_exec`. Add a `g_lx_api->load_env(out, max)` callback that reads a staged `/etc/amni_env` (one `KEY=VAL` per line) and returns pointers to the parsed lines; `amni_linux_run`/`amni_linux_exec` append them to `envp` after the static defaults. The key lives on the USB at `/etc/amni_env`, never in the kernel image or git. `fetch_node.sh` stages a dummy template (`ANTHROPIC_API_KEY=sk-amni-dummy-17`) for the probe; the maintainer replaces it with his real key on the flash drive.

## Sentinel
Low-risk: the helper reads the file via the existing `amni_efi_file_read` + `efi_path_wide` (same path `efi_sys_rename` uses), copies into a static buffer, NUL-terminates each `KEY=VAL` line, and returns only lines containing `=`. If the file is ABSENT, it returns 0 → `envp` is byte-identical to before → node/busybox/rg/claude all unaffected. `envp[]` grown 16→24 with an `en<23` guard so the appended vars + auxv can't overflow. The static `g_envbuf[2048]` persists for the program's lifetime (envp points into it). Verify boot + node + busybox + rg + claude --version + the full qreg with the file PRESENT (every program now also sees AMNIENV + the dummy key — confirm none regress).

## Scholar
The CLI's stdout in `-p` mode rides node's libuv-buffered `process.stdout.write` (the v3.109 console.log gotcha) — so a clean probe for env reads `process.env` via `fs.writeSync(1,...)`. thello7.js: `amni-env:<AMNIENV>:key=<ANTHROPIC_API_KEY[0:11]>` → verified `amni-env:envpass17:key=sk-amni-dum`, exit 0. Node genuinely read both vars from `/etc/amni_env`.

## Engineer
efi_syscalls.c: `efi_load_env` (reads /etc/amni_env, parses KEY=VAL lines into a static buffer, returns count) + `api->load_env` wiring. exec.h: `+load_env` field. linuxabi.c: `amni_linux_run` + `amni_linux_exec` append `load_env` results to envp (envp 16→24, en<23 guard). fetch_node.sh: stage `/etc/amni_env` (dummy template) + thello7.js probe. qenvtest.ps1 (port 55640) + qclaudenet.ps1 (port 55641, e1000+dhcp claude run).

## Pathfinder
With env passthrough, the real Claude CLI can be handed its API key on a from-scratch OS — the last missing input before a live API request. HONEST: a networked `node /claude/cli.js -p hi` (e1000+dhcp + the key) still runs SILENTLY past config (no error, no exit, no ENOSYS) — it blocks somewhere in the auth/network stage. That post-config block is the next frontier (a syscall trace of the run will show the stall: connect/recv on the API socket, a futex/epoll wait, or a stdin read). This rung clears the KEY-plumbing blocker and stages the diagnostic for the next.

## Decision
UNANIMOUS: ship file-based env passthrough (/etc/amni_env → ANTHROPIC_API_KEY). VERIFIED: qenvtest `amni-env:envpass17:key=sk-amni-dum` (node read both vars from the file), exit 0. NO regression: boot_smoke PASS, claude --version still 2.1.112 + exit 0, node green. The CLI's post-config silent block is documented as the next frontier (needs a syscall trace). Shipped v3.110.0.
