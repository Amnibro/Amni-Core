#include <string.h>
#include "amni_core/lvm.h"
static void cp_str(char* d, const char* s, uint32_t cap){
    if(!s){d[0]='\0';return;}
    uint32_t i=0u;
    for(;i<cap-1u&&s[i];i++)d[i]=s[i];
    d[i]='\0';
}
static amni_lvm_pv_t* pv_find(amni_lvm_ctx_t* ctx, uint32_t id){
    if(id==0u)return 0;
    for(uint32_t i=0;i<AMNI_LVM_PVS_MAX;i++)if(ctx->pvs[i].in_use&&ctx->pvs[i].id==id)return &ctx->pvs[i];
    return 0;
}
amni_lvm_vg_t* amni_lvm_vg_find(amni_lvm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_LVM_VGS_MAX;i++)if(ctx->vgs[i].in_use&&ctx->vgs[i].id==id)return &ctx->vgs[i];
    return 0;
}
amni_lvm_lv_t* amni_lvm_lv_find(amni_lvm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_LVM_LVS_MAX;i++)if(ctx->lvs[i].in_use&&ctx->lvs[i].id==id)return &ctx->lvs[i];
    return 0;
}
void amni_lvm_init(amni_lvm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_lvm_pv_create(amni_lvm_ctx_t* ctx, const char* name, uint64_t size_bytes){
    if(!ctx||!name)return 0u;
    if(size_bytes<(uint64_t)AMNI_LVM_PE_SIZE_BYTES){ctx->rejected_size++;return 0u;}
    for(uint32_t i=0;i<AMNI_LVM_PVS_MAX;i++){
        if(!ctx->pvs[i].in_use){
            amni_lvm_pv_t* p=&ctx->pvs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->id=ctx->next_id++;
            cp_str(p->name,name,AMNI_LVM_NAME_MAX);
            p->size_bytes=size_bytes;
            p->total_extents=(uint32_t)(size_bytes/AMNI_LVM_PE_SIZE_BYTES);
            return p->id;
        }
    }
    return 0u;
}
uint32_t amni_lvm_vg_create(amni_lvm_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0u;
    for(uint32_t i=0;i<AMNI_LVM_VGS_MAX;i++){
        if(!ctx->vgs[i].in_use){
            amni_lvm_vg_t* v=&ctx->vgs[i];
            memset(v,0,sizeof(*v));
            v->in_use=1u;
            v->id=ctx->next_id++;
            cp_str(v->name,name,AMNI_LVM_NAME_MAX);
            return v->id;
        }
    }
    return 0u;
}
int amni_lvm_vg_extend(amni_lvm_ctx_t* ctx, uint32_t vg_id, uint32_t pv_id){
    amni_lvm_vg_t* v=amni_lvm_vg_find(ctx,vg_id);
    amni_lvm_pv_t* p=pv_find(ctx,pv_id);
    if(!v||!p){if(ctx)ctx->rejected_notfound++;return 0;}
    if(p->vg_id!=0u)return 0;
    if(v->pv_count>=AMNI_LVM_PVS_MAX)return 0;
    v->pv_ids[v->pv_count++]=pv_id;
    v->total_extents+=p->total_extents;
    v->free_extents+=p->total_extents;
    p->vg_id=vg_id;
    return 1;
}
uint32_t amni_lvm_lv_create(amni_lvm_ctx_t* ctx, uint32_t vg_id, const char* name, uint32_t extents){
    amni_lvm_vg_t* v=amni_lvm_vg_find(ctx,vg_id);
    if(!v||!name||extents==0u)return 0u;
    if(extents>v->free_extents){ctx->rejected_nospace++;return 0u;}
    for(uint32_t i=0;i<AMNI_LVM_LVS_MAX;i++){
        if(!ctx->lvs[i].in_use){
            amni_lvm_lv_t* l=&ctx->lvs[i];
            memset(l,0,sizeof(*l));
            l->in_use=1u;
            l->id=ctx->next_id++;
            cp_str(l->name,name,AMNI_LVM_NAME_MAX);
            l->vg_id=vg_id;
            l->extents=extents;
            v->free_extents-=extents;
            uint32_t remaining=extents;
            for(uint32_t k=0;k<v->pv_count&&remaining>0u;k++){
                amni_lvm_pv_t* pv=pv_find(ctx,v->pv_ids[k]);
                if(!pv)continue;
                uint32_t avail=pv->total_extents-pv->used_extents;
                uint32_t take=avail<remaining?avail:remaining;
                pv->used_extents+=take;
                remaining-=take;
            }
            return l->id;
        }
    }
    return 0u;
}
int amni_lvm_lv_activate(amni_lvm_ctx_t* ctx, uint32_t lv_id){
    amni_lvm_lv_t* l=amni_lvm_lv_find(ctx,lv_id);
    if(!l)return 0;
    l->active=1u;
    return 1;
}
int amni_lvm_lv_remove(amni_lvm_ctx_t* ctx, uint32_t lv_id){
    amni_lvm_lv_t* l=amni_lvm_lv_find(ctx,lv_id);
    if(!l)return 0;
    if(l->active){ctx->rejected_active_lv++;return 0;}
    amni_lvm_vg_t* v=amni_lvm_vg_find(ctx,l->vg_id);
    if(v)v->free_extents+=l->extents;
    memset(l,0,sizeof(*l));
    return 1;
}
int amni_lvm_vg_remove(amni_lvm_ctx_t* ctx, uint32_t vg_id){
    amni_lvm_vg_t* v=amni_lvm_vg_find(ctx,vg_id);
    if(!v)return 0;
    for(uint32_t i=0;i<AMNI_LVM_LVS_MAX;i++)if(ctx->lvs[i].in_use&&ctx->lvs[i].vg_id==vg_id){ctx->rejected_active_lv++;return 0;}
    for(uint32_t k=0;k<v->pv_count;k++){
        amni_lvm_pv_t* pv=pv_find(ctx,v->pv_ids[k]);
        if(pv){pv->vg_id=0u;pv->used_extents=0u;}
    }
    memset(v,0,sizeof(*v));
    return 1;
}
