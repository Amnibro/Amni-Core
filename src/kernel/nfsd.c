#include <string.h>
#include "amni_core/nfsd.h"
static void amni_nfsd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_nfsd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_nfsd_init(amni_nfsd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_nfsd_export(amni_nfsd_ctx_t* ctx, const char* path, uint32_t read_only){
    if(!ctx||!path||!path[0])return 0;
    for(uint32_t i=0;i<AMNI_NFSD_EXPORT_MAX;i++)
        if(ctx->exports[i].in_use&&amni_nfsd_eq(ctx->exports[i].path,path)){ctx->rejected_dup_export++;return 0;}
    for(uint32_t i=0;i<AMNI_NFSD_EXPORT_MAX;i++){
        if(!ctx->exports[i].in_use){
            amni_nfsd_export_t* e=&ctx->exports[i];
            e->in_use=1u;e->read_only=read_only?1u:0u;
            amni_nfsd_cpy(e->path,path,AMNI_NFSD_PATH_MAX);
            ctx->export_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_nfsd_find_export(amni_nfsd_ctx_t* ctx, const char* path){
    for(uint32_t i=0;i<AMNI_NFSD_EXPORT_MAX;i++)if(ctx->exports[i].in_use&&amni_nfsd_eq(ctx->exports[i].path,path))return (int)i;
    return -1;
}
uint32_t amni_nfsd_mount(amni_nfsd_ctx_t* ctx, const char* path, const char* host){
    if(!ctx||!path||!host||!host[0])return 0u;
    int ei=amni_nfsd_find_export(ctx,path);
    if(ei<0){ctx->rejected_unknown_export++;return 0u;}
    for(uint32_t i=0;i<AMNI_NFSD_MOUNT_MAX;i++){
        if(!ctx->mounts[i].in_use){
            amni_nfsd_mount_t* m=&ctx->mounts[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->export_idx=(uint32_t)ei;
            amni_nfsd_cpy(m->host,host,AMNI_NFSD_HOST_MAX);
            ctx->mounts_total++;
            return i+1u;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_nfsd_read(amni_nfsd_ctx_t* ctx, uint32_t mount_id, uint64_t bytes){
    if(!ctx||mount_id==0u||mount_id>AMNI_NFSD_MOUNT_MAX)return 0;
    amni_nfsd_mount_t* m=&ctx->mounts[mount_id-1u];
    if(!m->in_use){ctx->rejected_unknown_mount++;return 0;}
    m->bytes_read+=bytes;ctx->reads++;return 1;
}
int amni_nfsd_write(amni_nfsd_ctx_t* ctx, uint32_t mount_id, uint64_t bytes){
    if(!ctx||mount_id==0u||mount_id>AMNI_NFSD_MOUNT_MAX)return 0;
    amni_nfsd_mount_t* m=&ctx->mounts[mount_id-1u];
    if(!m->in_use){ctx->rejected_unknown_mount++;return 0;}
    if(ctx->exports[m->export_idx].read_only){ctx->rejected_readonly_write++;return 0;}
    m->bytes_written+=bytes;ctx->writes++;return 1;
}
int amni_nfsd_unmount(amni_nfsd_ctx_t* ctx, uint32_t mount_id){
    if(!ctx||mount_id==0u||mount_id>AMNI_NFSD_MOUNT_MAX)return 0;
    amni_nfsd_mount_t* m=&ctx->mounts[mount_id-1u];
    if(!m->in_use){ctx->rejected_unknown_mount++;return 0;}
    m->in_use=0u;ctx->unmounts++;return 1;
}
