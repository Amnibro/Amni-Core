from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=root/"src/kernel/linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old2=(
"        case 2: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_open(p,(int)a1); } if(!mfs_isvirt(p)&&(a1&3u)==0&&!(a1&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a1); } *h=0; return 0; }\n"
"        case 257: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_open(p,(int)a2); } if(!mfs_isvirt(p)&&(a2&3u)==0&&!(a2&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a2); } *h=0; return 0; }\n"
"        case 4: case 6: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_stat(p,(uint8_t*)(uintptr_t)a1); } *h=0; return 0; }\n"
"        case 262: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_stat(p,(uint8_t*)(uintptr_t)a2); } *h=0; return 0; }\n"
"        case 21: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return 0; if(child){ if(mfs_isdev(p)){*h=0;return 0;} return -2; } *h=0; return 0; }"
)
new2=(
"        case 2: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} if(!mfs_isvirt(p)&&!(a1&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a1); } return mfs_open(p,(int)a1); } if(!mfs_isvirt(p)&&(a1&3u)==0&&!(a1&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a1); } *h=0; return 0; }\n"
"        case 257: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} if(!mfs_isvirt(p)&&!(a2&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a2); } return mfs_open(p,(int)a2); } if(!mfs_isvirt(p)&&(a2&3u)==0&&!(a2&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a2); } *h=0; return 0; }\n"
"        case 4: case 6: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} if(!mfs_isvirt(p)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_stat(p,(uint8_t*)(uintptr_t)a1); } return mfs_stat(p,(uint8_t*)(uintptr_t)a1); } *h=0; return 0; }\n"
"        case 262: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} if(!mfs_isvirt(p)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_stat(p,(uint8_t*)(uintptr_t)a2); } return mfs_stat(p,(uint8_t*)(uintptr_t)a2); } *h=0; return 0; }\n"
"        case 21: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return 0; if(child){ if(mfs_isdev(p)){*h=0;return 0;} if(!mfs_isvirt(p)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return 0; } return -2; } *h=0; return 0; }"
)
if old2 not in t:
    print("linuxabi OLD missing")
    raise SystemExit(1)
p.write_text(t.replace(old2,new2,1),encoding="utf-8")
print("linuxabi.c ok")
p2=root/"src/kernel/efi_main.c"
t2=p2.read_text(encoding="utf-8",errors="replace")
oldp='{static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so","/usr/lib/wine/x86_64-unix/libgcc_s.so.1","/hellowin.exe",0};for(int n=0;pre[n];n++)amni_lx_cache_real(pre[n]);}'
newp='{static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so","/usr/lib/wine/x86_64-unix/libgcc_s.so.1","/hellowin.exe","/usr/lib/wine/x86_64-windows/wineboot.exe",0};for(int n=0;pre[n];n++)amni_lx_cache_real(pre[n]);}'
if oldp not in t2:
    print("efi_main PRELOAD missing")
    raise SystemExit(1)
p2.write_text(t2.replace(oldp,newp,1),encoding="utf-8")
print("efi_main.c ok")
p3=root/"scripts/build_all.sh"
t3=p3.read_text(encoding="utf-8",errors="replace")
marker="mkdir -p build/efi_boot/EFI/amni/programs/wineprefix\n"
if marker not in t3:
    print("build_all marker missing")
    raise SystemExit(1)
t3=t3.replace(marker,'mkdir -p build/efi_boot/EFI/amni/programs/wineprefix\nmkdir -p build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32\nmkdir -p "build/efi_boot/EFI/amni/programs/wineprefix/dosdevices/c:/windows/system32"\n',1)
end_marker='echo "OK: build/efi_boot/ ready"'
late=(
'# r284: stage wineboot into prefix C: when wine tree already present (fetch_wine after build_all; re-run safe)\n'
'if [ -f build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe ]; then\n'
'  mkdir -p build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32\n'
'  mkdir -p "build/efi_boot/EFI/amni/programs/wineprefix/dosdevices/c:/windows/system32"\n'
'  cp -f build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32/wineboot.exe\n'
'  cp -f build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe "build/efi_boot/EFI/amni/programs/wineprefix/dosdevices/c:/windows/system32/wineboot.exe"\n'
'  echo "  staged wineboot.exe into wineprefix C:\\\\windows\\\\system32"\n'
'fi\n'
'echo "OK: build/efi_boot/ ready"'
)
if end_marker not in t3:
    print("build_all end missing")
    raise SystemExit(1)
p3.write_text(t3.replace(end_marker,late,1),encoding="utf-8")
print("build_all.sh ok")
wb=root/"build/efi_boot/EFI/amni/programs/usr/lib/wine/x86_64-windows/wineboot.exe"
if wb.is_file():
    d1=root/"build/efi_boot/EFI/amni/programs/wineprefix/drive_c/windows/system32"
    d2=root/"build/efi_boot/EFI/amni/programs/wineprefix/dosdevices/c:/windows/system32"
    d1.mkdir(parents=True,exist_ok=True)
    d2.mkdir(parents=True,exist_ok=True)
    import shutil
    shutil.copy2(wb,d1/"wineboot.exe")
    shutil.copy2(wb,d2/"wineboot.exe")
    print("live efi_boot wineboot staged", wb.stat().st_size)
else:
    print("live wineboot not found, skip stage")
