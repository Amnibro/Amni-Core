# Guardian Council — v3.55.0: broaden native-binary-compat (real ripgrep)

claude-on-TCG is real-silicon-gated (v3.54). Keep momentum with a TCG-unblocked verified capability: run a NEW real off-the-shelf Linux binary. ripgrep (claude-code's vendored `vendor/ripgrep/x64-linux/rg`, 6.5MB, static-PIE ET_DYN, no interp, linked@0x0) is ideal — real Rust binary, exercises directory traversal/regex/file I/O/threads.

## Architect
rg is static-PIE ET_DYN → the standard loader path (AllocateAnyPages identity + R_X86_64_RELATIVE relocation + jump), NO paging window, NO ld.so. Same path that ran hello.elf. Stage via fetch_node.sh (gitignored binary, reproducible), add a qrg.ps1 runner. `rg --version` first (cheap), then `rg <pattern> <file>` (real search) to exercise getdents/openat/regex/stat.

## Sentinel
Bootability untouched (no window CR3, no paging change for a static-PIE). Watch the ENOSYS radar for new syscalls rg needs (likely some thread/io ones); implement REAL, never stub. boot_smoke + qreg stay green. rg binary is gitignored (NEVER commit).

## Scholar
Rust static binaries use raw musl-like syscalls (rg is built with musl per the x64-linux target). Likely new syscalls: maybe `rseq`(334), `sched_getaffinity`(already), thread spawn via `clone`(already cooperative), `statx`(already), `getrandom`(already). The radar will name exact gaps.

## Engineer
1. Stage rg → /usr/bin/rg via fetch_node.sh. 2. Build + run `rg --version` → expect a version string + exit 0. 3. Run `rg <pat> <file>` against a staged text file → expect matching lines. 4. Fix each ENOSYS gap REAL. 5. Add to qreg.

## Pathfinder
Bundle: rg --version (verified) + rg search (verified) + any syscall gaps closed. This is a genuine native-binary-compat broadening (a 3rd-party Rust tool runs unmodified) — real capability, not padding. If rg hits a deep blocker, ship --version + scope search.

## Verdict
MAJORITY: stage + run real ripgrep via the static-PIE path (Architect/Engineer/Pathfinder), close ENOSYS gaps for real (Scholar), guard bootability + gitignore (Sentinel). Ship verified rg rungs + add to qreg.
