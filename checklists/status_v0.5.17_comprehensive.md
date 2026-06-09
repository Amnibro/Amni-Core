# Amni-Core v0.5.17 Comprehensive Status Checklist
**Date: 2026-03-05 | Post-Runtime + UI Overhaul Release**

---

## WORKING (Confirmed)

### Input — Mouse
- [x] VMMDev PCI driver (0x80EE:0xCAFE) — absolute mouse positioning
- [x] Cursor tracks physical mouse movement in VBox GUI
- [x] ps2_mouse_init() aux trigger for VMMDev integration
- [x] VMMDev ReportGuestInfo + SetMouseFeatures handshake
- [x] Mouse coordinate scaling (0-65535 → screen resolution)
- [x] **Double-click detection** — timer-based (15-frame window, 8px tolerance)
- [x] **Scroll wheel** — read via SimplePointer rz axis, consumed by terminal/notepad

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
- [x] **Ctrl+C** — cancel terminal command
- [x] **Ctrl+S** — save notepad file
- [x] **Ctrl+L** — clear terminal
- [x] **Alt+Tab** — cycle window focus (via Tab key)

### Input — Clicks
- [x] Single left click — confirmed via serial log
- [x] Single right click — opens context menu on desktop
- [x] Click detection: ml_click / mr_click edge detection
- [x] **Double-click on desktop icons** — opens app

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

### Desktop
- [x] Procedural wallpaper (deep space + nebula + stars) with animated particles
- [x] Taskbar with Start button
- [x] Start menu (8 app entries)
- [x] Right-click context menu (Terminal, SysInfo, Files, Settings, Refresh)
- [x] Desktop icons (left side, 8 apps)
- [x] Clock display in taskbar (from UEFI RTC) — toggleable via Settings
- [x] **Toast notifications** — bottom-right popup messages, auto-expire ~3s

### Apps — Working
- [x] **Terminal**: 25 commands, tab completion, command history (up/down), cursor movement (left/right), scroll wheel scrollback
- [x] **Notepad**: text input, scrolling, file open from browser, Ctrl+S save to EFI filesystem
- [x] Calculator: digit entry, display, +, -, *, / operators, C clear, = evaluate
- [x] System Info: OS version, arch, firmware, RAM, GPU, resolution, drivers, test count (804)
- [x] **File Browser**: dual-mode (real EFI FAT32 + virtual), directory navigation, click files to open in Notepad, toggle button
- [x] Benchmark: integer benchmark with bar chart visualization
- [x] **Settings**: interactive checkboxes (show clock, drop shadows, event logging), correct version (v0.5.17)
- [x] Task Manager: running windows list, close buttons, memory, uptime, event log

### Terminal Commands (25 total)
- [x] `help` — list commands and shortcuts
- [x] `info` — system info
- [x] `mem` — memory map from UEFI
- [x] `gpu` — GPU/display info
- [x] `drivers` / `drv` — driver status
- [x] `net` — network info
- [x] `fs` — filesystem info (real EFI FAT32 when available)
- [x] `bench` — integer benchmark
- [x] `ver` — version
- [x] `clear` — clear terminal
- [x] `date` — current date/time from RTC
- [x] `uptime` — frame count uptime
- [x] `ps` — list open windows/processes
- [x] `echo <text>` — print text
- [x] `run <file>` — load and execute ELF binary from \EFI\amni\programs\
- [x] `ls` — list files in \EFI\amni\programs\
- [x] `cat <file>` — display file contents (text, up to 4KB)
- [x] `hex <file>` — hexdump with address/hex/ASCII columns (up to 512 bytes)
- [x] `touch <file>` — create empty file
- [x] `write <file> <text>` — write text to file
- [x] `reboot` — UEFI cold reset via RuntimeServices.ResetSystem
- [x] `shutdown` / `poweroff` — UEFI shutdown
- [x] `whoami` — prints "root"
- [x] `hostname` — prints "amni-core"

### ELF Binary Execution
- [x] Static ELF64 x86_64 loading from EFI FAT32 partition
- [x] PT_LOAD segment mapping with BSS zeroing
- [x] PIE relocation support (R_X86_64_RELATIVE)
- [x] amni_kernel_api_t function pointer table passed to binaries
- [x] setjmp/longjmp execution engine for safe return
- [x] Syscalls: sys_write (terminal output), sys_read (keyboard), sys_exit, sys_mmap, sys_munmap, sys_brk
- [x] `run hello.elf` → loads, executes, displays output, shows exit code

### File System
- [x] EFI Simple File System Protocol (FAT32 on boot partition)
- [x] File read (amni_efi_file_read)
- [x] File write/create (amni_efi_file_write)
- [x] Directory listing (amni_efi_file_list)
- [x] File browser wired to real EFI filesystem
- [x] Terminal commands wired to real filesystem (ls, cat, hex, run, touch, write)

### Crypto / Security
- [x] SHAKE-256 (Keccak sponge)
- [x] Reffelt-256 SPN block cipher
- [x] Quantum-resistant key orchestration (qcrypto)
- [x] SHA-256 secure boot verification
- [x] ASLR with Keccak PRNG

### Visual Effects
- [x] Window drop shadows (toggleable)
- [x] Window focus glow (2px outer border)
- [x] Resize grip (diagonal lines)
- [x] Animated wallpaper with particle system
- [x] Compositor pipeline (anim, effects, particles, wallpaper layers)

### Build / Deploy
- [x] Clang 21 + lld-link cross-compilation → BOOTX64.EFI (159KB)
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
- [ ] Caps Lock not tracked (only shift toggles case)
- [ ] No key repeat (hold-to-repeat)
- [ ] No numpad support

### Calculator
- [ ] Integer-only math — `27 / 7` = `3` (truncates). No floating-point.
- [ ] No decimal point button
- [ ] No negative number input
- [ ] No order-of-operations (left-to-right only)

### Terminal
- [ ] No pipe / redirect support (`|`, `>`, `<`)
- [ ] No scripting / shell language
- [ ] No environment variables / variable expansion
- [ ] Output is static text for some commands (gpu, drivers, net)
- [ ] No ANSI color escape codes

### Context Menu
- [ ] Right-click only works on empty desktop (not on windows, taskbar, or icons)
- [ ] "Refresh" option doesn't visibly do anything

---

## MISSING FEATURES (Not Implemented)

### Core Architecture
- [ ] **Not GPU-first** — all rendering is CPU-side via UEFI GOP; no GPU command submission
- [ ] No GPU compute pipeline (PM4 ring buffer exists in Phase 1 sim only)
- [ ] No real process isolation / memory protection
- [ ] No actual networking (Terminal `net` shows static text)
- [ ] No actual driver model (Terminal `drivers` shows static text)
- [ ] No multi-threading / async task scheduling in UEFI environment
- [ ] No dynamic linking for loaded binaries

### Missing Apps
- [ ] Web Browser
- [ ] Device Manager (PCI/USB enumeration UI)
- [ ] Image Viewer
- [ ] System Monitor (CPU/GPU usage graphs)
- [ ] Package Manager
- [ ] Advanced Text Editor (select/copy/paste, syntax highlighting)

### UI / UX Gaps
- [ ] 8x8 bitmap font only — no scalable fonts
- [ ] No clipboard (copy/paste between apps)
- [ ] No on-screen keyboard
- [ ] No tooltips on hover
- [ ] No dialog boxes (confirm close, error messages)
- [ ] No multi-monitor support
- [ ] No window minimize-all / show desktop
- [ ] Start menu items have no icons (text only)

### File Browser Limitations
- [ ] Cannot rename/delete files
- [ ] No search functionality
- [ ] No file properties dialog

### Task Manager Limitations
- [ ] No CPU/GPU usage percentages or graphs
- [ ] No per-process memory tracking

---

## FIXED SINCE v0.5.15

Items from the v0.5.15 "BROKEN" and "MISSING" lists that are now resolved:

- [x] ~~Double-click not implemented~~ → timer-based detection added
- [x] ~~No mouse wheel / scroll support~~ → SimplePointer rz axis, terminal/notepad scroll
- [x] ~~Ctrl/Alt modifiers not detected~~ → Extended keyboard protocol (gInEx), shift_state
- [x] ~~Settings checkboxes are decorative~~ → now toggle clock/shadows/logging
- [x] ~~Settings version hardcoded to v0.5.4~~ → updated to v0.5.17
- [x] ~~No window snap (drag to edge)~~ → left/right/top snapping
- [x] ~~No notification system / toast messages~~ → toast notification system
- [x] ~~No scrollbars in app content~~ → terminal and notepad scrollback with scrollbar
- [x] ~~Terminal has no scroll-back history~~ → scroll wheel + scroll_off
- [x] ~~No system-wide keyboard shortcuts~~ → Alt+F4, Ctrl+C/S/L
- [x] ~~No tab-complete~~ → tab completion for all 25 commands
- [x] ~~No command history~~ → up/down arrow history (was already in v0.5.15)
- [x] ~~File Browser shows hardcoded mock directories~~ → wired to real EFI FAT32
- [x] ~~Cannot open files~~ → click file in browser → opens in Notepad
- [x] ~~Notepad has no save/load~~ → Ctrl+S save, file browser open
- [x] ~~Cannot create files~~ → `touch` and `write` commands
- [x] ~~No actual filesystem~~ → EFI Simple File System Protocol (FAT32)
- [x] ~~SysInfo shows "Tests: 162 passed"~~ → updated to 804
- [x] ~~Terminal `fs` shows mock GPUFS~~ → shows real EFI FAT32 listing when available
- [x] ~~No window shadows~~ → drop shadows with Settings toggle

---

## HARDCODED / STALE VALUES (Remaining)

- [ ] SysInfo "GPU: VGPU (QEMU VGA)" — should detect actual display adapter
- [ ] SysInfo "Scheduler: GPU-first preemptive" — not actually implemented
- [ ] SysInfo "Drivers: 8 loaded (all OK)" — static text
- [ ] Terminal `gpu` shows "RDNA3 VGPU" / "Wave64" — fantasy
- [ ] Terminal `drivers` lists fabricated driver names
- [ ] Terminal `net` shows "interface: vnet0" / "DHCP active" — no network
- [ ] Boot progress bars run on timers, not actual init progress
- [ ] Benchmark bar chart uses static simulated data

---

## ROADMAP — Next Milestones

### v0.6.0 — "Shell Power"
- [ ] ANSI color codes in terminal output
- [ ] Pipe support (`cmd1 | cmd2`)
- [ ] Output redirection (`cmd > file`)
- [ ] Environment variables (`set`, `$VAR` expansion)
- [ ] Shell scripting (`.sh` file execution)
- [ ] `grep`, `wc`, `sort` built-in commands
- [ ] Clipboard (copy/paste between apps)

### v0.7.0 — "Multi-Process"
- [ ] Background process execution (`run hello.elf &`)
- [ ] Process table with PIDs
- [ ] `kill` command
- [ ] Inter-process communication (shared memory or pipes)
- [ ] Real CPU/memory usage tracking in Task Manager
- [ ] Process priority / scheduling

### v0.8.0 — "Modern UI"
- [ ] Anti-aliased text rendering (larger font options)
- [ ] Window animations (open/close/minimize transitions)
- [ ] Dialog boxes (confirm, alert, file picker)
- [ ] Clipboard integration (Ctrl+C/V in notepad)
- [ ] Image viewer app (PPM/BMP from filesystem)
- [ ] System tray with status icons
- [ ] Desktop wallpaper from file

### v0.9.0 — "Connected"
- [ ] Real PCI device enumeration and display
- [ ] Device Manager app
- [ ] Network stack wired to real NIC (if available)
- [ ] HTTP client (terminal `curl` command)
- [ ] DNS resolution

### v1.0.0 — "GPU-First"
- [ ] GPU command submission (PM4/SDMA ring buffers)
- [ ] GPU-accelerated framebuffer compositing
- [ ] GPU compute shaders for effects/rendering
- [ ] VRAM management
- [ ] Vulkan ICD integration

---

## Architecture Summary

```
BOOTX64.EFI (159KB)
├── efi_main.c      — main loop, UI, terminal, 25 commands, apps
├── gfx.c           — framebuffer rendering, windows, taskbar, menus
├── string_efi.c    — freestanding string library
├── efi_file.c      — EFI Simple File System (read/write/list)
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

---

## NOTES
- VirtualBox config: `--firmware efi64 --mouse usbtablet --keyboard ps2 --graphicscontroller vboxsvga`
- Keyboard fix: UEFI firmware sets i8042 config byte to 0xFA (bit 4=keyboard disabled). kb_init clears it, kb_enforce re-enables every 60 frames.
- VMMDev mouse gives position only; AbsolutePointer returns NOT_READY for buttons. All clicks are virtual via keyboard or SimplePointer.
- The hybrid keyboard approach (kb_poll + UEFI fallback) works because UEFI consumes port 0x60 data via timer callbacks.
- EFI binary execution: ring 0, single address space, identity-mapped. No paging/isolation.
- File operations target the EFI boot partition (FAT32). Programs stored in \EFI\amni\programs\.
