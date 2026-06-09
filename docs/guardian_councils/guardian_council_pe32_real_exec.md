# Guardian Council — real PE32 execution (v2.24.0)

**Task:** Run an actual win32hi.exe (32-bit PE) end-to-end via the proven trampoline machinery.

- **Architect:** Reuse everything from v2.23 (pe32_gateway dispatch, handler table,
  seg32_probe transition). New glue only: a sub-4GB image loader, a custom IAT
  resolver that returns trampoline-stub addresses, and a launch stub that sets the
  32-bit stack before jumping the entry (the real entry doesn't set its own esp).
- **Sentinel:** Image + stack + trampolines all below 4GB (compat-mode addressing).
  Map each import to its true stdcall arg-bytes so the dispatcher pops the right
  amount (wrong count = stack corruption). Free the allocations after the run.
- **Scholar:** HIGHLOW relocs are already correct for any sub-4GB base, so loading
  low needs no reloc changes — just the low allocator. The IAT resolver is the clean
  seam: amni_pe_resolve_imports already calls resolve(dll,func) per import.
- **Engineer:** Verify the REAL binary prints its own bytes (not a hand-written
  caller) + exits 0, live in QEMU. Confirm 64-bit wine still works (no regression).
- **Pathfinder:** This completes the console-exe matrix (ELF + Mach-O + PE32+ + PE32).
  Next is the GUI layer: user32/gdi32 → gfx + a fiber message loop.

**Verdict (5/5):** Add efi_alloc_low + pe32_tramp_resolver + pe32_execute, wire the
wine PE32 branch to real execution. Verify live. Ship v2.24.0.
