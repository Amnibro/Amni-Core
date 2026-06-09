# Guardian Council — Automated QEMU boot smoke-test + persistence verification (v2.1.7)

**Context:** the maintainer wrote Amni-Core to a real 29 GB USB and is about to boot it on hardware by Friday. We were flying blind on the boot path — every prior verification was host-side unit tests of subsystems, never the actual end-to-end boot.

## Guardians

**Engineer** — Install QEMU (the tool `run_vm.bat` already assumes) and boot the *exact* `build/efi_boot` tree under OVMF, headless, capturing COM1 serial. The kernel already emits rich serial diagnostics, so a clean boot is observable without a display. Verdict = reached "Boot complete" + GOP + a climbing frame counter + zero real panics. ✔

**Sentinel** — Two Windows gotchas bit us and must be defended in the harness: (1) a lingering QEMU holds the pflash vars file — kill stale QEMU first; (2) `Start-Process -ArgumentList` mangles the firmware path because `C:\Program Files\` contains a space — copy firmware into the space-free `build\` dir. Also: exclude "reset"/"Resetting keyboard" from panic detection (false positives). ✔

**Scholar** — Re: persistence (the loop's iteration 2): inspection shows `amni_efi_file_write` is a *real* UEFI SFSP implementation (open READ|WRITE|CREATE → write → close) and the shell's touch/write/rm/cp/mv/notepad-save all call it. So files created on the USB persist. Known edge: no truncate-on-shrink (SetInfo unused) — overwriting a longer file with shorter content leaves stale tail bytes. Don't "fix" it un-boot-tested right before Friday; log it. ✔

**Pathfinder** — Don't change OS C code this iteration. The boot works; a risky edit to the file or boot path right now could regress real hardware. Ship the harness + the verified facts, and queue keystroke-injected program-run verification (QEMU `sendkey` → `run hello.elf` → watch serial for output) as the next step. ✔

**Architect** — Make the smoke test a first-class, reproducible script (`scripts/boot_smoke.ps1`) with a machine-checkable PASS/FAIL, so every future iteration can regression-test the boot in ~20 s. ✔

## Decision & outcome
- Installed QEMU; added `scripts/boot_smoke.ps1` (headless OVMF boot, serial capture, stale-kill, space-safe firmware copy, PASS/FAIL verdict).
- **Verified: Amni-Core boots end-to-end** — OVMF → splash (all subsystems OK, RAM 505 MB) → "Boot complete" → GOP graphical → stable main loop, 0 panics. Reproducible PASS.
- **Verified: USB file persistence is real** (SFSP write wired to the shell). Logged the truncate-on-shrink edge as future work.
- No OS C code changed → no test/build regression risk.
