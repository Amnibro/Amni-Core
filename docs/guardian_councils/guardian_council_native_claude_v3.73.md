# Guardian Council — v3.73.0: minimal in-kernel compositor → FIRST GUI WINDOW

GUI rung 4 + the first VISIBLE milestone. The compositor is kernel-side (owns the GOP framebuffer gG.fb). Build a `compose` shell cmd: a client surface (pixel buffer) → blit to framebuffer → readback-verify. Proves the surface→composite→screen pipeline = the first window.

## Architect
A SURFACE = a W×H BGRA pixel buffer (the shm client-buffer model). Fill it with a window: body color + a title-bar strip + a 1px border. BLIT it to gG.fb at a centered window position with clipping (skip pixels outside W/H). Draw a title string over the bar via the existing kgo_text. SELF-VERIFY by reading back fb pixels at known coords (title-bar far corner = tbar, body center = body, bottom border = border) — the framebuffer is readable memory. Reuse kgo_px/kgo_fill/kgo_text/amni_sub_pack_pixel. Gated `compose` cmd (like pgwin/pgrun) — never in the boot path.

## Sentinel
Bootability: compose is a manual shell cmd, NOT in autorun/boot — boot_smoke untouched. It only writes the framebuffer (already ours post-EBS) + reads it back; no paging/CR3/alloc surgery. Clip every blit to W/H (no OOB framebuffer writes). qreg/suite/qrg unaffected (kernel cmd, no Linux-ABI change). The static surface buffer is BSS (no .efi size bloat).

## Scholar
Real flow: client renders into an shm buffer (v3.72 memfd), passes the fd over the unix socket (v3.71), compositor mmaps + blits. For this in-process demo the kernel fills the surface (same concept) — note that the surface IS the client-buffer shape; wiring a real Linux client's shm buffer through is the multiprocess follow-up (needs CR3-fork + named sockets). software-rendered, no GPU.

## Engineer
1. `compose` cmd in efi_main.c shell dispatch (after pgwin). 2. static surf[400*260]; fill body/title-bar/border. 3. blit clipped to gG.fb at center. 4. kgo_text title. 5. readback 3 coords, compare → print "compose-ok-17" + the verified hex pixel values, else compose-FAIL. 6. qcompose.ps1 runner (send "compose", grep compose-ok-17). VERIFY readback matches + it's visually a window when the maintainer boots USB.

## Pathfinder
Ship the verified surface→framebuffer blit-with-readback = FIRST GUI WINDOW (software). Scope: real Linux-client shm surface over the socket (multiprocess), title-bar buttons/move, multiple windows, damage/redraw, GPU accel. Surface the milestone LOUDLY.

## Verdict
MAJORITY: implement the gated `compose` compositor cmd (surface→clip-blit→framebuffer→pixel-readback-verify) reusing the kgo helpers (Architect/Engineer), boot-path-safe + clipped (Sentinel), software-rendered in-process now with the real-client/multiprocess flow scoped (Scholar/Pathfinder). FIRST GUI WINDOW.
