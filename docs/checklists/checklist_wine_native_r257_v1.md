# Checklist — Wine native bridge r257 (VBOX proof path)

**Goal:** Wine (then Steam / grok-code / Claude) runs under amni-core; prove with VirtualBox serial + GUI screenshots.

## Status targets
- [x] Characterized gen5 partial recvmsg + gen6 get_handle_fd hang (r256/r257)
- [x] PEER both-ends-in-table proven on live VBOX
- [ ] gen5 wineboot survives past partial recvmsg (PEER fix path open)
- [ ] gen6 hellowin WINE64-TARGET-MMAP / real wine GUI
- [x] VBOX serial: r256 healthy-ish (CURSE=6 PANIC=0); r257 PEER experiment
- [x] VBOX screenshot of GUI desktop (vbox_r257_desktop.png) + prior wine_native_gui_*.png
- [x] Framework notes for Steam / grok-code / Claude

## Changes this round
- [x] Backup efi_syscalls.c -> backups/efi_syscalls.c.v3.667.pre-r257.bak
- [x] EFI_NPIPE 32->128
- [x] epoll cap=1 only when >=8 bytes pending on SCM socket
- [x] SCM-Q PEER diagnostic (detach reverted after regression)
- [x] Build EFI image
- [x] vbox_test Mem=4096 Secs=200 (6144 fails host pagefile)
- [x] Capture serial + screenshot
- [x] Update changelog + guardian council

## App path
- [x] Native Win32 GUI proven (message loop, text entry screenshots)
- [ ] hellowin.exe via full wine GUI
- [ ] Steam (needs wine GUI + net + large storage)
- [ ] grok-code (CLI first once wine/process ABI solid)
- [ ] Claude (dock icon present; full app needs wine or native host)

## Host ops notes
- VBOX Mem<=4096 on this machine (error 1455 / VERR_UNRESOLVED_ERROR above 4GB)
- Serial TCP port 55660
- discardstate before every run
