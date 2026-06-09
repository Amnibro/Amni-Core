#include <string.h>
#include "amni_core/msix.h"
void amni_msix_init(amni_msix_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_vector=32u;
    ctx->next_dev_id=1u;
}
uint32_t amni_msix_dev_register(amni_msix_ctx_t* ctx, uint32_t table_size){
    if(!ctx||table_size==0u||table_size>AMNI_MSIX_MAX_PER_DEV)return 0u;
    for(uint32_t i=0;i<AMNI_MSIX_MAX_DEVS;i++){
        if(ctx->devs[i].in_use)continue;
        amni_msix_dev_t* d=&ctx->devs[i];
        memset(d,0,sizeof(*d));
        d->dev_id=ctx->next_dev_id++;
        d->in_use=1u;
        d->table_size=table_size;
        return d->dev_id;
    }
    return 0u;
}
static amni_msix_dev_t* find_dev(amni_msix_ctx_t* ctx, uint32_t dev_id){
    for(uint32_t i=0;i<AMNI_MSIX_MAX_DEVS;i++)if(ctx->devs[i].in_use&&ctx->devs[i].dev_id==dev_id)return &ctx->devs[i];
    return 0;
}
int amni_msix_alloc(amni_msix_ctx_t* ctx, uint32_t dev_id, uint32_t count, uint32_t* out_base){
    if(!ctx||!out_base||count==0u)return 0;
    *out_base=0u;
    amni_msix_dev_t* d=find_dev(ctx,dev_id);
    if(!d||d->alloc_count+count>d->table_size){ctx->alloc_fails++;return 0;}
    uint32_t base=ctx->next_vector;
    if(base+count>AMNI_MSIX_MAX_VECTORS){ctx->alloc_fails++;return 0;}
    for(uint32_t i=0;i<count;i++){
        amni_msix_vec_t* v=&ctx->vecs[base-32u+i];
        v->in_use=1u;
        v->masked=1u;
        v->vector=base+i;
        v->dev_id=dev_id;
    }
    ctx->next_vector+=count;
    d->alloc_base=base;
    d->alloc_count+=count;
    *out_base=base;
    ctx->allocs++;
    return 1;
}
static amni_msix_vec_t* find_vec(amni_msix_ctx_t* ctx, uint32_t vector){
    if(vector<32u||vector-32u>=AMNI_MSIX_MAX_VECTORS)return 0;
    amni_msix_vec_t* v=&ctx->vecs[vector-32u];
    return v->in_use?v:0;
}
int amni_msix_free(amni_msix_ctx_t* ctx, uint32_t vector){
    if(!ctx)return 0;
    amni_msix_vec_t* v=find_vec(ctx,vector);
    if(!v)return 0;
    amni_msix_dev_t* d=find_dev(ctx,v->dev_id);
    if(d&&d->alloc_count>0u)d->alloc_count--;
    memset(v,0,sizeof(*v));
    ctx->frees++;
    return 1;
}
int amni_msix_set_affinity(amni_msix_ctx_t* ctx, uint32_t vector, uint32_t cpu_apic_id){
    amni_msix_vec_t* v=find_vec(ctx,vector);
    if(!v)return 0;
    v->cpu_affinity=cpu_apic_id;
    return 1;
}
int amni_msix_mask(amni_msix_ctx_t* ctx, uint32_t vector, int on){
    amni_msix_vec_t* v=find_vec(ctx,vector);
    if(!v)return 0;
    v->masked=on?1u:0u;
    return 1;
}
int amni_msix_deliver(amni_msix_ctx_t* ctx, uint32_t vector){
    if(!ctx)return 0;
    amni_msix_vec_t* v=find_vec(ctx,vector);
    if(!v){ctx->spurious++;return 0;}
    if(v->masked){v->last_error=1u;return 0;}
    v->irq_count++;
    return 1;
}
uint32_t amni_msix_dev_vector_count(const amni_msix_ctx_t* ctx, uint32_t dev_id){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_MSIX_MAX_DEVS;i++)if(ctx->devs[i].in_use&&ctx->devs[i].dev_id==dev_id)return ctx->devs[i].alloc_count;
    return 0u;
}
