# Checklist — Serial console + verified-usable shell (v2.2.0) — COMPLETE

- [x] Backups: efi_main.c.v2.1.9.bak, efi_syscalls.c.v2.1.9.bak
- [x] efi_main.c: term_putc mirrors char stream to COM1 (ser_putc), gated by gSerialConsole (default 1)
- [x] efi_syscalls.c: efi_sys_write uses term_putc (mirrors) when term set, else ser_putc — kills the doubled program output
- [x] Confirmed binary shrink (442880->341504) is benign de-inlining of term_putc (revert restored size; clean boot)
- [x] Build EFI clean; boot_smoke PASS (filesystem mounted, autorun 4 ran, 0 panics)
- [x] VERIFIED shell on live OS via serial: write greet.txt amnipersist123 -> cat greet.txt -> "amnipersist123" round-trips
- [x] VERIFIED: ls -> lists hello.elf; help -> shows command list (run)
- [x] Typing still clean (v2.1.9 dedup intact); autorun program output single
- [x] Full suite 5399/0; focused tests all PASS
- [x] boot_exec_test.ps1: -CmdSeq ";;"-delimited multi-command support
- [x] changelog v2.2.0 + architecture-map + version bump
- [ ] Refresh USB D: if present
- [ ] Low priority next: truncate-on-shrink in amni_efi_file_write (now serial-verifiable via write short over long + cat)
