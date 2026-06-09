#ifndef AMNI_CORE_USB_DRIVER_H
#define AMNI_CORE_USB_DRIVER_H
#include <stdint.h>
#define AMNI_USB_MAX_PORTS 32u
#define AMNI_USB_MAX_DEVICES 64u
typedef struct {
    uint32_t host_id;
    uint32_t ports;
    uint32_t power_budget_ma;
    uint8_t active;
} amni_usb_host_t;
typedef struct {
    uint32_t dev_id;
    uint8_t port;
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t configured;
} amni_usb_device_t;
typedef struct {
    amni_usb_host_t host;
    amni_usb_device_t devices[AMNI_USB_MAX_DEVICES];
    uint8_t port_power[AMNI_USB_MAX_PORTS];
    uint32_t device_count;
} amni_usb_ctx_t;
void amni_usb_init(amni_usb_ctx_t* ctx);
int amni_usb_register_host(amni_usb_ctx_t* ctx, uint32_t host_id, uint32_t ports, uint32_t power_budget_ma);
int amni_usb_attach_device(amni_usb_ctx_t* ctx, uint8_t port, uint32_t dev_id, uint16_t vendor_id, uint16_t product_id);
int amni_usb_enumerate(amni_usb_ctx_t* ctx, uint32_t dev_id);
int amni_usb_set_port_power(amni_usb_ctx_t* ctx, uint8_t port, uint8_t enabled);
#endif