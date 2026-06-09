#ifndef AMNI_CORE_COMPAT_DARWIN_H
#define AMNI_CORE_COMPAT_DARWIN_H
#include <stdint.h>
#include "amni_core/compat_posix.h"

#define AMNI_MACH_MAX_PORTS   128u
#define AMNI_MACH_INVALID_PORT 0u
#define AMNI_MACH_MSG_MAX     256u
#define AMNI_KQUEUE_MAX_EVENTS 64u

/* Darwin syscall numbers (subset — UNIX class = 0x2000000) */
#define DARWIN_SYS_EXIT       0x2000001u
#define DARWIN_SYS_FORK       0x2000002u
#define DARWIN_SYS_READ       0x2000003u
#define DARWIN_SYS_WRITE      0x2000004u
#define DARWIN_SYS_OPEN       0x2000005u
#define DARWIN_SYS_CLOSE      0x2000006u
#define DARWIN_SYS_GETPID     0x2000014u
#define DARWIN_SYS_PIPE       0x200002Au
#define DARWIN_SYS_KILL       0x2000025u
#define DARWIN_SYS_SOCKET     0x2000061u
#define DARWIN_SYS_CONNECT    0x2000062u
#define DARWIN_SYS_BIND       0x2000068u

/* Mach trap class = 0x1000000 */
#define MACH_MSG_TRAP         0x100001Fu
#define MACH_PORT_ALLOCATE    0x1000010u
#define MACH_PORT_DEALLOCATE  0x1000011u

/* Kqueue events */
#define EVFILT_READ  (-1)
#define EVFILT_WRITE (-2)

/* Mach port */
typedef struct {
    uint32_t port_id;
    uint32_t owner_pid;
    uint32_t msg_queue_id;   /* backed by amni_ipc msgq */
    uint8_t  active;
} amni_mach_port_t;

/* Mach message (simplified) */
typedef struct {
    uint32_t src_port;
    uint32_t dst_port;
    uint32_t msg_id;
    uint8_t  data[AMNI_MACH_MSG_MAX];
    uint32_t data_len;
} amni_mach_msg_t;

/* Kqueue event */
typedef struct {
    int32_t  ident;
    int16_t  filter;
    uint16_t flags;
    uint8_t  active;
} amni_kevent_t;

/* Darwin compatibility context (extends POSIX) */
typedef struct {
    amni_posix_ctx_t posix;  /* inherits POSIX layer */
    amni_mach_port_t ports[AMNI_MACH_MAX_PORTS];
    uint32_t port_count;
    uint32_t next_port_id;
    amni_kevent_t kevents[AMNI_KQUEUE_MAX_EVENTS];
    uint32_t kevent_count;
} amni_darwin_ctx_t;

void amni_darwin_init(amni_darwin_ctx_t* ctx, uint32_t pid, uint32_t ppid);

/* Mach port operations */
uint32_t amni_mach_port_alloc(amni_darwin_ctx_t* ctx, uint32_t owner_pid);
int amni_mach_port_dealloc(amni_darwin_ctx_t* ctx, uint32_t port_id);
amni_mach_port_t* amni_mach_port_get(amni_darwin_ctx_t* ctx, uint32_t port_id);
int amni_mach_msg_send(amni_darwin_ctx_t* ctx, uint32_t src_port, uint32_t dst_port,
                       uint32_t msg_id, const uint8_t* data, uint32_t len);
int amni_mach_msg_recv(amni_darwin_ctx_t* ctx, uint32_t port_id, amni_mach_msg_t* out);

/* Kqueue operations */
int32_t amni_kqueue_create(amni_darwin_ctx_t* ctx);
int amni_kevent_register(amni_darwin_ctx_t* ctx, int32_t ident, int16_t filter);

/* Darwin syscall dispatch */
uint64_t amni_darwin_syscall_dispatch(amni_darwin_ctx_t* ctx, uint32_t syscall_num,
                                      uint64_t a1, uint64_t a2, uint64_t a3,
                                      uint64_t a4, uint64_t a5, uint64_t a6);

#endif
