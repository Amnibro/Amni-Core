#ifndef AMNI_CORE_EXEC_H
#define AMNI_CORE_EXEC_H
#include <stdint.h>
#include "amni_core/loader.h"
#if defined(__x86_64__) || defined(_M_X64)
#define AMNI_SYSV __attribute__((sysv_abi))
#define AMNI_MS_ABI __attribute__((ms_abi))
#else
#define AMNI_SYSV
#define AMNI_MS_ABI
#endif

/* Freestanding setjmp/longjmp for x86_64 */
typedef struct {
    uint64_t rbx, rbp, r12, r13, r14, r15, rsp, rip;
} amni_jmpbuf_t;

/* Returns 0 on initial call, non-zero (val) when longjmp is called.
   sysv_abi: the naked bodies hardcode SysV arg registers (RDI/RSI), so callers
   (Win64 kernel) must be told to marshal args there — otherwise buf is garbage. */
AMNI_SYSV int  amni_setjmp(amni_jmpbuf_t* buf);
AMNI_SYSV void amni_longjmp(amni_jmpbuf_t* buf, int val);
AMNI_SYSV void amni_longjmp_cr3(amni_jmpbuf_t* buf, int val, uint64_t cr3);

/* Kernel API table passed to loaded binaries in RDI (SysV ABI) */
#define AMNI_API_VERSION 1u

typedef struct {
    uint32_t version;
    uint32_t table_size;
    uint64_t (*sys_write)(int fd, const void* buf, uint64_t len);
    uint64_t (*sys_read)(int fd, void* buf, uint64_t len);
    void     (*sys_exit)(int code);
    void*    (*sys_mmap)(void* addr, uint64_t len, int prot, int flags);
    void*    (*sys_mmap_fd)(void* addr, uint64_t len, int prot, int flags, int fd, uint64_t offset);
    int      (*sys_munmap)(void* addr, uint64_t len);
    void*    (*sys_brk)(void* addr);
    int64_t  (*sys_open)(const char* path, int flags, int mode);
    int64_t  (*sys_close)(int fd);
    int64_t  (*sys_lseek)(int fd, int64_t off, int whence);
    int64_t  (*sys_fsize)(int fd);
    int64_t  (*sys_finode)(int fd);
    int64_t  (*sys_eventfd)(uint64_t initval);
    int64_t  (*sys_pipe)(int* fds);
    int64_t  (*sys_dup2)(int oldfd, int newfd);
    int64_t  (*sys_dup)(int oldfd);
    int64_t  (*sys_socketpair)(int domain, int type, int proto, int* sv);
    int64_t  (*sys_memfd_create)(const char* name, unsigned int flags);
    int64_t  (*sys_ftruncate)(int fd, uint64_t len);
    int64_t  (*sys_mkdir)(const char* path);
    int64_t  (*sys_unlink)(const char* path);
    int64_t  (*sys_access)(const char* path);
    int64_t  (*sys_rename)(const char* oldp, const char* newp);
    int      (*load_env)(const char** out, int max);
    int      (*sys_fb_ioctl)(int fd, uint64_t req, void* arg);
    int64_t  (*sys_epoll)(void);
    int64_t  (*sys_epoll_ctl)(int epfd, int op, int fd, uint32_t events, uint64_t data);
    int64_t  (*sys_epoll_wait)(int epfd, void* out, int maxevents, int timeout);
    int64_t  (*sys_poll)(void* fds, uint64_t nfds, int timeout);
    int64_t  (*sys_socket)(int domain, int type, int proto);
    int64_t  (*sys_connect)(int fd, uint32_t ip, uint16_t port);
    int64_t  (*sys_bind)(int fd, const void* addr, int addrlen);
    int64_t  (*sys_listen)(int fd, int backlog);
    int64_t  (*sys_accept)(int fd);
    int64_t  (*sys_connect_unix)(int fd, const char* path);
    int64_t  (*sys_send)(int fd, const void* buf, uint64_t len);
    int64_t  (*sys_recv)(int fd, void* buf, uint64_t len);
    int64_t  (*sys_fcntl)(int fd, int cmd, int arg);
    int64_t  (*sys_timerfd_create)(int clockid, int flags);
    int64_t  (*sys_timerfd_settime)(int fd, int flags, const void* newval, void* oldval);
    int64_t  (*sys_sendto)(int fd, const void* buf, uint64_t len, const void* addr);
    int64_t  (*sys_recvfrom)(int fd, void* buf, uint64_t len, void* addr);
    void     (*wm_set_owner)(int owner);
    int      (*wm_close_owner)(int owner);
} amni_kernel_api_t;

/* Execute a loaded ELF image. Returns exit code (0+ for success, -1 for failure). */
int amni_exec_elf(amni_loaded_image_t* image, amni_kernel_api_t* api);

typedef struct amni_nt_ctx_t amni_nt_ctx_t;
int amni_exec_pe(amni_loaded_image_t* image, amni_nt_ctx_t* ctx);

/* Terminate a running PE: longjmp back to amni_exec_pe with the given exit code.
   Used by the kernel32 ExitProcess thunk. */
void AMNI_MS_ABI amni_exec_exit(int code);

#endif
