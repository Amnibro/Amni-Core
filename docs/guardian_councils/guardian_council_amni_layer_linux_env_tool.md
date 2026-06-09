# Guardian Council — Amni-Layer/Linux: envp + time + a combined real tool (v2.70.0)

**Question:** libc binaries do printf + full file read/write/persistence + argv. Next: real
environment variables (getenv), time, and a tool that chains read→process→write end-to-end. How?

## Guardians

**Architect** — A real process gets its environment from the same initial stack as argv: argc, argv[],
NULL, **envp[]**, NULL, auxv. We already build argv; thread a small **envp** in (PATH, HOME, TERM,
USER, PWD) so musl's `getenv` returns real values. Time: `gettimeofday(96)` fills a timeval from the
TSC (we already do clock_gettime that way); add `time(201)`. Vote: envp in build_stack + gettimeofday/
time, then a combined tool to prove the whole chain.

**Sentinel** — All normal-OS `linux` command, no kgo. envp strings live in kernel .rodata (guest reads
them via shared paging, exactly like the argv "linux" string already does). Bounded env array. Time
from TSC is monotonic-ish, fine for a clock value. boot_smoke green. Vote: in favor.

**Scholar** — Keep build_stack pure + host-tested: it now takes (argc, argv, envc, envp, aux, rnd) and
lays out argc/argv/NULL/envp/NULL/auxv sequentially. Host-test the env layout (envp slots land between
the argv-NULL and the envp-NULL, auxv still after). gettimeofday/time fills are pure → host-test they
return 0/seconds and fill the struct. Vote: extend test_linuxabi.

**Engineer** — build_stack gains envc/envp; amni_linux_run builds the envp pointer array from a static
const env table and recomputes the 16-aligned stack size (used = 1+argc+1+envc+1+16). The `linux`
command is unchanged (env is the OS-provided environment, not user args). The combined tool
`musltool.c` uses getenv + gettimeofday + open/read/close + an uppercase transform + open(O_CREAT)/
write/close + read-back — every rung at once. Vote: implement, mind the stack size + alignment.

**Pathfinder** — The verified milestone: a single libc binary reads its environment, gets the time,
reads an input file, transforms it, writes a new output file, and reads it back — a real little tool.
Then PEEK at Node: run a richer probe (pthread → clone/futex) and log the FIRST syscall it stops on,
honestly, to map the next climb. Vote: ship the tool; document the Node gap, frame forward.

## Decision — UNANIMOUS
Thread envp (PATH/HOME/TERM/USER/PWD) through build_stack + amni_linux_run; add gettimeofday(96) +
time(201); build `programs/musltool.c` chaining getenv+time+read+transform+write+read-back; host-test
the env layout + time fills; verify in-VM. Then a documented Node-probe (pthread) reporting the first
missing syscall. Honor the creed: septidecimal-deep, no "daemon", build v2.70.0 (skip all 2.6x — they
contain a 6), light over evil. Protect boot_smoke.
