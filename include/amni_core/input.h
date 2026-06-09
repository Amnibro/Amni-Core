#ifndef AMNI_CORE_INPUT_H
#define AMNI_CORE_INPUT_H
#include <stdint.h>
#define AMNI_INPUT_QUEUE_SIZE 256u
typedef enum{
    AMNI_INPUT_KEY_DOWN=1,
    AMNI_INPUT_KEY_UP,
    AMNI_INPUT_MOUSE_MOVE,
    AMNI_INPUT_MOUSE_DOWN,
    AMNI_INPUT_MOUSE_UP,
    AMNI_INPUT_MOUSE_WHEEL,
    AMNI_INPUT_TEXT
}amni_input_kind_t;
#define AMNI_INPUT_BTN_LEFT   0x1u
#define AMNI_INPUT_BTN_RIGHT  0x2u
#define AMNI_INPUT_BTN_MIDDLE 0x4u
#define AMNI_INPUT_MOD_SHIFT  0x1u
#define AMNI_INPUT_MOD_CTRL   0x2u
#define AMNI_INPUT_MOD_ALT    0x4u
#define AMNI_INPUT_MOD_META   0x8u
typedef struct{
    uint64_t time_ms;
    amni_input_kind_t kind;
    uint32_t keycode;
    uint32_t codepoint;
    int32_t x;
    int32_t y;
    int32_t dx;
    int32_t dy;
    int32_t wheel;
    uint32_t buttons;
    uint32_t mods;
}amni_input_event_t;
typedef struct{
    amni_input_event_t ring[AMNI_INPUT_QUEUE_SIZE];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint64_t pushed;
    uint64_t popped;
    uint64_t drops;
}amni_input_ctx_t;
void amni_input_init(amni_input_ctx_t* ctx);
int amni_input_push(amni_input_ctx_t* ctx, const amni_input_event_t* ev);
int amni_input_pop(amni_input_ctx_t* ctx, amni_input_event_t* out);
int amni_input_peek(const amni_input_ctx_t* ctx, amni_input_event_t* out);
uint32_t amni_input_pending(const amni_input_ctx_t* ctx);
#endif
