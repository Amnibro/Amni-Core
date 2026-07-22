#!/usr/bin/env python3
import os,sys
from pathlib import Path
SITE=0x33a86
OLD=bytes([0x8b,0x73,0x04])
NEW=bytes([0x31,0xf6,0x90])
ROOTS=[
 Path("build/efi_boot/EFI/amni/programs"),
 Path("build/wine_dl/root/usr/lib/wine"),
 Path("build/wine_hold/wine"),
]
def patch_one(p:Path):
 d=bytearray(p.read_bytes())
 if d[:4]!=b"\x7fELF": return "not-elf"
 if SITE+3>len(d): return "short"
 cur=bytes(d[SITE:SITE+3])
 if cur==NEW: return "already"
 if cur!=OLD: return "mismatch(%s)"%cur.hex()
 d[SITE:SITE+3]=NEW
 p.write_bytes(d)
 return "patched"
def main():
 n=0
 for root in ROOTS:
  if not root.exists(): continue
  for p in root.rglob("ntdll.so"):
   r=patch_one(p)
   print("  %-12s %s"%(r,p))
   n+=r in ("patched","already")
 print("ntdll handled",n)
 return 0 if n else 1
if __name__=="__main__":
 sys.exit(main())
