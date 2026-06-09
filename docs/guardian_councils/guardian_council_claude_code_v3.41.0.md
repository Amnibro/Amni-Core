# Guardian Council — v3.41.0: the REAL Claude Code staged + ET_EXEC fixed-address loading

## The discovery
The `@anthropic-ai/claude-code` npm package is now a thin installer; the real product ships as **platform-native binaries** — including **`@anthropic-ai/claude-code-linux-x64-musl`**: a 242MB ELF, **ET_EXEC** (fixed link addresses 0x200000→~0xE8A0000), interp `/lib/ld-musl-x86_64.so.1` — *exactly* the ABI our Linux personality serves (we already run musl-dynamic Alpine binaries). No Node-launch needed: Claude Code IS a native Linux binary now, and running unmodified native binaries is this layer's entire purpose.

## Guardians
- **Architect:** ET_EXEC = fixed-address loading, the faithful way: allocate pages AT the binary's linked range via `AllocateAddress` (new `efi_alloc_at` + `amni_elf_set_fixed_alloc` hook in loader_elf.c). With `mem` placed at `min_vaddr` and `base_offset=min_vaddr`, ALL existing loader arithmetic (segment copy, entry, AT_PHDR) works unchanged; relocations already skip non-PIE. No new math = no new bugs.
- **Sentinel:** No current consumer uses ET_EXEC (amni-ABI guests are static-PIE; busybox/node/dynhello are ET_DYN) — previously ET_EXEC loaded at the WRONG address and crashed; now it either loads correctly or fails honestly (hook unset → 0). Registration moved BEFORE the main-ELF load in the `linux` cmd. shutdown(48)→0 shipped (FIN still goes out at close; python http.server doesn't need the half-close — documented simplification).
- **Scholar:** The binary is Bun-based (cli bundled in a native runtime): expect heavy threads (our scheduler), TLS segment (musl handles main-exe TLS via AT_PHDR), possible io_uring probe (our honest ENOSYS → epoll fallback), getrandom (have), and a large BSS (141MB third LOAD). RAM: 242MB file buffer + 233MB segments → runner uses -m 2048.
- **Engineer:** fetch_node.sh now stages the musl binary (cached tarball in build/claude_code_stage, gitignored) at guest /usr/bin/claude; new scripts/qclaude.ps1 (-m 2048, dhcp, 180s drain, saves build/claude_serial.txt).
- **Pathfinder:** `claude --version` printing on Amni-Core = Claude Code's first breath. Then `claude` first-launch → OAuth device-code URL = the subscription unlock the maintainer's been driving toward. Risks called honestly: vvfat with a 242MB file, AllocateAddress collisions in the 2MB–233MB range, Bun's syscall surface. Whatever fails, the trace names it.

## Verdict (5–0)
Ship ET_EXEC fixed-address loading + staging + runner; report the first-breath result with complete honesty.
