# Guardian Council — v3.58.0: per-process memory reclaim

KNOWN (v3.57): rg recursive slow after node = node's unreclaimed heap. Two real gaps: munmap (case 11) is a no-op (never frees, even mid-run), and a process's mmaps aren't reclaimed on exit. Fix both safely.

## Architect
Track each PROCESS mmap (linuxabi case 9) as (base, len) — but ONLY non-MAP_FIXED ones. ld.so reserves a region (non-FIXED, tracked) then MAP_FIXEDs segments INTO it; freeing the reservation reclaims the segments, so tracking FIXED too would double-free. munmap (case 11): free+untrack only on EXACT (base,len) match (boot-services free_pages needs exact base+count; partial munmap → no-op, reclaimed in full later). reclaim at amni_linux_run entry frees the prior process's tracked regions via api->sys_munmap.

## Sentinel
free_pages with a wrong base/count corrupts the allocator — that's why case 11 was a no-op. The exact-match rule + non-FIXED-only tracking keep every free precise. Reclaim runs AFTER the prior process is dead and BEFORE the new one runs its code (new image already allocated, distinct) → no overlap. boot_smoke + full qreg + qrg recursive must stay green; the regression catches any double-free crash between commands.

## Scholar
node mmaps the big V8 heap (anonymous, non-FIXED) → the main leak; rg jemalloc arenas likewise. brk heap is smaller; reclaim it too (free ctx->heap_base) if simple. MAP_FIXED (0x10) excluded from tracking.

## Engineer
1. linuxabi.c: g_lx_mt[160] {base,len}, lx_mt_add (dedup by base), lx_mt_del (exact match), amni_linux_reclaim (free all via sys_munmap, clear). 2. case 9: track non-FIXED valid results. 3. case 11: exact free+untrack else no-op. 4. amni_linux_run entry: reclaim prior. 5. VERIFY: re-add rg recursive to qreg → passes after node; memory-pressure (node→node→rg recursive) succeeds.

## Pathfinder
This is a real OS capability (process memory lifecycle) + fixes the after-node slowness. Bundle: working munmap + per-process reclaim + rg-recursive-after-node verified in qreg. If a double-free surfaces, the regression catches it pre-commit → tighten the match rule.

## Verdict
MAJORITY: implement working munmap (exact-match) + per-process mmap reclaim, non-FIXED-only tracking (Architect/Engineer), exact free_pages always (Sentinel/Scholar), verify rg-recursive-after-node in qreg (Pathfinder). Ship + add recursive back to qreg.
