#include <string.h>
#include "amni_core/raid.h"
static void cp_str(char* d, const char* s, uint32_t cap){
    if(!s){d[0]='\0';return;}
    uint32_t i=0u;
    for(;i<cap-1u&&s[i];i++)d[i]=s[i];
    d[i]='\0';
}
amni_raid_array_t* amni_raid_find(amni_raid_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_RAID_ARRAYS_MAX;i++)if(ctx->arrays[i].in_use&&ctx->arrays[i].id==id)return &ctx->arrays[i];
    return 0;
}
void amni_raid_init(amni_raid_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_raid_create(amni_raid_ctx_t* ctx, const char* name, uint32_t level, uint32_t chunk_kb){
    if(!ctx||!name)return 0u;
    if(level!=AMNI_RAID_LEVEL_0&&level!=AMNI_RAID_LEVEL_1&&level!=AMNI_RAID_LEVEL_5){ctx->rejected_bad_level++;return 0u;}
    for(uint32_t i=0;i<AMNI_RAID_ARRAYS_MAX;i++){
        if(!ctx->arrays[i].in_use){
            amni_raid_array_t* a=&ctx->arrays[i];
            memset(a,0,sizeof(*a));
            a->in_use=1u;
            a->id=ctx->next_id++;
            cp_str(a->name,name,AMNI_RAID_NAME_MAX);
            a->level=level;
            a->chunk_size_kb=chunk_kb?chunk_kb:64u;
            a->state=AMNI_RAID_STATE_HEALTHY;
            return a->id;
        }
    }
    return 0u;
}
int amni_raid_add_device(amni_raid_ctx_t* ctx, uint32_t id, uint32_t device_id, uint64_t size_bytes){
    amni_raid_array_t* a=amni_raid_find(ctx,id);
    if(!a||device_id==0u||size_bytes==0u)return 0;
    if(a->device_count>=AMNI_RAID_DEVICES_MAX)return 0;
    if(a->device_count>0u){
        uint64_t first=a->devices[0].size_bytes;
        uint64_t hi=first+(first/20ull);
        uint64_t lo=first-(first/20ull);
        if(size_bytes<lo||size_bytes>hi){ctx->rejected_size_mismatch++;return 0;}
    }
    amni_raid_device_t* d=&a->devices[a->device_count++];
    memset(d,0,sizeof(*d));
    d->in_use=1u;
    d->device_id=device_id;
    d->size_bytes=size_bytes;
    return 1;
}
int amni_raid_assemble(amni_raid_ctx_t* ctx, uint32_t id){
    amni_raid_array_t* a=amni_raid_find(ctx,id);
    if(!a)return 0;
    uint32_t min_devs=a->level==AMNI_RAID_LEVEL_0?2u:(a->level==AMNI_RAID_LEVEL_1?2u:3u);
    if(a->device_count<min_devs){ctx->rejected_too_few++;return 0;}
    uint64_t d_size=a->devices[0].size_bytes;
    if(a->level==AMNI_RAID_LEVEL_0)a->total_bytes=d_size*a->device_count;
    else if(a->level==AMNI_RAID_LEVEL_1)a->total_bytes=d_size;
    else a->total_bytes=d_size*(a->device_count-1u);
    a->state=AMNI_RAID_STATE_HEALTHY;
    return 1;
}
int amni_raid_fail_device(amni_raid_ctx_t* ctx, uint32_t id, uint32_t device_id){
    amni_raid_array_t* a=amni_raid_find(ctx,id);
    if(!a)return 0;
    uint32_t fail_count=0u;
    for(uint32_t i=0;i<a->device_count;i++){
        if(a->devices[i].failed)fail_count++;
        if(a->devices[i].device_id==device_id&&!a->devices[i].failed){a->devices[i].failed=1u;fail_count++;}
    }
    if(a->level==AMNI_RAID_LEVEL_0){a->state=AMNI_RAID_STATE_FAILED;return 1;}
    if(fail_count==0u)return 0;
    if(a->level==AMNI_RAID_LEVEL_1){
        uint32_t alive=a->device_count-fail_count;
        if(alive==0u)a->state=AMNI_RAID_STATE_FAILED;
        else a->state=AMNI_RAID_STATE_DEGRADED;
    }else{
        if(fail_count>=2u){a->state=AMNI_RAID_STATE_FAILED;ctx->rejected_double_failure++;}
        else a->state=AMNI_RAID_STATE_DEGRADED;
    }
    return 1;
}
int amni_raid_rebuild(amni_raid_ctx_t* ctx, uint32_t id, uint32_t replacement_device_id, uint64_t size_bytes){
    amni_raid_array_t* a=amni_raid_find(ctx,id);
    if(!a||a->state!=AMNI_RAID_STATE_DEGRADED)return 0;
    for(uint32_t i=0;i<a->device_count;i++){
        if(a->devices[i].failed){
            a->devices[i].device_id=replacement_device_id;
            a->devices[i].size_bytes=size_bytes;
            a->devices[i].failed=0u;
            a->state=AMNI_RAID_STATE_HEALTHY;
            ctx->total_rebuilds++;
            return 1;
        }
    }
    return 0;
}
