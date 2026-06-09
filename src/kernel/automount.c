#include <string.h>
#include "amni_core/automount.h"
static int str_eq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;
    return a[i]==b[i];
}
static int fstype_ok(const char* t){
    return str_eq(t,"ext4")||str_eq(t,"vfat")||str_eq(t,"exfat")||str_eq(t,"ntfs")||str_eq(t,"iso9660");
}
static void cp_str(char* d, const char* s, uint32_t cap){
    if(!s){d[0]='\0';return;}
    uint32_t i=0u;
    for(;i<cap-1u&&s[i];i++)d[i]=s[i];
    d[i]='\0';
}
amni_automount_entry_t* amni_automount_find(amni_automount_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_AUTOMOUNT_ENTRIES_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].id==id)return &ctx->entries[i];
    return 0;
}
void amni_automount_init(amni_automount_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_automount_add(amni_automount_ctx_t* ctx, const char* device, const char* mountpoint, const char* fstype, uint32_t options){
    if(!ctx||!device||!mountpoint||!fstype)return 0u;
    if(!fstype_ok(fstype)){ctx->rejected_bad_fstype++;return 0u;}
    for(uint32_t i=0;i<AMNI_AUTOMOUNT_ENTRIES_MAX;i++){
        if(ctx->entries[i].in_use&&str_eq(ctx->entries[i].mountpoint,mountpoint)){ctx->rejected_already_mounted++;return 0u;}
    }
    for(uint32_t i=0;i<AMNI_AUTOMOUNT_ENTRIES_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_automount_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            cp_str(e->device,device,AMNI_AUTOMOUNT_PATH_MAX);
            cp_str(e->mountpoint,mountpoint,AMNI_AUTOMOUNT_PATH_MAX);
            cp_str(e->fstype,fstype,AMNI_AUTOMOUNT_FSTYPE_MAX);
            e->options=options;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_automount_mount(amni_automount_ctx_t* ctx, uint32_t id){
    amni_automount_entry_t* e=amni_automount_find(ctx,id);
    if(!e)return 0;
    if(e->mounted){ctx->rejected_already_mounted++;return 0;}
    e->mounted=1u;
    e->mounted_at_ms=ctx->now_ms;
    ctx->mounts_ok++;
    return 1;
}
int amni_automount_unmount(amni_automount_ctx_t* ctx, uint32_t id){
    amni_automount_entry_t* e=amni_automount_find(ctx,id);
    if(!e||!e->mounted)return 0;
    e->mounted=0u;
    ctx->unmounts_ok++;
    return 1;
}
int amni_automount_remove(amni_automount_ctx_t* ctx, uint32_t id){
    amni_automount_entry_t* e=amni_automount_find(ctx,id);
    if(!e)return 0;
    if(e->mounted)return 0;
    memset(e,0,sizeof(*e));
    return 1;
}
