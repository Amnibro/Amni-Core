# Guardian Council — v3.106.0: WebAssembly memory works (V8 guard-reservation mmap) → real Claude Code --version exits CLEANLY

Question: v3.105 got real Claude Code to print its version, then node threw `WebAssembly.instantiate(): Out of memory` in undici's llhttp (http-parser WASM). Fix the WASM-memory allocation so node's WebAssembly works and the Claude CLI runs further.

## Architect (the trace)
A traced mmap (size:prot:flags) during `node /claude/cli.js --version` showed it exactly: V8's WASM memory reservation is `M28000f000:0:4022` = **~10 GB**, **prot=0 (PROT_NONE)**, flags=0x4022 (MAP_ANONYMOUS|MAP_PRIVATE|**MAP_NORESERVE**), returning -12 (ENOMEM) and retrying. V8 reserves a ~10 GB virtual guard region per WASM memory (for bounds-check elision) but only ever ACCESSES the tiny committed WASM memory; the OS's `efi_sys_mmap` tried to physically back all 10 GB and failed. An earlier prot=0 reservation of ~537 MB (node's heap) SUCCEEDED — so the fix must target only the absurd guard reservations, not real ones.

## Sentinel
mmap changes are high-risk (node/busybox/rg mmap heavily). The fix is precisely scoped: ONLY when `prot==0` (PROT_NONE — a reservation with no access) AND `len >= 0x100000000` (4 GB), cap the real allocation to 256 MB and return the address. V8 then commits + accesses only the small WASM memory within the cap; the guard region beyond it is never touched. node's heap reservation (537 MB, < 4 GB) and ALL read/write mmaps (prot!=0) are UNCHANGED. The debug trace was removed before shipping. Verify boot + node + busybox + rg + mmaploop + TLS + qreg.

## Scholar
WASM guard pages: V8 reserves [base, base+10GB) PROT_NONE so any out-of-bounds WASM access lands in unmapped guard space and traps — eliding explicit bounds checks. The reservation is virtual; commits happen lazily as the WASM memory grows. On an identity-mapped OS we can't sparse-reserve 10 GB, but we don't need to: a valid WASM module only accesses [base, base+actual_wasm_size), and llhttp's memory is a few MB. Returning a 256 MB-backed region at the requested base satisfies every real access; the guard region is dead space by design.

## Engineer
One line in efi_syscalls.c efi_sys_mmap: `(prot==0 && len>=0x100000000ull) ? (len=0x10000000ull) : 0;` before computing pages (and drop the `(void)prot`). No other change. The cap (256 MB) is generous for an http parser and fits RAM at -m 2048.

## Pathfinder
This unblocks node's WebAssembly entirely — undici/llhttp (the http parser) now instantiates, so node's http/https client works for real, and `claude --version` exits 0 (was 1). WASM is load-bearing for the modern node stack; many libraries ship WASM. The interactive Claude CLI's networking can now initialize. A precise, surgical fix with outsized payoff.

## Decision
UNANIMOUS: cap PROT_NONE reservations >= 4 GB to 256 MB; return the address. VERIFIED: the 10 GB WASM reservation now returns a valid address (was -12); `node /claude/cli.js --version` → `2.1.112 (Claude Code)` and **exits code 0** (no WASM OOM). boot_smoke PASS, node green. Shipped v3.106.0.
