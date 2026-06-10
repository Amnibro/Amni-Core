# Guardian Council — v3.43.0: sync-flush stdio (redirected model) + Claude Code output-layer isolated

## The question
v3.42 left `claude --version` reaching XPA() but printing nothing. Hypothesis: stdio is a TTY (our ioctl→0 = isatty true), so Node's async TTY writes drop on `process.exit`.

## What the probes proved (each verified live)
- **Sync-file stdio fixes flushing** (the real win): made `fstat` report fd 0/1/2 as **S_IFREG** + `ioctl(TCGETS/TCSETS/TIOCGWINSZ…)` → **ENOTTY** → Node's `uv_guess_handle` returns UV_FILE → `process.stdout` is a synchronous `SyncWriteStream`. A harness (`process.stdout.write` + `console.log` + `process.exit(0)`) now prints **all** of HARNESS-WRITE/HARNESS-LOG even with a hard exit (previously async-TTY writes would drop). This is the faithful WSL/redirected model and fixes output for any program that does console.log-then-exit.
- **But Claude Code is NOT a flush problem.** `claude --version` AND `claude --help` both still produce **zero fd-1/fd-2 writes** (raw serial grep), clean exit 0. Our raw stdout works (harness proves it). Host analysis of the bundle: it **overrides `process.stdout.write` 4×** and has **41 `typeof Bun` checks** (it's the same source as the Bun-native build). Its own output layer (TUI/console wrapper, Bun-branched) swallows writes in plain-Node-on-our-stdio. There's even a `console={log:function(){}}` no-op path gated on browser detection. So the blocker is the bundle's internal output routing, not our kernel.

## Guardians
- **Architect:** Ship the sync-stdio fix — it's correct and faithful regardless of Claude Code. The bundle's output layer is a separate, deeper rung (reverse-engineering a 13MB minified Bun-targeted bundle's write path).
- **Sentinel:** S_IFREG stdio = full-buffered C stdio (vs line-buffered S_IFCHR) — verify busybox ls/sh still flush at exit; flagship console.log must still print (now synchronous). test_linuxabi fstat pin updated 0x2000→0x81ED (intentional, documented: sync-flush stdout).
- **Scholar:** `uv_guess_handle`: S_ISREG→UV_FILE (sync). Node's process.stdout for UV_FILE = SyncWriteStream → write() per call, no event-loop dependency, always flushed. Harness confirms. Claude Code's bundle bypasses this with its own process.stdout.write override.
- **Engineer:** Two-line kernel change (fstat stdio S_IFREG + ioctl TTY→ENOTTY) + test pin. Probes cleaned up.
- **Pathfinder:** Next rung for Claude Code: trap the bundle's process.stdout.write override (CJS -r preload that survives the override) OR find the Bun-branch that routes output, to see where the bytes go; possibly the native 2.1.170 binary (via the paging window) sidesteps the JS-bundle output quirk entirely.

## Verdict (5–0)
Ship sync-stdio (verified win) + the precise Claude-Code-output diagnosis. No fakery: --version does NOT print yet; the reason is now pinned to the bundle's own output layer, not our flush.
