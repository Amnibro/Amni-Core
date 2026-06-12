# Guardian Council — v3.162.0: enumerate node's mmap heap + guard extents (complete node-fork sourcing)

Question: v3.161 sourced node's image+stack from the loader descriptor; how to also source node's mmap'd JS-heap (and the V8 PROT_NONE guard) extent, which grow during the run via the ET_DYN mmap path?

## Architect
node's heap isn't in the loader descriptor — it's mmap'd at runtime. The kernel handles every mmap through `efi_sys_mmap`, so that is the single observation point. Track a high-water span [lo,hi) over node's mmaps and flag the giant PROT_NONE guard separately. Reset the marks when a big image loads (in amni_efi_record_image) so they track THAT program's mmaps. Vote: high-water span + guard flag, sourced at efi_sys_mmap.

## Sentinel
`efi_sys_mmap` is on node's HOTTEST path. The change MUST NOT alter the returned pointer or any control flow. The safe shape is a WRAPPER: rename the existing body to `efi_sys_mmap_impl` (byte-identical), and a new `efi_sys_mmap` calls it, observes the result into new globals, and returns it UNCHANGED. Every existing caller (forward-declared `efi_sys_mmap`) now routes through the wrapper, but the allocation logic is untouched. Vote: YES, wrapper-only, node re-verified.

## Scholar
The giant guard (prot==0, len>=4GiB, capped to 256MiB inside impl) must be EXCLUDED from the heap span — counting its uncapped 4GiB+ request would balloon hi-lo by 4GiB. So: if (prot==0 && len>=4GiB) record only g_mm_guard=base; else fold [base,base+roundup(len)) into [lo,hi). Reset lo/hi/guard at record_image so they belong to node. The tiny ET_EXEC probe doesn't mmap, so the marks stay node's. Vote: exclude the guard from the span, flag it separately.

## Engineer
Minimal: globals g_mm_lo/g_mm_hi/g_mm_guard; reset in amni_efi_record_image; wrapper over the renamed impl; extend ioctl 0x41570015 to also write heap_lo@40 / heap_extent@48 / guard@56; bump noderealmap's buffer to 96B + assert heap_extent>0 + report regions/imgMB/heapMB/guard. No new ioctl, no new prog. Vote: smallest viable.

## Pathfinder
After this the kernel sources node's FULL working region list — image (share), stack (COW), heap (COW), guard (preserve) — exactly what the noderegions builder consumes. The honest boundary: guard presence depends on the run (trivial scripts may not reserve V8's WASM guard); the heap high-water still captures the real footprint. Next is building+running a forked node child from these extents. Vote: ship it, name it noderealmap-17 (regions>=3).

## Verdict — UNANIMOUS
Ship the mmap high-water sourcing: a WRAPPER over the renamed `efi_sys_mmap_impl` records a heap span [g_mm_lo,g_mm_hi) (excluding the giant PROT_NONE guard, which is flagged in g_mm_guard) into new globals, reset per big-image load; the gated ioctl 0x41570015 reports heap span + guard; `noderealmap` (after node) verifies regions>=3 (image + stack + heap). Pure observation — node's mmap behavior byte-unchanged. Marker `noderealmap-17`. Revert to backup on any break.
