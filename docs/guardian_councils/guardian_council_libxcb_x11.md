# Guardian Council — Real libxcb / X11 client on Amni-Core, v3.194.0

**Question:** Graduate the display rung from "named-socket transport" (v3.193) toward a REAL X11 client — no theater (run a real X11 library, not our own bytes).

**Approach (node-arc methodology):** vendor the real Debian `libxcb.so.1` (+`libXau`,`libXdmcp`) into the rootfs; run a real libxcb client; read the ENOSYS/error; fill the real gaps until libxcb talks X11 to a server we run.

## Guardians
- **Architect:** Don't hand-roll X11 bytes (that's the guiproto theater). Link the REAL libxcb and let it speak the protocol. Prove libxcb LOADS+RUNS first (de-risk the 4-deep dynamic graph), then the handshake.
- **Sentinel:** PROTECT-BOOTABILITY. The kernel additions (named-socket abstract namespace, recvmsg/sendmsg over FK_UNIX, FK_UNIX read EAGAIN-on-empty) are additive/semantic; regression boot_smoke + socketpair + named-socket + glibc-thread after each.
- **Scholar:** libxcb needs glibc (Debian build) → the harness is glibc, so it needs glibc pthreads. v3.192 fixed musl threads; CONFIRM glibc threads too (glibcthread now passes — it does). EAGAIN-on-empty is correct socket semantics (0 = EOF; a live empty socket must say try-again) — it's why libxcb polls instead of seeing a false EOF.
- **Engineer:** Steps: (1) xcbprobe — link libxcb, call xcb_connect, observe it run; (2) xcbhand — a pthread X11 server + real libxcb client, complete the setup handshake. The server pre-builds a valid X11 setup-success; libxcb's poll pumps the server thread via efi_sys_poll's g_pump.
- **Pathfinder:** Each sub-rung is independently real: libxcb-loads-and-runs is a genuine Layer-2 lib rung even before the handshake. Bank it; don't block it on the harder handshake.

## Verdict (majority)
Vendor real libxcb; prove loads+runs (DONE, verified: xcbprobe). Push the handshake as far as it goes honestly; if a libxcb-internal parse detail remains, document it precisely and bank the verified rung — never claim the handshake works if libxcb reports otherwise.
