# Guardian Council: Wine running on Amni-Core validated under VBOX with full native GUI program

Date: 2026-07-02
Task: Get Wine (linux wine64 cascade) fully operational under VirtualBox, able to load and execute a complete Windows program that renders its native GUI inside the Amni desktop WM.

Current state (from scans): v3.627 advanced to user .exe execution via staged reexec (wineboot -> /hellowin.exe) but wall at writable .data of wine modules landing in RO preserved kernel-identity region (0x58-0x80) inside wine ppvm CR3s. g_wine_img relocated high but initial loads/spills collide. Native Win32 PE path exists for simple cases; Linux-wine needed for full arbitrary GUI apps.

## Guardian 1: Architect
Approach: Redesign the wine address carve-out. Extend the blanked per-process region in amni_new_user_cr3 (PDPT[1] low) to cover the spill range (up to 0x80 or beyond), and eagerly map wine's image data sections from memfs/ELF load directly into the high g_wine_img_base RW area (PML4[3]) before exec. This gives wine its full 128TB-style reservation without identity collision. Mirror mappings already exist for ppvm. Benefits: clean separation, scalable. Risk: changes to low VA assumptions in wine loader may require preload tweaks in efi_main.c.

## Guardian 2: Sentinel
Approach: Safety-first. Add strict guards around any preserved region writes (in amni_lazy_pf and map paths): only allow private COW/RW copies for pages in [g_wine_img_base range or detected wine module VA] when amni_cr3_is_ppvm(). Never touch the real kernel identity pages. Gate all wine fixes behind g_wine_test. Backup every edited kernel file. Run full green boot + non-wine tests after change to ensure no regression on default desktop. For VBOX validation use non-destructive headless + poweroff. Reject any change that could leak kernel memory or allow ring3 write to firmware area.

## Guardian 3: Scholar
Approach: Study prior patterns in the 70+ wine iterations (ppvm CR3 registry, cow_pool skip 0x40-0x58, US force in splits, store emulation, near-null reexec recovery, g_wine_img high bump + mirror). The recurring theme is "preserve kernel while giving wine private user space + on-demand RW for its writes". Scholar recommends the proven "eager private RW copy for wine image data at load time" (similar to how COW already does for heap). Reference docs/design/* and v3.618-627 logs. Avoid new huge mechanisms; extend lx_high_alloc + amni_map_phys for module loads.

## Guardian 4: Engineer
Approach: Concrete code change. In lx_high_alloc (efi_main.c) and the ELF load path, for wine (g_wine_test), redirect module data mappings to g_wine_img (already set for RW eager map + mirror). Or in amni_new_user_cr3 when cloning PDPT[1] top preserved, for the spill subrange used by wine modules, replace the identity entries with pointers to fresh pool pages (pre-zeroed RW). In amni_lazy_pf add a fast path before emulation: if cr2 in wine image range and ppvm, do the pool copy + remap RW+US exactly like existing COW paths. Update g_wine_img_base usage for initial wine64 load base if possible. Minimize diff, no comments, ternaries. Then rebuild + disk.

## Guardian 5: Pathfinder
Approach: Explore alternate path for validation. Instead of fixing full Linux wine cascade for GUI (complex ntdll/user32), strengthen the native PE "wine <exe>" path (loader_pe, win32_thunks) + make a real GUI Win32 test program that uses Amni WM ioctls or fb to draw native window. Validate that under VBOX (run_vbox + screenshot shows titled window with content from the PE app). Use VBox tablet for input test. This unblocks "full program native GUI" immediately while Linux-wine work continues in parallel. If majority prefers, hybrid: document both.

## Votes and Decision
- Architect: high-reserve redesign (1)
- Sentinel: safe COW guards + validation (1)
- Scholar: extend existing COW/copy for image (1)
- Engineer: targeted lx_high + lazy_pf + clone change (1)
- Pathfinder: native PE GUI path as primary for this task (1)

Tie 3-2 favoring root Linux-wine image RW fix (Architect+Scholar+Engineer) over pure native-PE. Pathfinder path explored as secondary for GUI proof if Linux-wine GUI render needs extra work. Majority: implement Engineer + Scholar hybrid fix in kernel (private RW for wine module data spills), use VBOX test harness for full validation of a GUI program (e.g. extend hellowin or stage a wine gui test that creates window visible via Amni WM or direct render). Proceed to checklist execution. If blocked, fallback to Pathfinder for immediate GUI validation.

Next: implement, test under VBOX, update logs.
