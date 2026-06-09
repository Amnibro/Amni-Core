#include <string.h>
#include "amni_core/fstab.h"
static int amni_fstab_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_fstab_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_fstab_init(amni_fstab_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_fstab_entry_t* amni_fstab_find(amni_fstab_ctx_t* ctx, const char* mount_point){
    if(!ctx||!mount_point)return 0;
    for(uint32_t i=0;i<AMNI_FSTAB_MAX;i++)if(ctx->entries[i].in_use&&amni_fstab_streq(ctx->entries[i].mount_point,mount_point))return &ctx->entries[i];
    return 0;
}
int amni_fstab_add(amni_fstab_ctx_t* ctx, const char* device, const char* mount_point, const char* fs_type, const char* options){
    if(!ctx||!device||!mount_point||!fs_type||!options)return 0;
    if(amni_fstab_find(ctx,mount_point)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_FSTAB_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_fstab_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            amni_fstab_strcpy(e->device,device,AMNI_FSTAB_DEV_MAX);
            amni_fstab_strcpy(e->mount_point,mount_point,AMNI_FSTAB_MOUNT_MAX);
            amni_fstab_strcpy(e->fs_type,fs_type,AMNI_FSTAB_FS_MAX);
            amni_fstab_strcpy(e->options,options,AMNI_FSTAB_OPTS_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_fstab_remove(amni_fstab_ctx_t* ctx, const char* mount_point){
    amni_fstab_entry_t* e=amni_fstab_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
int amni_fstab_mount(amni_fstab_ctx_t* ctx, const char* mount_point){
    amni_fstab_entry_t* e=amni_fstab_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(e->mounted){ctx->rejected_already_mounted++;return 0;}
    e->mounted=1u;
    ctx->mounts++;
    return 1;
}
int amni_fstab_unmount(amni_fstab_ctx_t* ctx, const char* mount_point){
    amni_fstab_entry_t* e=amni_fstab_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!e->mounted){ctx->rejected_not_mounted++;return 0;}
    e->mounted=0u;
    ctx->unmounts++;
    return 1;
}
uint32_t amni_fstab_count(const amni_fstab_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FSTAB_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
uint32_t amni_fstab_mounted_count(const amni_fstab_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FSTAB_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].mounted)n++;
    return n;
}
