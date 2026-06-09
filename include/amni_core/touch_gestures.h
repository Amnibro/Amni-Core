#ifndef AMNI_CORE_TOUCH_GESTURES_H
#define AMNI_CORE_TOUCH_GESTURES_H
#include <stdint.h>
#define AMNI_TG_CONTACT_MAX 10u
#define AMNI_TG_NONE        0u
#define AMNI_TG_TAP         1u
#define AMNI_TG_SWIPE_LEFT  2u
#define AMNI_TG_SWIPE_RIGHT 3u
#define AMNI_TG_SWIPE_UP    4u
#define AMNI_TG_SWIPE_DOWN  5u
#define AMNI_TG_PINCH_IN    6u
#define AMNI_TG_PINCH_OUT   7u
#define AMNI_TG_ROTATE_CW   8u
#define AMNI_TG_ROTATE_CCW  9u
typedef struct{
    int32_t x0, y0, x1, y1;
}amni_tg_contact_t;
typedef struct{
    uint64_t taps;
    uint64_t swipes;
    uint64_t pinches;
    uint64_t rotations;
    uint64_t nones;
    uint64_t rejected_bad_count;
}amni_tg_ctx_t;
void amni_tg_init(amni_tg_ctx_t* ctx);
uint32_t amni_tg_recognize(amni_tg_ctx_t* ctx, const amni_tg_contact_t* contacts, uint32_t count);
uint64_t amni_tg_total(const amni_tg_ctx_t* ctx);
#endif
