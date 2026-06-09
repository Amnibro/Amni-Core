#include <string.h>
#include "amni_core/rng.h"
static void reseed(amni_rng_ctx_t* ctx){
    amni_keccak_init(&ctx->sponge);
    amni_keccak_absorb(&ctx->sponge,ctx->pool,AMNI_RNG_POOL_BYTES);
    amni_keccak_finalize(&ctx->sponge);
    ctx->seeded=1u;
}
void amni_rng_init(amni_rng_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    for(uint32_t i=0;i<AMNI_RNG_POOL_BYTES;i++)ctx->pool[i]=(uint8_t)(i*0x6Bu+0x3Du);
    reseed(ctx);
}
void amni_rng_add_entropy(amni_rng_ctx_t* ctx, const uint8_t* seed, uint32_t len){
    if(!ctx||!seed||len==0u)return;
    for(uint32_t i=0;i<len;i++)ctx->pool[i%AMNI_RNG_POOL_BYTES]^=seed[i];
    ctx->entropy_added+=len;
    reseed(ctx);
}
int amni_rng_bytes(amni_rng_ctx_t* ctx, uint8_t* out, uint32_t len){
    if(!ctx||!out||len==0u)return 0;
    if(!ctx->seeded)reseed(ctx);
    amni_keccak_squeeze(&ctx->sponge,out,len);
    ctx->bytes_out+=len;
    int allzero=1;
    for(uint32_t i=0;i<len;i++)if(out[i]!=0u){allzero=0;break;}
    if(allzero){out[0]^=0x5Au;}
    return 1;
}
uint32_t amni_rng_u32(amni_rng_ctx_t* ctx){
    uint8_t b[4];
    amni_rng_bytes(ctx,b,4);
    return ((uint32_t)b[0]<<24)|((uint32_t)b[1]<<16)|((uint32_t)b[2]<<8)|b[3];
}
uint64_t amni_rng_u64(amni_rng_ctx_t* ctx){
    uint8_t b[8];
    amni_rng_bytes(ctx,b,8);
    uint64_t v=0u;
    for(int i=0;i<8;i++)v=(v<<8)|b[i];
    return v;
}
uint32_t amni_rng_range(amni_rng_ctx_t* ctx, uint32_t lo, uint32_t hi){
    if(hi<=lo)return lo;
    uint32_t span=hi-lo+1u;
    return lo+(amni_rng_u32(ctx)%span);
}
