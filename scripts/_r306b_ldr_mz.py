#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
old = "if(base<0x10000ull||base>0x00007fffffffffull){"
new = "if(base<0x10000ull||base>0x00007fffffffffull||((uint8_t*)(uintptr_t)base)[0]!='M'||((uint8_t*)(uintptr_t)base)[1]!='Z'){"
if old not in t:
    raise SystemExit("drop cond missing")
t = t.replace(old, new, 1)
old2 = 'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); }'
new2 = 'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); } lx_peb_fix_ldr();'
if old2 not in t:
    i = t.find("R299-MAPOK")
    raise SystemExit("MAPOK missing " + repr(t[i - 60 : i + 80]))
t = t.replace(old2, new2, 1)
old3 = (
    "else if(v1>=0||v2>=0) g_lx_result=0xC00000D4ull; "
    "else if(a&&b&&a==b) g_lx_result=0; "
    "else g_lx_result=0xC00000D4ull; "
)
new3 = (
    "else if(v1>=0||v2>=0) g_lx_result=0xC00000D4ull; "
    "else if(a&&b&&a==b) g_lx_result=0; "
    "else { uint32_t sa=0,sb=0; "
    "if(a>=0x10000ull){ uint8_t* p=(uint8_t*)(uintptr_t)(a&~0xfffull); if(p[0]=='M'&&p[1]=='Z'){ uint32_t el=*(uint32_t*)(void*)(p+0x3c); if(el>=4&&el<=0x800&&p[el]=='P'&&p[el+1]=='E') sa=*(uint32_t*)(void*)(p+el+8); } "
    "if(!sa){ uint64_t bb=a&~0xfffull; for(int zi=0;zi<0x400&&bb>=0x10000ull;zi++,bb-=0x1000ull){ uint8_t* p=(uint8_t*)(uintptr_t)bb; if(p[0]=='M'&&p[1]=='Z'){ uint32_t el=*(uint32_t*)(void*)(p+0x3c); if(el>=4&&el<=0x800&&p[el]=='P'&&p[el+1]=='E'){ sa=*(uint32_t*)(void*)(p+el+8); break; } } } } } "
    "if(b>=0x10000ull){ int pi=lx_pem_find(b); uint64_t bb=pi>=0?g_lx_pem[pi].base:(b&~0xfffull); uint8_t* p=(uint8_t*)(uintptr_t)bb; if(p[0]=='M'&&p[1]=='Z'){ uint32_t el=*(uint32_t*)(void*)(p+0x3c); if(el>=4&&el<=0x800&&p[el]=='P'&&p[el+1]=='E') sb=*(uint32_t*)(void*)(p+el+8); } } "
    "g_lx_result=(sa&&sb&&sa==sb)?0:0xC00000D4ull; } "
)
if old3 not in t:
    raise SystemExit("amfs tail missing")
t = t.replace(old3, new3, 1)
p.write_text(t, encoding="utf-8")
print("MZ-drop", t.count("!='M'"))
print("MAPOK+fix", t.count("R299-MAPOK]; while(*m3)g_lx_ser(*m3++); } lx_peb_fix_ldr"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
