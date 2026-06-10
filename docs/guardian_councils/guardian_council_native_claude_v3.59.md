# Guardian Council — v3.59.0: more busybox coreutils (find / grep -r / sort / wc)

Broaden native-binary-compat with more real coreutils via the already-staged busybox (dynamic musl). find + grep -r exercise recursive getdents traversal differently from rg; sort/wc exercise read/buffer/stdout paths. Surfaces any remaining ENOSYS gaps for everyday tools.

## Architect
busybox is dynamic-musl (loads via ld.so, already proven). Run `busybox find /rgtree -type f`, `busybox grep -r NEEDLE /rgtree`, `busybox sort` (on a staged file), `busybox wc` — each is a single applet dispatch. Watch the exit-time ENOSYS radar; fix gaps REAL. These reuse getdents64/open/read/write/stat — likely few/no new syscalls, confirming breadth.

## Sentinel
busybox already passes echo+sh+ls; these applets are low-risk (no threads, no namespaces). Bootability untouched. Verify exact expected output (find lists the .txt files, grep -r finds NEEDLE with path, sort orders lines, wc counts). boot_smoke + qreg + qrg stay green.

## Scholar
busybox applets are tiny C; the syscall surface is the same coreutils set. grep -r recurses (getdents); find recurses + stat; sort reads all + qsort + writes; wc reads + counts. If a gap appears it'll be a stat/readdir variant — implement REAL.

## Engineer
1. Stage a sort input (e.g. /sorthay.txt with unsorted lines) in fetch_node.sh if needed. 2. qbbx.ps1 runs the 4 applets + verdict. 3. Run, capture radar. 4. Fix gaps. 5. Verify each applet's correct output. 6. Add the solid ones to qreg.

## Pathfinder
Bundle: find + grep -r + sort + wc verified (4 real coreutils) + any gap closed. This proves broad everyday-tool compat (a real shell environment). If an applet hits a deep blocker, ship the ones that work + scope.

## Verdict
MAJORITY: run the 4 busybox applets (Architect/Engineer/Pathfinder), close any ENOSYS gap real (Scholar), verify exact output + guard regressions (Sentinel). Ship verified applets + add to qreg.
