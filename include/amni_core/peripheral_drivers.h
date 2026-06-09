#ifndef AMNI_CORE_PERIPHERAL_DRIVERS_H
#define AMNI_CORE_PERIPHERAL_DRIVERS_H
#include <stdint.h>
#define AMNI_PERIPH_MAX_HID 16u
#define AMNI_PERIPH_MAX_HOTPLUG 32u
#define AMNI_PERIPH_EVENT_CAPACITY 128u
typedef enum {
    AMNI_HID_UNKNOWN = 0,
    AMNI_HID_KEYBOARD,
    AMNI_HID_MOUSE
} amni_hid_type_t;
typedef struct {
    uint32_t device_id;
    amni_hid_type_t type;
    uint32_t poll_hz;
    uint8_t active;
} amni_hid_device_t;
typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t bpp;
    uint8_t enabled;
} amni_display_device_t;
typedef struct {
    uint64_t tick;
    uint32_t device_id;
    uint32_t code;
    int32_t value;
} amni_periph_event_t;
typedef struct {
    uint32_t slot;
    uint32_t device_id;
    amni_hid_type_t type;
    uint8_t connected;
} amni_hotplug_state_t;
typedef struct {
    amni_hid_device_t hid[AMNI_PERIPH_MAX_HID];
    amni_display_device_t display;
    amni_periph_event_t events[AMNI_PERIPH_EVENT_CAPACITY];
    amni_hotplug_state_t hotplug[AMNI_PERIPH_MAX_HOTPLUG];
    uint32_t hid_count;
    uint32_t event_head;
    uint32_t event_tail;
    uint32_t event_count;
} amni_periph_ctx_t;
void amni_periph_init(amni_periph_ctx_t* ctx);
int amni_usb_hid_register(amni_periph_ctx_t* ctx, uint32_t device_id, amni_hid_type_t type, uint32_t poll_hz);
int amni_display_setup(amni_periph_ctx_t* ctx, uint32_t width, uint32_t height, uint32_t bpp);
int amni_periph_push_event(amni_periph_ctx_t* ctx, amni_periph_event_t event);
int amni_periph_pop_event(amni_periph_ctx_t* ctx, amni_periph_event_t* out_event);
int amni_hotplug_set(amni_periph_ctx_t* ctx, uint32_t slot, uint32_t device_id, amni_hid_type_t type, uint8_t connected);
#endif