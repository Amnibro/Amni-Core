# Guardian Council — Syscall red-zone clobber fix (v3.195.0)

**Question:** Why does real libxcb's X11 setup parse as roots_len=0 (a 24-byte hole at setup[8..31]) even though our server writes a byte-correct 124-byte reply and reads return full counts?

**Diagnosis (empirically isolated, not guessed):** A pure-kernel raw-read repro (xcbraw, NO libxcb) reproduced the identical hole. The garbage bytes were SAVED REGISTERS (a stack pointer, a stable libc pointer, a small int). Root cause: our LSTAR syscall entry (linuxabi.c) saved the guest's callee-saved registers into `[rsp-64..rsp-24]` — INSIDE the guest's 128-byte x86-64 red zone. The compiler legitimately placed the server's reply buffer there, so the save clobbered the buffer BEFORE the write handler copied it to the pipe. Confirmed: moving the buffer to BSS (static) made it pass; this is a general bug affecting ANY syscall passing a pointer to red-zone stack data (small buffers like unixsock's just never overlapped).

## Guardians
- **Architect:** The kernel must never write into the guest's red zone. Move the register-save below the 128-byte red zone. Keep the save offset relative to guest_rsp consistent across all coupled sites (the cow2-fork child-launch restores from the same offsets via the copied stack).
- **Sentinel:** CROWN-JEWEL — this is the syscall ABI. Two coupled asm sites (LSTAR entry save/frame/restore + cow2 fork-launch restore). Change them together. Regress HARD: boot, cow2 fork (forkcow3b — uses the launch path), musl+glibc threads, sockets, and the real libxcb handshake.
- **Scholar:** New layout: save rbx/rbp/r12-r15 at `[guest_rsp-136..-176]` (below the -128 red-zone boundary); push the C-frame below that (`subq $192`) so the handler never overlaps the saved regs; restore from the same offsets. This is correct vs. the real Linux ABI (the kernel uses its own stack, never the user red zone) — we approximate by reserving below-red-zone scratch.
- **Engineer:** xcbraw (raw 8/116 read, stack buffers) is the permanent regression for this exact bug; keep it in the suite.
- **Pathfinder:** This single fix unblocks the REAL X11 connection (libxcb roots_len 0→1, xcb handshake complete) AND hardens every syscall — the highest-leverage rung available.

## Verdict
Move the LSTAR register-save below the red zone; update both coupled sites; verify against real libxcb + the full regression set. Done, all green.
