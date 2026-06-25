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
