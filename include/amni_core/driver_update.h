#ifndef AMNI_CORE_DRIVER_UPDATE_H
#define AMNI_CORE_DRIVER_UPDATE_H
#include <stdint.h>
typedef struct {
    uint16_t major;
    uint16_t minor;
    uint16_t patch;
    uint16_t build;
} amni_drv_version_t;
typedef struct {
    uint16_t api_major;
    uint16_t api_minor;
    uint32_t min_fw_build;
    uint32_t max_fw_build;
} amni_drv_compat_t;
amni_drv_version_t amni_drv_version_make(uint16_t major, uint16_t minor, uint16_t patch, uint16_t build);
int amni_drv_version_cmp(amni_drv_version_t left, amni_drv_version_t right);
int amni_drv_check_compat(amni_drv_compat_t compat, amni_drv_version_t runtime_version, uint32_t firmware_build);
#endif