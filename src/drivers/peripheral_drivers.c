#include <string.h>
#include "amni_core/peripheral_drivers.h"
void amni_periph_init(amni_periph_ctx_t* ctx) {
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
}
int amni_usb_hid_register(amni_periph_ctx_t* ctx, uint32_t device_id, amni_hid_type_t type, uint32_t poll_hz) {
    amni_hid_device_t* dev;
    if (!ctx || ctx->hid_count >= AMNI_PERIPH_MAX_HID || type == AMNI_HID_UNKNOWN || poll_hz == 0u) return 0;
    dev = &ctx->hid[ctx->hid_count++];
    dev->device_id = device_id;
    dev->type = type;
    dev->poll_hz = poll_hz;
    dev->active = 1u;
    return 1;
}
int amni_display_setup(amni_periph_ctx_t* ctx, uint32_t width, uint32_t height, uint32_t bpp) {
    if (!ctx || width == 0u || height == 0u || bpp == 0u) return 0;
    ctx->display.width = width;
    ctx->display.height = height;
    ctx->display.bpp = bpp;
    ctx->display.enabled = 1u;
    return 1;
}
int amni_periph_push_event(amni_periph_ctx_t* ctx, amni_periph_event_t event) {
    if (!ctx || ctx->event_count >= AMNI_PERIPH_EVENT_CAPACITY) return 0;
    ctx->events[ctx->event_tail] = event;
    ctx->event_tail = (ctx->event_tail + 1u) % AMNI_PERIPH_EVENT_CAPACITY;
    ctx->event_count++;
    return 1;
}
int amni_periph_pop_event(amni_periph_ctx_t* ctx, amni_periph_event_t* out_event) {
    if (!ctx || !out_event || ctx->event_count == 0u) return 0;
    *out_event = ctx->events[ctx->event_head];
    ctx->event_head = (ctx->event_head + 1u) % AMNI_PERIPH_EVENT_CAPACITY;
    ctx->event_count--;
    return 1;
}
int amni_hotplug_set(amni_periph_ctx_t* ctx, uint32_t slot, uint32_t device_id, amni_hid_type_t type, uint8_t connected) {
    if (!ctx || slot >= AMNI_PERIPH_MAX_HOTPLUG) return 0;
    ctx->hotplug[slot].slot = slot;
    ctx->hotplug[slot].device_id = device_id;
    ctx->hotplug[slot].type = type;
    ctx->hotplug[slot].connected = connected ? 1u : 0u;
    return 1;
}