#ifndef AMNI_CORE_ATOMICS_H
#define AMNI_CORE_ATOMICS_H
#include <stdint.h>
#if defined(__GNUC__)||defined(__clang__)
#define AMNI_ATOMIC_HAS_BUILTINS 1
static inline uint32_t amni_atomic_load_u32(const volatile uint32_t* p){return __atomic_load_n(p,__ATOMIC_SEQ_CST);}
static inline void amni_atomic_store_u32(volatile uint32_t* p, uint32_t v){__atomic_store_n(p,v,__ATOMIC_SEQ_CST);}
static inline uint32_t amni_atomic_fetch_add_u32(volatile uint32_t* p, uint32_t v){return __atomic_fetch_add(p,v,__ATOMIC_SEQ_CST);}
static inline uint32_t amni_atomic_fetch_sub_u32(volatile uint32_t* p, uint32_t v){return __atomic_fetch_sub(p,v,__ATOMIC_SEQ_CST);}
static inline uint32_t amni_atomic_fetch_or_u32(volatile uint32_t* p, uint32_t v){return __atomic_fetch_or(p,v,__ATOMIC_SEQ_CST);}
static inline uint32_t amni_atomic_fetch_and_u32(volatile uint32_t* p, uint32_t v){return __atomic_fetch_and(p,v,__ATOMIC_SEQ_CST);}
static inline int amni_atomic_cas_u32(volatile uint32_t* p, uint32_t* expected, uint32_t desired){return __atomic_compare_exchange_n(p,expected,desired,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);}
static inline uint64_t amni_atomic_load_u64(const volatile uint64_t* p){return __atomic_load_n(p,__ATOMIC_SEQ_CST);}
static inline void amni_atomic_store_u64(volatile uint64_t* p, uint64_t v){__atomic_store_n(p,v,__ATOMIC_SEQ_CST);}
static inline uint64_t amni_atomic_fetch_add_u64(volatile uint64_t* p, uint64_t v){return __atomic_fetch_add(p,v,__ATOMIC_SEQ_CST);}
static inline void amni_atomic_fence(void){__atomic_thread_fence(__ATOMIC_SEQ_CST);}
#else
#define AMNI_ATOMIC_HAS_BUILTINS 0
static inline uint32_t amni_atomic_load_u32(const volatile uint32_t* p){return *p;}
static inline void amni_atomic_store_u32(volatile uint32_t* p, uint32_t v){*p=v;}
static inline uint32_t amni_atomic_fetch_add_u32(volatile uint32_t* p, uint32_t v){uint32_t o=*p;*p=o+v;return o;}
static inline uint32_t amni_atomic_fetch_sub_u32(volatile uint32_t* p, uint32_t v){uint32_t o=*p;*p=o-v;return o;}
static inline uint32_t amni_atomic_fetch_or_u32(volatile uint32_t* p, uint32_t v){uint32_t o=*p;*p=o|v;return o;}
static inline uint32_t amni_atomic_fetch_and_u32(volatile uint32_t* p, uint32_t v){uint32_t o=*p;*p=o&v;return o;}
static inline int amni_atomic_cas_u32(volatile uint32_t* p, uint32_t* expected, uint32_t desired){if(*p==*expected){*p=desired;return 1;}*expected=*p;return 0;}
static inline uint64_t amni_atomic_load_u64(const volatile uint64_t* p){return *p;}
static inline void amni_atomic_store_u64(volatile uint64_t* p, uint64_t v){*p=v;}
static inline uint64_t amni_atomic_fetch_add_u64(volatile uint64_t* p, uint64_t v){uint64_t o=*p;*p=o+v;return o;}
static inline void amni_atomic_fence(void){}
#endif
#endif
