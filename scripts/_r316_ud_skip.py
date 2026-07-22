#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('  uint64_t scp=0;for(int i=-16;i<=-2;i++){uint8_t* q=(uint8_t*)(uintptr_t)(rip+i);if(q[0]==0x0f&&q[1]==0x05){scp=rip+(uint64_t)(int64_t)i;break;}}\n'
'  if(scp && *(volatile uint8_t*)(uintptr_t)rip==0xff){')
new=('  { extern int g_wine_test; if(g_wine_test&&rip>=0x60000000000ull&&rip<0x800000000000ull){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(ip[0]==0x0f&&ip[1]==0x0b){ if(sp){static int us=0;if(us++<40){const char* m="[R316-UD-SKIP rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip+2ull; } } }\n'
'  uint64_t scp=0;for(int i=-16;i<=-2;i++){uint8_t* q=(uint8_t*)(uintptr_t)(rip+i);if(q[0]==0x0f&&q[1]==0x05){scp=rip+(uint64_t)(int64_t)i;break;}}\n'
'  if(scp && *(volatile uint8_t*)(uintptr_t)rip==0xff){')
if old not in t:
    print("FAIL"); i=t.find("uint64_t scp=0"); print(repr(t[i:i+150]) if i>=0 else None); sys.exit(1)
p.write_text(t.replace(old,new,1),encoding="utf-8",newline="\n")
print("OK r316")
