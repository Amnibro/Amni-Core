#include <stdint.h>
#include "wasm_hello.h"
static inline uint8_t winb(uint16_t pt){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(pt));return r;}
static inline void woutb(uint16_t pt,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(pt));}
static void ser_putc(char c){while(!(winb(0x3FD)&0x20)){}woutb(0x3F8,(uint8_t)c);}
static void ser_puts(const char* s){while(*s)ser_putc(*s++);}
#define WLIN (4u*1024u*1024u)
static uint8_t wlin[WLIN];
static uint64_t vs[1024];
static uint64_t loc[128];
static uint32_t rdu(const uint8_t** p){uint32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(uint32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);return r;}
static int32_t rds(const uint8_t** p){int32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(int32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<32&&(b&0x40))r|=(int32_t)(~0u<<s);return r;}
static int name_eq(const uint8_t* s,uint32_t n,const char* lit){uint32_t i=0;for(;i<n&&lit[i];i++)if(s[i]!=(uint8_t)lit[i])return 0;return (i==n&&lit[i]==0)?1:0;}
static void putdec(uint32_t v){char t[12];int i=0;if(!v){ser_putc('0');return;}while(v){t[i++]=(char)('0'+(char)(v%10));v/=10;}while(i)ser_putc(t[--i]);}
static void puthex(uint8_t v){const char* h="0123456789abcdef";ser_putc(h[v>>4]);ser_putc(h[v&15]);}
static void host_log(uint32_t ptr,uint32_t len){uint32_t i;for(i=0;i<len&&(uint64_t)ptr+i<WLIN;i++)ser_putc((char)wlin[ptr+i]);ser_puts("\r\n");}
int amni_wasm_run(const uint8_t* mod,uint32_t len){
  if(len<8||mod[0]!=0x00||mod[1]!=0x61||mod[2]!=0x73||mod[3]!=0x6d){ser_puts("[wasm] bad magic\r\n");return -1;}
  const uint8_t* p=mod+8;const uint8_t* end=mod+len;
  uint32_t num_imports=0;int host_id[16];uint32_t mem_min=0;
  const uint8_t* code_start=0;uint32_t code_count=0;uint32_t main_funcidx=0xffffffffu;
  for(int z=0;z<16;z++)host_id[z]=0;
  while(p<end){
    uint8_t sid=*p++;uint32_t ssz=rdu(&p);const uint8_t* snext=p+ssz;
    if(sid==2){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){
        uint32_t ml=rdu(&p);p+=ml;
        uint32_t nl=rdu(&p);const uint8_t* fn=p;p+=nl;
        uint8_t kind=*p++;
        if(kind==0){rdu(&p);if(num_imports<16)host_id[num_imports]=name_eq(fn,nl,"host_log")?1:0;num_imports++;}
        else if(kind==1){p++;uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==2){uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==3){p+=2;}
      }
    } else if(sid==5){
      uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){uint8_t fl=*p++;mem_min=rdu(&p);if(fl&1)rdu(&p);}
    } else if(sid==7){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){uint32_t nl=rdu(&p);const uint8_t* nm=p;p+=nl;uint8_t kind=*p++;uint32_t idx=rdu(&p);if(kind==0&&name_eq(nm,nl,"amni_main"))main_funcidx=idx;}
    } else if(sid==10){
      code_count=rdu(&p);code_start=p;
    } else if(sid==11){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){uint32_t flags=rdu(&p);uint32_t off=0;if(flags==2)rdu(&p);if(flags==0||flags==2){uint8_t oop=*p++;if(oop==0x41)off=(uint32_t)rds(&p);p++;}uint32_t dl=rdu(&p);for(uint32_t k=0;k<dl;k++){if((uint64_t)off+k<WLIN)wlin[off+k]=p[k];}p+=dl;}
    }
    p=snext;
  }
  if((uint64_t)mem_min*65536u>WLIN){ser_puts("[wasm] mem too large (");putdec(mem_min);ser_puts(" pages)\r\n");return -2;}
  if(main_funcidx==0xffffffffu){ser_puts("[wasm] no amni_main export\r\n");return -3;}
  uint32_t defidx=main_funcidx-num_imports;
  const uint8_t* cp=code_start;const uint8_t* body=0;const uint8_t* bend=0;uint32_t nloc=0;
  for(uint32_t i=0;i<code_count;i++){
    uint32_t bsz=rdu(&cp);const uint8_t* bnext=cp+bsz;
    if(i==defidx){uint32_t lg=rdu(&cp);for(uint32_t j=0;j<lg;j++){uint32_t c=rdu(&cp);nloc+=c;cp++;}body=cp;bend=bnext;}
    cp=bnext;
  }
  if(!body){ser_puts("[wasm] no body for amni_main\r\n");return -4;}
  int sp=0;for(uint32_t i=0;i<nloc&&i<128;i++)loc[i]=0;
  const uint8_t* ip=body;
  while(ip<bend){
    uint8_t op=*ip++;
    if(op==0x41){int32_t v=rds(&ip);vs[sp++]=(uint32_t)v;}
    else if(op==0x42){int64_t v=0;int s=0;uint8_t b;do{b=*ip++;v|=(int64_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<64&&(b&0x40))v|=(int64_t)(~0ull<<s);vs[sp++]=(uint64_t)v;}
    else if(op==0x1a){sp--;}
    else if(op==0x20){uint32_t l=rdu(&ip);vs[sp++]=loc[l];}
    else if(op==0x21){uint32_t l=rdu(&ip);loc[l]=vs[--sp];}
    else if(op==0x22){uint32_t l=rdu(&ip);loc[l]=vs[sp-1];}
    else if(op==0x6a){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a+b);}
    else if(op==0x6b){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a-b);}
    else if(op==0x6c){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a*b);}
    else if(op==0x10){uint32_t f=rdu(&ip);if(f<num_imports){if(host_id[f]==1){uint32_t l=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];host_log(pt,l);}}else{ser_puts("[wasm] nested call unimpl\r\n");}}
    else if(op==0x0f){break;}
    else if(op==0x0b){break;}
    else if(op==0x01){}
    else{ser_puts("[wasm] unimpl op 0x");puthex(op);ser_puts("\r\n");break;}
  }
  return sp>0?(int)(uint32_t)vs[sp-1]:0;
}
int amni_wasm_selftest(void){
  ser_puts("[wasm] in-kernel runtime: loading embedded hello.wasm (");putdec(hello_wasm_len);ser_puts(" bytes)\r\n");
  int r=amni_wasm_run(hello_wasm,hello_wasm_len);
  ser_puts("[wasm] amni_main returned ");putdec((uint32_t)r);ser_puts(" (expect 17)\r\n");
  return r;
}
