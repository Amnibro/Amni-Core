# Guardian Council — v3.71.0: AF_UNIX socketpair (rung 2 start) + scope CR3-fork

Planned fork-then-exec, but found the wall: execve replaces the image at its linked vaddr (0x200000); in vfork's SHARED address space the child exec'ing a same-vaddr program OVERWRITES the parent. So general fork+exec needs SEPARATE per-process address spaces (COW/CR3 fork) — a big dedicated piece, scope it. Pivot to the clean verifiable rung-2 start: AF_UNIX socketpair (unix sockets are how GUI clients connect to the display server / pass fds).

## Architect
socketpair(AF_UNIX, SOCK_STREAM, 0, sv[2]) = a bidirectional connected pair. Build on the existing unidirectional pipe machinery (g_pipes ring + FK_PIPE_R/W): a new FK_UNIX fd kind holding TWO pipe slots — write-pipe + read-pipe. fd A: write→p_ab, read←p_ba; fd B: write→p_ba, read←p_ab. Reuse pipe_idx for the write slot + evcount for the read slot (unused field for this kind). Verifiable in ONE process (no fork): write on sv[0], read on sv[1], and reverse.

## Sentinel
Additive: a new fd kind + new case 53 + FK_UNIX branches in read/write/readable/writable/close. Existing kinds (FILE/PIPE/SOCKET/RANDOM/EVENTFD/...) untouched → no regression. boot_smoke + full qreg + qrg stay green. Don't break the working binaries.

## Scholar
Wayland/X11 clients connect to a NAMED unix socket (path) via socket+connect; socketpair is the pre-connected-pair subset (used for fd-passing channels, libwayland's internal pair, many libs). socketpair is the foundation + immediately useful; NAMED AF_UNIX (bind/listen/accept/connect-by-path over a name registry) is rung 2b — same buffer machinery, scope next.

## Engineer
1. FK_UNIX kind + efi_sys_socketpair (alloc 2 pipe slots + 2 fds cross-wired) + api->sys_socketpair. 2. read/write/readable/writable/close: FK_UNIX branches (write→g_pipes[pipe_idx], read←g_pipes[evcount]). 3. linuxabi case 53. 4. programs/sockpairtest.c (socketpair → write "ping-17" sv[0] → read sv[1]=="ping-17"; write "pong-17" sv[1] → read sv[0]=="pong-17" → print "sockpair-ok-17"). Add to qreg.

## Pathfinder
Ship socketpair verified by sockpairtest = real rung-2 start (bidirectional local IPC, the display-socket foundation). Scope CR3-fork (unlocks general fork + fork-then-exec) + named AF_UNIX as the next focused pieces. Honest, safe, verifiable.

## Verdict
MAJORITY: implement AF_UNIX socketpair on the pipe machinery (Architect/Engineer), additive + non-regressing (Sentinel), verified by sockpairtest (Pathfinder); scope CR3-fork + named AF_UNIX (Scholar). Pivot from fork+exec (needs CR3-fork) documented honestly.
