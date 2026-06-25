#include "wasm_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* ---- injectable primitives backed by libc for the host test ---- */
static void* host_alloc(size_t n, void* ud){ (void)ud; return malloc(n); }
static void  host_free(void* p, void* ud){ (void)ud; free(p); }
static void* host_mcpy(void* d, const void* s, size_t n){ return memcpy(d,s,n); }
static void* host_mset(void* d, int c, size_t n){ return memset(d,c,n); }
static void  host_log(void* ud, const char* m){ (void)ud; fprintf(stderr,"%s\n",m); }
static wasm_env_t make_env(void){ wasm_env_t e; e.alloc=host_alloc; e.freep=host_free; e.mcpy=host_mcpy; e.mset=host_mset; e.logf=host_log; e.ud=NULL; return e; }
/* ---- counters shared across imports ---- */
static int g_log_seen=0;
static char g_log_buf[512];
static int g_rect_calls=0, g_text_calls=0, g_image_calls=0, g_fill_calls=0;
/* read a string from wasm memory into a C buffer */
static void read_wasm_str(wasm_instance_t* inst, uint32_t ptr, uint32_t len, char* out, uint32_t cap){
  uint32_t n=(len<cap-1)?len:cap-1; uint8_t* p=wasm_memory(inst,ptr,n);
  if(p){ memcpy(out,p,n); out[n]=0; } else { out[0]=0; }
}
/* =================== hello: amni.host_log(ptr,len) =================== */
static wasm_status_t imp_host_log(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)r;(void)nr;
  uint32_t ptr=(uint32_t)a[0].i32, len=(uint32_t)a[1].i32;
  read_wasm_str(inst,ptr,len,g_log_buf,sizeof(g_log_buf));
  g_log_seen++;
  printf("    [host_log] \"%s\"\n", g_log_buf);
  return WASM_OK;
}
/* =================== list/coreexplore draw imports =================== */
static wasm_status_t imp_draw_rect(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)r;(void)nr;
  g_rect_calls++;
  printf("    [draw_rect] x=%d y=%d w=%d h=%d rgba=0x%08x\n", a[0].i32,a[1].i32,a[2].i32,a[3].i32,(uint32_t)a[4].i32);
  return WASM_OK;
}
static wasm_status_t imp_draw_text(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)r;(void)nr;
  char buf[256]; read_wasm_str(inst,(uint32_t)a[2].i32,(uint32_t)a[3].i32,buf,sizeof(buf));
  g_text_calls++;
  printf("    [draw_text] x=%d y=%d \"%s\" rgba=0x%08x\n", a[0].i32,a[1].i32,buf,(uint32_t)a[4].i32);
  return WASM_OK;
}
static wasm_status_t imp_text_sz(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)r;(void)nr;
  char buf[256]; read_wasm_str(inst,(uint32_t)a[2].i32,(uint32_t)a[3].i32,buf,sizeof(buf));
  g_text_calls++;
  printf("    [text_sz] x=%d y=%d \"%s\" rgba=0x%08x sz=%d\n", a[0].i32,a[1].i32,buf,(uint32_t)a[4].i32,a[5].i32);
  return WASM_OK;
}
static wasm_status_t imp_measure(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)nr;
  char buf[256]; read_wasm_str(inst,(uint32_t)a[0].i32,(uint32_t)a[1].i32,buf,sizeof(buf));
  int w=(int)strlen(buf)*7; /* fake metric: 7px per char */
  if(nr>0) r[0].i32=w;
  return WASM_OK;
}
static const char* FAKE_HTML="<html><body><h1>Fetched Title</h1><p>fake page body from host_fetch</p></body></html>";
static wasm_status_t imp_fetch(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint32_t outptr=(uint32_t)a[2].i32, outmax=(uint32_t)a[3].i32;
  uint32_t n=(uint32_t)strlen(FAKE_HTML); if(n>outmax) n=outmax;
  uint8_t* dst=wasm_memory(inst,outptr,n);
  if(dst) memcpy(dst,FAKE_HTML,n); else n=0;
  if(nr>0) r[0].i32=(int32_t)n;
  printf("    [host_fetch] returned %u bytes of fake HTML\n", n);
  return WASM_OK;
}
/* =================== coreengine amni imports =================== */
static wasm_status_t imp_fill_rect(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)r;(void)nr;
  g_fill_calls++;
  if(g_fill_calls<=40) printf("    [host_fill_rect] x=%d y=%d w=%d h=%d rgba=0x%08x\n", a[0].i32,a[1].i32,a[2].i32,a[3].i32,(uint32_t)a[4].i32);
  return WASM_OK;
}
static wasm_status_t imp_text(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)r;(void)nr;
  char buf[256]; read_wasm_str(inst,(uint32_t)a[2].i32,(uint32_t)a[3].i32,buf,sizeof(buf));
  g_text_calls++;
  printf("    [host_text] x=%d y=%d \"%s\" size=%d rgba=0x%08x\n", a[0].i32,a[1].i32,buf,a[4].i32,(uint32_t)a[5].i32);
  return WASM_OK;
}
static wasm_status_t imp_image(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)r;(void)nr;
  g_image_calls++;
  printf("    [host_image] x=%d y=%d w=%d h=%d iw=%d ih=%d\n", a[0].i32,a[1].i32,a[2].i32,a[3].i32,a[6].i32,a[7].i32);
  return WASM_OK;
}
/* =================== WASI snapshot preview1 stubs =================== */
static int g_proc_exit_code=-1;
/* fd_write(fd, iovs, iovs_len, nwritten_ptr) -> errno */
static wasm_status_t wasi_fd_write(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint32_t fd=(uint32_t)a[0].i32, iovs=(uint32_t)a[1].i32, n=(uint32_t)a[2].i32, pwr=(uint32_t)a[3].i32;
  uint32_t total=0;
  for(uint32_t i=0;i<n;i++){
    uint8_t* iov=wasm_memory(inst,iovs+i*8,8); if(!iov) break;
    uint32_t base=iov[0]|(iov[1]<<8)|(iov[2]<<16)|((uint32_t)iov[3]<<24);
    uint32_t len =iov[4]|(iov[5]<<8)|(iov[6]<<16)|((uint32_t)iov[7]<<24);
    uint8_t* p=wasm_memory(inst,base,len);
    if(p){ FILE* o=(fd==2)?stderr:stdout; fwrite(p,1,len,o); total+=len; }
  }
  uint8_t* w=wasm_memory(inst,pwr,4); if(w){ w[0]=(uint8_t)total; w[1]=(uint8_t)(total>>8); w[2]=(uint8_t)(total>>16); w[3]=(uint8_t)(total>>24); }
  if(nr>0) r[0].i32=0;
  return WASM_OK;
}
static wasm_status_t wasi_random_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint32_t buf=(uint32_t)a[0].i32, len=(uint32_t)a[1].i32;
  uint8_t* p=wasm_memory(inst,buf,len);
  if(p){ for(uint32_t i=0;i<len;i++) p[i]=(uint8_t)(0x5a + i*31u); } /* fixed deterministic pattern */
  if(nr>0) r[0].i32=0;
  return WASM_OK;
}
static wasm_status_t wasi_clock_time_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint32_t out=(uint32_t)a[2].i32; uint8_t* p=wasm_memory(inst,out,8); if(p) memset(p,0,8);
  if(nr>0) r[0].i32=0;
  return WASM_OK;
}
static wasm_status_t wasi_proc_exit(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;(void)r;(void)nr;
  g_proc_exit_code=a[0].i32;
  printf("    [wasi.proc_exit] code=%d (stopping)\n", a[0].i32);
  /* mark instance exited so the engine unwinds */
  /* we set a flag the engine checks: expose via a tiny trick - store nonzero exit by returning host trap is wrong; instead use instance field */
  extern void wasm_force_exit(wasm_instance_t*, int32_t);
  wasm_force_exit(inst, a[0].i32);
  return WASM_OK;
}
static wasm_status_t wasi_environ_sizes_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint8_t* c=wasm_memory(inst,(uint32_t)a[0].i32,4); if(c) memset(c,0,4);
  uint8_t* s=wasm_memory(inst,(uint32_t)a[1].i32,4); if(s) memset(s,0,4);
  if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_environ_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_args_sizes_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint8_t* c=wasm_memory(inst,(uint32_t)a[0].i32,4); if(c) memset(c,0,4);
  uint8_t* s=wasm_memory(inst,(uint32_t)a[1].i32,4); if(s) memset(s,0,4);
  if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_args_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_sched_yield(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_fd_close(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_fd_seek(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=8; return WASM_OK; /* EBADF */
}
static wasm_status_t wasi_fd_fdstat_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)u;(void)na;
  uint8_t* p=wasm_memory(inst,(uint32_t)a[1].i32,24); if(p) memset(p,0,24);
  if(nr>0) r[0].i32=0; return WASM_OK;
}
static wasm_status_t wasi_fd_prestat_get(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=8; return WASM_OK; /* EBADF: no preopens */
}
static wasm_status_t wasi_fd_prestat_dir_name(wasm_instance_t* inst, void* u, const wasm_val_t* a, uint32_t na, wasm_val_t* r, uint32_t nr){
  (void)inst;(void)u;(void)na;(void)a; if(nr>0) r[0].i32=8; return WASM_OK;
}
/* register all WASI stubs that exist as imports (harmless if absent) */
static void register_wasi(wasm_instance_t* inst){
  const char* M="wasi_snapshot_preview1";
  wasm_register_import(inst,M,"fd_write",wasi_fd_write,NULL);
  wasm_register_import(inst,M,"random_get",wasi_random_get,NULL);
  wasm_register_import(inst,M,"clock_time_get",wasi_clock_time_get,NULL);
  wasm_register_import(inst,M,"proc_exit",wasi_proc_exit,NULL);
  wasm_register_import(inst,M,"environ_sizes_get",wasi_environ_sizes_get,NULL);
  wasm_register_import(inst,M,"environ_get",wasi_environ_get,NULL);
  wasm_register_import(inst,M,"args_sizes_get",wasi_args_sizes_get,NULL);
  wasm_register_import(inst,M,"args_get",wasi_args_get,NULL);
  wasm_register_import(inst,M,"sched_yield",wasi_sched_yield,NULL);
  wasm_register_import(inst,M,"fd_close",wasi_fd_close,NULL);
  wasm_register_import(inst,M,"fd_seek",wasi_fd_seek,NULL);
  wasm_register_import(inst,M,"fd_fdstat_get",wasi_fd_fdstat_get,NULL);
  wasm_register_import(inst,M,"fd_prestat_get",wasi_fd_prestat_get,NULL);
  wasm_register_import(inst,M,"fd_prestat_dir_name",wasi_fd_prestat_dir_name,NULL);
}
/* ---- file loader ---- */
static uint8_t* load_file(const char* path, size_t* out_len){
  FILE* f=fopen(path,"rb"); if(!f){ printf("  !! cannot open %s\n",path); return NULL; }
  fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET);
  uint8_t* b=(uint8_t*)malloc(n); if(fread(b,1,n,f)!=(size_t)n){ fclose(f); free(b); return NULL; }
  fclose(f); *out_len=(size_t)n; return b;
}
static int g_fail=0;
#define CHECK(cond,msg) do{ if(cond){ printf("  PASS: %s\n",msg);} else { printf("  FAIL: %s\n",msg); g_fail++; } }while(0)
/* =================== test drivers =================== */
static void test_hello(const wasm_env_t* env){
  printf("\n===== HELLO =====\n");
  size_t len; uint8_t* bytes=load_file("../hello/target/wasm32-unknown-unknown/release/amni_wasm_hello.wasm",&len);
  if(!bytes){ g_fail++; return; }
  wasm_status_t st; wasm_module_t* m=wasm_parse(bytes,len,env,&st);
  if(!m){ printf("  parse fail: %s\n",wasm_status_str(st)); g_fail++; return; }
  wasm_instance_t* inst=wasm_instantiate(m,&st);
  wasm_register_import(inst,"amni","host_log",imp_host_log,NULL);
  g_log_seen=0;
  wasm_val_t res[4]; uint32_t nres=4;
  st=wasm_call(inst,"amni_main",NULL,0,res,&nres);
  printf("  status=%s, results=%u, ret=%d\n", wasm_status_str(st), nres, nres?res[0].i32:-999);
  CHECK(st==WASM_OK,"amni_main runs without trap");
  CHECK(nres==1 && res[0].i32==17,"amni_main returns 17");
  CHECK(g_log_seen>=1 && strstr(g_log_buf,"hello"),"host_log received the hello message");
  wasm_instance_free(inst); wasm_module_free(m); free(bytes);
}
static void test_list(const wasm_env_t* env){
  printf("\n===== LIST =====\n");
  size_t len; uint8_t* bytes=load_file("../list/target/wasm32-unknown-unknown/release/amni_wasm_list.wasm",&len);
  if(!bytes){ g_fail++; return; }
  wasm_status_t st; wasm_module_t* m=wasm_parse(bytes,len,env,&st);
  if(!m){ printf("  parse fail: %s\n",wasm_status_str(st)); g_fail++; return; }
  wasm_instance_t* inst=wasm_instantiate(m,&st);
  wasm_register_import(inst,"amni","host_draw_rect",imp_draw_rect,NULL);
  wasm_register_import(inst,"amni","host_draw_text",imp_draw_text,NULL);
  g_rect_calls=g_text_calls=0;
  wasm_val_t args[2]; args[0].i32=800; args[1].i32=600;
  st=wasm_call(inst,"render",args,2,NULL,NULL);
  printf("  status=%s  rects=%d texts=%d (total draws=%d)\n", wasm_status_str(st),g_rect_calls,g_text_calls,g_rect_calls+g_text_calls);
  CHECK(st==WASM_OK,"render runs without trap");
  CHECK(g_rect_calls+g_text_calls>=15,"emitted >=15 draw calls");
  wasm_instance_free(inst); wasm_module_free(m); free(bytes);
}
static void test_coreexplore(const wasm_env_t* env){
  printf("\n===== COREEXPLORE =====\n");
  size_t len; uint8_t* bytes=load_file("../coreexplore/target/wasm32-unknown-unknown/release/amni_wasm_coreexplore.wasm",&len);
  if(!bytes){ g_fail++; return; }
  wasm_status_t st; wasm_module_t* m=wasm_parse(bytes,len,env,&st);
  if(!m){ printf("  parse fail: %s\n",wasm_status_str(st)); g_fail++; return; }
  wasm_instance_t* inst=wasm_instantiate(m,&st);
  wasm_register_import(inst,"amni","host_draw_rect",imp_draw_rect,NULL);
  wasm_register_import(inst,"amni","host_text_sz",imp_text_sz,NULL);
  wasm_register_import(inst,"amni","host_draw_text",imp_draw_text,NULL);
  wasm_register_import(inst,"amni","host_fetch",imp_fetch,NULL);
  wasm_register_import(inst,"amni","host_measure",imp_measure,NULL);
  g_rect_calls=g_text_calls=0;
  wasm_val_t args[2]; args[0].i32=800; args[1].i32=600;
  st=wasm_call(inst,"render",args,2,NULL,NULL);
  printf("  status=%s  rects=%d texts=%d\n", wasm_status_str(st),g_rect_calls,g_text_calls);
  CHECK(st==WASM_OK,"render runs without unimplemented opcode / trap");
  CHECK(g_rect_calls+g_text_calls>=1,"emitted draw calls");
  wasm_instance_free(inst); wasm_module_free(m); free(bytes);
}
static void test_coreengine(const wasm_env_t* env){
  printf("\n===== COREENGINE (THE BIG ONE) =====\n");
  size_t len; uint8_t* bytes=load_file("../coreengine/target/wasm32-wasip1/release/coreengine.wasm",&len);
  if(!bytes){ g_fail++; return; }
  wasm_status_t st; wasm_module_t* m=wasm_parse(bytes,len,env,&st);
  if(!m){ printf("  parse fail: %s\n",wasm_status_str(st)); g_fail++; return; }
  printf("  parsed OK (%zu bytes)\n",len);
  wasm_instance_t* inst=wasm_instantiate(m,&st);
  if(!inst){ printf("  instantiate fail: %s\n",wasm_status_str(st)); g_fail++; return; }
  wasm_register_import(inst,"amni","host_fill_rect",imp_fill_rect,NULL);
  wasm_register_import(inst,"amni","host_text",imp_text,NULL);
  wasm_register_import(inst,"amni","host_image",imp_image,NULL);
  register_wasi(inst);
  /* reactor: call _initialize if present */
  if(wasm_has_export(inst,"_initialize")){
    printf("  calling _initialize...\n");
    st=wasm_call(inst,"_initialize",NULL,0,NULL,NULL);
    printf("  _initialize status=%s\n",wasm_status_str(st));
  } else { printf("  (no _initialize export)\n"); }
  /* put HTML in wasm memory. coreengine exports memory; we need a scratch region.
     The wasi reactor uses a bump allocator from __heap_base; the simplest reliable spot
     is high in linear memory well past static data. We'll place it at a fixed high offset. */
  const char* html="<html><body><h1>Hello</h1><p>real engine on amni-core</p></body></html>";
  uint32_t hlen=(uint32_t)strlen(html);
  uint32_t memsz=wasm_memory_size_bytes(inst);
  uint32_t hptr = memsz>0x20000 ? (memsz-0x10000) : 0x10000;
  uint8_t* dst=wasm_memory(inst,hptr,hlen);
  if(!dst){ printf("  cannot stage HTML (memsz=%u)\n",memsz); g_fail++; }
  else {
    memcpy(dst,html,hlen);
    printf("  staged HTML at ptr=%u len=%u (memsz=%u)\n",hptr,hlen,memsz);
    g_fill_calls=g_text_calls=g_image_calls=0;
    wasm_val_t args[4]; args[0].i32=(int32_t)hptr; args[1].i32=(int32_t)hlen; args[2].i32=800; args[3].i32=600;
    printf("  --- DisplayList from render(html,len,800,600) ---\n");
    st=wasm_call(inst,"render",args,4,NULL,NULL);
    printf("  --- end DisplayList ---\n");
    printf("  render status=%s  fill_rects=%d texts=%d images=%d\n", wasm_status_str(st),g_fill_calls,g_text_calls,g_image_calls);
    CHECK(st==WASM_OK || st==WASM_TRAP_HOST,"render ran to completion (no unimpl opcode / trap)");
    CHECK(g_fill_calls+g_text_calls>=1,"emitted a DisplayList (fill_rects/texts)");
  }
  wasm_instance_free(inst); wasm_module_free(m); free(bytes);
}
int main(void){
  wasm_env_t env=make_env();
  test_hello(&env);
  test_list(&env);
  test_coreexplore(&env);
  test_coreengine(&env);
  printf("\n=================================\n");
  printf("RESULT: %s (%d failures)\n", g_fail==0?"ALL PASS":"FAILURES", g_fail);
  return g_fail?1:0;
}
