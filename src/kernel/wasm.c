#include <stdint.h>
#include "wasm_hello.h"
#include "wasm_list.h"
#include "wasm_browser.h"
#include "wasm_coreexplore.h"
static inline uint8_t winb(uint16_t pt){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(pt));return r;}
static inline void woutb(uint16_t pt,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(pt));}
static void ser_putc(char c){while(!(winb(0x3FD)&0x20)){}woutb(0x3F8,(uint8_t)c);}
static void ser_puts(const char* s){while(*s)ser_putc(*s++);}
typedef struct{uint8_t b,g,r,a;}col_t;
extern void gfx_fill(void* c,int32_t x,int32_t y,int32_t w,int32_t h,col_t col);
extern void gfx_str_ui(void* c,int32_t x,int32_t y,const char* s,col_t col);
extern int amni_host_fetch(const char* url,int url_len,char* out,int out_max);
extern void gfx_str(void* c,int32_t x,int32_t y,const char* s,col_t col,col_t bg,int32_t sc);
extern int32_t gfx_str_w(const char* s,int32_t sc);
#define WLIN (4u*1024u*1024u)
static uint8_t wlin[WLIN];
static uint64_t vs[2048];
static uint64_t loc[256];
static uint32_t globals[32];
static void* g_wgfx=0;static int32_t g_wox=0,g_woy=0;
static uint32_t rdu(const uint8_t** p){uint32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(uint32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);return r;}
static int32_t rds(const uint8_t** p){int32_t r=0;int s=0;uint8_t b;do{b=**p;(*p)++;r|=(int32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<32&&(b&0x40))r|=(int32_t)(~0u<<s);return r;}
static const uint8_t* skip_leb(const uint8_t* p){while(*p&0x80)p++;return p+1;}
static const uint8_t* skip_imm(uint8_t op,const uint8_t* p){
  if(op==0x41||op==0x42)return skip_leb(p);
  if(op==0x43)return p+4;
  if(op==0x44)return p+8;
  if(op==0x20||op==0x21||op==0x22||op==0x23||op==0x24||op==0x0c||op==0x0d||op==0x10)return skip_leb(p);
  if(op==0x0e){uint32_t n=0;int s=0;uint8_t b;do{b=*p++;n|=(uint32_t)(b&0x7f)<<s;s+=7;}while(b&0x80);for(uint32_t i=0;i<n+1;i++)p=skip_leb(p);return p;}
  if(op==0x11)return skip_leb(skip_leb(p));
  if(op>=0x28&&op<=0x3e)return skip_leb(skip_leb(p));
  if(op==0x3f||op==0x40)return p+1;
  return p;
}
static const uint8_t* scan_end(const uint8_t* p,const uint8_t* end){int d=1;while(p<end){uint8_t op=*p++;if(op==0x02||op==0x03||op==0x04){p++;d++;}else if(op==0x0b){d--;if(d==0)return p;}else if(op==0x05){}else p=skip_imm(op,p);}return p;}
static const uint8_t* scan_else(const uint8_t* p,const uint8_t* end){int d=1;while(p<end){uint8_t op=*p++;if(op==0x02||op==0x03||op==0x04){p++;d++;}else if(op==0x0b){d--;if(d==0)return p;}else if(op==0x05&&d==1)return p;else p=skip_imm(op,p);}return p;}
static int name_eq(const uint8_t* s,uint32_t n,const char* lit){uint32_t i=0;for(;i<n&&lit[i];i++)if(s[i]!=(uint8_t)lit[i])return 0;return (i==n&&lit[i]==0)?1:0;}
static void putdec(uint32_t v){char t[12];int i=0;if(!v){ser_putc('0');return;}while(v){t[i++]=(char)('0'+(char)(v%10));v/=10;}while(i)ser_putc(t[--i]);}
static void puthex(uint8_t v){const char* h="0123456789abcdef";ser_putc(h[v>>4]);ser_putc(h[v&15]);}
static col_t rgba2col(uint32_t v){col_t c;c.r=(uint8_t)(v>>24);c.g=(uint8_t)(v>>16);c.b=(uint8_t)(v>>8);c.a=(uint8_t)v;return c;}
static void host_log(uint32_t ptr,uint32_t len){uint32_t i;for(i=0;i<len&&(uint64_t)ptr+i<WLIN;i++)ser_putc((char)wlin[ptr+i]);ser_puts("\r\n");}
static void host_draw_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t rgba){if(!g_wgfx)return;gfx_fill(g_wgfx,g_wox+x,g_woy+y,w,h,rgba2col(rgba));}
static void host_draw_text(int32_t x,int32_t y,uint32_t ptr,uint32_t len,uint32_t rgba){if(!g_wgfx)return;char b[256];uint32_t i;for(i=0;i<len&&i<255&&(uint64_t)ptr+i<WLIN;i++)b[i]=(char)wlin[ptr+i];b[i]=0;gfx_str_ui(g_wgfx,g_wox+x,g_woy+y,b,rgba2col(rgba));}
static void host_text_sz(int32_t x,int32_t y,uint32_t ptr,uint32_t len,uint32_t rgba,int32_t sz){if(!g_wgfx)return;char b[256];uint32_t i;for(i=0;i<len&&i<255&&(uint64_t)ptr+i<WLIN;i++)b[i]=(char)wlin[ptr+i];b[i]=0;col_t z={0,0,0,0};gfx_str(g_wgfx,g_wox+x,g_woy+y,b,rgba2col(rgba),z,sz);}
static int host_measure(uint32_t ptr,uint32_t len,int32_t sz){char b[256];uint32_t i;for(i=0;i<len&&i<255&&(uint64_t)ptr+i<WLIN;i++)b[i]=(char)wlin[ptr+i];b[i]=0;return (int)gfx_str_w(b,sz);}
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
        if(kind==0){rdu(&p);int hid=name_eq(fn,nl,"host_log")?1:name_eq(fn,nl,"host_draw_rect")?2:name_eq(fn,nl,"host_draw_text")?3:name_eq(fn,nl,"host_fetch")?4:name_eq(fn,nl,"host_text_sz")?5:name_eq(fn,nl,"host_measure")?6:0;if(num_imports<16)host_id[num_imports]=hid;num_imports++;}
        else if(kind==1){p++;uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==2){uint8_t fl=*p++;rdu(&p);if(fl&1)rdu(&p);}
        else if(kind==3){p+=2;}
      }
    } else if(sid==5){uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){uint8_t fl=*p++;mem_min=rdu(&p);if(fl&1)rdu(&p);}}
    else if(sid==6){uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){p++;p++;uint8_t oop=*p++;int32_t gv=0;if(oop==0x41)gv=rds(&p);while(p<end&&*p!=0x0b)p++;if(p<end)p++;if(i<32)globals[i]=(uint32_t)gv;}}
    else if(sid==7){uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){uint32_t nl=rdu(&p);const uint8_t* nm=p;p+=nl;uint8_t kind=*p++;uint32_t idx=rdu(&p);if(kind==0&&name_eq(nm,nl,entry))main_funcidx=idx;}}
    else if(sid==10){code_count=rdu(&p);code_start=p;}
    else if(sid==11){uint32_t n=rdu(&p);for(uint32_t i=0;i<n;i++){uint32_t flags=rdu(&p);uint32_t off=0;if(flags==2)rdu(&p);if(flags==0||flags==2){uint8_t oop=*p++;if(oop==0x41)off=(uint32_t)rds(&p);p++;}uint32_t dl=rdu(&p);for(uint32_t k=0;k<dl;k++){if((uint64_t)off+k<WLIN)wlin[off+k]=p[k];}p+=dl;}}
    p=snext;
  }
  if((uint64_t)mem_min*65536u>WLIN){ser_puts("[wasm] mem too large\r\n");return -2;}
  if(main_funcidx==0xffffffffu){ser_puts("[wasm] no '");ser_puts(entry);ser_puts("' export\r\n");return -3;}
  uint32_t defidx=main_funcidx-num_imports;
  const uint8_t* cp=code_start;const uint8_t* body=0;const uint8_t* bend=0;uint32_t nloc=0;
  for(uint32_t i=0;i<code_count;i++){uint32_t bsz=rdu(&cp);const uint8_t* bnext=cp+bsz;if(i==defidx){uint32_t lg=rdu(&cp);for(uint32_t j=0;j<lg;j++){uint32_t c=rdu(&cp);nloc+=c;cp++;}body=cp;bend=bnext;}cp=bnext;}
  if(!body){ser_puts("[wasm] no body\r\n");return -4;}
  for(uint32_t i=0;i<nargs&&i<256;i++)loc[i]=args[i];
  for(uint32_t i=nargs;i<nargs+nloc&&i<256;i++)loc[i]=0;
  int sp=0;const uint8_t* ip=body;
  struct{const uint8_t* tgt;int spb;uint8_t loop;}lbl[64];int nlbl=0;
  while(ip<bend){
    uint8_t op=*ip++;
    if(op==0x41){vs[sp++]=(uint32_t)rds(&ip);}
    else if(op==0x42){int64_t v=0;int s=0;uint8_t b;do{b=*ip++;v|=(int64_t)(b&0x7f)<<s;s+=7;}while(b&0x80);if(s<64&&(b&0x40))v|=(int64_t)(~0ull<<s);vs[sp++]=(uint64_t)v;}
    else if(op==0x1a){sp--;}
    else if(op==0x1b){uint32_t c=(uint32_t)vs[--sp];uint64_t b=vs[--sp];uint64_t a=vs[--sp];vs[sp++]=c?a:b;}
    else if(op==0x20){vs[sp++]=loc[rdu(&ip)];}
    else if(op==0x21){loc[rdu(&ip)]=vs[--sp];}
    else if(op==0x22){loc[rdu(&ip)]=vs[sp-1];}
    else if(op==0x23){uint32_t g=rdu(&ip);vs[sp++]=g<32?globals[g]:0;}
    else if(op==0x24){uint32_t g=rdu(&ip);if(g<32)globals[g]=(uint32_t)vs[--sp];else sp--;}
    else if(op==0x02){ip++;if(nlbl<64){lbl[nlbl].tgt=scan_end(ip,bend);lbl[nlbl].spb=sp;lbl[nlbl].loop=0;nlbl++;}}
    else if(op==0x03){ip++;if(nlbl<64){lbl[nlbl].tgt=ip;lbl[nlbl].spb=sp;lbl[nlbl].loop=1;nlbl++;}}
    else if(op==0x04){ip++;uint32_t cd=(uint32_t)vs[--sp];const uint8_t* ep=scan_end(ip,bend);const uint8_t* lp=scan_else(ip,bend);if(nlbl<64){lbl[nlbl].tgt=ep;lbl[nlbl].spb=sp;lbl[nlbl].loop=0;nlbl++;}if(cd==0)ip=lp;}
    else if(op==0x05){if(nlbl>0){ip=lbl[nlbl-1].tgt;nlbl--;}}
    else if(op==0x0c){uint32_t L=rdu(&ip);if(L<(uint32_t)nlbl){int ti=nlbl-1-(int)L;sp=lbl[ti].spb;ip=lbl[ti].tgt;nlbl=lbl[ti].loop?(nlbl-(int)L):(nlbl-1-(int)L);}}
    else if(op==0x0d){uint32_t L=rdu(&ip);uint32_t cd=(uint32_t)vs[--sp];if(cd&&L<(uint32_t)nlbl){int ti=nlbl-1-(int)L;sp=lbl[ti].spb;ip=lbl[ti].tgt;nlbl=lbl[ti].loop?(nlbl-(int)L):(nlbl-1-(int)L);}}
    else if(op==0x10){uint32_t f=rdu(&ip);if(f<num_imports){int hid=host_id[f];if(hid==1){uint32_t l=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];host_log(pt,l);}else if(hid==2){uint32_t rg=(uint32_t)vs[--sp];int32_t h=(int32_t)(uint32_t)vs[--sp];int32_t w=(int32_t)(uint32_t)vs[--sp];int32_t y=(int32_t)(uint32_t)vs[--sp];int32_t x=(int32_t)(uint32_t)vs[--sp];host_draw_rect(x,y,w,h,rg);}else if(hid==3){uint32_t rg=(uint32_t)vs[--sp];uint32_t ln=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];int32_t y=(int32_t)(uint32_t)vs[--sp];int32_t x=(int32_t)(uint32_t)vs[--sp];host_draw_text(x,y,pt,ln,rg);}else if(hid==4){uint32_t om=(uint32_t)vs[--sp];uint32_t op2=(uint32_t)vs[--sp];uint32_t ul=(uint32_t)vs[--sp];uint32_t up=(uint32_t)vs[--sp];int rn=(up<WLIN&&op2<WLIN&&(uint64_t)op2+om<=WLIN)?amni_host_fetch((const char*)(wlin+up),(int)ul,(char*)(wlin+op2),(int)om):0;vs[sp++]=(uint32_t)rn;}else if(hid==5){int32_t sz=(int32_t)(uint32_t)vs[--sp];uint32_t rg=(uint32_t)vs[--sp];uint32_t ln=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];int32_t y=(int32_t)(uint32_t)vs[--sp];int32_t x=(int32_t)(uint32_t)vs[--sp];host_text_sz(x,y,pt,ln,rg,sz);}else if(hid==6){int32_t sz=(int32_t)(uint32_t)vs[--sp];uint32_t ln=(uint32_t)vs[--sp];uint32_t pt=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)host_measure(pt,ln,sz);}}else{ser_puts("[wasm] nested call unimpl\r\n");}}
    else if(op==0x28){rdu(&ip);uint32_t off=rdu(&ip);uint32_t ad=(uint32_t)vs[--sp]+off;uint32_t v=0;if((uint64_t)ad+4<=WLIN)v=(uint32_t)wlin[ad]|((uint32_t)wlin[ad+1]<<8)|((uint32_t)wlin[ad+2]<<16)|((uint32_t)wlin[ad+3]<<24);vs[sp++]=v;}
    else if(op==0x2c||op==0x2d){rdu(&ip);uint32_t off=rdu(&ip);uint32_t ad=(uint32_t)vs[--sp]+off;uint32_t v=(ad<WLIN)?wlin[ad]:0;if(op==0x2c&&(v&0x80))v|=0xffffff00u;vs[sp++]=v;}
    else if(op==0x2e||op==0x2f){rdu(&ip);uint32_t off=rdu(&ip);uint32_t ad=(uint32_t)vs[--sp]+off;uint32_t v=((uint64_t)ad+2<=WLIN)?((uint32_t)wlin[ad]|((uint32_t)wlin[ad+1]<<8)):0;if(op==0x2e&&(v&0x8000))v|=0xffff0000u;vs[sp++]=v;}
    else if(op==0x36){rdu(&ip);uint32_t off=rdu(&ip);uint32_t v=(uint32_t)vs[--sp];uint32_t ad=(uint32_t)vs[--sp]+off;if((uint64_t)ad+4<=WLIN){wlin[ad]=(uint8_t)v;wlin[ad+1]=(uint8_t)(v>>8);wlin[ad+2]=(uint8_t)(v>>16);wlin[ad+3]=(uint8_t)(v>>24);}}
    else if(op==0x3a){rdu(&ip);uint32_t off=rdu(&ip);uint32_t v=(uint32_t)vs[--sp];uint32_t ad=(uint32_t)vs[--sp]+off;if(ad<WLIN)wlin[ad]=(uint8_t)v;}
    else if(op==0x3b){rdu(&ip);uint32_t off=rdu(&ip);uint32_t v=(uint32_t)vs[--sp];uint32_t ad=(uint32_t)vs[--sp]+off;if((uint64_t)ad+2<=WLIN){wlin[ad]=(uint8_t)v;wlin[ad+1]=(uint8_t)(v>>8);}}
    else if(op==0x45){vs[sp-1]=((uint32_t)vs[sp-1]==0);}
    else if(op==0x46){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a==b);}
    else if(op==0x47){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a!=b);}
    else if(op==0x48){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(a<b);}
    else if(op==0x49){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a<b);}
    else if(op==0x4a){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(a>b);}
    else if(op==0x4b){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a>b);}
    else if(op==0x4c){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(a<=b);}
    else if(op==0x4d){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a<=b);}
    else if(op==0x4e){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(a>=b);}
    else if(op==0x4f){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(a>=b);}
    else if(op==0x6a){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a+b);}
    else if(op==0x6b){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a-b);}
    else if(op==0x6c){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a*b);}
    else if(op==0x6d){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(b?a/b:0);}
    else if(op==0x6e){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=b?a/b:0;}
    else if(op==0x6f){int32_t b=(int32_t)(uint32_t)vs[--sp],a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(b?a%b:0);}
    else if(op==0x70){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=b?a%b:0;}
    else if(op==0x71){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=a&b;}
    else if(op==0x72){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=a|b;}
    else if(op==0x73){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=a^b;}
    else if(op==0x74){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=a<<(b&31);}
    else if(op==0x75){int32_t b=(int32_t)(uint32_t)vs[--sp];int32_t a=(int32_t)(uint32_t)vs[--sp];vs[sp++]=(uint32_t)(a>>(b&31));}
    else if(op==0x76){uint32_t b=(uint32_t)vs[--sp],a=(uint32_t)vs[--sp];vs[sp++]=a>>(b&31);}
    else if(op==0x0f){break;}
    else if(op==0x0b){if(nlbl>0)nlbl--;else break;}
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
  wasm_run(coreexplore_wasm,coreexplore_wasm_len,"render",a,2);
}
