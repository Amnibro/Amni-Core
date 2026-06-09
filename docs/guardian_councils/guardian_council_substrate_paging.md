# Guardian Council — Substrate S1: own paging (CR3) (v2.45.0)

**Task:** Build our OWN 4-level page tables identity-mapping all physical RAM + the
framebuffer + our kernel, load CR3 with ours while still under firmware, verify, restore.
The riskiest single step — a wrong map = instant triple-fault.

- **Architect:** Prefer 1GiB pages (CPUID 0x80000001 EDX bit 26): PML4[0]→PDPT, PDPT[i] =
  (i<<30)|P|RW|PS for 0..511 → maps 0..512GiB with just TWO page-table pages, covering
  everything (RAM, fb BAR, kernel, stack, the page tables themselves) no matter where they
  sit. Fall back to 2MiB pages mapping 0..16GiB (PML4+PDPT+16 PDs) if 1GiB unsupported. Page
  tables live in 4KiB-aligned BSS (no gBS dependency in ksubstrate.c).
- **Sentinel:** The map MUST cover the currently-running RIP + RSP + the page-table pages
  themselves + the framebuffer, or the CR3 load triple-faults. A full 0..512GiB identity map
  guarantees all of that (1GiB RAM VM → everything is low). Keep it REVERSIBLE: read+save the
  firmware CR3, cli, load ours, do a write+readback test through our map + touch the fb, load
  the saved CR3 back, sti. Survival + readback-match + shell-returns = proof. MTRRs (fb
  write-combining) are physical-address-based and persist across our page tables, so fb access
  still works. Behind the `substrate` command; boot path never runs it.
- **Scholar:** PTE = (phys & 0x000FFFFFFFFFF000) | flags. P=1, RW=2, PS=0x80 (large page).
  PML4E/PDPTE-to-table = P|RW (no PS); 1GiB/2MiB leaf = P|RW|PS. CR3 = phys of PML4
  (4KiB-aligned). Loading CR3 flushes the TLB; the next instruction fetch + stack must be
  mapped (they are, identity).
- **Engineer:** Host-test the pure `amni_sub_pte(addr,flags)` (address masking + flag OR).
  Verify LIVE in QEMU: extend `substrate` with an S1 stage printing our CR3, 1GiB-vs-2MiB,
  RW-through-our-map OK, fb readable, firmware CR3 restored => PAGING OWNERSHIP VERIFIED.
- **Pathfinder:** With GDT+IDT+paging ours, the machine-ownership trio is in place. Next S2 =
  a timer firing our IDT handler (scheduler heartbeat), then S3 = ExitBootServices survival.

**Verdict (5/5):** Build our own page tables (1GiB pages, 0..512GiB) + swap CR3 reversibly
behind the command; host-test the PTE builder, verify live in QEMU. Ship v2.45.0. Honest that
it's reversible (still under firmware) and that real device memory-typing (PAT) beyond MTRRs
isn't handled yet.
