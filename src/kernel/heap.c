#include <string.h>
#include "amni_core/heap.h"
static uint32_t align_up(uint32_t v, uint32_t a){return (v+a-1u)&~(a-1u);}
int amni_heap_init(amni_heap_t* h, void* arena, uint32_t arena_size){
    if(!h||!arena||arena_size<sizeof(amni_heap_block_t)+AMNI_HEAP_ALIGN)return 0;
    memset(h,0,sizeof(*h));
    h->arena=(uint8_t*)arena;
    h->arena_size=arena_size;
    amni_heap_block_t* blk=(amni_heap_block_t*)arena;
    blk->magic=AMNI_HEAP_MAGIC_FREE;
    blk->size=arena_size-(uint32_t)sizeof(amni_heap_block_t);
    blk->next=0;
    blk->prev=0;
    blk->free=1u;
    h->head=blk;
    return 1;
}
static void split(amni_heap_block_t* b, uint32_t want){
    uint32_t remainder=b->size-want;
    if(remainder<=sizeof(amni_heap_block_t)+AMNI_HEAP_ALIGN)return;
    amni_heap_block_t* nb=(amni_heap_block_t*)((uint8_t*)(b+1)+want);
    nb->magic=AMNI_HEAP_MAGIC_FREE;
    nb->size=remainder-(uint32_t)sizeof(amni_heap_block_t);
    nb->free=1u;
    nb->next=b->next;
    nb->prev=b;
    if(b->next)b->next->prev=nb;
    b->next=nb;
    b->size=want;
}
void* amni_kmalloc(amni_heap_t* h, uint32_t size){
    if(!h||size==0u)return 0;
    uint32_t want=align_up(size,AMNI_HEAP_ALIGN);
    for(amni_heap_block_t* b=h->head;b;b=b->next){
        if(b->magic!=AMNI_HEAP_MAGIC_FREE&&b->magic!=AMNI_HEAP_MAGIC_ALLOC){h->corruption_detected++;return 0;}
        if(b->free&&b->size>=want){
            split(b,want);
            b->free=0u;
            b->magic=AMNI_HEAP_MAGIC_ALLOC;
            h->allocs++;
            h->bytes_in_use+=b->size;
            return (void*)(b+1);
        }
    }
    return 0;
}
static void coalesce(amni_heap_t* h, amni_heap_block_t* b){
    if(b->next&&b->next->free){
        amni_heap_block_t* n=b->next;
        b->size+=(uint32_t)sizeof(amni_heap_block_t)+n->size;
        b->next=n->next;
        if(n->next)n->next->prev=b;
        (void)h;
    }
    if(b->prev&&b->prev->free){
        amni_heap_block_t* p=b->prev;
        p->size+=(uint32_t)sizeof(amni_heap_block_t)+b->size;
        p->next=b->next;
        if(b->next)b->next->prev=p;
    }
}
void amni_kfree(amni_heap_t* h, void* ptr){
    if(!h||!ptr)return;
    amni_heap_block_t* b=((amni_heap_block_t*)ptr)-1;
    if(b->magic==AMNI_HEAP_MAGIC_FREE){h->double_free_detected++;return;}
    if(b->magic!=AMNI_HEAP_MAGIC_ALLOC){h->corruption_detected++;return;}
    b->free=1u;
    b->magic=AMNI_HEAP_MAGIC_FREE;
    h->frees++;
    h->bytes_in_use-=b->size;
    coalesce(h,b);
}
void* amni_krealloc(amni_heap_t* h, void* ptr, uint32_t new_size){
    if(!h)return 0;
    if(!ptr)return amni_kmalloc(h,new_size);
    if(new_size==0u){amni_kfree(h,ptr);return 0;}
    amni_heap_block_t* b=((amni_heap_block_t*)ptr)-1;
    if(b->magic!=AMNI_HEAP_MAGIC_ALLOC){h->corruption_detected++;return 0;}
    if(b->size>=new_size)return ptr;
    void* np=amni_kmalloc(h,new_size);
    if(!np)return 0;
    memcpy(np,ptr,b->size);
    amni_kfree(h,ptr);
    return np;
}
uint32_t amni_heap_bytes_used(const amni_heap_t* h){return h?(uint32_t)h->bytes_in_use:0u;}
int amni_heap_integrity(const amni_heap_t* h){
    if(!h)return 0;
    for(const amni_heap_block_t* b=h->head;b;b=b->next){
        if(b->magic!=AMNI_HEAP_MAGIC_FREE&&b->magic!=AMNI_HEAP_MAGIC_ALLOC)return 0;
    }
    return 1;
}
