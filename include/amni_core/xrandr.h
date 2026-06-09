#ifndef AMNI_CORE_XRANDR_H
#define AMNI_CORE_XRANDR_H
#include <stdint.h>
#define AMNI_XRANDR_OUTPUT_MAX 4u
#define AMNI_XRANDR_MODE_MAX 8u
#define AMNI_XRANDR_NAME_MAX 24u
#define AMNI_XRANDR_ROT_NORMAL   0u
#define AMNI_XRANDR_ROT_LEFT     1u
#define AMNI_XRANDR_ROT_INVERTED 2u
#define AMNI_XRANDR_ROT_RIGHT    3u
typedef struct{
    uint32_t in_use;
    uint32_t width;
    uint32_t height;
    uint32_t refresh_hz;
}amni_xrandr_mode_t;
typedef struct{
    uint32_t in_use;
    uint32_t connected;
    uint32_t active_mode;
    uint32_t has_active;
    uint32_t rotation;
    int32_t x;
    int32_t y;
    char name[AMNI_XRANDR_NAME_MAX];
    amni_xrandr_mode_t modes[AMNI_XRANDR_MODE_MAX];
}amni_xrandr_output_t;
typedef struct{
    amni_xrandr_output_t outputs[AMNI_XRANDR_OUTPUT_MAX];
    uint64_t registers;
    uint64_t mode_adds;
    uint64_t mode_sets;
    uint64_t rotations;
    uint64_t positions;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_rotation;
    uint64_t rejected_bad_mode;
}amni_xrandr_ctx_t;
void amni_xrandr_init(amni_xrandr_ctx_t* ctx);
int amni_xrandr_register(amni_xrandr_ctx_t* ctx, const char* name, uint32_t connected);
int amni_xrandr_add_mode(amni_xrandr_ctx_t* ctx, const char* name, uint32_t width, uint32_t height, uint32_t refresh_hz);
int amni_xrandr_set_mode(amni_xrandr_ctx_t* ctx, const char* name, uint32_t width, uint32_t height, uint32_t refresh_hz);
int amni_xrandr_set_rotation(amni_xrandr_ctx_t* ctx, const char* name, uint32_t rotation);
int amni_xrandr_set_position(amni_xrandr_ctx_t* ctx, const char* name, int32_t x, int32_t y);
uint32_t amni_xrandr_output_count(const amni_xrandr_ctx_t* ctx);
#endif
