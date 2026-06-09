#ifndef AMNI_CORE_DRIVER_REGISTRY_H
#define AMNI_CORE_DRIVER_REGISTRY_H
#include <stdint.h>
#define AMNI_MAX_DRIVERS 32u
#define AMNI_DRIVER_NAME_LEN 32u
typedef enum {
    AMNI_DRV_UNKNOWN = 0,
    AMNI_DRV_DISPLAY,
    AMNI_DRV_INPUT,
    AMNI_DRV_STORAGE,
    AMNI_DRV_AUDIO,
    AMNI_DRV_NETWORK,
    AMNI_DRV_USB,
    AMNI_DRV_GPU
} amni_driver_type_t;
typedef enum {
    AMNI_DRV_UNLOADED = 0,
    AMNI_DRV_PROBING,
    AMNI_DRV_ACTIVE,
    AMNI_DRV_ERROR
} amni_driver_state_t;
typedef int (*amni_drv_probe_fn)(void* hw_ctx);
typedef int (*amni_drv_init_fn)(void* hw_ctx);
typedef void (*amni_drv_shutdown_fn)(void* hw_ctx);
typedef struct {
    char name[AMNI_DRIVER_NAME_LEN];
    amni_driver_type_t type;
    uint32_t vendor_id;
    uint32_t device_id;
    amni_drv_probe_fn probe;
    amni_drv_init_fn init;
    amni_drv_shutdown_fn shutdown;
} amni_driver_desc_t;
typedef struct {
    amni_driver_desc_t desc;
    amni_driver_state_t state;
    void* hw_ctx;
    uint64_t load_tick;
} amni_driver_entry_t;
typedef struct {
    amni_driver_entry_t entries[AMNI_MAX_DRIVERS];
    uint32_t count;
} amni_driver_registry_t;
void amni_drv_registry_init(amni_driver_registry_t* reg);
int amni_drv_register(amni_driver_registry_t* reg, const amni_driver_desc_t* desc, void* hw_ctx);
int amni_drv_probe_all(amni_driver_registry_t* reg);
int amni_drv_init_all(amni_driver_registry_t* reg);
void amni_drv_shutdown_all(amni_driver_registry_t* reg);
amni_driver_entry_t* amni_drv_find_by_type(amni_driver_registry_t* reg, amni_driver_type_t type);
amni_driver_entry_t* amni_drv_find_by_name(amni_driver_registry_t* reg, const char* name);
uint32_t amni_drv_count(const amni_driver_registry_t* reg);
#endif
