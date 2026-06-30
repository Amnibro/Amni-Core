#!/usr/bin/env python3
"""Patch the staged wine unix-ntdll.so to NOP-out the premature 'No LDT support
on this platform' abort.

Background: wine's ntdll early-init (func at ~NtSetLdtEntries+0x20, reached from
__wine_main+0x79) does `if ([rdi+0x180c]!=0 && word[0xaf968]==0) -> fwrite("No LDT
support on this platform"); exit(1)`.  word[0xaf968] is a "segment/LDT setup ran"
.bss flag whose only writer is a server-area init fn (~NtSetLdtEntries+0x150,
called from the wine_server_handle_to_fd region).  On Amni-Core the FIRST wine
process runs that setup before the check (flag set -> ok), but every SUBSEQUENT
process (fresh per-process CR3 spawn / REEXEC) hits the check BEFORE the setup
runs -> flag 0 -> premature abort.  Removing the abort lets those processes
proceed; verified to unblock the wineserver multi-process flow (CLEAN-SPAWN
wineserver + real server calls).  The check is the conditional jump
`74 1a` (jz abort) at vaddr 0x3c284 -> NOP NOP (90 90).

Idempotent: skips files already patched.  Run after staging wine, before
packaging the EFI disk image.
"""
import os, struct, sys

PROGRAMS = os.path.join(os.path.dirname(__file__), "..", "build", "efi_boot", "EFI", "amni", "programs")
SITE = 0x3c284  # vaddr == file_off for this build's unix ntdll.so

def f2o(f, va):
    e_shoff = struct.unpack_from('<Q', f, 0x28)[0]
    e_shent = struct.unpack_from('<H', f, 0x3a)[0]
    e_shnum = struct.unpack_from('<H', f, 0x3c)[0]
    for i in range(e_shnum):
        typ, _, addr, off, size = struct.unpack_from('<IQQQQ', f, e_shoff + i*e_shent + 4)
        if typ == 1 and addr <= va < addr + size:
            return off + (va - addr)
    return None

def patch_one(path):
    f = bytearray(open(path, 'rb').read())
    if len(f) < 0x40 or f[:4] != b'\x7fELF':
        return 'not-elf'
    o = f2o(f, SITE)
    if o is None or o + 1 >= len(f):
        return 'no-site'
    if f[o] == 0x90 and f[o+1] == 0x90:
        return 'already'
    if f[o] == 0x74 and f[o+1] == 0x1a:
        f[o] = 0x90; f[o+1] = 0x90
        open(path, 'wb').write(f)
        return 'patched'
    return 'site-mismatch(%02x %02x)' % (f[o], f[o+1])

def main():
    base = os.path.normpath(PROGRAMS)
    if not os.path.isdir(base):
        print('no staged programs dir:', base); return 1
    n = 0
    for root, _, files in os.walk(base):
        for name in files:
            if name == 'ntdll.so':
                p = os.path.join(root, name)
                r = patch_one(p)
                print('  %-9s %s' % (r, p))
                n += (r in ('patched', 'already'))
    print('ntdll.so unix copies handled:', n)
    return 0

if __name__ == '__main__':
    sys.exit(main())
