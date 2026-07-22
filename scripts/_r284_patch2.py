from pathlib import Path
root=Path(__file__).resolve().parents[1]
la=root/"src/kernel/linuxabi.c"
lt=la.read_text(encoding="utf-8",errors="replace")
needle="void amni_mfs_preload(const char* abs,uint8_t* data,uint32_t size)"
if "void amni_mfs_mkdir" not in lt:
    if needle not in lt:
        print("preload decl missing")
        raise SystemExit(1)
    lt=lt.replace(needle,"void amni_mfs_mkdir(const char* abs){ mfs_make(abs,1); }\n"+needle,1)
    la.write_text(lt,encoding="utf-8")
    print("amni_mfs_mkdir ok")
else:
    print("amni_mfs_mkdir exists")
em=root/"src/kernel/efi_main.c"
et=em.read_text(encoding="utf-8",errors="replace")
if "WS-WINEBOOT dual-mfs" in et:
    print("dual already")
else:
    mark='{static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so","/usr/lib/wine/x86_64-unix/libgcc_s.so.1","/hellowin.exe","/usr/lib/wine/x86_64-windows/wineboot.exe",0};for(int n=0;pre[n];n++)amni_lx_cache_real(pre[n]);}'
    ins=(
        mark
        + '{extern void amni_mfs_mkdir(const char*);extern uint8_t* amni_mfs_get(const char*,uint32_t*);extern void amni_mfs_preload(const char*,uint8_t*,uint32_t);'
        + 'static const char* md[]={"/wineprefix","/wineprefix/dosdevices","/wineprefix/dosdevices/c:","/wineprefix/dosdevices/c:/windows","/wineprefix/dosdevices/c:/windows/system32","/wineprefix/drive_c","/wineprefix/drive_c/windows","/wineprefix/drive_c/windows/system32",0};'
        + 'for(int n=0;md[n];n++)amni_mfs_mkdir(md[n]);'
        + 'uint32_t wbsz=0;uint8_t* wbd=amni_mfs_get("/usr/lib/wine/x86_64-windows/wineboot.exe",&wbsz);'
        + 'if(wbd&&wbsz){amni_mfs_preload("/wineprefix/dosdevices/c:/windows/system32/wineboot.exe",wbd,wbsz);amni_mfs_preload("/wineprefix/drive_c/windows/system32/wineboot.exe",wbd,wbsz);ser_puts("[WS-WINEBOOT dual-mfs]\\n");}}'
    )
    if mark not in et:
        print("preload mark missing")
        raise SystemExit(1)
    em.write_text(et.replace(mark,ins,1),encoding="utf-8")
    print("dual-mfs ok")
ba=root/"scripts/build_all.sh"
bt=ba.read_text(encoding="utf-8")
lines=[]
for ln in bt.splitlines(True):
    if "dosdevices/c:" in ln:
        continue
    if "staged wineboot.exe into wineprefix C:" in ln:
        lines.append('  echo "  staged wineboot.exe into wineprefix/drive_c/windows/system32"\n')
        continue
    lines.append(ln)
ba.write_text("".join(lines),encoding="utf-8")
print("build_all cleaned")
