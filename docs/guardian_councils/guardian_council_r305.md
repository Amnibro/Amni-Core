# Guardian Council — r305 child silence post-BULK / #DE

## Architect
Root: child wine64 dies on musl `divl %r10d` when DSO hashtab nbucket is 0 (null/zero page readable). Free-scan bulk then runs with OVMF RIP noise. Install #DE fixup + denser multi-shot bulk so child survives to wineserver protocol.

## Sentinel
Do not reintroduce FAKEIN. Keep LOFORCE/ZP-first. #DE handler must only skip zero-divisor reg-form DIV/IDIV; else hlt.

## Scholar
ld-musl @ 0x36758: `xor edx; mov r10d,[r9]; div r10d` — classic SYSV hash `h % nbucket`. File .hash nbucket=1017; live hashtab was 0/null. OVMF #DE dump every VFORK run (r301b–r304c).

## Engineer
Ship: amni_de_fix + amni_de_isr (Win64 rcx), amni_de_install IST1; R305-BULK cursor 32 steps/fault. ISR arg must be RCX not RDI (PE ABI).

## Pathfinder
Prove: no OVMF #DE; VFORK; 002c init_first unix_pid=5; open_mapping; then R295-MAP path.

## Vote
Majority: Engineer+Architect+Scholar → #DE + multi-shot bulk. Ship r305.
