#ifndef AMNI_CORE_SHADER_H
#define AMNI_CORE_SHADER_H
#include <stdint.h>
#define AMNI_SHADER_MAX 64u
#define AMNI_SHADER_KEY_BYTES 32u
#define AMNI_SHADER_MAX_BYTES (1024u*1024u)
#define AMNI_SHADER_STAGE_COMPUTE 1u
#define AMNI_SHADER_STAGE_VERTEX  2u
#define AMNI_SHADER_STAGE_PIXEL   3u
typedef struct{
    uint32_t id;
    uint32_t stage;
    uint32_t in_use;
    uint32_t size;
    uint8_t key[AMNI_SHADER_KEY_BYTES];
    const uint8_t* bytes;
    uint64_t dispatches;
    uint64_t last_gx;
    uint64_t last_gy;
    uint64_t last_gz;
}amni_shader_t;
typedef struct{
    amni_shader_t slots[AMNI_SHADER_MAX];
    uint32_t next_id;
    uint64_t loads;
    uint64_t hits;
    uint64_t misses;
    uint64_t dispatches;
    uint64_t rejects;
}amni_shader_cache_t;
void amni_shader_cache_init(amni_shader_cache_t* c);
uint32_t amni_shader_load(amni_shader_cache_t* c, uint32_t stage, const uint8_t* bytes, uint32_t size);
amni_shader_t* amni_shader_find(amni_shader_cache_t* c, uint32_t id);
amni_shader_t* amni_shader_find_by_key(amni_shader_cache_t* c, const uint8_t key[AMNI_SHADER_KEY_BYTES]);
int amni_shader_unload(amni_shader_cache_t* c, uint32_t id);
int amni_shader_dispatch(amni_shader_cache_t* c, uint32_t id, uint32_t gx, uint32_t gy, uint32_t gz);
#endif
