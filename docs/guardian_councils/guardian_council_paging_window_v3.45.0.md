# Guardian Council — v3.45.0: the paging-window primitive (non-identity vaddr→phys map)

## The question
The native Claude Code (242MB, ET_EXEC, linked 0x200000→~0xE8A0000) failed v3.41 because `AllocateAddress(0x200000)` = EFI_NOT_FOUND (OVMF firmware occupies that physical range under boot services). The fix: map the binary's linked VADDR range to FRESH physical pages via our own page tables. First, prove the primitive.

## Evidence (verified live)
- `amni_sub_map_window_probe(vaddr, phys)`: builds a full PML4→PDPT→PD hierarchy that **identity-maps the first 16 GiB with 2 MiB pages EXCEPT one 2 MiB window** at `vaddr` → fresh `phys`; switches CR3 (cli), writes 0xCAFEBABE@vaddr / reads@phys (alias ✓), writes 0x12345678@phys / reads@vaddr (alias ✓), restores firmware CR3 (sti). `pgwin` command: alloc 4 MiB → 2 MiB-aligned `phys=0x7BE00000`, window `vaddr=0x100000000` (4 GiB, unused with 2 GiB RAM) → **"PAGING-WINDOW PRIMITIVE VERIFIED"**, firmware CR3 restored, boot services intact.
- This is the non-identity mapping the native loader needs: it can give vaddr `0x200000` a fresh physical backing instead of the OVMF-occupied identity phys.

## Guardians
- **Architect:** Reuses the proven S1 mechanism (`amni_sub_paging_probe` already switches to our CR3 + back). The only new capability is a non-identity window — built by splitting the identity 2 MiB map at one entry. Minimal, surgical, faithful (real page tables, real CR3, no emulation).
- **Sentinel:** GATED behind the manual `pgwin` command — NOT in autorun/boot, so boot_smoke can't be affected even if the probe faulted. Window vaddr = 4 GiB (above 2 GiB RAM) = nothing live disturbed; the switch+test+restore is interrupts-off and short. test_linuxabi/suite untouched. Verify flagship (efi_main cmd-dispatch addition) + boot_smoke unchanged.
- **Scholar:** 2 MiB pages (PS=1 in the PD) — robust regardless of 1 GiB-page CPUID support. PML4[0]→PDPT, PDPT[0..15]→PD[i] (16 GiB), PD entries identity except the window. CR3 reload flushes the TLB. The kernel code/stack/EFI all live <2 GiB → identity-mapped in the new tables → the switch is safe.
- **Engineer:** New `amni_sub_map_window_probe` (ksubstrate.c) + `pgwin` cmd (efi_main.c) + `scripts/qpgwin.ps1`. No change to any existing path.
- **Pathfinder:** This unblocks the native binary. Next (v3.47.0): a `lx_map_range(vaddr,size)` that maps the binary's whole linked range to a fresh contiguous AllocateAnyPages block, loaded segments at their vaddrs, then run the binary under the window CR3 for the duration (one-way switch like amni_linux_run; restore on exit). Then native `claude --version` → Bun's own output works natively.

## Verdict (5–0)
Ship the primitive + the in-VM proof. Scope the full native loader next. No fakery — the alias test is a real CR3 switch verified both directions.
