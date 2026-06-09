#ifndef AMNI_PROGRAM_H
#define AMNI_PROGRAM_H
/*
 * Amni-Core User Program API
 *
 * When a program is loaded by the Amni-Core kernel, _start() receives
 * a pointer to this API table in RDI (x86_64 SysV ABI first argument).
 * Programs call kernel services through these function pointers.
 */
#include <stdint.h>

typedef struct {
    uint32_t version;
    uint32_t table_size;
    uint64_t (*sys_write)(int fd, const void* buf, uint64_t len);
    uint64_t (*sys_read)(int fd, void* buf, uint64_t len);
    void     (*sys_exit)(int code);
    void*    (*sys_mmap)(void* addr, uint64_t len, int prot, int flags);
    int      (*sys_munmap)(void* addr, uint64_t len);
    void*    (*sys_brk)(void* addr);
} amni_kernel_api_t;

/* Convenience: global API pointer set by crt0 */
extern amni_kernel_api_t* __amni_api;

static inline uint64_t write(int fd, const void* buf, uint64_t len) {
    return __amni_api->sys_write(fd, buf, len);
}

static inline void exit(int code) {
    __amni_api->sys_exit(code);
}

/* User must provide main() */
int main(void);

#endif
