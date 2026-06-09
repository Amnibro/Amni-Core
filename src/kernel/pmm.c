#include <string.h>
#include "amni_core/pmm.h"
static int bit_get(const uint8_t* bm, uint64_t i){return (bm[i>>3]>>(i&7u))&1u;}
static void bit_set(uint8_t* bm, uint64_t i){bm[i>>3]|=(uint8_t)(1u<<(i&7u));}
static void bit_clr(uint8_t* bm, uint64_t i){bm[i>>3]&=(uint8_t)~(1u<<(i&7u));}
static uint64_t phys_to_idx(const amni_pmm_t* p, uint64_t phys){return (phys-p->base)/AMNI_PMM_PAGE_SIZE;}
static uint64_t idx_to_phys(const amni_pmm_t* p, uint64_t idx){return p->base+idx*AMNI_PMM_PAGE_SIZE;}
int amni_pmm_init(amni_pmm_t* p, uint64_t base, uint64_t total_pages, uint8_t* bitmap, uint64_t bitmap_bytes){
    if(!p||!bitmap||total_pages==0u)return 0;
    uint64_t need=(total_pages+7u)/8u;
    if(bitmap_bytes<need)return 0;
    memset(p,0,sizeof(*p));
    p->base=base;
    p->total_pages=total_pages;
    p->bitmap=bitmap;
    p->bitmap_bytes=bitmap_bytes;
    memset(bitmap,0,bitmap_bytes);
    return 1;
}
int amni_pmm_mark_region(amni_pmm_t* p, uint64_t base, uint64_t length, uint32_t type){
    if(!p||length==0u)return 0;
    if(base<p->base)return 0;
    uint64_t start=(base-p->base)/AMNI_PMM_PAGE_SIZE;
    uint64_t end=(base+length-p->base+AMNI_PMM_PAGE_SIZE-1u)/AMNI_PMM_PAGE_SIZE;
    if(end>p->total_pages)end=p->total_pages;
    if(start>=end)return 0;
    if(type==AMNI_PMM_REGION_USABLE){
        for(uint64_t i=start;i<end;i++)if(bit_get(p->bitmap,i)){bit_clr(p->bitmap,i);if(p->used_pages>0u)p->used_pages--;}
    }else{
        for(uint64_t i=start;i<end;i++)if(!bit_get(p->bitmap,i)){bit_set(p->bitmap,i);p->used_pages++;}
    }
    return 1;
}
uint64_t amni_pmm_alloc(amni_pmm_t* p){
    if(!p||p->total_pages==0u)return 0ull;
    uint64_t start=p->last_hint;
    for(uint64_t k=0;k<p->total_pages;k++){
        uint64_t i=(start+k)%p->total_pages;
        if(!bit_get(p->bitmap,i)){
            bit_set(p->bitmap,i);
            p->used_pages++;
            p->allocs++;
            p->last_hint=i+1u;
            return idx_to_phys(p,i);
        }
    }
    p->alloc_fails++;
    return 0ull;
}
int amni_pmm_alloc_at(amni_pmm_t* p, uint64_t phys){
    if(!p||phys<p->base)return 0;
    uint64_t i=phys_to_idx(p,phys);
    if(i>=p->total_pages)return 0;
    if(bit_get(p->bitmap,i))return 0;
    bit_set(p->bitmap,i);
    p->used_pages++;
    p->allocs++;
    return 1;
}
uint64_t amni_pmm_alloc_contig(amni_pmm_t* p, uint64_t pages){
    if(!p||pages==0u||pages>p->total_pages)return 0ull;
    uint64_t run=0u;
    uint64_t first=0u;
    for(uint64_t i=0;i<p->total_pages;i++){
        if(bit_get(p->bitmap,i)){run=0u;continue;}
        if(run==0u)first=i;
        run++;
        if(run==pages){
            for(uint64_t j=0;j<pages;j++){bit_set(p->bitmap,first+j);p->used_pages++;}
            p->allocs++;
            return idx_to_phys(p,first);
        }
    }
    p->alloc_fails++;
    return 0ull;
}
void amni_pmm_free(amni_pmm_t* p, uint64_t phys){
    if(!p||phys<p->base)return;
    uint64_t i=phys_to_idx(p,phys);
    if(i>=p->total_pages)return;
    if(!bit_get(p->bitmap,i))return;
    bit_clr(p->bitmap,i);
    if(p->used_pages>0u)p->used_pages--;
    p->frees++;
    if(i<p->last_hint)p->last_hint=i;
}
void amni_pmm_free_contig(amni_pmm_t* p, uint64_t phys, uint64_t pages){
    if(!p||pages==0u)return;
    for(uint64_t k=0;k<pages;k++)amni_pmm_free(p,phys+k*AMNI_PMM_PAGE_SIZE);
}
uint64_t amni_pmm_free_pages(const amni_pmm_t* p){return p?(p->total_pages-p->used_pages):0ull;}
uint64_t amni_pmm_largest_free_run(const amni_pmm_t* p){
    if(!p)return 0ull;
    uint64_t best=0u;
    uint64_t run=0u;
    for(uint64_t i=0;i<p->total_pages;i++){
        if(bit_get(p->bitmap,i)){if(run>best)best=run;run=0u;}else run++;
    }
    if(run>best)best=run;
    return best;
}
int amni_pmm_is_allocated(const amni_pmm_t* p, uint64_t phys){
    if(!p||phys<p->base)return 0;
    uint64_t i=phys_to_idx(p,phys);
    if(i>=p->total_pages)return 0;
    return bit_get(p->bitmap,i);
}
