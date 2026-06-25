#include "wasm_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void* ha(size_t n,void* u){(void)u;return malloc(n);} static void hf(void* p,void* u){(void)u;free(p);}
static void* hc(void* d,const void* s,size_t n){return memcpy(d,s,n);} static void* hs(void* d,int c,size_t n){return memset(d,c,n);}
static void hl(void* u,const char* m){(void)u;fprintf(stderr,"%s\n",m);}
static int fills=0,texts=0,images=0;
static wasm_status_t i_fill(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)in;(void)u;(void)na;(void)r;(void)nr;fills++;printf("  fill_rect x=%d y=%d w=%d h=%d rgba=0x%08x\n",a[0].i32,a[1].i32,a[2].i32,a[3].i32,(uint32_t)a[4].i32);return WASM_OK;}
static wasm_status_t i_text(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;(void)r;(void)nr;char b[256];uint32_t p=(uint32_t)a[2].i32,l=(uint32_t)a[3].i32;uint8_t* m=wasm_memory(in,p,l);uint32_t n=l<255?l:255;if(m){memcpy(b,m,n);b[n]=0;}else b[0]=0;texts++;printf("  text x=%d y=%d \"%s\" size=%d rgba=0x%08x\n",a[0].i32,a[1].i32,b,a[4].i32,(uint32_t)a[5].i32);return WASM_OK;}
static wasm_status_t i_image(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)in;(void)u;(void)na;(void)r;(void)nr;images++;return WASM_OK;}
static wasm_status_t w_fdwrite(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;uint32_t fd=(uint32_t)a[0].i32,iovs=(uint32_t)a[1].i32,n=(uint32_t)a[2].i32,pw=(uint32_t)a[3].i32,tot=0;for(uint32_t i=0;i<n;i++){uint8_t* io=wasm_memory(in,iovs+i*8,8);if(!io)break;uint32_t base=io[0]|(io[1]<<8)|(io[2]<<16)|((uint32_t)io[3]<<24);uint32_t len=io[4]|(io[5]<<8)|(io[6]<<16)|((uint32_t)io[7]<<24);uint8_t* p=wasm_memory(in,base,len);if(p){fwrite(p,1,len,stderr);tot+=len;}}uint8_t* w=wasm_memory(in,pw,4);if(w){w[0]=(uint8_t)tot;w[1]=(uint8_t)(tot>>8);w[2]=(uint8_t)(tot>>16);w[3]=(uint8_t)(tot>>24);}if(nr>0)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_rand(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;uint32_t b=(uint32_t)a[0].i32,l=(uint32_t)a[1].i32;uint8_t* p=wasm_memory(in,b,l);if(p)for(uint32_t i=0;i<l;i++)p[i]=(uint8_t)(0x5a+i*31u);if(nr>0)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_clock(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;uint8_t* p=wasm_memory(in,(uint32_t)a[2].i32,8);if(p)memset(p,0,8);if(nr>0)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_exit(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;(void)r;(void)nr;printf("  proc_exit(%d)\n",a[0].i32);wasm_force_exit(in,a[0].i32);return WASM_OK;}
static wasm_status_t w_zero2(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)u;(void)na;uint8_t* c=wasm_memory(in,(uint32_t)a[0].i32,4);if(c)memset(c,0,4);uint8_t* s=wasm_memory(in,(uint32_t)a[1].i32,4);if(s)memset(s,0,4);if(nr>0)r[0].i32=0;return WASM_OK;}
static wasm_status_t w_ok(wasm_instance_t* in,void* u,const wasm_val_t* a,uint32_t na,wasm_val_t* r,uint32_t nr){(void)in;(void)u;(void)na;(void)a;if(nr>0)r[0].i32=0;return WASM_OK;}
static uint8_t* loadf(const char* p,size_t* L){FILE* f=fopen(p,"rb");if(!f)return 0;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);uint8_t* b=malloc(n);if(fread(b,1,n,f)!=(size_t)n){fclose(f);free(b);return 0;}fclose(f);*L=n;return b;}
static void run_html(const char* tag,const char* html){
  static uint8_t* bytes=0; static size_t len=0;
  if(!bytes) bytes=loadf("../coreengine/target/wasm32-wasip1/release/coreengine.wasm",&len);
  wasm_env_t env={ha,hf,hc,hs,hl,0};
  wasm_status_t st; wasm_module_t* m=wasm_parse(bytes,len,&env,&st);
  wasm_instance_t* in=wasm_instantiate(m,&st);
  wasm_register_import(in,"amni","host_fill_rect",i_fill,0);
  wasm_register_import(in,"amni","host_text",i_text,0);
  wasm_register_import(in,"amni","host_image",i_image,0);
  const char* W="wasi_snapshot_preview1";
  wasm_register_import(in,W,"fd_write",w_fdwrite,0);
  wasm_register_import(in,W,"random_get",w_rand,0);
  wasm_register_import(in,W,"clock_time_get",w_clock,0);
  wasm_register_import(in,W,"proc_exit",w_exit,0);
  wasm_register_import(in,W,"environ_sizes_get",w_zero2,0);
  wasm_register_import(in,W,"environ_get",w_ok,0);
  wasm_register_import(in,W,"args_sizes_get",w_zero2,0);
  wasm_register_import(in,W,"args_get",w_ok,0);
  wasm_register_import(in,W,"sched_yield",w_ok,0);
  uint32_t hl_=(uint32_t)strlen(html); uint32_t memsz=wasm_memory_size_bytes(in);
  uint32_t hp=memsz>0x20000?(memsz-0x10000):0x10000;
  uint8_t* d=wasm_memory(in,hp,hl_); memcpy(d,html,hl_);
  fills=texts=images=0;
  printf("\n=== %s ===\n",tag);
  wasm_val_t ar[4]; ar[0].i32=(int32_t)hp; ar[1].i32=(int32_t)hl_; ar[2].i32=800; ar[3].i32=600;
  st=wasm_call(in,"render",ar,4,0,0);
  printf("  -> status=%s fills=%d texts=%d images=%d\n",wasm_status_str(st),fills,texts,images);
  wasm_instance_free(in); wasm_module_free(m);
}
int main(void){
  run_html("plain","<html><body><h1>Hello</h1><p>real engine on amni-core</p></body></html>");
  run_html("bgcolor","<html><body style=\"background:#ffcc00\"><h1>Title</h1><div style=\"background:#3366ff;width:200px;height:80px\">box</div></body></html>");
  run_html("multi","<html><body><h1>A</h1><h2>B</h2><p>line one</p><p>line two</p><ul><li>x</li><li>y</li></ul></body></html>");
  run_html("empty","<html><body></body></html>");
  return 0;
}
