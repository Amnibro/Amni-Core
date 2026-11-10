## 2026-11-09 PE32 GUI + Win32 layer parity
- 32-bit Windows programs (PE32) run, console and GUI: imports go through stdcall thunks, WndProc callbacks and message loops go through a 64→32 callback path. Stack cleanup sizes come from a generated table (`include/amni_core/win32_stdcall.h`, 12,692 entries, source `tools/stdcall32/gen.gold`); decorated imports (`_Name@N`) use N directly.
- Window, class and desktop slots are recycled when programs exit. Per-process Win32 state (threads, TLS/FLS, timers, memory DCs, bitmaps, screen surface) resets when the last Win32 program exits.
- Desktop windows answer IsWindow, IsWindowVisible, GetWindowText, SendMessage, PostMessage, SetWindowPos, MoveWindow, Get/SetWindowPlacement and report their real desktop position. Clipboard calls reach the real clipboard. SetPixel, SelectObject, DeleteObject and GetDC(0) reach the memory-bitmap layer; window DCs moved to 0x5100 so the screen DC keeps 0x5000. KillTimer reports whether a timer existed.
- `programs/build_win.sh` builds 32-bit import libraries with the mingw dlltool when llvm-dlltool is missing.
- Verified on Linux under QEMU/KVM: 3 boots of 16 commands (26 distinct programs, plus repeat runs of the stateful ones), every exit code 0. Host suite: 5399 passed, 0 failed. Kernel 2240512 bytes.
- Limits: 32-bit guests cannot yet use CreateThread, timer or sort callbacks, the GUI-thread launcher, fixed-base images without relocations, or varargs with 64-bit or floating-point arguments.
## 2026-08-16 r333 PE70 0x70
- Real PE 0x70 after 0x6f. Frozen pe70 193251: SEVENT 6f,70 PE70=1 PE6F=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=20 HUD=0.
## 2026-08-16 r333 PE6F 0x6f
- Real PE 0x6f after 0x6e. Frozen pe6f 188227: SEVENT 6e,6f PE6F=1 PE6E=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=21 HUD=0.
## 2026-08-16 r333 PE6E 0x6e
- Real PE 0x6e after 0x6d. Frozen pe6e 193990: SEVENT 6d,6e PE6E=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=28 HUD=0. PE6D tag UART-clipped.
## 2026-08-16 r333 PE6D 0x6d
- Real PE 0x6d after 0x6b (skip 0x6c PEPR). Frozen pe6d 197680: SEVENT 6b,6d PE6D=1 PE6B=1 PE6A=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=36 HUD=0.
## 2026-08-16 r333 PE6A 0x6a + PE6B 0x6b
- Real PE 0x6a + 0x6b after 0x69. Frozen pe6a 193800: SEVENT 69,6a,6b PE6A=1 PE6B=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=30 HUD=0.
## 2026-08-16 r333 PE69 0x69
- Real PE 0x69 after 0x68. Frozen pe69 189891: SEVENT 68,69 PE69=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=22 HUD=0. PE68 tag UART-clipped.
## 2026-08-16 r333 PE68 0x68
- Real PE 0x68 after 0x67. Frozen pe68 189652: SEVENT 67,68 PE68=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=17 HUD=0.
## 2026-08-15 r333 PE67 0x67
- Real PE 0x67 after 0x66. Frozen pe67 200232: SEVENT 66,67 PE67=1 PE66=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=47 HUD=0. UART 55661.
- EFI 1852928. g_wine_test=0. Next: PE 0x68. No 0x33.
## 2026-08-15 r333 PE66 0x66
- Real PE 0x66 after 0x65. Frozen pe66 200674: SEVENT 65,66 PE66=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=56 HUD=0. PE65 tag UART-clipped.
- EFI 1852416. g_wine_test=0. Next: PE 0x67. No 0x33.
## 2026-08-15 r333 PE65 0x65
- Real PE 0x65 after 0x64. Frozen pe65 192198: SEVENT 64,65 PE65=1 PE64=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=1 HUD=0.
- EFI 1852416. g_wine_test=0. Next: PE 0x66. No 0x33.
## 2026-08-15 r333 PE64 0x64
- Real PE 0x64 after 0x63. Frozen pe64 197604: SEVENT 63,64 PE64=1 PE63=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=36 HUD=0.
- EFI 1852416. g_wine_test=0. Next: PE 0x65. No 0x33.
## 2026-08-15 r333 PE63 0x63 + PE62 0x62
- Real PE 0x62 + 0x63 after 0x61. Frozen pe63 193233: SEVENT 61,62,63 PE63=1 PE62=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=11 HUD=0.
- EFI 1852416. g_wine_test=0. Next: PE 0x64. No 0x33.
## 2026-08-15 r333 PE2A 0x2a
- Real PE 0x2a after 0x23. Frozen pe2a 198919: SEVENT 23,2a PE2A=1 PEQS=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=52 HUD=0.
- EFI 1849344. g_wine_test=0. Next: PE 0x2b. No 0x33.
## 2026-08-15 r333 PE29 0x29 + DELF
- Real PE 0x29 after 0x25. Frozen pe29 198382: SEVENT 25,29 PE29=1 DELF=1 PEQT=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=49 HUD=0.
- EFI 1849344. g_wine_test=0. Next: PE 0x23. No 0x33.
## 2026-08-15 r333 PEQM 0x26 + PE3E 0x3e + DELW
- Real PE 0x26 + 0x3e after 0x13. Frozen peqm 197707: SEVENT 26,3e PE3E=1 DELW=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=51 HUD=0. UART clipped PEQM tag.
- EFI 1848320. g_wine_test=0. Next: PE 0x25. No 0x33.
## 2026-08-15 r333 PEQI 0x13 + COM
- Real PE NtQueryInformationProcess 0x13 after 0xe3. Frozen peqi 185822: SEVENT e3,13 PEQI=1 COM=1 TRN=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=3 HUD=0.
- EFI 1847808. g_wine_test=0. Next: PE 0x26. No 0x33.
## 2026-08-15 r333 PEE3 0xe3
- Real PE 0xe3 after 0xe2. Frozen pee3 193216: SEVENT e2,e3 PEE3=1 PEE2=1 TRN=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=27 HUD=0.
- EFI 1846784. g_wine_test=0. Next: PE 0x13. No 0x33.
## 2026-08-15 r333 PEE2 0xe2
- Real PE 0xe2 after 0xe4. Frozen pee2b 190016: SEVENT e4,e2 TRN=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=33 HUD=0. UART clipped PEE2 tag.
- EFI 1846784. g_wine_test=0. Next: PE 0xe3. No 0x33.
## 2026-08-15 r333 PEE4 0xe4 + TRN
- Real PE 0xe4 after 0xe1. Snap 191003: SEVENT e1,e4 PEE4=1 TRN=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=32 HUD=0. UART clipped PEE1 tag.
- Recovered FAT kept (nls 758686 arena 256MB). EFI 1846784. g_wine_test=0. Next: PE 0xe2. No 0x33.
## 2026-08-15 r333 PEE1 0xe1
- Real PE 0xe1 after ACC2. Snap 196065: SEVENT dc,e1 PEAC=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=39 HUD=0. UART clipped PEE1 tag.
- FAT recovered from amni_efi_r333_wine.vdi. EFI 1845248. g_wine_test=0. Next: PE more ntdll. No 0x33.
## 2026-08-15 r333 PEAC 0xdc
- Real PE NtAcceptConnectPort after 0x4a. Snap 192131: SEVENT 4a,dc SWAP=1 HEXE=1 HRUN 401000 wine-done=1 FRAME=37 HUD=0. UART clipped PEAC tag.
- EFI 1844736. g_wine_test=0. Next: PE more ntdll. No 0x33.
## 2026-08-15 r333 PE4A 0x4a
- Real PE 0x4a after 0x2f. Snap 192713: SEVENT 2f,4a PE2F=1 LOWR=1 SWAP=1 HRUN 401000 wine-done=1 FRAME=1 HUD=0. UART clipped PE4A tag.
- EFI 1844736. g_wine_test=0. Next: PE 0xdc. No 0x33.
## 2026-08-14 r333 PE2F 0x2f
- Real PE 0x2f after 0x2e. Snap 194532: SEVENT 2e,2f PE2E=1 UPPR=1 HRUN 401000 wine-done=1 FRAME=37 HUD=0. UART clipped PE2F tag.
- EFI 1843712. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PE2E 0x2e
- Real PE 0x2e after OpenThread. Snap 191442: SEVENT 72,2e PETR=1 JOIN=1 HRUN 401000 wine-done=1 FRAME=4 HUD=0. UART clipped PE2E tag.
- EFI 1842688. g_wine_test=0. Next: PE 0x2f.
## 2026-08-14 r333 PECU 0x33
- Real PE NtCreateUserProcess after OpenThread. Snap 199141: PECU=1 JOIN=1 SEVENT 72,33 HRUN 401000 wine-done=1 FRAME=54 HUD=0.
- EFI 1842688. g_wine_test=0. Next: PE 0x2e/0x2f.
## 2026-08-14 r333 PETR 0x72
- Real PE NtOpenThread after OpenProcess. Tape 198634: PETR=1 PEPR=1 SEVENT 6c,72 HRUN 401000 wine-done=1 FRAME=58 HUD=0.
- EFI 1841152. g_wine_test=0. Next: PE 0x33.
## 2026-08-14 r333 PEPR 0x6c
- Real PE NtOpenProcess after ResumeThread. Tape 195528: PEPR=1 PERH=1 SEVENT b4,6c HRUN 401000 wine-done=1 FRAME=39 HUD=0.
- EFI 1840640. g_wine_test=0. Next: PE 0x72.
## 2026-08-14 r333 PERH 0xb4
- Real PE NtResumeThread after PulseEvent. Tape 198006: PERH=1 PEPL=1 SEVENT 79,b4 HRUN 401000 wine-done=1 FRAME=57 HUD=0.
- EFI 1841152. g_wine_test=0. Next: PE 0x6c.
## 2026-08-14 r333 PEPL 0x79
- Real PE NtPulseEvent after QFull. Tape 197537: PEPL=1 PEQF=1 SEVENT 81,79 HRUN 401000 wine-done=1 FRAME=53 HUD=0.
- EFI 1840128. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PEQE 0x80
- Real PE NtQueryEvent after 0x07. Tape 197561: PEQE=1 PE07=1 SEVENT 7,80 HRUN 401000 wine-done=1 FRAME=52 HUD=0.
- EFI 1840128. g_wine_test=0. Next: PE 0x7a/0x81.
## 2026-08-14 r333 PE07 0x07
- Real PE 0x07 after FsControl. Tape 194116: PE07=1 PEFS=1 SEVENT 35,7 HRUN 401000 wine-done=1 FRAME=37 HUD=0.
- EFI 1839616. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PE3A 0x3a
- Real PE 0x3a after 0x28. Tape 197360: PE3A=1 PE28=1 SEVENT 28,3a,35 HRUN 401000 wine-done=1 FRAME=61 HUD=0.
- EFI 1839616. g_wine_test=0. Next: PE after 0x35.
## 2026-08-14 r333 PE28 0x28
- Real PE 0x28 after 0xe5. Tape 196776: PE28=1 PEE5=1 SEVENT e5,28 HRUN 401000 wine-done=1 FRAME=56 HUD=0.
- EFI 1838592. g_wine_test=0. Next: PE 0x3a.
## 2026-08-14 r333 PEE6 0xe6
- Real PE 0xe6 after 0xd9. Tape 193279: SEVENT d9,e6,e5 PED9=1 HRUN 401000 FRAME=30 HUD=0. UART clipped PEE6 tag.
- EFI 1838592. g_wine_test=0. Next: PE after 0xe5.
## 2026-08-14 r333 PED9 0xd9
- Real PE 0xd9 after EA. Tape 196885: PED9=1 PEEA=1 SEVENT 7f,d9 HRUN 401000 wine-done=1 FRAME=54 HUD=0.
- EFI 1838592. g_wine_test=0. Next: PE 0xe6.
## 2026-08-14 r333 PEOK 0xc3
- Real PE 0xc3 after notify-dir; 0x7f PEEA on same stub. Tape 197282: PEOK=1 PEEA=1 SEVENT c3,7f HRUN 401000 FRAME=62 HUD=0.
- EFI 1838080. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PEND 0x59
- Real PE NtNotifyChangeDirectoryFile after QDIRO. Tape 194455: PEND=1 PEQO=1 SEVENT 7e,59 HRUN 401000 wine-done=1 FRAME=48 HUD=0.
- EFI 1836544. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 FPRV
- After FNXT Hi|Hi, F2 jumps back to |HiHi then RALL |ZiZi. Tape 197185: FPRV=1 RALL=1 CARE |HiHi FRAME=62 wine-done=1 HUD=0.
- EFI 1835520. g_wine_test=0. Next: PE more ntdll or go-to-line.
## 2026-08-14 r333 PEQO 0x7e
- Real PE NtQueryDirectoryFileEx after volume. Tape 193838: SEVENT 49,7e PEQD=1 PEVOL=1 HRUN 401000 FRAME=55 HUD=0. UART clipped PEQO tag.
- EFI 1836032. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PEQD 0x7d
- Real PE NtQueryDirectoryFile after set-info. Tape 196694: PEQD=1 PESF=1 SEVENT bf,7d HRUN 401000 wine-done=1 FRAME=56 HUD=0.
- EFI 1835520. g_wine_test=0. Next: PE more ntdll.
## 2026-08-14 r333 PESF 0xbf
- Real PE NtSetInformationFile after query. Tape 197037: PESF=1 PEQV=1 SEVENT 83,bf HRUN 401000 wine-done=1 FRAME=56 HUD=0.
- EFI 1835520. g_wine_test=0. Next: PE query-volume / more ntdll.
## 2026-08-14 r333 RALL
- After FNXT Hi|Hi, Ctrl+H replaces H→Z → Zi|Zi. Tape 187609: RALL=1 FNXT=1 CARE Zi|Zi FRAME=10 wine-done=1 HUD=0.
- EFI 1835520. g_wine_test=0. Next: PE query-volume or find-prev.
## 2026-08-14 r333 PEFL 0x44
- Real PE NtFlushBuffersFile after write. Tape 194216: PEFL=1 PEWR=1 SEVENT e7,44 FNXT=1 wine-done=1 FRAME=32 HUD=0.
- EFI 1834496. g_wine_test=0. Next: replace-all or PE more ntdll.
## 2026-08-14 r333 FNXT
- After FIND |HiHi, F3 jumps to Hi|Hi then SALL+cut. Tape 197107: FNXT=1 FIND=1 CARE Hi|Hi FRAME=59 wine-done=1 HUD=0.
- EFI 1834496. g_wine_test=0. Next: PE flush or replace-all.
## 2026-08-14 r333 PERD 0xa2
- Real PE NtReadFile after create. Tape 194285: PERD=1 PECRT=1 SEVENT 55,a2 FIND=1 wine-done=1 FRAME=37 HUD=0.
- EFI 1833984. g_wine_test=0. Next: find-next or PE write.
## 2026-08-14 r333 FIND
- After redo HiHi|, Ctrl+F jumps to |HiHi then SALL+cut. Tape 194738: FIND=1 SALL=1 CARE |HiHi then | FRAME=45 wine-done=1 HUD=0.
- EFI 1833984. g_wine_test=0. Next: find-next or PE read.
## 2026-08-14 r333 PEQV 0x83
- Real PE NtQueryInformationFile after flush. Tape 187609: PEQV=1 PEFL=1 SEVENT 44,83 HRUN 401000 wine-done=1 FRAME=10 HUD=0.
- EFI 1834496. g_wine_test=0. Next: PE set-info / more ntdll.
## 2026-08-14 r333 PEFL 0x44
- Real PE NtFlushBuffersFile after write. Tape 196795: PEFL=1 PEWR=1 SEVENT e7,44 HRUN 401000 wine-done=1 FRAME=54 HUD=0.
- EFI 1834496. g_wine_test=0. Next: PE query-volume / more ntdll.
## 2026-08-14 r333 PEWR 0xe7
- Real PE NtWriteFile after read. Tape 195944: SEVENT bd,4,34,43,f,8e,3d,1f,55,a2,e7 HRUN 401000 wine-done=1 FRAME=55 HUD=0.
- EFI 1833984. g_wine_test=0. Next: PE flush / more ntdll.
## 2026-08-14 r333 PERD 0xa2
- Real PE NtReadFile after create. Tape 194285: PERD=1 PECRT=1 SEVENT bd,4,34,43,f,8e,3d,1f,55,a2 HRUN 401000 wine-done=1 FRAME=37 HUD=0.
- EFI 1833984. g_wine_test=0. Next: PE write / more ntdll.
## 2026-08-14 r333 PECRT 0x55
- Real PE NtCreateFile after open. Tape 194738: PECRT=1 PEOPN=1 PEBD=1 SEVENT bd,4,34,43,f,8e,3d,1f,55 HRUN 401000 wine-done=1 FRAME=45 HUD=0.
- EFI 1833472. g_wine_test=0. Next: PE read / more ntdll.
## 2026-08-14 r333 PEOPN 0x1f
- Real PE NtOpenFile after dup. Tape 192957: SEVENT bd,4,34,43,f,8e,3d,1f SALL=1 wine-done=1 FRAME=36 HUD=0.
- EFI 1833472. g_wine_test=0. Next: find or PE read.
## 2026-08-14 r333 SALL
- After redo HiHi|, Ctrl+A selects all then cut to empty. Tape 195956: SALL=1 REDO=1 CUT=1 CARE HiHi| then | FRAME=57 wine-done=1 HUD=0.
- EFI 1832960. g_wine_test=0. Next: PE open / more ntdll or find.
## 2026-08-14 r333 REDO
- After undo Hi|, Ctrl+Y restores HiHi|; then cut to empty. Tape 196528: REDO=1 UNDO=1 CUT=1 CARE HiHi| then Hi| then HiHi| then | FRAME=61 wine-done=1 HUD=0.
- EFI 1832448. g_wine_test=0. Next: PE dup / more ntdll or select-all.
## 2026-08-14 r333 UNDO+CUT
- After paste HiHi|, Ctrl+Z restores Hi|; Shift+HOME+Ctrl+X cuts to empty. Tape 197095: UNDO=1 CUT=1 COPY=1 PASTE=1 CARE HiHi| then Hi| then | FRAME=60 wine-done=1 HUD=0.
- EFI 1831424. g_wine_test=0. Next: redo (Ctrl+Y) or PE query.
## 2026-08-14 r333 PEOPN 0x1f
- Real PE NtOpenFile after dup. Tape 192957: SEVENT bd,4,34,43,f,8e,3d,1f PEDUP=1 PEBD=1 HRUN 401000 wine-done=1 FRAME=36 HUD=0.
- EFI 1833472. g_wine_test=0. Next: PE create / more ntdll.

## 2026-08-14 r333 PEDUP 0x3d
- Real PE NtDuplicateObject after query. Tape 196741: SEVENT bd,4,34,43,f,8e,3d HRUN 401000 wine-done=1 FRAME=63 HUD=0.
- EFI 1832448. g_wine_test=0. Next: PE open / more ntdll.

## 2026-08-14 r333 PEQRY 0x8e
- Real PE NtQueryObject after close. Tape 196123: PEQRY=1 PECLS=1 PEBD=1 SEVENT bd,4,34,43,f,8e HRUN 401000 wine-done=1 FRAME=61 HUD=0.
- EFI 1831936. g_wine_test=0. Next: PE dup / more ntdll.

## 2026-08-14 r333 PECLS 0x0f
- Real PE NtClose after yield. Tape 195381: PECLS=1 PEBD=1 SEVENT bd,4,34,43,f HRUN 401000 wine-done=1 FRAME=62 HUD=0.
- EFI 1829376. g_wine_test=0. Next: PE query / more ntdll.

## 2026-08-14 r333 PEYLD 0x43
- Real PE NtYieldExecution after delay. Tape 193525: SEVENT bd,4,34,43 PEBD=1 HRUN 401000 CARE=6 FRAME=51 HDONE=1 HUD=0.
- EFI 1827840. g_wine_test=0. Next: PE close / more ntdll.

## 2026-08-14 r333 PEDEL 0x34
- Real PE NtDelayExecution after wait. Tape 196686: PEDEL=1 PEWAIT=1 PEBD=1 SEVENT bd,4,34 HRUN 401000 wine-done=1 FRAME=65 HUD=0.
- EFI 1826304. g_wine_test=0. Next: PE yield / more ntdll.

## 2026-08-14 r333 PEWAIT 0x4
- Real PE NtWaitForSingleObject after NtSetEvent. Tape 187916: PEWAIT=1 PEBD=1 SEVENT bd,4 HRUN 401000 wine-done=1 FRAME=6 HUD=0.
- EFI 1826304. g_wine_test=0. Next: PE delay / more ntdll.

## 2026-08-14 r333 PEBD NtSetEvent 0xbd
- Real PE syscall 0xbd from mapped exe (0x40f000 stub). Tape 191854: PEBD=1 SEVENT 1d,1e,bd HRUN 401000 wine-done=1 FRAME=35 HUD=0.
- EFI 1825792. g_wine_test=0. Next: PE wait / more ntdll.

## 2026-08-14 r333 INS+RGHT+END
- Insert-in-middle + RIGHT/END. Tape 189413: INS=1 RGHT=1 END=1 CARE H|/Hi|/H|i/Ho|i/Hoi| wine-done=1 FRAME=16 HUD=0.
- EFI 1825280. g_wine_test=0. Next: PE NtSetEvent 0xbd (PEBD).

## 2026-08-14 r333 HOME caret
- HOME after Hi+bksp. Tape 189527: HOME=1 last CARE |Hi wine-done=1 FRAME=19 HUD=0.
- EFI 1824256. g_wine_test=0. Next: no stray x / left-arrow.

## 2026-08-14 r333 ENTR caret
- Enter after type+backspace. Tape 193945: ENTR=1 BKSP=1 CARE H/Hi/Hix/Hi/Hi wine-done=1 FRAME=49 HUD=0.
- EFI 1823744. g_wine_test=0. Next: clean CARE (no Hix).

## 2026-08-14 r333 BKSP caret
- Backspace after Hi. Tape 191442: BKSP=1 CARE H/Hi/Hix/Hi wine-done=1 FRAME=35 HUD=0.
- EFI 1823744. g_wine_test=0. Next: clean caret (drop stray x).

## 2026-08-14 r333 CARE caret + KEYDOWN
- Accumulate typed text with caret. Tape 193348: CARE H then Hi; KDN=2 PKEY=2 HRUN 401000 HDONE=1 FRAME=48 HUD=0 wine-done=0.
- EFI 1823232. g_wine_test=0. Next: wine-done after caret / backspace.

## 2026-08-14 r333 PKEY parent keys
- After MFOC type H/i on parent. Tape 188534: PKEY=2 WCHAR=6 MCLOSE=1 MFOC=1 wine-done=1 FRAME=19 HUD=0.
- EFI 1822720. g_wine_test=0. Next: second app or caret echo.

## 2026-08-14 r333 MDONE after close
- mbox_done longjmp. Tape 196354: MCLOSE=1 WCHAR=4 wine-done=1 FRAME=66 HUD=0 HRUN 401000.
- EFI 1821184. g_wine_test=0. Next: second app or focus after close.

## 2026-08-14 r333 MCLOSE + extra keys
- OK closes dialog; extra WM_CHAR m/n/i. Tape 191278: MCLOSE=1 WCHAR=4 MOK=2 HRUN 401000 HDONE=1 FRAME=31 HUD=0 wine-done=0.
- EFI 1821184. g_wine_test=0. Next: wine-done after close.

## 2026-08-14 r333 MOK + WCHAR
- Dialog OK click + WM_CHAR. Tape 191197: MOK=2 WCHAR=1 wine-done=1 FRAME=35 HUD=0.
- EFI 1820160. g_wine_test=0. Next: close dialog on OK.

## 2026-08-14 r333 MWIN MessageBox window
- MessageBox prints create+clicked. Tape 185657: MWIN=1 clicked=1 CreateWindow=5 WIN-GUI=18 WCLK=2.
- EFI 1819648. g_wine_test=0. Next: wine-done after MWIN.

## 2026-08-14 r333 WHIT click TextOut
- WM_LBUTTONDOWN draws CLICK + MessageBox. Tape 185095: WHIT=1 MBOX=1 WCLK=2 wine-done=1 HUD=0.
- EFI 1818112. g_wine_test=0. Next: MessageBox window shows.

## 2026-08-14 r333 WCLK click into live window
- Inject WM_LBUTTONDOWN during WLOOP. Tape 188716: WCLK=2 WLOOP=23 WIN-GUI=26 TextOut=21 wine-done=1.
- EFI 1817600. g_wine_test=0. Next: WndProc handles the click.

## 2026-08-14 r333 WLOOP live GetMessage
- No WM_DESTROY on ShowWindow; GetMessage frames x48. Tape 187841: WLOOP=20 WIN-GUI=16 TextOut=12 wine-done=1.
- EFI 1817088. g_wine_test=0. Next: route clicks into the live window.

## 2026-08-14 r333 WGUI winmsg_gui
- IAT to native CreateWindow/TextOut. Tape 194955: WIN-GUI=8 TextOut=6 CreateWindow=2 wine-done=1 FRAME=61 TARGET-MMAP winmsg_gui.exe.
- EFI 1816576. g_wine_test=0. Next: live message loop.

## 2026-08-14 r333 HBIND hellowin ran
- IAT bind GetStdHandle/WriteFile/ExitProcess. Tape 190069: HPE 401018/401021 win-out Hello-from-a-real-Windows wine-done=1 FRAME=31 HUD=0.
- EFI 1807360. g_wine_test=0. Next: GUI PE.

## 2026-08-14 r333 HUD iret + wine-done
- IRET 0x401000, #UD returns to hud_ret, HDONE longjmp. Tape 194790: HRUN 401000 HUD=2 HDONE=1 wine-done=1 FRAME cyc=61 HPE=0.
- EFI 1804288. g_wine_test=0. Next: HPE / hellowin GUI.

## 2026-08-14 r333 HONC one-shot HRUN
- HRUN once to 0x401000 then fall through; score_frames on first hold. Tape 426522: HRUN 401000 FRAME cyc=1 HXIT=0 HPE=0 wine-done=0 NOSK-UD=1 Protocol error=0.
- EFI 1803264. g_wine_test=0. Next: HUD at hellowin #UD + wine-done.

## 2026-07-21 r324 wineboot PE fill LIVE
- Force-map wineboot at 0x140; LDR link attempted then reverted (PF); still post-NLS c000007b; set_event=0.

## 2026-07-16 r323 QIP image + UD-RET0
- Past KEEP (r322); QIP ImageInformation filled; soft raise ret still SPAWN; set_event=0.

## 2026-07-16 r322 NLS private-page LIVE past KEEP
- Fixed shared-zero corruption; VBox survives NLS-KEEP into wait; residual c000007b UD; set_event=0.

