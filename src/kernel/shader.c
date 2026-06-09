#include <string.h>
#include "amni_core/shader.h"
#include "amni_core/keccak.h"
static void key_of(const uint8_t* bytes, uint32_t size, uint8_t out[AMNI_SHADER_KEY_BYTES]){
    amni_shake256(bytes,size,out,AMNI_SHADER_KEY_BYTES);
}
static int key_eq(const uint8_t* a, const uint8_t* b){
    for(uint32_t i=0;i<AMNI_SHADER_KEY_BYTES;i++)if(a[i]!=b[i])return 0;
    return 1;
}
void amni_shader_cache_init(amni_shader_cache_t* c){
    if(!c)return;
    memset(c,0,sizeof(*c));
    c->next_id=1u;
}
amni_shader_t* amni_shader_find_by_key(amni_shader_cache_t* c, const uint8_t key[AMNI_SHADER_KEY_BYTES]){
    if(!c||!key)return 0;
    for(uint32_t i=0;i<AMNI_SHADER_MAX;i++)if(c->slots[i].in_use&&key_eq(c->slots[i].key,key))return &c->slots[i];
    return 0;
}
amni_shader_t* amni_shader_find(amni_shader_cache_t* c, uint32_t id){
    if(!c||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SHADER_MAX;i++)if(c->slots[i].in_use&&c->slots[i].id==id)return &c->slots[i];
    return 0;
}
uint32_t amni_shader_load(amni_shader_cache_t* c, uint32_t stage, const uint8_t* bytes, uint32_t size){
    if(!c||!bytes||size==0u||size>AMNI_SHADER_MAX_BYTES){if(c)c->rejects++;return 0u;}
    if(stage!=AMNI_SHADER_STAGE_COMPUTE&&stage!=AMNI_SHADER_STAGE_VERTEX&&stage!=AMNI_SHADER_STAGE_PIXEL){c->rejects++;return 0u;}
    uint8_t key[AMNI_SHADER_KEY_BYTES];
    key_of(bytes,size,key);
    amni_shader_t* hit=amni_shader_find_by_key(c,key);
    if(hit&&hit->stage==stage){c->hits++;c->loads++;return hit->id;}
    for(uint32_t i=0;i<AMNI_SHADER_MAX;i++){
        if(c->slots[i].in_use)continue;
        amni_shader_t* s=&c->slots[i];
        memset(s,0,sizeof(*s));
        s->id=c->next_id++;
        s->stage=stage;
        s->in_use=1u;
        s->size=size;
        s->bytes=bytes;
        memcpy(s->key,key,AMNI_SHADER_KEY_BYTES);
        c->misses++;
        c->loads++;
        return s->id;
    }
    c->rejects++;
    return 0u;
}
int amni_shader_unload(amni_shader_cache_t* c, uint32_t id){
    amni_shader_t* s=amni_shader_find(c,id);
    if(!s)return 0;
    s->in_use=0u;
    return 1;
}
int amni_shader_dispatch(amni_shader_cache_t* c, uint32_t id, uint32_t gx, uint32_t gy, uint32_t gz){
    amni_shader_t* s=amni_shader_find(c,id);
    if(!s||gx==0u||gy==0u||gz==0u){if(c)c->rejects++;return 0;}
    s->last_gx=gx;
    s->last_gy=gy;
    s->last_gz=gz;
    s->dispatches++;
    c->dispatches++;
    return 1;
}
