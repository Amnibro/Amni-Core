#ifndef AMNI_CORE_EFI_SYSCALLS_H
#define AMNI_CORE_EFI_SYSCALLS_H
#include <stdint.h>
#include "amni_core/exec.h"
#include "amni_core/efi_file.h"

/* Terminal output callback — efi_main.c provides the actual implementations.
   term_ctx is an opaque pointer to the terminal state. */
typedef void (*amni_term_putc_fn)(void* term_ctx, char c);
typedef void (*amni_ser_putc_fn)(char c);

/* Syscall context: holds references to all EFI/OS services */
typedef struct {
    struct efi_boot_services* bs;
    amni_efi_file_ctx_t* files;
    void* term;                     /* opaque pointer to term_state_t */
    amni_term_putc_fn term_putc;
    amni_ser_putc_fn ser_putc;
    amni_jmpbuf_t* exit_target;
    int exit_code;
    /* Heap management for brk */
    uint8_t* heap_base;
    uint8_t* heap_end;
    uint64_t heap_size;
    int (*tcp_fetch)(const uint8_t ip[4], uint16_t port, const uint8_t* req, uint32_t reqlen, uint8_t* out, uint32_t outcap);
    int (*https_req)(const uint8_t ip[4], uint16_t port, const char* host, const char* path, const char* method, const uint8_t* body, uint32_t bodylen, const char* xhdr, int require_trust, uint8_t* out, uint32_t outcap);
    int (*dns_resolve)(const char* host, uint8_t out_ip[4]);
    int (*tcp_socket)(int nonblock);
    int (*tcp_connect)(int sid, const uint8_t ip[4], uint16_t port);
    int (*tcp_send)(int sid, const uint8_t* buf, uint32_t len);
    int (*tcp_recv)(int sid, uint8_t* buf, uint32_t cap);
    int (*tcp_poll)(int sid, int want);
    void (*tcp_setnb)(int sid, int nonblock);
    void (*tcp_sclose)(int sid);
    int (*udp_socket)(void);
    int (*udp_sendto)(int sid, uint32_t ip, uint16_t port, const uint8_t* buf, uint32_t len);
    int (*udp_recvfrom)(int sid, uint8_t* buf, uint32_t cap, uint32_t* out_ip, uint16_t* out_port);
    void (*udp_close)(int sid);
    uint8_t* self_exe_data;
    uint64_t self_exe_size;
    const char* self_exe_path;
} amni_efi_syscall_ctx_t;

/* Initialize syscall context and populate kernel API table */
void amni_efi_syscalls_init(amni_efi_syscall_ctx_t* ctx, amni_kernel_api_t* api);
void amni_efi_syscalls_set_pump(void(*p)(void));
void amni_efi_syscalls_set_window(uint64_t lo, uint64_t hi);
void amni_efi_record_image(uint64_t base, uint64_t size, uint64_t stk, uint64_t stksz);
void amni_efi_set_framebuffer(void* base, uint32_t stride_px, uint32_t w, uint32_t h, int bgr);
void amni_wm_blit(uint32_t* dst, uint32_t stride, uint32_t w, uint32_t h);
void amni_wm_set_owner(int owner);
int amni_wm_close_owner(int owner);
void amni_efi_input_push(uint16_t type, uint16_t code, int32_t value);

/* Global syscall context (single-process, so one is enough) */
extern amni_efi_syscall_ctx_t* g_syscall_ctx;

#endif
