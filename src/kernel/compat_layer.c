#include "amni_core/compat_layer.h"
static amni_target_os_t g_target = AMNI_TARGET_WINDOWS;
void amni_compat_init(amni_target_os_t target) {
    g_target = target;
}
amni_target_os_t amni_compat_target(void) {
    return g_target;
}
void amni_compat_caps(amni_compat_caps_t* out_caps) {
    out_caps->fs_case_sensitive = g_target == AMNI_TARGET_WINDOWS ? 0u : 1u;
    out_caps->supports_epoll = g_target == AMNI_TARGET_LINUX ? 1u : 0u;
    out_caps->supports_kqueue = g_target == AMNI_TARGET_MACOS ? 1u : 0u;
    out_caps->supports_iocp = g_target == AMNI_TARGET_WINDOWS ? 1u : 0u;
    out_caps->path_uses_backslash = g_target == AMNI_TARGET_WINDOWS ? 1u : 0u;
}
int32_t amni_compat_translate_syscall(int32_t amni_syscall_id) {
    return g_target == AMNI_TARGET_WINDOWS ? (1000 + amni_syscall_id) : (g_target == AMNI_TARGET_MACOS ? (2000 + amni_syscall_id) : (3000 + amni_syscall_id));
}
