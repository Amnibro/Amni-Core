# Checklist — Serial RX / two-way chat (v2.3.0) — DONE

- [x] Backup `efi_main.c` → `backups/efi_main.c.v2.2.1.bak`
- [x] Add `ser_rx_ready()` (LSR 0x3FD: not 0xFF AND bit0 set)
- [x] Add `ser_rx_poll()`: drain ≤64 bytes from RBR 0x3F8, map CR/LF/BS/ESC/printable → `efi_input_key_t`, push into `kb_buf` ring (`&31`), gated on `gSerialConsole`
- [x] Wire `ser_rx_poll()` into the main loop beside `kb_poll()`
- [x] Gate all diagnostic serial output behind new `gSerialDebug` (default off) — `KEY uc=`, `KS=`, `KB_ENFORCE`, `F=` heartbeat, `CLICK!`
- [x] `bash scripts/build_efi.sh` + `build_all.sh` → BOOTX64.EFI rebuilt + deployed (339968 bytes)
- [x] Boot-test: send `help\r` over TCP serial → full command list returned (PASS)
- [x] Boot-test: `write sc.txt serialchat99\r` then `cat sc.txt\r` → `serialchat99` round-trips (PASS)
- [x] Learned: pace serial input char-by-char (~45 ms) — bulk send overflows 16-byte UART FIFO
- [x] `bash scripts/run_tests.sh` → 5,399 passed, 0 failed
- [x] `scripts/boot_smoke.ps1` → PASS (clean serial, autorun ran ELF+PE+Mach-O)
- [x] Launchers: `scripts/qemu.ps1` (window + chat-log), `scripts/qemu_chat.ps1` + `scripts/qsend.ps1` (Claude drives over serial), `scripts/qserial_chat_test.ps1` (regression)
- [x] changelog.md (2.3.0) + architecture-map.md updated
- [x] Refresh USB D: (AMNI-CORE, 29.3 GB) → v2.3.0; removed sc.txt test artifact
