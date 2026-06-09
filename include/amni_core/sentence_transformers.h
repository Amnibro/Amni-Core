#ifndef AMNI_CORE_SENTENCE_TRANSFORMERS_H
#define AMNI_CORE_SENTENCE_TRANSFORMERS_H
#include <stdint.h>
#define AMNI_ST_MAX_MODELS 8u
#define AMNI_ST_MAX_CACHE 32u
typedef struct { char name[32]; uint32_t dim; } amni_st_model_t;
typedef struct { uint32_t hash; uint32_t mix; } amni_st_cache_t;
typedef struct { amni_st_model_t models[AMNI_ST_MAX_MODELS]; uint32_t n_models; amni_st_cache_t cache[AMNI_ST_MAX_CACHE]; uint32_t n_cache; uint32_t encodes; uint32_t rejected_model_unknown; } amni_st_t;
void amni_st_init(amni_st_t*);
uint32_t amni_st_register(amni_st_t*, const char*, uint32_t);
uint32_t amni_st_encode(amni_st_t*, uint32_t, uint32_t);
#endif
