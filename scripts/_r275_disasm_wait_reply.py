#!/usr/bin/env python3
from pathlib import Path
from capstone import Cs, CS_ARCH_X86, CS_MODE_64
d=Path("build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-unix/ntdll.so").read_bytes()
md=Cs(CS_ARCH_X86, CS_MODE_64)
print("==== 0x331d0 (read helper) ====")
for insn in md.disasm(d[0x331d0:0x331d0+0x90], 0x331d0):
    print(f"  {insn.address:x}: {insn.mnemonic} {insn.op_str}")
print("==== wait_reply from 0x339a0 ====")
for insn in md.disasm(d[0x339a0:0x339a0+0x150], 0x339a0):
    print(f"  {insn.address:x}: {insn.mnemonic} {insn.op_str}")
    if insn.address>=0x33ae0: break
s=d.find(b"wineserver doesn't support")
print("arch string", hex(s) if s>=0 else None)
hits=[]
for i in range(0x7000, 0x61b90-7):
    if d[i] in (0x48,0x4c) and d[i+1]==0x8d and (d[i+2]&0xc7)==0x5:
        disp=int.from_bytes(d[i+3:i+7],"little",signed=True)
        if i+7+disp==s:
            hits.append(hex(i))
print("xrefs arch", hits)
s2=d.find(b"init_first_thread failed")
print("init_first fail str", hex(s2) if s2>=0 else None)
hits2=[]
for i in range(0x7000, 0x61b90-7):
    if d[i] in (0x48,0x4c) and d[i+1]==0x8d and (d[i+2]&0xc7)==0x5:
        disp=int.from_bytes(d[i+3:i+7],"little",signed=True)
        if i+7+disp==s2:
            hits2.append(hex(i))
print("xrefs init_fail", hits2)
print("==== around first arch xref ====")
if hits:
    a=int(hits[0],16)-0x40
    for insn in md.disasm(d[a:a+0xc0], a):
        print(f"  {insn.address:x}: {insn.mnemonic} {insn.op_str}")
