#ifndef AMNI_CORE_TANTIVY_H
#define AMNI_CORE_TANTIVY_H
#include <stdint.h>
#define AMNI_TV_MAX_SEGMENTS 16u
typedef struct { uint32_t segment_id; } amni_tv_seg_t;
typedef struct { amni_tv_seg_t segs[AMNI_TV_MAX_SEGMENTS]; uint32_t n_segs; uint32_t last_seg_id; uint32_t merged; uint32_t rejected_segment_out_of_order; } amni_tv_t;
void amni_tv_init(amni_tv_t*);
uint32_t amni_tv_commit_segment(amni_tv_t*, uint32_t);
#endif
