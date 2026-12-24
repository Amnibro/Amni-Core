#ifndef AMNI_HELIUM_EFI_HRT_H
#define AMNI_HELIUM_EFI_HRT_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef struct{uint8_t*p;int64_t n;}hsl;
typedef struct{uint8_t*b;int64_t n;int64_t top;int64_t*fl;int64_t fln,flc;}hrv;
#define HR_LIKELY(x) __builtin_expect(!!(x),1)
#define HR_UNLIKELY(x) __builtin_expect(!!(x),0)
#define HR_DBG 0
#define HR_SADD(T,a,b,loc) ((T)((int64_t)(a)+(int64_t)(b)))
#define HR_SSUB(T,a,b,loc) ((T)((int64_t)(a)-(int64_t)(b)))
#define HR_SMUL(T,a,b,loc) ((T)((int64_t)(a)*(int64_t)(b)))
#define HR_SNEG(T,a,loc) ((T)(0-(uint64_t)(a)))
#define HR_SINC(T,p,d,loc) ((void)(*(p)+=(d)))
#define HR_CF2I(T,x,loc) ((T)(int64_t)(x))
static inline int64_t hr_f2i(double x){return(int64_t)x;}
#define HR_CI2I(T,x,loc) ((T)(x))
#define HR_SDIV(T,a,b,loc) ({T _da=(a),_db=(b);_db==0?(T)0:(_db==-1?(T)(0-(uint64_t)_da):(T)(_da/_db));})
#define HR_UDIV(T,a,b,loc) ({T _da=(a),_db=(b);_db==0?(T)0:(T)(_da/_db);})
#define HR_UDIV_MOD(T,a,b,loc) ({T _da=(a),_db=(b);_db==0?(T)0:(T)(_da%_db);})
#define HR_SMOD(T,a,b,loc) ({T _da=(a),_db=(b);T _dr=(_db==0||_db==-1)?0:(T)(_da%_db);(T)(_dr<0?(_db<0?_dr-_db:_dr+_db):_dr);})
static uint8_t hr_arena[131072];
static int64_t hr_ap=0;
static hrv hr_ob={0};
#ifdef _WIN32
__attribute__((selectany)) int _fltused=0x9875;
#endif
#if defined(__aarch64__)
static inline void hr_die(const char*m,const char*loc){(void)m;(void)loc;for(;;)__asm__ volatile("yield");}
#else
static inline void hr_die(const char*m,const char*loc){(void)m;(void)loc;for(;;)__asm__ volatile("pause");}
#endif
static inline void hr_oob(int64_t i,int64_t n,const char*loc){(void)i;(void)n;hr_die("oob",loc);}
static inline void hr_slerr(int64_t a,int64_t b,int64_t n,const char*loc){(void)a;(void)b;(void)n;hr_die("slice",loc);}
static inline void hr_flush(void){}
static inline void*hr_canonp(const void*p){return(void*)p;}
static inline void hr_mset(void*d,int c,size_t n){uint8_t*p=(uint8_t*)d;for(size_t i=0;i<n;i++)p[i]=(uint8_t)c;}
static inline void hr_mcpy(void*d,const void*s,size_t n){uint8_t*dp=(uint8_t*)d;const uint8_t*sp=(const uint8_t*)s;for(size_t i=0;i<n;i++)dp[i]=sp[i];}
static inline void hr_mmov(void*d,const void*s,size_t n){uint8_t*dp=(uint8_t*)d;const uint8_t*sp=(const uint8_t*)s;if(dp<sp){for(size_t i=0;i<n;i++)dp[i]=sp[i];}else{for(size_t i=n;i>0;i--)dp[i-1]=sp[i-1];}}
static inline int hr_mcmp(const void*a,const void*b,size_t n){const uint8_t*pa=(const uint8_t*)a,*pb=(const uint8_t*)b;for(size_t i=0;i<n;i++)if(pa[i]!=pb[i])return(int)pa[i]-(int)pb[i];return 0;}
static inline uint8_t*hr_take(void){int64_t blk=4096;if(hr_ap+blk>(int64_t)sizeof(hr_arena))hr_ap=0;uint8_t*p=hr_arena+hr_ap;hr_ap+=blk;return p;}
static inline void hr_give(uint8_t*b,int64_t used){(void)b;(void)used;}
static inline void hr_rinit(hrv*v){if(HR_UNLIKELY(!v->b))v->b=hr_take();}
static inline uint8_t*hr_grow(hrv*v,int64_t k,int64_t esz){hr_rinit(v);int64_t o=v->n*esz;v->n+=k;return v->b+o;}
static inline void hr_resize(hrv*v,int64_t n,int64_t esz){hr_rinit(v);if(n>v->n)hr_mset(v->b+v->n*esz,0,(size_t)((n-v->n)*esz));v->n=n;}
static inline void hr_append(hrv*v,const void*p,int64_t k,int64_t esz){if(k<=0)return;uint8_t*d=hr_grow(v,k,esz);hr_mmov(d,p,(size_t)(k*esz));}
static inline void hr_rfree(hrv*v,int64_t esz){(void)esz;v->b=0;v->n=0;v->top=0;}
static inline void hr_rgive(hrv v){(void)v;}
static inline hsl hr_sl(hrv v){return(hsl){v.b,v.n};}
static inline hsl hr_str(const char*s,int64_t n){return(hsl){(uint8_t*)s,n};}
static inline void hr_fb(hrv*o,uint8_t c){*hr_grow(o,1,1)=c;}
static inline void hr_fs(hrv*o,hsl s){hr_append(o,s.p,s.n,1);}
static inline int64_t hr_ix(int64_t i,int64_t n,const char*loc){(void)loc;return(uint64_t)i<(uint64_t)n?i:0;}
static inline bool hr_memeq(const void*a,const void*b,int64_t n){return n==0||hr_mcmp(a,b,(size_t)n)==0;}
static inline bool hr_streq(hsl a,hsl b){return a.n==b.n&&hr_memeq(a.p,b.p,a.n);}
static inline int hr_strcmp(hsl a,hsl b){int64_t n=a.n<b.n?a.n:b.n;int c=n?hr_mcmp(a.p,b.p,(size_t)n):0;return c?c:(a.n>b.n)-(a.n<b.n);}
static inline uint8_t hr_ld1(uint64_t p){return *(const uint8_t*)(uintptr_t)p;}
static inline void hr_st1(uint64_t p,uint8_t v){*(uint8_t*)(uintptr_t)p=v;}
static inline uint16_t hr_ld2(uint64_t p){return *(const uint16_t*)(uintptr_t)p;}
static inline void hr_st2(uint64_t p,uint16_t v){*(uint16_t*)(uintptr_t)p=v;}
static inline uint32_t hr_ld4(uint64_t p){return *(const uint32_t*)(uintptr_t)p;}
static inline void hr_st4(uint64_t p,uint32_t v){*(uint32_t*)(uintptr_t)p=v;}
static inline uint64_t hr_ld8(uint64_t p){return *(const uint64_t*)(uintptr_t)p;}
static inline void hr_st8(uint64_t p,uint64_t v){*(uint64_t*)(uintptr_t)p=v;}
static inline double hr_ldf8(uint64_t p){return *(const double*)(uintptr_t)p;}
static inline void hr_stf8(uint64_t p,double v){*(double*)(uintptr_t)p=v;}
static inline float hr_ldf4(uint64_t p){return *(const float*)(uintptr_t)p;}
static inline void hr_stf4(uint64_t p,float v){*(float*)(uintptr_t)p=v;}
static inline uint64_t hr_d2b(double x){uint64_t b;hr_mcpy(&b,&x,8);return b;}
static inline double hr_b2d(uint64_t b){double x;hr_mcpy(&x,&b,8);return x;}
static inline uint32_t hr_f2b(float x){uint32_t b;hr_mcpy(&b,&x,4);return b;}
static inline float hr_b2f(uint32_t b){float x;hr_mcpy(&x,&b,4);return x;}
#if defined(__aarch64__)
static inline double hr_sqrtd(double x){double r;__asm__("fsqrt %d0,%d1":"=w"(r):"w"(x));return r;}
static inline float hr_sqrtf(float x){float r;__asm__("fsqrt %s0,%s1":"=w"(r):"w"(x));return r;}
static inline uint8_t hr_inb(uint16_t p){(void)p;return 0;}
static inline void hr_outb(uint16_t p,uint8_t v){(void)p;(void)v;}
static inline uint64_t hr_rdtsc(void){uint64_t v=0;__asm__ volatile("mrs %0, cntvct_el0":"=r"(v));return v;}
static inline void hr_hlt(void){__asm__ volatile("wfi");}
#else
static inline double hr_sqrtd(double x){double r;__asm__("sqrtsd %1,%0":"=x"(r):"x"(x));return r;}
static inline float hr_sqrtf(float x){float r;__asm__("sqrtss %1,%0":"=x"(r):"x"(x));return r;}
static inline uint8_t hr_inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void hr_outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint64_t hr_rdtsc(void){uint32_t lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return((uint64_t)hi<<32)|lo;}
static inline void hr_hlt(void){__asm__ volatile("hlt");}
#endif
extern int g_unimpl_trace;
static inline int32_t hr_unimpl_trace(void){return g_unimpl_trace;}
static inline uint64_t hr_ffi_ptr(hsl s){return(uint64_t)(uintptr_t)s.p;}
static inline void hr_ffi_write(uint64_t p,hsl s){if(p&&s.n>0)hr_mcpy((void*)(uintptr_t)p,s.p,(size_t)s.n);}
static inline void hr_copy(uint64_t d,uint64_t s,uint64_t n){hr_mcpy((void*)(uintptr_t)d,(const void*)(uintptr_t)s,(size_t)n);}
static inline void hr_move(uint64_t d,uint64_t s,uint64_t n){hr_mmov((void*)(uintptr_t)d,(const void*)(uintptr_t)s,(size_t)n);}
static inline void hr_zero(uint64_t d,uint64_t n){hr_mset((void*)(uintptr_t)d,0,(size_t)n);}
static inline int32_t hr_call_io3(uint64_t fn,uint64_t io,uint64_t buf,uint32_t len){return((int32_t(*)(void*,void*,uint32_t))(uintptr_t)fn)((void*)(uintptr_t)io,(void*)(uintptr_t)buf,len);}
static inline uint64_t hr_call1_u64(uint64_t fn,uint64_t a){return((uint64_t(*)(uint64_t))(uintptr_t)fn)(a);}
static inline uint64_t hr_call2_u64(uint64_t fn,uint64_t a,uint64_t b){return((uint64_t(*)(uint64_t,uint64_t))(uintptr_t)fn)(a,b);}
extern int32_t amni_loader_parse_pe(uint64_t data,uint32_t size,uint64_t out);
extern int32_t amni_loader_parse_elf(uint64_t data,uint32_t size,uint64_t out);
extern int32_t amni_loader_parse_macho(uint64_t data,uint32_t size,uint64_t out);
extern int64_t amni_gf17_norm(int64_t x);
extern int64_t amni_gf17_inv(int64_t x);
extern int64_t amni_gf17_sbox(int64_t x);
extern int64_t amni_gf17_pow(int64_t a,int64_t e);
extern void amni_keccak_init(uint64_t ctx);
extern void amni_keccak_absorb(uint64_t ctx,uint64_t data,uint32_t len);
extern void amni_keccak_finalize(uint64_t ctx);
extern void amni_keccak_squeeze(uint64_t ctx,uint64_t out,uint32_t len);
extern void amni_shake256(uint64_t data,uint32_t data_len,uint64_t out,uint32_t out_len);
extern void amni_sha256_init(uint64_t ctx);
extern void amni_sha256_update(uint64_t ctx,uint64_t data,uint32_t len);
extern void amni_sha256_final(uint64_t ctx,uint64_t digest);
extern void amni_sha256(uint64_t data,uint32_t len,uint64_t digest);
extern void amni_hmac_sha256(uint64_t key,uint32_t key_len,uint64_t data,uint32_t data_len,uint64_t mac);
extern void amni_sha384(uint64_t data,uint32_t len,uint64_t out);
extern int32_t amni_x25519(uint64_t out,uint64_t scalar,uint64_t u);
extern int32_t amni_x25519_base(uint64_t out,uint64_t scalar);
extern void amni_aes128_gcm_encrypt(uint64_t key,uint64_t iv,uint64_t aad,uint32_t aad_len,uint64_t pt,uint32_t len,uint64_t ct,uint64_t tag);
extern int32_t amni_aes128_gcm_decrypt(uint64_t key,uint64_t iv,uint64_t aad,uint32_t aad_len,uint64_t ct,uint32_t len,uint64_t tag,uint64_t pt);
extern void amni_aead_chacha20poly1305_seal(uint64_t key,uint64_t nonce,uint64_t aad,uint32_t aad_len,uint64_t pt,uint32_t pt_len,uint64_t ct,uint64_t tag);
extern int32_t amni_aead_chacha20poly1305_open(uint64_t key,uint64_t nonce,uint64_t aad,uint32_t aad_len,uint64_t ct,uint32_t ct_len,uint64_t tag,uint64_t pt);
extern void amni_reffelt_init(uint64_t ctx,uint64_t key);
extern void amni_reffelt_encrypt(uint64_t ctx,uint64_t inp,uint64_t out,uint32_t len);
extern void amni_reffelt_decrypt(uint64_t ctx,uint64_t inp,uint64_t out,uint32_t len);
extern int32_t amni_rsa_pkcs1_sha256_verify(uint64_t n,uint32_t n_len,uint64_t e,uint32_t e_len,uint64_t sig,uint32_t sig_len,uint64_t hash);
extern int32_t amni_ecdsa_p256_verify(uint64_t qx,uint64_t qy,uint64_t hash,uint64_t r,uint64_t s);
extern int32_t amni_ecdsa_p384_verify(uint64_t qx,uint64_t qy,uint64_t hash,uint64_t r,uint64_t s);
extern void amni_x509_ctx_init(uint64_t ctx);
extern int32_t amni_x509_parse(uint64_t ctx,uint64_t der,uint32_t len,uint64_t out);
extern int32_t amni_x509_host_matches(uint64_t cert,uint64_t host);
extern int32_t amni_x509_tbs(uint64_t der,uint32_t len,uint64_t tbs_out,uint64_t tbs_len_out);
extern int32_t amni_x509_signature(uint64_t der,uint32_t len,uint64_t sig_out,uint64_t sig_len_out);
extern int32_t amni_x509_sigalg(uint64_t der,uint32_t len);
extern int32_t amni_x509_rsa_pubkey(uint64_t der,uint32_t len,uint64_t n_out,uint64_t nl_out,uint64_t e_out,uint64_t el_out);
extern int32_t amni_x509_ec_pubkey(uint64_t der,uint32_t len,uint64_t x,uint64_t y,uint64_t cl_out);
extern int32_t amni_x509_ecdsa_sig(uint64_t sig,uint32_t sig_len,uint64_t r,uint64_t s,int32_t cl);
extern void amni_tls_init(uint64_t ctx);
extern int32_t amni_tls_set_client_random(uint64_t ctx,uint64_t rnd);
extern int32_t amni_tls_set_x25519_priv(uint64_t ctx,uint64_t priv);
extern void amni_tls_transcript_init(uint64_t ctx);
extern void amni_tls_transcript_update(uint64_t ctx,uint64_t msg,uint32_t len);
extern void amni_tls_transcript_hash(uint64_t ctx,uint64_t out);
extern void amni_tls_key_schedule(uint64_t ecdhe,uint64_t hello_hash,uint64_t early,uint64_t hs,uint64_t c_hs,uint64_t s_hs);
extern void amni_tls_set_traffic_keys(uint64_t ctx,uint64_t send_sec,uint64_t recv_sec);
extern void amni_tls_finished_verify_data(uint64_t ts,uint64_t th,uint64_t out);
extern void amni_tls_master_secret(uint64_t hs,uint64_t ms);
extern void amni_tls_app_traffic_secrets(uint64_t ms,uint64_t th,uint64_t c_ap,uint64_t s_ap);
extern int32_t amni_tls_wrap(uint64_t ctx,uint8_t ct,uint64_t plain,uint32_t plen,uint64_t out,uint32_t cap,uint64_t out_len);
extern int32_t amni_tls_unwrap(uint64_t ctx,uint64_t inp,uint32_t ilen,uint64_t out,uint32_t cap,uint64_t out_len,uint64_t out_ct);
extern int32_t amni_tls_client_handshake(uint64_t ctx,uint64_t sni,uint64_t io,uint64_t send_fn,uint64_t recv_fn);
extern int32_t amni_tls_st_snd(uint64_t io,uint64_t buf,uint32_t len);
extern int32_t amni_tls_st_rcv(uint64_t io,uint64_t buf,uint32_t len);
static inline uint64_t hr_addr_tls_st_snd(void){return(uint64_t)(uintptr_t)&amni_tls_st_snd;}
static inline uint64_t hr_addr_tls_st_rcv(void){return(uint64_t)(uintptr_t)&amni_tls_st_rcv;}
static inline int32_t hr_clz32(uint32_t a){return a?(int32_t)__builtin_clz(a):32;}
static inline int32_t hr_ctz32(uint32_t a){return a?(int32_t)__builtin_ctz(a):32;}
static inline int32_t hr_pop32(uint32_t a){return(int32_t)__builtin_popcount(a);}
static inline int64_t hr_clz64(uint64_t a){return a?(int64_t)__builtin_clzll(a):64;}
static inline int64_t hr_ctz64(uint64_t a){return a?(int64_t)__builtin_ctzll(a):64;}
static inline int64_t hr_pop64(uint64_t a){return(int64_t)__builtin_popcountll(a);}
static inline uint64_t hr_d2u64(double x){return(uint64_t)x;}
static inline uint64_t hr_f2u64(float x){return(uint64_t)x;}
static inline uint32_t hr_d2u32(double x){return(uint32_t)x;}
static inline uint32_t hr_f2u32(float x){return(uint32_t)x;}
static inline double hr_u64d(uint64_t x){return(double)x;}
static inline float hr_u64f(uint64_t x){return(float)x;}
extern void gfx_fill(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t col);
extern void gfx_str_ui(uint64_t c,int32_t x,int32_t y,uint64_t s,uint32_t col);
extern void gfx_str(uint64_t c,int32_t x,int32_t y,uint64_t s,uint32_t col,uint32_t bg,int32_t sc);
extern int32_t gfx_str_w(uint64_t s,int32_t sc);
extern void gfx_px(uint64_t c,int32_t x,int32_t y,uint32_t col);
extern int32_t amni_host_fetch(uint64_t url,int32_t url_len,uint64_t out,int32_t out_max);
extern int32_t amni_engine_fetch_url(uint64_t url,uint64_t out,uint32_t outcap);
extern uint64_t wasm_parse(uint64_t bytes,uint64_t len,uint64_t env,uint64_t out_st);
extern uint64_t wasm_instantiate(uint64_t m,uint64_t out_st);
extern int32_t wasm_register_import(uint64_t inst,uint64_t mod,uint64_t name,uint64_t fn,uint64_t user);
extern int32_t wasm_call(uint64_t inst,uint64_t name,uint64_t args,uint32_t nargs,uint64_t res,uint64_t nres);
extern uint64_t wasm_memory(uint64_t inst,uint32_t off,uint32_t len);
extern uint32_t wasm_memory_size_bytes(uint64_t inst);
extern void wasm_force_exit(uint64_t inst,int32_t code);
extern uint64_t wasm_status_str(int32_t s);
extern void amni_wasm_set_budget(uint64_t b);
extern uint64_t amni_wasm_get_steps(void);
#include "hrt_hw.h"
static void hr_main(void) __attribute__((unused));
static void hr_init_globals(void) __attribute__((unused));
#if defined(_WIN32)
static void (*const he_init_slot)(void) __attribute__((used,section(".heini$m"))) = hr_init_globals;
#else
__attribute__((constructor)) static void he_init_host(void){hr_init_globals();}
#endif
#endif
