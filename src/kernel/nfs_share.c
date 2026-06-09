#include <string.h>
#include "amni_core/nfs_share.h"
static int amni_nfs_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_nfs_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_nfs_init(amni_nfs_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_nfs_entry_t* amni_nfs_find(amni_nfs_ctx_t* ctx, const char* mount_point){
    if(!ctx||!mount_point)return 0;
    for(uint32_t i=0;i<AMNI_NFS_MAX;i++)if(ctx->entries[i].in_use&&amni_nfs_streq(ctx->entries[i].mount_point,mount_point))return &ctx->entries[i];
    return 0;
}
int amni_nfs_add(amni_nfs_ctx_t* ctx, const char* server, const char* export_path, const char* mount_point, uint32_t version){
    if(!ctx||!server||!export_path||!mount_point)return 0;
    if(!server[0]||!mount_point[0])return 0;
    if(!export_path[0]){ctx->rejected_empty_export++;return 0;}
    if(version!=3u&&version!=4u){ctx->rejected_bad_version++;return 0;}
    if(amni_nfs_find(ctx,mount_point)){ctx->rejected_dup_mount++;return 0;}
    for(uint32_t i=0;i<AMNI_NFS_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_nfs_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->version=version;
            amni_nfs_strcpy(e->server,server,AMNI_NFS_SERVER_MAX);
            amni_nfs_strcpy(e->export_path,export_path,AMNI_NFS_EXPORT_MAX);
            amni_nfs_strcpy(e->mount_point,mount_point,AMNI_NFS_MOUNT_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_nfs_remove(amni_nfs_ctx_t* ctx, const char* mount_point){
    amni_nfs_entry_t* e=amni_nfs_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
int amni_nfs_mount(amni_nfs_ctx_t* ctx, const char* mount_point){
    amni_nfs_entry_t* e=amni_nfs_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(e->mounted){ctx->rejected_already_mounted++;return 0;}
    e->mounted=1u;
    ctx->mounts++;
    return 1;
}
int amni_nfs_unmount(amni_nfs_ctx_t* ctx, const char* mount_point){
    amni_nfs_entry_t* e=amni_nfs_find(ctx,mount_point);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!e->mounted){ctx->rejected_not_mounted++;return 0;}
    e->mounted=0u;
    ctx->unmounts++;
    return 1;
}
uint32_t amni_nfs_count(const amni_nfs_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NFS_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
uint32_t amni_nfs_mounted_count(const amni_nfs_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NFS_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].mounted)n++;
    return n;
}
