#!/usr/bin/env python3
from pathlib import Path
root = Path(__file__).resolve().parents[1]
# --- efi_syscalls: /sys cpu stubs after statm ---
ep = root / "src" / "kernel" / "efi_syscalls.c"
t = ep.read_text(encoding="utf-8", errors="replace")
needle = 'if (seqz(path,"/proc/self/statm")) { uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="131072 16384 4096 8192 0 32768 0\\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; return fd; } } }'
if needle not in t:
    raise SystemExit("statm needle missing")
cpu_stub = (
needle
+ ' if(seqz(path,"/sys/devices/system/cpu/online")||seqz(path,"/sys/devices/system/cpu/possible")||seqz(path,"/sys/devices/system/cpu/present")||seqz(path,"/sys/devices/system/cpu/cpu0/online")){ uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="0\\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int sc=0;if(sc++<20){const char* m="[R301-CPU path]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}} return fd; } } }'
+ ' if(seqz(path,"/proc/cpuinfo")){ uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="processor\\t: 0\\nvendor_id\\t: GenuineIntel\\ncpu family\\t: 6\\nmodel\\t\\t: 60\\nmodel name\\t: Amni-Core\\nstepping\\t: 1\\ncpu MHz\\t\\t: 2000.000\\ncache size\\t: 8192 KB\\nphysical id\\t: 0\\nsiblings\\t: 1\\ncore id\\t\\t: 0\\ncpu cores\\t: 1\\n\\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; return fd; } } }'
)
t = t.replace(needle, cpu_stub, 1)
ep.write_text(t, encoding="utf-8")
print("efi cpu stubs ok")
# --- linuxabi: epoll pump boost + PE SYSINFO logical processor ---
lp = root / "src" / "kernel" / "linuxabi.c"
d = lp.read_text(encoding="utf-8", errors="replace")
old_ep = "for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); if(to==0)return 0; if(to>0&&++it>(to>>1)+1)return 0;"
new_ep = "for(int pz=0;pz<LX_NTH*4;pz++){ if(!lx_run_one())amni_linux_pump_threads(); } if(to==0)return 0; if(to>0&&++it>(to>>1)+1)return 0; if(to<0&&((++it)&0x3ff)==0){ static int el=0; if(g_wine_test&&g_lx_ser&&el++<20){ const char* m=\"[R301-EPOLL-PUMP]\"; while(*m)g_lx_ser(*m++); } }"
if old_ep not in d:
    raise SystemExit("epoll needle missing")
d = d.replace(old_ep, new_ep, 1)
# Expand SYSINFO PE handler: after class 0 handling, add class 73/107
old_si = "if(cls==0u&&len>=64u){ *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=1; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint64_t*)(void*)(buf+16)=0x7fffffe00000ull; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=64*1024u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=64; } else if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n; g_lx_result=0;"
new_si = (
"if(cls==0u&&len>=64u){ *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=1; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint64_t*)(void*)(buf+16)=0x7fffffe00000ull; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=64*1024u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=64; }"
" else if((cls==73u||cls==0x49u)&&len>=32u){ for(uint32_t zi=0;zi<len&&zi<64u;zi++)buf[zi]=0; *(uint64_t*)(void*)buf=1ull; *(uint32_t*)(void*)(buf+8)=0; buf[16]=1; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=32; if(g_lx_ser){const char* m=\"[R301-SYSINFO-LP]\";while(*m)g_lx_ser(*m++);} }"
" else if((cls==107u||cls==0x6bu)&&len>=48u){ for(uint32_t zi=0;zi<len&&zi<128u;zi++)buf[zi]=0; *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=48; *(uint64_t*)(void*)(buf+8)=1ull; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; if(g_lx_ser){const char* m=\"[R301-SYSINFO-LPEX]\";while(*m)g_lx_ser(*m++);} }"
" else if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n; g_lx_result=0;"
)
if old_si not in d:
    raise SystemExit("sysinfo needle missing: " + repr(d[d.find("cls==0u&&len>=64u"):d.find("cls==0u&&len>=64u")+200] if "cls==0u&&len>=64u" in d else "none"))
d = d.replace(old_si, new_si, 1)
lp.write_text(d, encoding="utf-8")
print("linuxabi epoll+sysinfo ok")
bal = sum(1 if c == "{" else -1 if c == "}" else 0 for c in d)
print("linuxabi bal", bal)
bal2 = sum(1 if c == "{" else -1 if c == "}" else 0 for c in ep.read_text(encoding="utf-8", errors="replace"))
print("efi bal", bal2)
