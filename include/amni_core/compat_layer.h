#ifndef AMNI_CORE_COMPAT_LAYER_H
#define AMNI_CORE_COMPAT_LAYER_H
#include <stdint.h>
typedef enum {
    AMNI_TARGET_WINDOWS = 0,
    AMNI_TARGET_MACOS = 1,
    AMNI_TARGET_LINUX = 2
} amni_target_os_t;
typedef struct {
    uint8_t fs_case_sensitive;
    uint8_t supports_epoll;
    uint8_t supports_kqueue;
    uint8_t supports_iocp;
    uint8_t path_uses_backslash;
} amni_compat_caps_t;
void amni_compat_init(amni_target_os_t target);
amni_target_os_t amni_compat_target(void);
void amni_compat_caps(amni_compat_caps_t* out_caps);
int32_t amni_compat_translate_syscall(int32_t amni_syscall_id);
#endif
