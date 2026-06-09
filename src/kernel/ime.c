#include <string.h>
#include "amni_core/ime.h"
void amni_ime_init(amni_ime_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->enabled=1u;
}
void amni_ime_enable(amni_ime_ctx_t* ctx, int on){
    if(!ctx)return;
    ctx->enabled=on?1u:0u;
    if(!on){
        ctx->compose_len=0u;
        ctx->cand_count=0u;
        ctx->cand_index=0u;
        memset(ctx->composition,0,sizeof(ctx->composition));
    }
}
int amni_ime_input(amni_ime_ctx_t* ctx, char ch){
    if(!ctx||!ctx->enabled)return 0;
    if(ctx->compose_len>=AMNI_IME_COMPOSE_MAX-1u){ctx->rejected_overflow++;return 0;}
    ctx->composition[ctx->compose_len++]=ch;
    ctx->composition[ctx->compose_len]=0;
    return 1;
}
int amni_ime_set_candidates(amni_ime_ctx_t* ctx, const char* const* cands, uint32_t n){
    if(!ctx||!cands)return 0;
    if(n>AMNI_IME_CANDIDATES_MAX)n=AMNI_IME_CANDIDATES_MAX;
    ctx->cand_count=n;
    ctx->cand_index=0u;
    for(uint32_t i=0;i<n;i++){
        uint32_t k=0;while(k<AMNI_IME_CAND_MAX-1u&&cands[i]&&cands[i][k]){ctx->candidates[i][k]=cands[i][k];k++;}
        ctx->candidates[i][k]=0;
    }
    return 1;
}
int amni_ime_select(amni_ime_ctx_t* ctx, uint32_t idx){
    if(!ctx)return 0;
    if(idx>=ctx->cand_count){ctx->rejected_bad_index++;return 0;}
    ctx->cand_index=idx;
    return 1;
}
int amni_ime_commit(amni_ime_ctx_t* ctx){
    if(!ctx)return 0;
    const char* src=ctx->cand_count>0u?ctx->candidates[ctx->cand_index]:ctx->composition;
    uint32_t k=0;while(src[k]&&ctx->commit_len<AMNI_IME_COMMIT_MAX-1u){ctx->commit_buf[ctx->commit_len++]=src[k++];}
    ctx->commit_buf[ctx->commit_len]=0;
    ctx->compose_len=0u;
    ctx->cand_count=0u;
    ctx->cand_index=0u;
    memset(ctx->composition,0,sizeof(ctx->composition));
    ctx->commits++;
    return 1;
}
int amni_ime_cancel(amni_ime_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->compose_len=0u;
    ctx->cand_count=0u;
    ctx->cand_index=0u;
    memset(ctx->composition,0,sizeof(ctx->composition));
    ctx->cancels++;
    return 1;
}
const char* amni_ime_drain_commit(amni_ime_ctx_t* ctx){
    if(!ctx)return 0;
    static __thread char out[AMNI_IME_COMMIT_MAX];
    memcpy(out,ctx->commit_buf,ctx->commit_len);
    out[ctx->commit_len]=0;
    ctx->commit_len=0u;
    ctx->commit_buf[0]=0;
    return out;
}
