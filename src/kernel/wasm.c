#include <stdint.h>
#include "wasm_hello.h"
#include "wasm_paint.h"
static inline uint8_t winb(uint16_t pt){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(pt));return r;}
static inline void woutb(uint16_t pt,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(pt));}
static void ser_putc(char c){while(!(winb(0x3FD)&0x20)){}woutb(0x3F8,(uint8_t)c);}
static void ser_puts(const char* s){while(*s)ser_putc(*s++);}
typedef struct{uint8_t b,g,r,a;}col_t;
extern void gfx_fill(void* c,int32_t x,int32_t y,int32_t w,int32_t h,col_t col);
extern void gfx_str_ui(void* c,int32_t x,int32_t y,const char* s,col_t col);
#define WLIN (4u*1024u*1024u)
static uint8_t wlin[WLIN];
static uint64_t vs[1024];
static uint64_t loc[128];
static uint32_t globals[32];
static void* g_wgfx=0;static int32_t g_wox=0,g_woy=0;
static uint32_t rdu(const uint8_t** p){uint32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(uint32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);return r;}
static int32_t rds(const uint8_t** p){int32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(int32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<32&&(b&0x40))r|=(int32_t)(~0u<<s);return r;}
static int name_eq(const uint8_t* s,uint32_t n,const char* lit){uint32_t i=0;for(;i<n&&lit[i];i++)if(s[i]!=(uint8_t)lit[i])return 0;return (i==n&&lit[i]==0)?1:0;}
static void putdec(uint32_t v){char t[12];int i=0;if(!v){ser_putc('0');return;}while(v){t[i++]=(char)('0'+(char)(v%10));v/=10;}while(i)ser_putc(t[--i]);}
static void puthex(uint8_t v){const char* h="0123456789abcdef";ser_putc(h[v>>4]);ser_putc(h[v&15]);}
static col_t rgba2col(uint32_t v){col_t c;c.r=(uint8_t)(v>>24);c.g=(uint8_t)(v>>16);c.b=(uint8_t)(v>>8);c.a=(uint8_t)v;return c;}
static void host_log(uint32_t ptr,uint32_t len){uint32_t i;for(i=0;i<len&&(uint64_t)ptr+i<WLIN;i++)ser_putc((char)wlin[ptr+i]);ser_puts("\r\n");}
static void host_draw_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t rgba){if(!g_wgfx)return;gfx_fill(g_wgfx,g_wox+x,g_woy+y,w,h,rgba2col(rgba));}
static void host_draw_text(int32_t x,int32_t y,uint32_t ptr,uint32_t len,uint32_t rgba){if(!g_wgfx)return;char b[256];uint32_t i;for(i=0;i<len&&i<255&&(uint64_t)ptr+i<WLIN;i++)b[i]=(char)wlin[ptr+i];b[i]=0;gfx_str_ui(g_wgfx,g_wox+x,g_woy+y,b,rgba2col(rgba));}
static int wasm_run(const uint8_t* mod,uint32_t len,const char* entry,const uint64_t* args,uint32_t nargs){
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
        if(kind==0){rdu(&p);int hid=name_eq(fn,nl,"host_log")?1:name_eq(fn,nl,"host_draw_rect")?2:name_eq(fn,nl,"host_draw_text")?3:0;if(num_imports<16)host_id[num_imports]=hid;num_imports++;}
        else if(kind==1){p++;uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==2){uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==3){p+=2;}
      }
    } else if(sid==5){
      uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){uint8_t fl=*p++;mem_min=rdu(&p);if(fl&1)rdu(&p);}
    } else if(sid==6){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){p++;p++;uint8_t oop=*p++;int32_t gv=0;if(oop==0x41)gv=rds(&p);while(p<end&&*p!=0x0b)p++;if(p<end)p++;if(i<32)globals[i]=(uint32_t)gv;}
    } else if(sid==7){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){uint32_t nl=rdu(&p);const uint8_t* nm=p;p+=nl;uint8_t kind=*p++;uint32_t idx=rdu(&p);if(kind==0&&name_eq(nm,nl,entry))main_funcidx=idx;}
    } else if(sid==10){
      code_count=rdu(&p);code_start=p;
    } else if(sid==11){
      uint32_t n=rdu(&p);
      for(uint32_t i=0;i<n;i++){uint32_t flags=rdu(&p);uint32_t off=0;if(flags==2)rdu(&p);if(flags==0||flags==2){uint8_t oop=*p++;if(oop==0x41)off=(uint32_t)rds(&p);p++;}uint32_t dl=rdu(&p);for(uint32_t k=0;k<dl;k++){if((uint64_t)off+k<WLIN)wlin[off+k]=p[k];}p+=dl;}
    }
    p=snext;
  }
  if((uint64_t)mem_min*65536u>WLIN){ser_puts("[wasm] mem too large\r\n");return -2;}
  if(main_funcidx==0xffffffffu){ser_puts("[wasm] no '");ser_puts(entry);ser_puts("' export\r\n");return -3;}
  uint32_t defidx=main_funcidx-num_imports;
  const uint8_t* cp=code_start;const uint8_t* body=0;const uint8_t* bend=0;uint32_t nloc=0;
  for(uint32_t i=0;i<code_count;i++){
    uint32_t bsz=rdu(&cp);const uint8_t* bnext=cp+bsz;
    if(i==defidx){uint32_t lg=rdu(&cp);for(uint32_t j=0;j<lg;j++){uint32_t c=rdu(&cp);nloc+=c;cp++;}body=cp;bend=bnext;}
    cp=bnext;
  }
  if(!body){ser_puts("[wasm] no body\r\n");return -4;}
  for(uint32_t i=0;i<nargs&&i<128;i++)loc[i]=args[i];
  for(uint32_t i=nargs;i<nargs+nloc&&i<128;i++)loc[i]=0;
  int sp=0;const uint8_t* ip=body;
  while(ip<bend){
    uint8_t op=*ip++;
    if(op==0x41){int32_t v=rds(&ip);vs[sp++]=(uint32_t)v;}
    else if(op==0x42){int64_t v=0;int s=0;uint8_t b;do{b=*ip++;v|=(int64_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<64&&(b&0x40))v|=(int64_t)(~0ull<<s);vs[sp++]=(uint64_t)v;}
    else if(op==0x1a){sp--;}
    else if(op==0x20){uint32_t l=rdu(&ip);vs[sp++]=loc[l];}
    else if(op==0x21){uint32_t l=rdu(&ip);loc[l]=vs[--sp];}
    else if(op==0x22){uint32_t l=rdu(&ip);loc[l]=vs[sp-1];}
    else if(op==0x23){uint32_t g=rdu(&ip);vs[sp++]=g<32?globals[g]:0;}
    else if(op==0x24){uint32_t g=rdu(&ip);if(g<32)globals[g]=(uint32_t)vs[--sp];else sp--;}
    else if(op==0x6a){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a+b);}
    else if(op==0x6b){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a-b);}
    else if(op==0x6c){uint32_t b=(uint32_t)vs[--sp];uint32_t a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a*b);}
    else if(op==0x10){uint32_t f=rdu(&ip);
      if(f<num_imports){int hid=host_id[f];
        if(hid==1){uint32_t l=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];host_log(pt,l);}
        else if(hid==2){uint32_t rg=(uint32_t)vs[--sp];int32_t h=(int32_t)(uint32_t)vs[--sp];int32_t w=(int32_t)(uint32_t)vs[--sp];int32_t y=(int32_t)(uint32_t)vs[--sp];int32_t x=(int32_t)(uint32_t)vs[--sp];host_draw_rect(x,y,w,h,rg);}
        else if(hid==3){uint32_t rg=(uint32_t)vs[--sp];uint32_t ln=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];int32_t y=(int32_t)(uint32_t)vs[--sp];int32_t x=(int32_t)(uint32_t)vs[--sp];host_draw_text(x,y,pt,ln,rg);}
      } else {ser_puts("[wasm] nested call unimpl\r\n");}
    }
    else if(op==0x0f){break;}
    else if(op==0x0b){break;}
    else if(op==0x01){}
    else{ser_puts("[wasm] unimpl op 0x");puthex(op);ser_puts("\r\n");break;}
  }
  return sp>0?(int)(uint32_t)vs[sp-1]:0;
}
int amni_wasm_selftest(void){
  ser_puts("[wasm] in-kernel runtime: loading embedded hello.wasm (");putdec(hello_wasm_len);ser_puts(" bytes)\r\n");
  int r=wasm_run(hello_wasm,hello_wasm_len,"amni_main",0,0);
  ser_puts("[wasm] amni_main returned ");putdec((uint32_t)r);ser_puts(" (expect 17)\r\n");
  return r;
}
void amni_wasm_render(void* ctx,int32_t ox,int32_t oy,int32_t ow,int32_t oh){
  g_wgfx=ctx;g_wox=ox;g_woy=oy;
  uint64_t a[2];a[0]=(uint32_t)ow;a[1]=(uint32_t)oh;
  wasm_run(paint_wasm,paint_wasm_len,"render",a,2);
}
