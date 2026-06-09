#include <string.h>
#include "amni_core/smb_share.h"
static int amni_smb_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_smb_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_smb_init(amni_smb_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_smb_entry_t* amni_smb_find_mount(amni_smb_ctx_t* ctx, const char* mount_point){
    if(!ctx||!mount_point)return 0;
    for(uint32_t i=0;i<AMNI_SMB_MAX;i++)if(ctx->entries[i].in_use&&amni_smb_streq(ctx->entries[i].mount_point,mount_point))return &ctx->entries[i];
    return 0;
}
static amni_smb_entry_t* amni_smb_find_share(amni_smb_ctx_t* ctx, const char* server, const char* share){
    if(!ctx||!server||!share)return 0;
    for(uint32_t i=0;i<AMNI_SMB_MAX;i++)if(ctx->entries[i].in_use&&amni_smb_streq(ctx->entries[i].server,server)&&amni_smb_streq(ctx->entries[i].share,share))return &ctx->entries[i];
    return 0;
}
int amni_smb_add(amni_smb_ctx_t* ctx, const char* server, const char* share, const char* mount_point, const char* user){
    if(!ctx||!server||!share||!mount_point||!user)return 0;
    if(!server[0]||!share[0]||!mount_point[0])return 0;
    if(amni_smb_find_mount(ctx,mount_point)){ctx->rejected_dup_mount++;return 0;}
    if(amni_smb_find_share(ctx,server,share)){ctx->rejected_dup_share++;return 0;}
    for(uint32_t i=0;i<AMNI_SMB_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_smb_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            amni_smb_strcpy(e->server,server,AMNI_SMB_SERVER_MAX);
            amni_smb_strcpy(e->share,share,AMNI_SMB_SHARE_MAX);
            amni_smb_strcpy(e->mount_point,mount_point,AMNI_SMB_MOUNT_MAX);
            amni_smb_strcpy(e->user,user,AMNI_SMB_USER_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_smb_remove(amni_smb_ctx_t* ctx, const char* mount_point){
    amni_smb_entry_t* e=amni_smb_find_mount(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
int amni_smb_mount(amni_smb_ctx_t* ctx, const char* mount_point){
    amni_smb_entry_t* e=amni_smb_find_mount(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(e->mounted){ctx->rejected_already_mounted++;return 0;}
    e->mounted=1u;
    ctx->mounts++;
    return 1;
}
int amni_smb_unmount(amni_smb_ctx_t* ctx, const char* mount_point){
    amni_smb_entry_t* e=amni_smb_find_mount(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!e->mounted){ctx->rejected_not_mounted++;return 0;}
    e->mounted=0u;
    ctx->unmounts++;
    return 1;
}
uint32_t amni_smb_count(const amni_smb_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMB_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
uint32_t amni_smb_mounted_count(const amni_smb_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMB_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].mounted)n++;
    return n;
}
