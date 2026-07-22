#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
i=t.find("uint32_t need=12u; uint32_t dlen=0u; uint32_t typ=1u;")
if i<0:
    print("FAIL need"); sys.exit(1)
j=t.find("} else if(nr==0x96ull", i)
if j<0:
    print("FAIL end"); sys.exit(1)
old=t[i:j]
new=(
"uint32_t need=12u; uint32_t dlen=0u; uint32_t typ=1u; uint8_t payload[64]; uint32_t plen=0;"
" if(vch0==((uint16_t)'S')&&vch1==((uint16_t)'a')){ typ=4u; plen=4; payload[0]=1;payload[1]=0;payload[2]=0;payload[3]=0; }"
" else if((vch0==((uint16_t)'V')&&vch1==((uint16_t)'e'))||(vch0==((uint16_t)'C')&&vch1==((uint16_t)'u'))){"
" typ=1u; const char* vs=\"10.0\"; for(plen=0;vs[plen]&&plen<8;plen++){ payload[plen*2]=(uint8_t)vs[plen]; payload[plen*2+1]=0; }"
" payload[plen*2]=0; payload[plen*2+1]=0; plen=plen*2+2; }"
" else if(vch0==((uint16_t)'S')&&vch1==((uint16_t)'y')){"
" typ=1u; const char* vs=\"C:\\\\windows\"; for(plen=0;vs[plen]&&plen<20;plen++){ payload[plen*2]=(uint8_t)vs[plen]; payload[plen*2+1]=0; }"
" payload[plen*2]=0; payload[plen*2+1]=0; plen=plen*2+2; }"
" else { typ=1u; plen=2; payload[0]=0; payload[1]=0; }"
" dlen=plen;"
" if(qcls==0u)need=16u; else if(qcls==1u)need=24u+dlen; else if(qcls==2u)need=12u+dlen;"
" else { g_lx_result=0xC0000003ull; if(g_wine_test&&g_lx_ser){ static int qb=0; if(qb++<20){ const char* m=\"[R327-QVK-BADCLS \"; while(*m)g_lx_ser(*m++); lxhex(qcls); g_lx_ser(']'); } } }"
" if(g_lx_result!=0xC0000003ull){"
" if(!qbuf||(uint64_t)(uintptr_t)qbuf<0x1000ull||qlen<need){"
" if(qret)*qret=need; g_lx_result=0xC0000023ull;"
" if(g_wine_test&&g_lx_ser){ static int qs=0; if(qs++<20){ const char* m=\"[R327-QVK-SMALL]\"; while(*m)g_lx_ser(*m++); } }"
" } else {"
" for(uint32_t zi=0;zi<qlen&&zi<256u;zi++)qbuf[zi]=0;"
" if(qcls==2u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=dlen; for(uint32_t k=0;k<dlen&&k<64u;k++)qbuf[12+k]=payload[k]; }"
" else if(qcls==0u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=0; *(uint32_t*)(void*)(qbuf+12)=0; }"
" else if(qcls==1u){ *(uint32_t*)(void*)qbuf=0; *(uint32_t*)(void*)(qbuf+4)=typ; *(uint32_t*)(void*)(qbuf+8)=0; *(uint32_t*)(void*)(qbuf+12)=dlen; *(uint32_t*)(void*)(qbuf+16)=0; for(uint32_t k=0;k<dlen&&k<64u;k++)qbuf[20+k]=payload[k]; }"
" if(qret)*qret=need; g_lx_result=0;"
" if(g_wine_test&&g_lx_ser){ static int qk=0; if(qk++<40){ const char* m=\"[R327-QVK ok cls=\"; while(*m)g_lx_ser(*m++); lxhex(qcls);"
" const char* m2=\" ty=\"; while(*m2)g_lx_ser(*m2++); lxhex(typ); const char* m3=\" dl=\"; while(*m3)g_lx_ser(*m3++); lxhex(dlen);"
" const char* m4=\" n=\"; while(*m4)g_lx_ser(*m4++); if(vch0){ g_lx_ser((char)(vch0<128?(char)vch0:'?')); if(vch1)g_lx_ser((char)(vch1<128?(char)vch1:'?')); } else g_lx_ser('-'); g_lx_ser(']'); } }"
" } }"
)
ob=old.count("{")-old.count("}")
nb=new.count("{")-new.count("}")
print("bal old",ob,"new",nb)
if nb!=ob:
    print("FAIL balance"); sys.exit(1)
p.write_text(t[:i]+new+t[j:],encoding="utf-8",newline="\n")
print("OK r327", p.read_text(encoding="utf-8").count("R327-QVK"))
