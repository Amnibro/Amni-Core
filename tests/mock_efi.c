#include <stdint.h>

int g_wine_test = 0;
int g_wine_spawnbg = 0;
int g_gui_test = 0;
volatile int g_preempt_safe = 0;
int g_lazy_pfdiag = 0;
uint64_t g_ud_v = 0;
int g_wine_exec_gen = 0;
uint8_t* g_ws_pool_cur = 0;
uint8_t* g_ws_pool_end = 0;

void g_cow_mark_parent(uint64_t a) { (void)a; }
uint64_t amni_fork_cow_cr3(void) { return 0; }
int amni_efi_unix_exists(const char* p) { (void)p; return 0; }
void amni_efi_shutdown(void) {}
int amni_efi_fd_blocking(int fd) { (void)fd; return 1; }
void reply_stash_clear(void) {}
int64_t reply_stash_take(int fd, void* b, uint64_t l) { (void)fd; (void)b; (void)l; return 0; }
void reply_stash_put(int fd, const void* b, uint32_t l) { (void)fd; (void)b; (void)l; }
void amni_efi_setcwd(const char* p) { (void)p; }
void amni_wine_score_frames(void) {}
void amni_efi_fdtab_release(int pid) { (void)pid; }
int amni_efi_pipe_used_count(void) { return 0; }
int amni_efi_unixln_used_count(void) { return 0; }
int amni_efi_curtable_used_count(void) { return 0; }
int amni_efi_scm_send(int fd, const void* b, uint32_t l, int sfd) { (void)fd; (void)b; (void)l; (void)sfd; return 0; }
int amni_efi_scm_recv(int fd, void* b, uint32_t l, int* rfd) { (void)fd; (void)b; (void)l; (void)rfd; return 0; }
int amni_efi_pipe_avail(int fd) { (void)fd; return 0; }
void* amni_win32_iat(const char* name) { (void)name; return 0; }
void* amni_efi_fdtab_cur(void) { return 0; }
void amni_efi_fdtab_restore(void* t) { (void)t; }
void amni_map_zero_ro(uint64_t va, uint64_t sz) { (void)va; (void)sz; }
void amni_efi_unix_reset_all(void) {}
int amni_efi_find_sockpair_fd(int fd) { (void)fd; return -1; }
int g_lx_spawned_wine = 0;
void amni_efi_fdtab_switch(int pid) { (void)pid; }
void* amni_lx_cache_real(const char* p) { (void)p; return 0; }
