#include "amni_core/driver_update.h"
amni_drv_version_t amni_drv_version_make(uint16_t major, uint16_t minor, uint16_t patch, uint16_t build) {
    amni_drv_version_t v;
    v.major = major;
    v.minor = minor;
    v.patch = patch;
    v.build = build;
    return v;
}
int amni_drv_version_cmp(amni_drv_version_t left, amni_drv_version_t right) {
    if (left.major != right.major) return (left.major > right.major) ? 1 : -1;
    if (left.minor != right.minor) return (left.minor > right.minor) ? 1 : -1;
    if (left.patch != right.patch) return (left.patch > right.patch) ? 1 : -1;
    if (left.build != right.build) return (left.build > right.build) ? 1 : -1;
    return 0;
}
int amni_drv_check_compat(amni_drv_compat_t compat, amni_drv_version_t runtime_version, uint32_t firmware_build) {
    if (runtime_version.major != compat.api_major) return 0;
    if (runtime_version.minor < compat.api_minor) return 0;
    if (firmware_build < compat.min_fw_build || firmware_build > compat.max_fw_build) return 0;
    return 1;
}