#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R295-OPEN" in d
assert "R295-READ" not in d
# Insert after CreateSection block, before MapView - find SECT marker end
# Actually inject handlers for 0xa2 ReadFile and 0x90 QuerySection before final else / unk
# Find MapView block start
m=d.find("} else if(nr==0x5cull){")
if m<0:
    # mapview might use different format
    m=d.find("nr==0x5cull")
    print("5c at", m, repr(d[m-20:m+80]) if m>=0 else "")
# Insert ReadFile and QuerySection before 0x5c or before 0x78 or before 0x9b
ins_at=d.find("} else if(nr==0x78ull){ g_lx_result=0;")
if ins_at<0:
    ins_at=d.find("} else if(nr==0x9bull||nr==0x9dull)")
assert ins_at>0
handlers=(
"} else if(nr==0xa2ull){"
" uint64_t fh=g_lx_a3; int fi=(int)(fh-0x200ull);"
" uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a4; uint32_t len=(uint32_t)g_lx_a5;"
" uint64_t* iosb=g_lx_guest_rsp?(uint64_t*)(uintptr_t)g_lx_a2:0;"
" /* NtReadFile: Handle r10=a3, Event rdx=a2, ApcRoutine r8=a4? WAIT */"
" /* correct: Handle=r10=a3, Event=rdx=a2, ApcRoutine=r8=a4, ApcContext=r9=a5, IoStatusBlock=stack+28, Buffer=stack+30, Length=stack+38, ByteOffset=stack+40, Key=stack+48 */"
" buf=g_lx_guest_rsp?(uint8_t*)(uintptr_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x30ull):0;"
" len=g_lx_guest_rsp?(uint32_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x38ull):0;"
" iosb=g_lx_guest_rsp?(uint64_t*)(uintptr_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0;"
" int64_t off=0; if(g_lx_guest_rsp){ uint64_t bop=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x40ull); if(bop>=0x1000ull) off=*(int64_t*)(uintptr_t)bop; }"
" if(fi>=0&&fi<LX_PEF&&g_lx_pef[fi].used&&buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len){"
" uint32_t av=g_lx_pef[fi].size; uint32_t o=(uint32_t)(off>0?off:0); uint32_t n=len;"
" if(o>=av) n=0; else if(o+n>av) n=av-o;"
" for(uint32_t i=0;i<n;i++) buf[i]=g_lx_pef[fi].data[o+i];"
" if(iosb&&(uint64_t)(uintptr_t)iosb>=0x1000ull){ *(uint32_t*)(void*)iosb=0; *(uint32_t*)(void*)((uint8_t*)iosb+4)=0; *(uint64_t*)(void*)((uint8_t*)iosb+8)=n; }"
" g_lx_result=0; if(g_lx_ser){ const char* m=\"[R295-READ n=\"; while(*m)g_lx_ser(*m++); lxhex(n); g_lx_ser(']'); }"
" } else g_lx_result=0xC0000008ull;"
" } else if(nr==0x90ull){"
" uint64_t sh=g_lx_a3; int si=(int)(sh-0x300ull);"
" uint32_t cls=(uint32_t)g_lx_a2; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a4; uint32_t len=(uint32_t)g_lx_a5;"
" if(si>=0&&si<LX_PES&&g_lx_pes[si].used&&buf&&(uint64_t)(uintptr_t)buf>=0x1000ull){"
" int fi=g_lx_pes[si].fi; uint32_t fsz=g_lx_pef[fi].size; uint8_t* file=g_lx_pef[fi].data; uint64_t soi=fsz;"
" if(file&&fsz>=0x40){ uint32_t el=*(uint32_t*)(void*)(file+0x3c); if(el+24+56<fsz) soi=*(uint32_t*)(void*)(file+el+24+56); }"
" for(uint32_t i=0;i<len&&i<64;i++) buf[i]=0;"
" if(cls==0u&&len>=24u){ *(uint32_t*)(void*)buf=0x1000000u; *(uint64_t*)(void*)(buf+8)=soi; *(uint32_t*)(void*)(buf+16)=0x2u; g_lx_result=0; }"
" else if(cls==1u&&len>=16u){ *(uint64_t*)(void*)buf=soi; *(uint64_t*)(void*)(buf+8)=0; g_lx_result=0; }"
" else { g_lx_result=0; }"
" if(g_lx_ser){ const char* m=\"[R295-QSECT cls=\"; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=\" soi=\"; while(*m2)g_lx_ser(*m2++); lxhex(soi); g_lx_ser(']'); }"
" } else g_lx_result=0xC0000008ull;"
" } else if(nr==0x49ull){ g_lx_result=0;"
)
d=d[:ins_at]+handlers+d[ins_at:]
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r295b ok READ/QSECT", "R295-READ" in d, "R295-QSECT" in d)
