#include <string.h>
#include "amni_core/entropy.h"
void amni_entropy_init(amni_entropy_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
uint64_t amni_entropy_tsc(void){
#if defined(__x86_64__)||defined(_M_X64)
    uint32_t lo,hi;
    __asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));
    return ((uint64_t)hi<<32)|lo;
#elif defined(__i386__)||defined(_M_IX86)
    uint64_t t;
    __asm__ volatile("rdtsc":"=A"(t));
    return t;
#elif defined(__aarch64__)
    uint64_t t;
    __asm__ volatile("mrs %0, cntvct_el0":"=r"(t));
    return t;
#else
    static uint64_t counter=0u;
    return ++counter;
#endif
}
uint32_t amni_entropy_collect_jitter(amni_entropy_ctx_t* ctx, uint32_t rounds){
    if(!ctx||rounds==0u)return 0u;
    uint64_t acc=0u;
    for(uint32_t i=0;i<rounds;i++){
        uint64_t a=amni_entropy_tsc();
        volatile uint64_t spin=0u;
        for(uint32_t j=0;j<64u;j++)spin+=(j*0x9E3779B97F4A7C15ull)^amni_entropy_tsc();
        uint64_t b=amni_entropy_tsc();
        acc^=(b-a)^(spin<<1);
        ctx->samples++;
    }
    ctx->jitter_bits^=acc;
    ctx->last_tsc=amni_entropy_tsc();
    return (uint32_t)(acc&0xFFFFFFFFu);
}
int amni_entropy_feed_rng(amni_entropy_ctx_t* ctx, amni_rng_ctx_t* rng, uint32_t rounds){
    if(!ctx||!rng)return 0;
    amni_entropy_collect_jitter(ctx,rounds);
    uint8_t buf[24];
    uint64_t a=ctx->jitter_bits;
    uint64_t b=ctx->last_tsc;
    uint64_t c=amni_entropy_tsc();
    for(int i=0;i<8;i++){buf[i]=(uint8_t)(a&0xFFu);a>>=8;}
    for(int i=0;i<8;i++){buf[8+i]=(uint8_t)(b&0xFFu);b>>=8;}
    for(int i=0;i<8;i++){buf[16+i]=(uint8_t)(c&0xFFu);c>>=8;}
    amni_rng_add_entropy(rng,buf,sizeof(buf));
    ctx->mixed++;
    return 1;
}
