#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
old="if(!(a3&0x10ull)&&r>0&&(uint64_t)r<(uint64_t)-4096)lx_mt_add((uint64_t)r,((a1+4095)&~4095ull)); return r; }"
new=("if(!(a3&0x10ull)&&r>0&&(uint64_t)r<(uint64_t)-4096)lx_mt_add((uint64_t)r,((a1+4095)&~4095ull));"
" if((a3&0x10ull)&&r>0&&(uint64_t)r<(uint64_t)-4096ull&&a1>=0x1000ull&&a1<=0x40000ull){"
" uint8_t* d=(uint8_t*)(uintptr_t)r;"
" if(!d[0]&&!d[1]){"
" for(int mi=0;mi<MFS_N;mi++){"
" if(!g_mfs[mi].used) continue;"
" const char* nm=g_mfs[mi].name; int hit=0;"
" for(int z=0;nm[z];z++){"
" if((nm[z]=='a'||nm[z]=='A')&&(nm[z+1]=='p'||nm[z+1]=='P')&&(nm[z+2]=='i'||nm[z+2]=='I')&&(nm[z+3]=='s'||nm[z+3]=='S')&&(nm[z+4]=='e'||nm[z+4]=='E')&&(nm[z+5]=='t'||nm[z+5]=='T')){hit=1;break;}"
" }"
" if(!hit) continue;"
" uint8_t* src=g_mfs[mi].big?g_mfs[mi].big:g_mfs[mi].data;"
" uint32_t sz=g_mfs[mi].big?g_mfs[mi].bigsz:g_mfs[mi].size;"
" if(!src||sz<0x40u||(uint64_t)sz>a1) continue;"
" if(src[0]!='M'||src[1]!='Z') continue;"
" for(uint32_t k=0;k<sz;k++) d[k]=src[k];"
" for(uint64_t k=sz;k<a1;k++) d[k]=0;"
" if(g_lx_ser){const char* m=\"[R310-APISET-FILL]\";while(*m)g_lx_ser(*m++);}"
" break;"
" }"
" }"
" }"
" return r; }")
if old not in t:
    print("FAIL: anchor not found")
    i=t.find("return r; }")
    print("nearby",repr(t[i-120:i+40]) if i>0 else "none")
    sys.exit(1)
t=t.replace(old,new,1)
if t==orig:
    print("FAIL: no change"); sys.exit(1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r310 patched",p,"delta",len(t)-len(orig))
