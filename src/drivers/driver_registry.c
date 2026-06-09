#include <string.h>
#include "amni_core/driver_registry.h"
void amni_drv_registry_init(amni_driver_registry_t* reg) {
    memset(reg, 0, sizeof(*reg));
}
int amni_drv_register(amni_driver_registry_t* reg, const amni_driver_desc_t* desc, void* hw_ctx) {
    if (!desc || reg->count >= AMNI_MAX_DRIVERS) return 0;
    amni_driver_entry_t* e = &reg->entries[reg->count++];
    e->desc = *desc;
    e->hw_ctx = hw_ctx;
    e->state = AMNI_DRV_UNLOADED;
    e->load_tick = 0;
    return 1;
}
int amni_drv_probe_all(amni_driver_registry_t* reg) {
    int active = 0;
    for (uint32_t i = 0; i < reg->count; i++) {
        amni_driver_entry_t* e = &reg->entries[i];
        if (e->state != AMNI_DRV_UNLOADED) continue;
        e->state = AMNI_DRV_PROBING;
        int ok = e->desc.probe ? e->desc.probe(e->hw_ctx) : 1;
        e->state = ok ? AMNI_DRV_UNLOADED : AMNI_DRV_ERROR;
        active += ok;
    }
    return active;
}
int amni_drv_init_all(amni_driver_registry_t* reg) {
    int active = 0;
    for (uint32_t i = 0; i < reg->count; i++) {
        amni_driver_entry_t* e = &reg->entries[i];
        if (e->state == AMNI_DRV_ERROR || e->state == AMNI_DRV_ACTIVE) continue;
        int ok = e->desc.init ? e->desc.init(e->hw_ctx) : 1;
        e->state = ok ? AMNI_DRV_ACTIVE : AMNI_DRV_ERROR;
        active += ok;
    }
    return active;
}
void amni_drv_shutdown_all(amni_driver_registry_t* reg) {
    for (uint32_t i = 0; i < reg->count; i++) {
        amni_driver_entry_t* e = &reg->entries[i];
        if (e->state != AMNI_DRV_ACTIVE) continue;
        if (e->desc.shutdown) e->desc.shutdown(e->hw_ctx);
        e->state = AMNI_DRV_UNLOADED;
    }
}
amni_driver_entry_t* amni_drv_find_by_type(amni_driver_registry_t* reg, amni_driver_type_t type) {
    for (uint32_t i = 0; i < reg->count; i++) {
        if (reg->entries[i].desc.type == type && reg->entries[i].state == AMNI_DRV_ACTIVE) return &reg->entries[i];
    }
    return 0;
}
amni_driver_entry_t* amni_drv_find_by_name(amni_driver_registry_t* reg, const char* name) {
    for (uint32_t i = 0; i < reg->count; i++) {
        if (strncmp(reg->entries[i].desc.name, name, AMNI_DRIVER_NAME_LEN) == 0) return &reg->entries[i];
    }
    return 0;
}
uint32_t amni_drv_count(const amni_driver_registry_t* reg) { return reg->count; }
