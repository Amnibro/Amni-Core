#include "wasm_engine.h"
#include "wasm_hello.h"
#include <stdint.h>
static inline void wo(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t wir(uint16_t p){uint8_t r;__asm__ volatile("inb %1,%0":"=a"(r):"Nd"(p));return r;}
static void sps(const char* s){while(*s){while(!(wir(0x3FD)&0x20)){}wo(0x3F8,(uint8_t)*s++);}}
static void spd(uint32_t v){char t[12];int i=0;char o[13];if(!v){sps("0");return;}while(v){t[i++]=(char)('0'+(char)(v%10));v/=10;}int j=0;while(i)o[j++]=t[--i];o[j]=0;sps(o);}
double wsqrtd(double x){__asm__("sqrtsd %0,%0":"+x"(x));return x;}
float wsqrtf(float x){__asm__("sqrtss %0,%0":"+x"(x));return x;}
double wtruncd(double x){return (double)(long long)x;}
float wtruncf(float x){return (float)(long long)x;}
double wfloord(double x){double t=(double)(long long)x;return (t>x)?t-1.0:t;}
float wfloorf(float x){float t=(float)(long long)x;return (t>x)?t-1.0f:t;}
double wceild(double x){double t=(double)(long long)x;return (t<x)?t+1.0:t;}
float wceilf(float x){float t=(float)(long long)x;return (t<x)?t+1.0f:t;}
double wnearestd(double x){double f=wfloord(x);double d=x-f;return (d<0.5)?f:((d>0.5)?f+1.0:(((long long)f&1)?f+1.0:f));}
float wnearestf(float x){float f=wfloorf(x);float d=x-f;return (d<0.5f)?f:((d>0.5f)?f+1.0f:(((long long)f&1)?f+1.0f:f));}
double wfabsd(double x){return x<0.0?-x:x;}
float wfabsf(float x){return x<0.0f?-x:x;}
int wisnand(double x){return x!=x;}
int wisnanf(float x){return x!=x;}
static uint8_t g_arena[64u*1024u*1024u];
static uint64_t g_atop=0;
static void* k_alloc(size_t n,void* ud){(void)ud;n=(n+15u)&~(size_t)15u;if(g_atop+n>sizeof(g_arena))return 0;void* p=g_arena+g_atop;g_atop+=n;return p;}
static void k_free(void* p,void* ud){(void)p;(void)ud;}
static void* k_mcpy(void* d,const void* s,size_t n){return __builtin_memcpy(d,s,n);}
static void* k_mset(void* d,int c,size_t n){return __builtin_memset(d,c,n);}
static void k_log(void* ud,const char* m){(void)ud;sps(m);sps("\r\n");}
static wasm_env_t g_wenv={k_alloc,k_free,k_mcpy,k_mset,k_log,0};
static wasm_status_t h_host_log(wasm_instance_t* inst,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)r;(void)nr;if(na>=2){uint32_t ptr=(uint32_t)a[0].i32,len=(uint32_t)a[1].i32;uint8_t* m=wasm_memory(inst,ptr,len);sps("[wasm2] host_log: ");if(m){for(uint32_t i=0;i<len;i++){while(!(wir(0x3FD)&0x20)){}wo(0x3F8,m[i]);}}sps("\r\n");}return WASM_OK;}
int amni_wasm2_test(void){
  g_atop=0;
  sps("[wasm2] NEW complete engine: parse hello.wasm (");spd(hello_wasm_len);sps(" bytes)\r\n");
  wasm_status_t st;
  wasm_module_t* m=wasm_parse(hello_wasm,(size_t)hello_wasm_len,&g_wenv,&st);
  if(!m){sps("[wasm2] parse FAIL: ");sps(wasm_status_str(st));sps("\r\n");return -1;}
  wasm_instance_t* in=wasm_instantiate(m,&st);
  if(!in){sps("[wasm2] instantiate FAIL: ");sps(wasm_status_str(st));sps("\r\n");return -2;}
  wasm_register_import(in,"amni","host_log",h_host_log,0);
  wasm_val_t res[1];uint32_t nres=1;
  st=wasm_call(in,"amni_main",0,0,res,&nres);
  if(st!=WASM_OK){sps("[wasm2] call FAIL: ");sps(wasm_status_str(st));sps("\r\n");return -3;}
  sps("[wasm2] amni_main returned ");spd((uint32_t)res[0].i32);sps(" (expect 17) -- NEW ENGINE WORKS IN KERNEL\r\n");
  return res[0].i32;
}
static void sph(uint32_t v){const char* h="0123456789abcdef";char o[9];for(int i=7;i>=0;i--)o[7-i]=h[(v>>(i*4))&0xf];o[8]=0;sps(o);}
static int g_ehits=0;
typedef struct{uint8_t type;int32_t x,y,w,h;uint32_t rgba;int32_t size;uint32_t toff;int32_t iw,ih;uint32_t ioff;}ecmd_t;
static ecmd_t g_ec[8192];static int g_nec=0;static char g_etx[65536];static uint32_t g_etp=0;
static uint8_t g_imgpool[8u*1024u*1024u];static uint32_t g_imgtop=0;
static struct{int32_t x,y,w,h;char href[256];}g_links[512];static int g_nlinks=0;
typedef struct{uint8_t b,g,r,a;}wcol_t;
extern void gfx_fill(void* c,int32_t x,int32_t y,int32_t w,int32_t h,wcol_t col);
extern void gfx_str(void* c,int32_t x,int32_t y,const char* s,wcol_t col,wcol_t bg,int32_t sc);
extern void gfx_px(void* c,int32_t x,int32_t y,wcol_t col);
static wcol_t e_col(uint32_t v){wcol_t c;c.r=(uint8_t)(v>>24);c.g=(uint8_t)(v>>16);c.b=(uint8_t)(v>>8);c.a=(uint8_t)v;return c;}
static wasm_status_t h_fill_rect(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)in;(void)u;(void)r;(void)nr;if(na>=5){g_ehits++;sps("[engine] fill_rect ");spd((uint32_t)a[0].i32);sps(",");spd((uint32_t)a[1].i32);sps(" ");spd((uint32_t)a[2].i32);sps("x");spd((uint32_t)a[3].i32);sps(" #");sph((uint32_t)a[4].i32);sps("\r\n");if(g_nec<8192){ecmd_t* c=&g_ec[g_nec++];c->type=1;c->x=a[0].i32;c->y=a[1].i32;c->w=a[2].i32;c->h=a[3].i32;c->rgba=(uint32_t)a[4].i32;}}return WASM_OK;}
static wasm_status_t h_text(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)r;(void)nr;if(na>=6){g_ehits++;uint32_t ptr=(uint32_t)a[2].i32,len=(uint32_t)a[3].i32;sps("[engine] text ");spd((uint32_t)a[0].i32);sps(",");spd((uint32_t)a[1].i32);sps(" sz=");spd((uint32_t)a[4].i32);sps(" '");uint8_t* m=wasm_memory(in,ptr,len);if(m)for(uint32_t i=0;i<len&&i<200;i++){while(!(wir(0x3FD)&0x20)){}wo(0x3F8,m[i]);}sps("'\r\n");if(g_nec<8192){ecmd_t* c=&g_ec[g_nec++];c->type=2;c->x=a[0].i32;c->y=a[1].i32;c->size=a[4].i32;c->rgba=(uint32_t)a[5].i32;c->toff=g_etp;uint32_t k=0;if(m)for(;k<len&&g_etp<sizeof(g_etx)-1u;k++)g_etx[g_etp++]=(char)m[k];if(g_etp<sizeof(g_etx))g_etx[g_etp++]=0;}}return WASM_OK;}
static wasm_status_t h_image(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)r;(void)nr;if(na>=8&&a[5].i32>0){uint32_t ptr=(uint32_t)a[4].i32,len=(uint32_t)a[5].i32;uint8_t* m=wasm_memory(in,ptr,len);sps("[engine] IMG ");spd((uint32_t)a[6].i32);sps("x");spd((uint32_t)a[7].i32);sps(" rgba=");spd(len);sps("B\r\n");if(m&&(g_imgtop+len)<=sizeof(g_imgpool)&&g_nec<8192){for(uint32_t i=0;i<len;i++)g_imgpool[g_imgtop+i]=m[i];g_ehits++;ecmd_t* c=&g_ec[g_nec++];c->type=4;c->x=a[0].i32;c->y=a[1].i32;c->w=a[2].i32;c->h=a[3].i32;c->iw=a[6].i32;c->ih=a[7].i32;c->ioff=g_imgtop;g_imgtop+=len;return WASM_OK;}}if(na>=4&&g_nec<8192){g_ehits++;ecmd_t* c=&g_ec[g_nec++];c->type=3;c->x=a[0].i32;c->y=a[1].i32;c->w=a[2].i32;c->h=a[3].i32;c->rgba=0x556070ffu;}return WASM_OK;}
static wasm_status_t h_link(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)r;(void)nr;if(na>=6&&g_nlinks<512){uint32_t ptr=(uint32_t)a[4].i32,len=(uint32_t)a[5].i32;g_links[g_nlinks].x=a[0].i32;g_links[g_nlinks].y=a[1].i32;g_links[g_nlinks].w=a[2].i32;g_links[g_nlinks].h=a[3].i32;uint8_t* m=wasm_memory(in,ptr,len);uint32_t k=0;if(m)for(;k<len&&k<255;k++)g_links[g_nlinks].href[k]=(char)m[k];g_links[g_nlinks].href[k]=0;g_nlinks++;}return WASM_OK;}
static wasm_status_t h_fetch(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;if(nr>0)r[0].i32=0;if(na<4)return WASM_OK;uint32_t up=(uint32_t)a[0].i32,ul=(uint32_t)a[1].i32,op=(uint32_t)a[2].i32,oc=(uint32_t)a[3].i32;uint8_t* um=wasm_memory(in,up,ul);if(!um)return WASM_OK;static char url[1024];uint32_t n=ul<1023?ul:1023;for(uint32_t i=0;i<n;i++)url[i]=(char)um[i];url[n]=0;extern int amni_engine_fetch_url(const char*,uint8_t*,uint32_t);static uint8_t fb[262144];int got=amni_engine_fetch_url(url,fb,sizeof(fb));if(got<=0)return WASM_OK;uint32_t wn=(uint32_t)got;if(wn>oc)wn=oc;uint8_t* om=wasm_memory(in,op,wn);if(om){for(uint32_t i=0;i<wn;i++)om[i]=fb[i];if(nr>0)r[0].i32=(int32_t)wn;}return WASM_OK;}
void amni_engine_replay(void* ctx,int32_t ox,int32_t oy,int32_t ct,int32_t cb){wcol_t z={0,0,0,0};for(int i=0;i<g_nec;i++){ecmd_t* c=&g_ec[i];int32_t dy=oy+c->y;if(c->type==1||c->type==3){int32_t y0=dy,y1=dy+c->h;if(y0<ct)y0=ct;if(y1>cb)y1=cb;if(y1>y0)gfx_fill(ctx,ox+c->x,y0,c->w,y1-y0,e_col(c->rgba));}else if(c->type==2){if(dy>=ct&&dy<=cb-10){int sc=c->size<=18?1:(c->size<=26?2:3);gfx_str(ctx,ox+c->x,dy,g_etx+c->toff,e_col(c->rgba),z,sc);}}else if(c->type==4&&c->iw>0&&c->ih>0){for(int32_t ry=0;ry<c->h;ry++){int32_t py=dy+ry;if(py<ct||py>=cb)continue;int32_t sy=ry*c->ih/c->h;for(int32_t rx=0;rx<c->w;rx++){int32_t sx=rx*c->iw/c->w;uint32_t off=c->ioff+(uint32_t)(sy*c->iw+sx)*4u;if(g_imgpool[off+3]<16)continue;wcol_t col;col.r=g_imgpool[off];col.g=g_imgpool[off+1];col.b=g_imgpool[off+2];col.a=g_imgpool[off+3];gfx_px(ctx,ox+c->x+rx,py,col);}}}}}
int amni_engine_ncmds(void){return g_nec;}
int amni_engine_height(void){int32_t mx=0;for(int i=0;i<g_nec;i++){int32_t b=g_ec[i].y+(g_ec[i].type==2?16:g_ec[i].h);if(b>mx)mx=b;}return mx;}
const char* amni_engine_link_at(int32_t px,int32_t py){for(int i=0;i<g_nlinks;i++){if(px>=g_links[i].x&&px<g_links[i].x+g_links[i].w&&py>=g_links[i].y&&py<g_links[i].y+g_links[i].h)return g_links[i].href;}return 0;}
static wasm_status_t w_random(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;if(na>=2){uint32_t ptr=(uint32_t)a[0].i32,len=(uint32_t)a[1].i32;uint8_t* m=wasm_memory(in,ptr,len);if(m){uint64_t s=0x9e3779b97f4a7c15ull;for(uint32_t i=0;i<len;i++){s^=s<<13;s^=s>>7;s^=s<<17;m[i]=(uint8_t)s;}}}if(nr>=1)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_envsz(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;if(na>=2){uint8_t* c=wasm_memory(in,(uint32_t)a[0].i32,4);uint8_t* z=wasm_memory(in,(uint32_t)a[1].i32,4);if(c){c[0]=c[1]=c[2]=c[3]=0;}if(z){z[0]=z[1]=z[2]=z[3]=0;}}if(nr>=1)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_zero(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)in;(void)u;(void)a;(void)na;if(nr>=1)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_clock(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;if(na>=3){uint8_t* m=wasm_memory(in,(uint32_t)a[2].i32,8);if(m)for(int i=0;i<8;i++)m[i]=0;}if(nr>=1)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_fdwrite(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;uint32_t tot=0;if(na>=4){uint32_t iovs=(uint32_t)a[1].i32,n=(uint32_t)a[2].i32;for(uint32_t i=0;i<n;i++){uint8_t* iv=wasm_memory(in,iovs+i*8u,8);if(!iv)break;uint32_t p=(uint32_t)iv[0]|((uint32_t)iv[1]<<8)|((uint32_t)iv[2]<<16)|((uint32_t)iv[3]<<24);uint32_t l=(uint32_t)iv[4]|((uint32_t)iv[5]<<8)|((uint32_t)iv[6]<<16)|((uint32_t)iv[7]<<24);uint8_t* d=wasm_memory(in,p,l);if(d)for(uint32_t k=0;k<l;k++){while(!(wir(0x3FD)&0x20)){}wo(0x3F8,d[k]);}tot+=l;}uint8_t* wp=wasm_memory(in,(uint32_t)a[3].i32,4);if(wp){wp[0]=(uint8_t)tot;wp[1]=(uint8_t)(tot>>8);wp[2]=(uint8_t)(tot>>16);wp[3]=(uint8_t)(tot>>24);}}if(nr>=1)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_exit(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)r;(void)nr;wasm_force_exit(in,na>=1?a[0].i32:0);return WASM_OK;}
int amni_engine_run(const uint8_t* wasm,uint32_t len,const uint8_t* html_in,uint32_t hlen_in,int32_t vw,int32_t vh){
  g_atop=0;g_ehits=0;g_nec=0;g_etp=0;g_nlinks=0;g_imgtop=0;
  extern uint64_t g_wasm_steps,g_wasm_step_budget;g_wasm_steps=0;g_wasm_step_budget=60000000ull;
  sps("[engine] loading coreengine.wasm (");spd(len);sps(" bytes) -- the REAL Amni-Browse engine\r\n");
  wasm_status_t st;
  wasm_module_t* m=wasm_parse(wasm,(size_t)len,&g_wenv,&st);
  if(!m){sps("[engine] parse FAIL: ");sps(wasm_status_str(st));sps("\r\n");return -1;}
  wasm_instance_t* in=wasm_instantiate(m,&st);
  if(!in){sps("[engine] instantiate FAIL: ");sps(wasm_status_str(st));sps("\r\n");return -2;}
  wasm_register_import(in,"amni","host_fill_rect",h_fill_rect,0);
  wasm_register_import(in,"amni","host_text",h_text,0);
  wasm_register_import(in,"amni","host_image",h_image,0);
  wasm_register_import(in,"amni","host_link",h_link,0);
  wasm_register_import(in,"amni","host_fetch",h_fetch,0);
  wasm_register_import(in,"wasi_snapshot_preview1","random_get",w_random,0);
  wasm_register_import(in,"wasi_snapshot_preview1","environ_get",w_zero,0);
  wasm_register_import(in,"wasi_snapshot_preview1","environ_sizes_get",w_envsz,0);
  wasm_register_import(in,"wasi_snapshot_preview1","clock_time_get",w_clock,0);
  wasm_register_import(in,"wasi_snapshot_preview1","fd_write",w_fdwrite,0);
  wasm_register_import(in,"wasi_snapshot_preview1","proc_exit",w_exit,0);
  wasm_register_import(in,"wasi_snapshot_preview1","sched_yield",w_zero,0);
  static const char html[]="<html><body style=\"background:#1e2836\"><h1 style=\"color:#eaf2ff\">CoreEngine on Amni-Core</h1><p style=\"color:#c8d2e0\">The real Amni-Browse engine, compiled to WebAssembly, running on a from-scratch interpreter in the kernel.</p></body></html>";
  const uint8_t* hsrc=(html_in&&hlen_in>0)?html_in:(const uint8_t*)html;
  uint32_t hlen=(html_in&&hlen_in>0)?hlen_in:(uint32_t)(sizeof(html)-1);
  uint32_t memsz=wasm_memory_size_bytes(in);
  sps("[engine] memsz=");spd(memsz);sps("\r\n");
  uint32_t region=(memsz>0x80000u)?0x40000u:0x10000u;
  uint32_t hoff=(memsz>0x20000u)?(memsz-region):0;
  if(hlen>region-0x1000u)hlen=region-0x1000u;
  uint8_t* hm=wasm_memory(in,hoff,hlen);
  if(!hm){sps("[engine] no mem for html (memsz=");spd(memsz);sps(")\r\n");return -4;}
  for(uint32_t i=0;i<hlen;i++)hm[i]=hsrc[i];
  sps("[engine] render(html, vw=800, vh=600) ...\r\n");
  wasm_val_t args[4];args[0].i32=(int32_t)hoff;args[1].i32=(int32_t)hlen;args[2].i32=vw;args[3].i32=vh;
  wasm_val_t res[1];uint32_t nres=1;
  st=wasm_call(in,"render",args,4,res,&nres);
  sps("[engine] render -> ");sps(wasm_status_str(st));sps(" (");spd((uint32_t)g_ehits);sps(" draws, ");spd((uint32_t)g_nlinks);sps(" links, ");spd((uint32_t)(g_wasm_steps/1000u));sps("K steps) -- REAL ENGINE RENDERED IN KERNEL\r\n");
  for(int li=0;li<g_nlinks;li++){sps("[engine] link rect ");spd((uint32_t)g_links[li].x);sps(",");spd((uint32_t)g_links[li].y);sps(" ");spd((uint32_t)g_links[li].w);sps("x");spd((uint32_t)g_links[li].h);sps(" href=");sps(g_links[li].href);sps("\r\n");}
  return (st==WASM_OK)?g_ehits:-3;
}
