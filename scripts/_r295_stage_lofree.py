#!/usr/bin/env python3
from pathlib import Path
ep=Path("src/kernel/efi_main.c")
ed=ep.read_text(encoding="utf-8",errors="replace")
old_pre='static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so"'
if old_pre in ed and "/usr/lib/wine/x86_64-windows/kernel32.dll" not in ed[ed.find(old_pre):ed.find(old_pre)+600]:
    ed=ed.replace(old_pre, old_pre+
        ',"/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/kernel32.dll"'
        ',"/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll"'
        ',"/usr/lib/wine/x86_64-windows/sechost.dll","/usr/lib/wine/x86_64-windows/advapi32.dll"'
        ',"/usr/lib/wine/x86_64-windows/apisetschema.dll"',1)
    print("pre extended")
else:
    print("pre skip", old_pre in ed)
marker='amni_mfs_preload("/wineprefix/drive_c/windows/system32/wineboot.exe",wbd,wbsz);'
if marker in ed and "R295-STAGE" not in ed:
    extra=marker+r'''{static const char* pe[]={"/usr/lib/wine/x86_64-windows/kernel32.dll","/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll","/usr/lib/wine/x86_64-windows/apisetschema.dll",0};for(int pi=0;pe[pi];pi++){uint32_t psz=0;uint8_t* pd=amni_mfs_get(pe[pi],&psz);if(pd&&psz){const char* bn=pe[pi];while(*bn)bn++;while(bn>pe[pi]&&bn[-1]!='/')bn--;char dp[180];int di=0;const char* px="/wineprefix/drive_c/windows/system32/";for(int k=0;px[k]&&di<160;k++)dp[di++]=px[k];for(int k=0;bn[k]&&di<178;k++)dp[di++]=bn[k];dp[di]=0;amni_mfs_preload(dp,pd,psz);ser_puts("[R295-STAGE ");ser_puts(dp);ser_puts("]\n");}}}'''
    ed=ed.replace(marker,extra,1)
    print("stage added")
else:
    print("stage skip")
ep.write_text(ed,encoding="utf-8")
sp=Path("src/kernel/efi_syscalls.c")
sd=sp.read_text(encoding="utf-8",errors="replace")
if "R295-LOFREE" not in sd:
    needle="uint64_t pages = (len + 4095) / 4096;"
    if needle not in sd:
        raise SystemExit("needle missing")
    inj=needle+r''' { extern int g_wine_test; if(g_wine_test&&!addr&&len>0&&len<=0x4000000ull){ static uint64_t s_lo=0x10000000ull; uint64_t va=(s_lo+0xffffull)&~0xffffull; if(va+((len+4095)&~4095ull)<0x70000000ull){ uint64_t pg=(len+4095)/4096; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end&&amni_map_phys(va,pp,pg)==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln); s_lo=va+ln; if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R295-LOFREE va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} return (void*)(uintptr_t)va; }}}}'''
    sd=sd.replace(needle,inj,1)
    sp.write_text(sd,encoding="utf-8")
    print("LOFREE ok")
else:
    print("LOFREE already")
print("stage_lofree done")
