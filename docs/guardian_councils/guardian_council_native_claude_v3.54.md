# Guardian Council — v3.54.0: Bun standalone module-graph entry

Frontier: native Claude Code's Bun runtime fully boots (v3.53.0) but its embedded module-graph entry resolves to a corrupt specifier → `error: Module not found '<garbage>'` exit 1. Reach `2.1.170 (Claude Code)`.

## Architect
Bun standalone = appended module-graph blob + a trailing Offsets struct (host xxd: an offset 0x0e6a813c≈241.5MB near EOF, NO string magic at the very end). Detection reads the trailer struct, validates a magic field, then uses byte offsets into the blob. The corrupt specifier means either (a) our /proc/self/exe bytes are wrong at some offset, or (b) Bun's parse mis-reads on our env. Instrument the exact self-exe access pattern (lseek/read/pread/mmap offsets + returned bytes) in ONE run — don't theorize across many slow QEMU boots.

## Sentinel
Protect bootability: diagnostics are read-only logging gated to the self-exe fd; strip before commit (keep heartbeat). No paging/boot change. boot_smoke + qreg must stay green. The 242MB allocate_pool + full-file read loop already verified; confirm self_exe_size == exact 241863728 (a short buffer = silent trailer truncation).

## Scholar
Bun's StandaloneModuleGraph: the Offsets trailer holds entry_point_id + byte_count + per-module {path,contents} offset/length pairs into the blob. A ~107-char garbage specifier = a path string read at a wrong offset/length, OR Bun read the trailer from the wrong file position. Confirm byte-fidelity at the trailer offset first; that bisects (a) vs (b) cleanly.

## Engineer
Add a one-shot dump on open(/proc/self/exe): print self_exe_size + last 48 bytes of self_exe_data (compare to host xxd already captured). Then log every lseek/read/mmap_fd on that fd (offset/len/ret + first bytes). Run once, read the pattern, implement the REAL fix (serve the missing/wrong piece bit-exact). If fidelity is perfect and it's purely Bun's parse, scope precisely.

## Pathfinder
Bundle whatever real capability this surfaces (e.g. a faithful fstat size on the self-exe fd, correct large mmap_fd of the whole binary, an unserved seek/stat path) + the precise diagnosis. Ship verified rungs even if the milestone needs another pass. No faking, no doom.

## Verdict
MAJORITY: instrument the self-exe access pattern in one run (Architect/Scholar/Engineer), bisect byte-fidelity vs parse, implement the real bit-exact fix, ship + scope. Sentinel guards bootability + diagnostic stripping; Pathfinder ensures a verified rung lands regardless.
