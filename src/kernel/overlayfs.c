#include <string.h>
#include "amni_core/overlayfs.h"
static int amni_ovl_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_ovl_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_ovl_init(amni_ovl_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_ovl_mount_t* amni_ovl_find(amni_ovl_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_OVL_MOUNTS_MAX;i++)if(ctx->mounts[i].in_use&&ctx->mounts[i].id==id)return &ctx->mounts[i];
    return 0;
}
uint32_t amni_ovl_mount(amni_ovl_ctx_t* ctx, const char* mountpoint, uint32_t lower_count){
    if(!ctx||!mountpoint||!mountpoint[0])return 0u;
    if(lower_count==0u||lower_count>AMNI_OVL_LAYERS_MAX-1u){ctx->rejected_no_layers++;return 0u;}
    for(uint32_t i=0;i<AMNI_OVL_MOUNTS_MAX;i++){
        if(!ctx->mounts[i].in_use){
            amni_ovl_mount_t* m=&ctx->mounts[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;
            m->id=ctx->next_id++;
            amni_ovl_strcpy(m->mountpoint,mountpoint,AMNI_OVL_PATH_MAX);
            m->lower_count=lower_count;
            m->upper_layer=lower_count;
            ctx->mounted++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_ovl_seed_lower(amni_ovl_ctx_t* ctx, uint32_t id, const char* path, uint32_t layer_idx, uint64_t size){
    amni_ovl_mount_t* m=amni_ovl_find(ctx,id);
    if(!m||!path)return 0;
    if(layer_idx>=m->lower_count)return 0;
    if(m->file_count>=AMNI_OVL_FILES_MAX){ctx->rejected_files_full++;return 0;}
    amni_ovl_file_t* f=&m->files[m->file_count++];
    f->in_use=1u;
    amni_ovl_strcpy(f->path,path,AMNI_OVL_PATH_MAX);
    f->layer_idx=layer_idx;
    f->whiteout=0u;
    f->size=size;
    return 1;
}
int amni_ovl_write(amni_ovl_ctx_t* ctx, uint32_t id, const char* path, uint64_t size){
    amni_ovl_mount_t* m=amni_ovl_find(ctx,id);
    if(!m||!path)return 0;
    for(uint32_t i=0;i<m->file_count;i++){
        if(m->files[i].in_use&&amni_ovl_streq(m->files[i].path,path)){
            if(m->files[i].layer_idx!=m->upper_layer){
                m->files[i].layer_idx=m->upper_layer;
                m->files[i].whiteout=0u;
            }
            m->files[i].size=size;
            ctx->writes++;
            return 1;
        }
    }
    if(m->file_count>=AMNI_OVL_FILES_MAX){ctx->rejected_files_full++;return 0;}
    amni_ovl_file_t* f=&m->files[m->file_count++];
    f->in_use=1u;
    amni_ovl_strcpy(f->path,path,AMNI_OVL_PATH_MAX);
    f->layer_idx=m->upper_layer;
    f->whiteout=0u;
    f->size=size;
    ctx->writes++;
    return 1;
}
int amni_ovl_whiteout(amni_ovl_ctx_t* ctx, uint32_t id, const char* path){
    amni_ovl_mount_t* m=amni_ovl_find(ctx,id);
    if(!m||!path)return 0;
    for(uint32_t i=0;i<m->file_count;i++){
        if(m->files[i].in_use&&amni_ovl_streq(m->files[i].path,path)){
            m->files[i].layer_idx=m->upper_layer;
            m->files[i].whiteout=1u;
            m->files[i].size=0ull;
            ctx->whiteouts++;
            return 1;
        }
    }
    if(m->file_count>=AMNI_OVL_FILES_MAX){ctx->rejected_files_full++;return 0;}
    amni_ovl_file_t* f=&m->files[m->file_count++];
    f->in_use=1u;
    amni_ovl_strcpy(f->path,path,AMNI_OVL_PATH_MAX);
    f->layer_idx=m->upper_layer;
    f->whiteout=1u;
    f->size=0ull;
    ctx->whiteouts++;
    return 1;
}
const amni_ovl_file_t* amni_ovl_lookup(const amni_ovl_ctx_t* ctx, uint32_t id, const char* path){
    if(!ctx||id==0u||!path)return 0;
    const amni_ovl_mount_t* m=0;
    for(uint32_t i=0;i<AMNI_OVL_MOUNTS_MAX;i++)if(ctx->mounts[i].in_use&&ctx->mounts[i].id==id){m=&ctx->mounts[i];break;}
    if(!m)return 0;
    const amni_ovl_file_t* best=0;
    uint32_t best_layer=0u;
    for(uint32_t i=0;i<m->file_count;i++){
        if(m->files[i].in_use&&amni_ovl_streq(m->files[i].path,path)){
            if(!best||m->files[i].layer_idx>=best_layer){best=&m->files[i];best_layer=m->files[i].layer_idx;}
        }
    }
    if(best&&best->whiteout)return 0;
    return best;
}
