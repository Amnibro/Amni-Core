# Guardian Council — 32-bit Win32 GUI path, sub-step d (v2.30.0)

**Task:** Run a 32-bit (PE32/i386) Win32 GUI program through the compat-mode trampolines.

- **Architect:** Route the 32-bit IAT resolver through the same `efi_win_resolve` as
  64-bit; the trampoline dispatcher just needs the right stdcall arg-bytes per func
  and to handle up to 12 args (CreateWindowExA). Drop the WNDPROC callback for now
  (64->32 reverse transition is its own deep step).
- **Sentinel:** GUI handlers must be firmware-free inside the cli/GDT-swap window
  (drop the paintbuf alloc). The compat-mode unwind must depend on NOTHING the guest
  can touch — the guest's i386 code clobbers ebx/esi/ebp (32-bit writes zero-extend
  into the 64-bit regs). Stash the orchestrator RSP AND the GDTR images in
  RIP-relative static memory, not registers.
- **Scholar:** 32-bit structs differ from 64-bit (WNDCLASS lpfnWndProc@4/cls@36, not
  @8/@64). A bitness flag picks the right reader. PAINTSTRUCT/return-value contracts
  still hold because the app uses BeginPaint's return, not the struct.
- **Engineer:** Verify the i386 GUI window paints AND the program exits — run it
  MANY times (the unwind bug was ~1-in-3, address-dependent). 6/6 after the fix.
- **Pathfinder:** Create+paint proven for 32-bit. Next: the 32-bit WNDPROC callback,
  then richer GDI/controls.

**Verdict (5/5):** Wire the 32-bit GUI resolver + argbytes + 12-arg dispatch + bitness
reader; fix the firmware-in-cli + the register-clobber unwind (RIP-relative statics).
Ship v2.30.0. Honest about the deferred 32-bit WNDPROC callback.
