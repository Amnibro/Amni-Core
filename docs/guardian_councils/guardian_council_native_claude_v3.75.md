# Guardian Council — v3.75.0: Linux input via evdev /dev/input/event0

GUI rung 5: a Linux GUI program RECEIVES input (complements /dev/fb0 output). open(/dev/input/event0) → readable evdev fd returning input_event structs.

## Architect
New FK_INPUT fd kind + a kernel ring of input_event structs (24B: timeval@0(16) + type@16(u16) + code@18(u16) + value@20(s32)). open(/dev/input/event0) → FK_INPUT fd; read() drains one-or-more 24B events from the ring. EVIOCGVERSION(0x80044501)→write 0x010001 to arg. For HEADLESS verification (no keypress in QEMU): inject a synthetic seq on open — EV_KEY(1) code KEY_A(30) value 1, then EV_SYN(0) — so inputtest reads+verifies the struct. Live PS2/USB-event routing into the ring (efi_main ps2_*/kb) is the follow-up (needs pumping input during a linux read).

## Sentinel
Additive FK_INPUT kind (existing fds untouched). close no-free (no buffer owned to free; the ring is a static). readable = ring non-empty; non-blocking read returns -EAGAIN(-11) or 0 when empty. boot_smoke/qreg/qrg green. HONEST: this verifies the evdev READ PATH + struct format via a synthetic event; live hardware-input routing is scoped (headless can't test real keypresses anyway).

## Scholar
evdev: read() returns whole input_event structs (24B on x86-64). A real input lib (libinput/SDL) also calls EVIOCGVERSION, EVIOCGNAME(0x81004506+len), EVIOCGBIT(0x80..0x4520+ev), EVIOCGABS — minimal/zeroed returns let it proceed. For inputtest only EVIOCGVERSION + read are essential; add the others minimally so a real lib can open.

## Engineer
1. FK_INPUT kind + static g_inring (32 events) + inring_push(type,code,value). 2. open /dev/input/event0 → FK_INPUT fd + inject synthetic EV_KEY(30,1)+EV_SYN. 3. read FK_INPUT → copy 24B events from ring (min(len/24, avail)). 4. ioctl EVIOCGVERSION→0x010001; EVIOCGNAME→"amni-input"; others→0. 5. readable branch. 6. close no-free. 7. inputtest.c: open → EVIOCGVERSION → read 24B → verify type==1,code==30,value==1 → inputtest-ok-17. Add to qreg.

## Pathfinder
Ship the evdev read path verified by inputtest = the Linux input primitive (a GUI program can read events). Scope: live PS2/USB routing into the ring (pump during read), mouse EV_REL/EV_ABS, multiple event devices, the full ioctl bitmaps. Be honest: read-path + struct verified; live hardware routing next.

## Verdict
MAJORITY: implement FK_INPUT evdev (/dev/input/event0 open + 24B-event read + EVIOCGVERSION + synthetic-event verification) (Architect/Engineer), additive + no-free + EAGAIN-when-empty (Sentinel), minimal ioctls for real-lib compat (Scholar), verified by inputtest (Pathfinder). HONEST: read path verified via synthetic; live PS2/USB routing scoped.
