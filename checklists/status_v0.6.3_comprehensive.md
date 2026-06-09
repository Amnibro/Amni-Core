# Amni-Core v0.6.3 Comprehensive Status Checklist
**Date: 2026-03-07 | Full Shell + Process Table + Custom Wallpaper**

---

## WORKING (Confirmed)

### Input — Mouse
- [x] VMMDev PCI driver (0x80EE:0xCAFE) — absolute mouse positioning
- [x] Cursor tracks physical mouse movement in VBox GUI
- [x] ps2_mouse_init() aux trigger for VMMDev integration
- [x] VMMDev ReportGuestInfo + SetMouseFeatures handshake
- [x] Mouse coordinate scaling (0-65535 → screen resolution)
- [x] **Double-click detection** — timer-based (30-frame window, 12px tolerance)
- [x] **Scroll wheel** — read via SimplePointer rz axis, consumed by terminal/notepad/file browser
- [x] **Single-click opens desktop icons** — no double-click required (VM-friendly)

### Input — Keyboard
- [x] kb_init() — clears i8042 config bit 4, re-enables keyboard port
- [x] kb_enforce() — periodic re-enable every 60 frames
- [x] kb_poll() — direct PS/2 scan set 1 decode with ring buffer
- [x] UEFI read_key_stroke fallback (paravirtual path)
- [x] Shift key support (uppercase letters, symbols)
- [x] E0 prefix handling (arrow keys, Home/End/PgUp/PgDn/Delete)
- [x] Full ASCII: a-z, 0-9, punctuation, space, enter, backspace, tab
- [x] F1-F12 function keys
- [x] Virtual clicks: F9=left click, F10=right click, Enter/Space=left click
- [x] **Extended keyboard protocol** (gInEx) — reads shift_state for modifier keys
- [x] **Alt+F4** — close focused window
- [x] **Ctrl+C** — cancel/copy
- [x] **Ctrl+V** — paste from clipboard
- [x] **Ctrl+S** — save notepad file
- [x] **Ctrl+L** — clear terminal
- [x] **Ctrl+F** — find in notepad
- [x] **Alt+Tab** — cycle window focus
- [x] **F11** — minimize all / show desktop
- [x] **Caps Lock** tracking
- [x] **Key repeat** — hold-to-repeat after delay

### Window Management
- [x] Open windows from Start menu, desktop icons, F1-F8 hotkeys, context menu
- [x] Close windows (X button, ESC, or Alt+F4)
- [x] Minimize windows (taskbar restore, _ button)
- [x] Maximize / restore toggle (button or drag to top edge)
- [x] Window dragging (titlebar)
- [x] Window resizing (bottom-right corner with diagonal grip lines)
- [x] Z-order / bring-to-front on click
- [x] Focus tracking (highlighted titlebar + focus glow effect)
- [x] Tab key cycles focus between windows
- [x] Taskbar shows running windows
- [x] Up to 16 simultaneous windows
- [x] **Window snapping** — drag to left edge = left half, right edge = right half, top = maximize
- [x] **Drop shadow** — toggleable via Settings
- [x] **Window open/close animations** — scaling rectangle effect
- [x] **Dialog boxes** — alert + confirm with button handling

### Desktop
- [x] Procedural wallpaper (deep space + nebula + stars) with animated particles
- [x] **Custom wallpaper from file** — PPM/BMP loaded from EFI filesystem, scaled to screen
- [x] Taskbar with Start button
- [x] Start menu (10 app entries with colored dots)
- [x] Right-click context menu (Terminal, SysInfo, Files, Settings, Refresh)
- [x] Desktop icons (left side, 10 apps)
- [x] Clock display in taskbar (from UEFI RTC) — toggleable via Settings
- [x] **Toast notifications** — bottom-right popup messages, auto-expire ~3s
- [x] **System tray** — FS indicator, Caps Lock, window count, date
- [x] **Tooltips** — hover over icons for name display

### Apps — Working (10 total)
- [x] **Terminal**: 96 commands, tab completion, command history, cursor movement, scroll wheel scrollback, colored prompt, pipes, redirects, env vars, aliases
- [x] **Notepad**: text input, scrolling, Ctrl+S save, Ctrl+F find with highlight, line numbers toggle, file open from browser
- [x] **Calculator**: digit entry, display, +, -, *, / operators, C clear, = evaluate
- [x] **System Info**: OS version, arch, firmware, real RAM, GOP display, dynamic driver count, test count
- [x] **File Browser**: dual-mode (real EFI FAT32 + virtual), directory navigation, click files to open in Notepad, toggle button, scroll wheel
- [x] **Benchmark**: horizontal progress bars with labels, memory bandwidth test
- [x] **Settings**: theme selection (3 themes), checkboxes (clock, shadows, logging, line numbers), wallpaper section, version display
- [x] **Task Manager**: running windows list, close buttons, real memory bar with percentage, uptime, event log
- [x] **Image Viewer**: PPM (P3/P6) and BMP (24-bit) loading, zoom in/out, checkerboard placeholder
- [x] **Device Manager**: real PCI device enumeration (vendor:device, class, vendor name), USB device detection

### Terminal Commands (96 total)
**System:** help, info, mem, gpu, drivers, net, fs, bench, ver, clear, date, uptime, ps, reboot, shutdown, whoami, hostname, uname, arch, id, tty, logname, dmesg, mount, df, lsof, procs
**Files:** ls, cat, hex, type, head, tail, touch, write, rm, del, mv, cp, diff, find, wc, count, strings, sha256, tree, stat, uniq, cut, paste, base64, tac
**Text:** echo, grep, sort, rev, yes, factor, color, tr, fold, printf, basename, dirname
**Shell:** run, alias, unalias, aliases, env, set, export, sh, source, sleep, pwd, cd, history, calc, theme, wallpaper, kill, top, free, view, pci, about, neofetch, screenfetch, cls, replace, seq, which, true, false, lsof

### Shell Features
- [x] **Pipe support** — `cmd | grep`, `cmd | sort`, `cmd | wc`
- [x] **Output redirection** — `cmd > file`
- [x] **Environment variables** — `$VAR` expansion, `set KEY=VALUE`, `env`
- [x] **Shell scripting** — `sh <file>` line-by-line execution
- [x] **Command aliases** — `alias name=cmd`, `unalias`, `aliases`
- [x] **Colored prompt** — `root@amni:/>`
- [x] **Tab completion** — 96 commands
- [x] **Command history** — up/down arrows

### Process Management
- [x] **Process table** — tracks launched ELF binaries with PID, state, memory usage
- [x] **PID assignment** — auto-incrementing from PID 100
- [x] **`ps` command** — shows kernel, GUI windows, and ELF processes with color-coded state
- [x] **`procs` command** — detailed ELF process history
- [x] **`kill` command** — close windows by index

### ELF Binary Execution
- [x] Static ELF64 x86_64 loading from EFI FAT32 partition
- [x] PT_LOAD segment mapping with BSS zeroing
- [x] PIE relocation support (R_X86_64_RELATIVE)
- [x] amni_kernel_api_t function pointer table passed to binaries
- [x] setjmp/longjmp execution engine for safe return
- [x] Syscalls: sys_write, sys_read, sys_exit, sys_mmap, sys_munmap, sys_brk
- [x] Process table integration (PID shown on launch)

### Clipboard
- [x] **Ctrl+C** — copy in notepad (all text or selection)
- [x] **Ctrl+V** — paste into notepad or terminal
- [x] **2KB clipboard buffer** — shared between apps

### File System
- [x] EFI Simple File System Protocol (FAT32 on boot partition)
- [x] File read, write/create, directory listing, delete
- [x] File browser wired to real EFI filesystem
- [x] Terminal commands wired to real filesystem
- [x] SHA-256 hashing of files

### Crypto / Security
- [x] SHAKE-256 (Keccak sponge)
- [x] Reffelt-256 SPN block cipher
- [x] Quantum-resistant key orchestration (qcrypto)
- [x] SHA-256 secure boot verification + file hashing command
- [x] ASLR with Keccak PRNG

### Visual Effects
- [x] Window drop shadows (toggleable)
- [x] Window focus glow (2px outer border)
- [x] Resize grip (diagonal lines)
- [x] Animated wallpaper with particle system
- [x] Custom wallpaper from file (PPM/BMP, scaled)
- [x] Compositor pipeline (anim, effects, particles, wallpaper layers)
- [x] Window open/close animations
- [x] 3 color themes (Dark Space, Ocean Blue, Forest Green)

### Build / Deploy
- [x] Clang 21 + lld-link cross-compilation → BOOTX64.EFI (344KB)
- [x] FAT16 disk image builder (make_efi_disk.py)
- [x] VirtualBox VM provisioning (setup_vbox.bat)
- [x] 804 unit tests passing (host mode)
- [x] Test program build scripts (programs/build.sh)

### System
- [x] Serial debug (COM1 → file)
- [x] WaitForEvent timer-based main loop (~60fps)
- [x] UEFI boot sequence with progress bars
- [x] GOP framebuffer double-buffered rendering
- [x] Event log ring buffer (32 entries, timestamped)
- [x] Base-17 debug overlay on screen
- [x] Memory probing via UEFI memory map
- [x] Watchdog timer disabled
- [x] UEFI RuntimeServices.ResetSystem for reboot/shutdown

---

## PARTIALLY WORKING / KNOWN LIMITATIONS

### Input — Mouse
- [ ] Physical mouse buttons not readable in VBox — VMMDev provides position only; relies on keyboard virtual clicks (F9/F10) and UEFI SimplePointer for button state
- [ ] No drag-and-drop for desktop icons

### Input — Keyboard
- [ ] No numpad support

### Calculator
- [ ] Integer-only math — no floating-point
- [ ] No decimal point button
- [ ] No negative number input
- [ ] No order-of-operations (left-to-right only)

### Context Menu
- [ ] Right-click only works on empty desktop (not on windows, taskbar, or icons)

---

## REMAINING GAPS

### Core Architecture
- [ ] **Not GPU-first** — all rendering is CPU-side via UEFI GOP; no GPU command submission
- [ ] No real process isolation / memory protection (everything ring 0)
- [ ] No background process execution (ELF runs synchronously)
- [ ] No multi-threading / async task scheduling
- [ ] No dynamic linking for loaded binaries

### Networking
- [ ] No actual network stack wired to hardware
- [ ] SNP detection works but no data transfer
- [ ] No HTTP/curl functionality

### UI / UX Gaps
- [ ] 8x8 bitmap font only — no scalable fonts
- [ ] No on-screen keyboard
- [ ] No multi-monitor support
- [ ] No text selection in notepad (full copy only)
- [ ] No syntax highlighting

### Missing from v1.0 Vision
- [ ] GPU command submission (PM4/SDMA ring buffers)
- [ ] GPU-accelerated framebuffer compositing
- [ ] GPU compute shaders
- [ ] VRAM management
- [ ] Vulkan ICD integration

---

## ROADMAP COMPLETION STATUS

### v0.6.0 "Shell Power" — COMPLETE ✓
- [x] ANSI color codes
- [x] Pipe support
- [x] Output redirection
- [x] Environment variables
- [x] Shell scripting
- [x] grep, wc, sort
- [x] Clipboard (Ctrl+C/V)

### v0.7.0 "Multi-Process" — MOSTLY DONE
- [x] `kill` command
- [x] Process table with PIDs
- [x] Real memory tracking in Task Manager
- [ ] Background process execution (blocked: UEFI is single-threaded)
- [ ] Inter-process communication
- [ ] Process priority / scheduling

### v0.8.0 "Modern UI" — MOSTLY DONE
- [x] Window animations (open/close)
- [x] Dialog boxes (alert + confirm)
- [x] Clipboard integration (Ctrl+C/V)
- [x] Image viewer (PPM + BMP)
- [x] System tray with status icons
- [x] Desktop wallpaper from file
- [ ] Anti-aliased / larger fonts
- [ ] File picker dialog

### v0.9.0 "Connected" — PARTIALLY DONE
- [x] Real PCI device enumeration
- [x] Device Manager app (PCI + USB)
- [ ] Network stack wired to real NIC
- [ ] HTTP client / curl command
- [ ] DNS resolution

### v1.0.0 "GPU-First" — NOT STARTED
- [ ] GPU command submission
- [ ] GPU-accelerated compositing
- [ ] GPU compute shaders
- [ ] VRAM management
- [ ] Vulkan ICD integration

---

## Architecture Summary

```
BOOTX64.EFI (344KB)
├── efi_main.c      — main loop, UI, terminal (96 cmds), 10 apps, process table
├── gfx.c           — framebuffer rendering, windows, taskbar, menus, system tray
├── string_efi.c    — freestanding string library
├── efi_file.c      — EFI Simple File System (read/write/list/delete)
├── loader.c        — binary format detection
├── loader_elf.c    — ELF64 parser + loader with relocation
├── loader_pe.c     — PE parser (metadata only)
├── loader_macho.c  — Mach-O parser (metadata only)
├── exec.c          — setjmp/longjmp execution engine
├── efi_syscalls.c  — syscall implementations (write/read/exit/mmap/brk)
├── crypto.c        — SHA-256
├── keccak.c        — SHAKE-256 / Keccak sponge
├── reffelt.c       — Reffelt-256 SPN cipher
├── qcrypto.c       — quantum-resistant key orchestration
├── anim.c          — animation system
├── effects.c       — visual effects
├── particles.c     — particle system
├── wallpaper.c     — procedural wallpaper
└── compositor.c    — compositor pipeline
```

### Host Test Suite (804 tests)
```
test_kernel.c + 53 source files
├── Kernel: gpu_mem, process, scheduler, sync, interrupts, syscalls, ...
├── Drivers: registry, vendor, update, diag, audio, network, storage, USB, NVMe
├── Filesystem: gpufs, gpufs_journal
├── Networking: netstack, ip, tcp, arp, dns, http
├── Security: sandbox, secure_boot, aslr, crypto, keccak, reffelt, qcrypto
├── Loaders: loader, loader_elf, loader_pe, loader_macho
└── Exec: exec engine, setjmp/longjmp
```
