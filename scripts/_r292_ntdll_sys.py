#!/usr/bin/env python3
import urllib.request, pathlib, struct
for path in ["include/wine/asm.h","dlls/ntdll/unix/signal_x86_64.c"]:
    try:
        data=urllib.request.urlopen("https://raw.githubusercontent.com/wine-mirror/wine/wine-9.17/"+path,timeout=30).read().decode("utf-8","replace")
    except Exception as e:
        print(path, e); continue
    for pat in ["ASM_SYSCALL","__ASM_SYSCALL","DEFINE_SYSCALL","syscall_dispatcher","mov $0x","syscall"]:
        c=data.count(pat)
        if c: print(path, pat, c)
    if "ASM_SYSCALL" in data or "__ASM_SYSCALL" in data:
        i=data.find("ASM_SYSCALL")
        print(data[i:i+600])
p=pathlib.Path("build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/ntdll.dll")
print("ntdll", p.exists(), p.stat().st_size if p.exists() else 0)
if p.exists():
    b=p.read_bytes()
    # PE parse export NtAllocateVirtualMemory
    e_lfanew=struct.unpack_from("<I", b, 0x3c)[0]
    # optional header magic
    magic=struct.unpack_from("<H", b, e_lfanew+24)[0]
    print("magic", hex(magic))
    if magic==0x20b:
        export_rva=struct.unpack_from("<I", b, e_lfanew+24+112)[0]
        print("export_rva", hex(export_rva))
        # section table
        num_sec=struct.unpack_from("<H", b, e_lfanew+6)[0]
        opt_size=struct.unpack_from("<H", b, e_lfanew+20)[0]
        sec_off=e_lfanew+24+opt_size
        secs=[]
        for i in range(num_sec):
            off=sec_off+i*40
            name=b[off:off+8].split(b"\0")[0].decode()
            vsz,va,rsz,raw=struct.unpack_from("<IIII", b, off+8)
            secs.append((name,va,vsz,raw,rsz))
        def rva_to_off(rva):
            for name,va,vsz,raw,rsz in secs:
                if va<=rva<va+max(vsz,rsz):
                    return raw+(rva-va)
            return None
        eo=rva_to_off(export_rva)
        print("export off", eo)
        if eo:
            num_names=struct.unpack_from("<I", b, eo+24)[0]
            names_rva=struct.unpack_from("<I", b, eo+32)[0]
            ords_rva=struct.unpack_from("<I", b, eo+36)[0]
            funcs_rva=struct.unpack_from("<I", b, eo+28)[0]
            print("num_names", num_names)
            for i in range(num_names):
                nrva=struct.unpack_from("<I", b, rva_to_off(names_rva)+4*i)[0]
                no=rva_to_off(nrva)
                name=b[no:no+64].split(b"\0")[0].decode(errors="replace")
                if "AllocateVirtual" in name or name=="NtAllocateVirtualMemory":
                    ordv=struct.unpack_from("<H", b, rva_to_off(ords_rva)+2*i)[0]
                    frva=struct.unpack_from("<I", b, rva_to_off(funcs_rva)+4*ordv)[0]
                    fo=rva_to_off(frva)
                    print(name, "ord", ordv, "rva", hex(frva), "bytes", b[fo:fo+32].hex())
