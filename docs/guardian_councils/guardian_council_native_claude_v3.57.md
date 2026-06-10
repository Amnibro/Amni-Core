# Guardian Council — v3.57.0: ripgrep RECURSIVE search (getdents traversal + threads)

v3.55 got rg --version + single-file search. Next: recursive `rg <pat> /rgtree` — rg's core use (and what claude-code uses rg for). Exercises getdents64 directory walking, multi-file open/read/stat, and rayon worker threads via our cooperative scheduler.

## Architect
Stage a small dir tree (/rgtree with subdirs + files, some containing the needle) via fetch_node.sh. Run `rg NEEDLE /rgtree` recursively. rg walks dirs (getdents64), opens/stats each file, spawns rayon threads. Watch the exit-time ENOSYS radar for new syscalls (likely statx/openat variants/thread ones). Static-PIE path, no paging window.

## Sentinel
Bootability untouched. Fix gaps REAL (no stubs). The cooperative scheduler must handle rg's rayon threads without deadlock — if threads block on a futex/poll that never fires, rg hangs; the fatal-signal termination (v3.55) ensures any abort exits + prints the radar. boot_smoke + qreg stay green.

## Scholar
getdents64 already works (busybox ls verified). Recursion adds depth + many opens. rg's walker is parallel (ignore crate + rayon). Likely-needed: statx(332, have), newfstatat(262, have), maybe openat2(437) or faccessat2(439). The radar names exact gaps.

## Engineer
1. Stage /rgtree (a/, b/, sub/, files with+without NEEDLE) in fetch_node.sh. 2. Add recursive search to qrg.ps1 + verdict. 3. Run, capture radar. 4. Fix each gap REAL. 5. Verify rg finds the needle in the right files (path:line output) + exit 0. 6. Add to qreg.

## Pathfinder
Bundle: recursive search verified + any new syscalls implemented. This proves real directory-tree traversal + parallel file processing — a major native-binary-compat capability (it's how a real code tool scans a repo). If a deep thread/deadlock blocker appears, ship what's verified + scope precisely.

## Verdict
MAJORITY: stage a dir tree + run recursive rg (Architect/Engineer/Pathfinder), close ENOSYS gaps real (Scholar), guard bootability + scheduler health (Sentinel). Ship verified recursive-search rung + add to qreg.
