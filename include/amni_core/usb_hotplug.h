#ifndef AMNI_CORE_USB_HOTPLUG_H
#define AMNI_CORE_USB_HOTPLUG_H
#include <stdint.h>
#define AMNI_USB_HOTPLUG_EVENTS_MAX 64u
#define AMNI_USB_HOTPLUG_HANDLERS_MAX 16u
#define AMNI_USB_HOTPLUG_WHITELIST_MAX 8u
#define AMNI_USB_HOTPLUG_RATE_LIMIT 4u
#define AMNI_USB_HOTPLUG_ARRIVED 1u
#define AMNI_USB_HOTPLUG_LEFT    2u
#define AMNI_USB_HOTPLUG_ERROR   3u
#define AMNI_USB_CLASS_VENDOR 0xFFu
typedef struct{
    uint32_t kind;
    uint32_t device_id;
    uint16_t vid;
    uint16_t pid;
    uint8_t dev_class;
    uint8_t dev_subclass;
    uint8_t dev_protocol;
    uint64_t timestamp_ms;
    uint32_t in_use;
}amni_usb_hotplug_event_t;
typedef void(*amni_usb_hotplug_fn)(const amni_usb_hotplug_event_t* evt, void* priv);
typedef struct{
    uint8_t dev_class;
    amni_usb_hotplug_fn fn;
    void* priv;
    uint32_t in_use;
    uint64_t deliveries;
}amni_usb_hotplug_handler_t;
typedef struct{
    uint16_t vid;
    uint16_t pid;
    uint32_t in_use;
}amni_usb_hotplug_allow_t;
typedef struct{
    amni_usb_hotplug_event_t events[AMNI_USB_HOTPLUG_EVENTS_MAX];
    amni_usb_hotplug_handler_t handlers[AMNI_USB_HOTPLUG_HANDLERS_MAX];
    amni_usb_hotplug_allow_t allow[AMNI_USB_HOTPLUG_WHITELIST_MAX];
    uint32_t head;
    uint32_t count;
    uint32_t next_device_id;
    uint64_t now_ms;
    uint64_t window_start_ms;
    uint32_t events_in_window;
    uint64_t total_arrived;
    uint64_t total_left;
    uint64_t total_errors;
    uint64_t dropped_rate;
    uint64_t rejected_vendor_class;
    uint64_t dispatches;
}amni_usb_hotplug_ctx_t;
void amni_usb_hotplug_init(amni_usb_hotplug_ctx_t* ctx);
int amni_usb_hotplug_allow(amni_usb_hotplug_ctx_t* ctx, uint16_t vid, uint16_t pid);
int amni_usb_hotplug_register(amni_usb_hotplug_ctx_t* ctx, uint8_t dev_class, amni_usb_hotplug_fn fn, void* priv);
uint32_t amni_usb_hotplug_arrived(amni_usb_hotplug_ctx_t* ctx, uint16_t vid, uint16_t pid, uint8_t cls, uint8_t sub, uint8_t proto);
int amni_usb_hotplug_left(amni_usb_hotplug_ctx_t* ctx, uint32_t device_id);
int amni_usb_hotplug_error(amni_usb_hotplug_ctx_t* ctx, uint32_t device_id);
uint32_t amni_usb_hotplug_pending(const amni_usb_hotplug_ctx_t* ctx);
void amni_usb_hotplug_advance(amni_usb_hotplug_ctx_t* ctx, uint64_t delta_ms);
#endif
