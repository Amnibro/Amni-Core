#ifndef AMNI_CORE_CHROMA_H
#define AMNI_CORE_CHROMA_H
#include <stdint.h>
#define AMNI_CHR_MAX_COLLS 8u
#define AMNI_CHR_MAX_IDS 32u
typedef struct { char name[32]; uint32_t ids[AMNI_CHR_MAX_IDS]; uint32_t n_ids; } amni_chr_coll_t;
typedef struct { amni_chr_coll_t colls[AMNI_CHR_MAX_COLLS]; uint32_t n_colls; uint32_t adds; uint32_t rejected_dup_id; } amni_chr_t;
void amni_chr_init(amni_chr_t*);
uint32_t amni_chr_create(amni_chr_t*, const char*);
uint32_t amni_chr_add(amni_chr_t*, uint32_t, uint32_t);
#endif
