#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
start=d.find("static int lx_pe_map_image(")
end=d.find("static uint8_t g_lx_random[16];", start)
assert start>0 and end>start
new=(
"static int lx_pe_map_image(const uint8_t* file,uint32_t fsz,uint8_t* base,uint64_t blen){"
" if(!file||fsz<0x40||!base||file[0]!='M'||file[1]!='Z')return -1;"
" uint32_t el=*(const uint32_t*)(const void*)(file+0x3c); if(el+0x18>=fsz)return -1;"
" const uint8_t* nt=file+el; if(nt[0]!='P'||nt[1]!='E')return -1;"
" uint16_t nsec=*(const uint16_t*)(const void*)(nt+6); uint16_t optsz=*(const uint16_t*)(const void*)(nt+20);"
" uint16_t magic=*(const uint16_t*)(const void*)(nt+24);"
" uint32_t soh=*(const uint32_t*)(const void*)(nt+24+60); uint32_t soi=*(const uint32_t*)(const void*)(nt+24+56);"
" if(soi>blen||soh>fsz)return -1; for(uint32_t i=0;i<soi&&i<blen;i++)base[i]=0;"
" uint32_t hc=soh<fsz?soh:fsz; for(uint32_t i=0;i<hc;i++)base[i]=file[i];"
" const uint8_t* sec=nt+24+optsz;"
" for(uint16_t s=0;s<nsec;s++){ const uint8_t* sh=sec+s*40;"
" uint32_t va=*(const uint32_t*)(const void*)(sh+12); uint32_t vs=*(const uint32_t*)(const void*)(sh+8);"
" uint32_t rs=*(const uint32_t*)(const void*)(sh+16); uint32_t pr=*(const uint32_t*)(const void*)(sh+20);"
" uint32_t n=rs; if(vs&&vs<n)n=vs; if(pr+n>fsz) continue; if((uint64_t)va+n>blen) continue;"
" for(uint32_t i=0;i<n;i++)base[va+i]=file[pr+i]; }"
" uint64_t pref=0; if(magic==0x20b) pref=*(const uint64_t*)(const void*)(nt+24+24); else if(magic==0x10b) pref=*(const uint32_t*)(const void*)(nt+24+28);"
" uint64_t actual=(uint64_t)(uintptr_t)base; int64_t delta=(int64_t)(actual-pref);"
" if(delta&&magic==0x20b){ *(uint64_t*)(void*)(base+el+24+24)=actual;"
" uint32_t rrva=*(const uint32_t*)(const void*)(nt+24+112+40); uint32_t rsz=*(const uint32_t*)(const void*)(nt+24+112+44);"
" if(rrva&&rsz&&rrva+rsz<=soi){ uint32_t off=rrva; while(off+8<=rrva+rsz){"
" uint32_t page=*(uint32_t*)(void*)(base+off); uint32_t sz=*(uint32_t*)(void*)(base+off+4); if(sz<8)break;"
" uint32_t cnt=(sz-8)/2; for(uint32_t k=0;k<cnt;k++){ uint16_t e=*(uint16_t*)(void*)(base+off+8+k*2);"
" uint16_t type=(uint16_t)(e>>12); uint16_t o=(uint16_t)(e&0xfff); if(type==0) continue;"
" if(type==10){ uint64_t* p=(uint64_t*)(void*)(base+page+o); if((uint8_t*)(void*)p+8<=base+soi) *p=(uint64_t)((int64_t)(*p)+delta); }"
" else if(type==3){ uint32_t* p=(uint32_t*)(void*)(base+page+o); if((uint8_t*)(void*)p+4<=base+soi) *p=(uint32_t)((int32_t)(*p)+(int32_t)delta); }"
" } off+=sz; } }"
" if(g_lx_ser){ const char* m=\"[R295-RELOC d=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)delta); g_lx_ser(']'); }"
" } return (int)soi; }"
)
d=d[:start]+new+" "+d[end:]
bal=0
for c in d:
    bal+=1 if c=="{" else (-1 if c=="}" else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r295c reloc ok", "R295-RELOC" in d)
