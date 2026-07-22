#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int n9=0; if(n9++<30){ const char* m=\"[R325-9B-OK]\"; while(*m)g_lx_ser(*m++); } } }"
new=(
"else if(nr==0x9bull||nr==0x9dull){"
" uint32_t qcls=(uint32_t)g_lx_a4; uint8_t* qbuf=(uint8_t*)(uintptr_t)g_lx_a5;"
" uint32_t qlen=0; uint32_t* qret=0;"
" if(g_lx_guest_rsp){ qlen=(uint32_t)*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull);"
" uint64_t rp=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x30ull);"
" if(rp>=0x1000ull)qret=(uint32_t*)(uintptr_t)rp; }"
" uint16_t vch0=0,vch1=0; uint8_t* vus=(uint8_t*)(uintptr_t)g_lx_a2;"
" if(vus&&(uint64_t)(uintptr_t)vus>=0x1000ull){ uint16_t vl=*(uint16_t*)(void*)vus; uint64_t vb=*(uint64_t*)(void*)(vus+8);"
" if(vb>=0x1000ull&&vl>=2){ vch0=*(uint16_t*)(uintptr_t)vb; if(vl>=4)vch1=*(uint16_t*)(uintptr_t)(vb+2); } }"
" uint32_t need=12u; uint32_t dlen=0u; uint32_t typ=1u;"
" if(qcls==0u)need=16u; else if(qcls==1u)need=24u; else if(qcls==2u)need=12u;"
" else { g_lx_result=0xC0000003ull; if(g_wine_test&&g_lx_ser){ static int qb=0; if(qb++<20){ const char* m=\"[R326-QVK-BADCLS \"; while(*m)g_lx_ser(*m++); lxhex(qcls); g_lx_ser(']'); } } }"
" if(g_lx_result!=0xC0000003ull){"
" if(!qbuf||(uint64_t)(uintptr_t)qbuf<0x1000ull||qlen<need){"
" if(qret)*qret=need; g_lx_result=0xC0000023ull;"
" if(g_wine_test&&g_lx_ser){ static int qs=0; if(qs++<20){ const char* m=\"[R326-QVK-SMALL]\"; while(*m)g_lx_ser(*m++); } }"
" } else {"
" for(uint32_t zi=0;zi<qlen&&zi<256u;zi++)qbuf[zi]=0;"
" if(qcls==2u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=dlen; }"
" else if(qcls==0u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=0; *(uint32_t*)(void*)(qbuf+12)=0; }"
" else if(qcls==1u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=0; *(uint32_t*)(void*)(qbuf+12)=dlen; *(uint32_t*)(void*)(qbuf+16)=0; }"
" if(qret)*qret=need; g_lx_result=0;"
" if(g_wine_test&&g_lx_ser){ static int qk=0; if(qk++<40){ const char* m=\"[R326-QVK ok cls=\"; while(*m)g_lx_ser(*m++); lxhex(qcls);"
" const char* m2=\" ln=\"; while(*m2)g_lx_ser(*m2++); lxhex(qlen); const char* m3=\" n=\";"
" while(*m3)g_lx_ser(*m3++); if(vch0){ g_lx_ser((char)(vch0<128?(char)vch0:'?')); if(vch1)g_lx_ser((char)(vch1<128?(char)vch1:'?')); } else g_lx_ser('-'); g_lx_ser(']'); } }"
" } } }"
)
if old not in t:
    print("FAIL find 9b block")
    # show nearby
    i=t.find("0x9bull")
    print(repr(t[i:i+200]) if i>=0 else "no 9b")
    sys.exit(1)
t=t.replace(old,new,1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r326 qvk")
