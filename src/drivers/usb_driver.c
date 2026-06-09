#include <string.h>
#include "amni_core/usb_driver.h"
void amni_usb_init(amni_usb_ctx_t* ctx) {
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
}
int amni_usb_register_host(amni_usb_ctx_t* ctx, uint32_t host_id, uint32_t ports, uint32_t power_budget_ma) {
    if (!ctx || ports == 0u || ports > AMNI_USB_MAX_PORTS) return 0;
    ctx->host.host_id = host_id;
    ctx->host.ports = ports;
    ctx->host.power_budget_ma = power_budget_ma;
    ctx->host.active = 1u;
    return 1;
}
int amni_usb_attach_device(amni_usb_ctx_t* ctx, uint8_t port, uint32_t dev_id, uint16_t vendor_id, uint16_t product_id) {
    amni_usb_device_t* dev;
    if (!ctx || !ctx->host.active || port == 0u || port > ctx->host.ports || ctx->device_count >= AMNI_USB_MAX_DEVICES) return 0;
    dev = &ctx->devices[ctx->device_count++];
    dev->dev_id = dev_id;
    dev->port = port;
    dev->vendor_id = vendor_id;
    dev->product_id = product_id;
    dev->configured = 0u;
    return 1;
}
int amni_usb_enumerate(amni_usb_ctx_t* ctx, uint32_t dev_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->device_count; i++) {
        if (ctx->devices[i].dev_id == dev_id) {
            ctx->devices[i].configured = 1u;
            return 1;
        }
    }
    return 0;
}
int amni_usb_set_port_power(amni_usb_ctx_t* ctx, uint8_t port, uint8_t enabled) {
    if (!ctx || port == 0u || port > ctx->host.ports) return 0;
    ctx->port_power[port - 1u] = enabled ? 1u : 0u;
    return 1;
}