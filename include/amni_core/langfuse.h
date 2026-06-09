#ifndef AMNI_CORE_LANGFUSE_H
#define AMNI_CORE_LANGFUSE_H
#include <stdint.h>
#define AMNI_LFS_MAX 32u
typedef struct { uint32_t span_id; uint32_t parent_id; } amni_lfs_span_t;
typedef struct { amni_lfs_span_t s[AMNI_LFS_MAX]; uint32_t n; uint32_t recorded; uint32_t rejected_parent_unknown; } amni_lfs_t;
void amni_lfs_init(amni_lfs_t* l);
uint32_t amni_lfs_record(amni_lfs_t* l, uint32_t span_id, uint32_t parent_id);
#endif
