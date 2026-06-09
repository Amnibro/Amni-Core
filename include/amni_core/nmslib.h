#ifndef AMNI_CORE_NMSLIB_H
#define AMNI_CORE_NMSLIB_H
#include <stdint.h>
#define AMNI_NMS_MAX 16u
typedef struct { uint32_t index_id; uint32_t max_depth; } amni_nms_idx_t;
typedef struct { amni_nms_idx_t x[AMNI_NMS_MAX]; uint32_t n; uint32_t searched; uint32_t rejected_depth_exceeded; } amni_nms_t;
void amni_nms_init(amni_nms_t* n);
uint32_t amni_nms_build(amni_nms_t* n, uint32_t index_id, uint32_t max_depth);
uint32_t amni_nms_search(amni_nms_t* n, uint32_t index_id, uint32_t walk_depth);
#endif
