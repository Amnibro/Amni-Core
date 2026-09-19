#include <string.h>
#include "amni_core/exec.h"
__attribute__((weak)) uint16_t* amni_win32_cmdlineW(void) { return 0; }

/*
 * Freestanding setjmp: save callee-saved registers + rsp + return address.
 * Returns 0 on first call, val on longjmp.
 *
 * x86_64 SysV ABI: RDI = first arg (buf pointer)
 * Callee-saved: RBX, RBP, R12-R15
 */
AMNI_SYSV __attribute__((naked)) int amni_setjmp(amni_jmpbuf_t* buf) {
    __asm__ volatile(
        "movq %%rbx,  0(%%rdi)\n"
        "movq %%rbp,  8(%%rdi)\n"
        "movq %%r12, 16(%%rdi)\n"
        "movq %%r13, 24(%%rdi)\n"
        "movq %%r14, 32(%%rdi)\n"
        "movq %%r15, 40(%%rdi)\n"
        "leaq 8(%%rsp), %%rax\n"    /* RSP after ret pops return addr */
        "movq %%rax, 48(%%rdi)\n"
        "movq (%%rsp), %%rax\n"     /* return address */
        "movq %%rax, 56(%%rdi)\n"
        "xorl %%eax, %%eax\n"       /* return 0 */
        "retq\n"
        ::: "memory"
    );
}

/*
 * Freestanding longjmp: restore registers and jump back.
 * x86_64 SysV ABI: RDI = buf, ESI = val
 */
AMNI_SYSV __attribute__((naked)) void amni_longjmp(amni_jmpbuf_t* buf, int val) {
    __asm__ volatile(
        "movl %%esi, %%eax\n"       /* return val */
        "testl %%eax, %%eax\n"
        "jnz 1f\n"
        "incl %%eax\n"              /* if val==0, return 1 */
        "1:\n"
        "movq  0(%%rdi), %%rbx\n"
        "movq  8(%%rdi), %%rbp\n"
        "movq 16(%%rdi), %%r12\n"
        "movq 24(%%rdi), %%r13\n"
        "movq 32(%%rdi), %%r14\n"
        "movq 40(%%rdi), %%r15\n"
        "movq 48(%%rdi), %%rsp\n"   /* restore stack */
        "jmpq *56(%%rdi)\n"         /* jump to saved return address */
        ::: "memory"
    );
}
AMNI_SYSV __attribute__((naked)) void amni_longjmp_cr3(amni_jmpbuf_t* buf, int val, uint64_t cr3) {
    __asm__ volatile(
        "movq %%rdx, %%cr3\n"
        "movl %%esi, %%eax\n"
        "testl %%eax, %%eax\n"
        "jnz 1f\n"
        "incl %%eax\n"
        "1:\n"
        "movq  0(%%rdi), %%rbx\n"
        "movq  8(%%rdi), %%rbp\n"
        "movq 16(%%rdi), %%r12\n"
        "movq 24(%%rdi), %%r13\n"
        "movq 32(%%rdi), %%r14\n"
        "movq 40(%%rdi), %%r15\n"
        "movq 48(%%rdi), %%rsp\n"
        "jmpq *56(%%rdi)\n"
        ::: "memory"
    );
}

/*
 * Execute a loaded ELF. Sets up stack with argc/argv, passes API table in RDI,
 * and jumps to the entry point. On sys_exit, longjmp returns here.
 */

/* Saved jump buffer for sys_exit to return to */
static amni_jmpbuf_t g_exec_jmpbuf;
static int g_exec_exit_code;

/* This is called by the loaded binary's sys_exit */
static void exec_sys_exit_trampoline(int code) {
    g_exec_exit_code = code;
    amni_longjmp(&g_exec_jmpbuf, code + 1); /* +1 so val is never 0 */
}

/* SysV<->Win64 bridge: the kernel is built Win64, but ELF/Mach-O guests are
   compiled for the System V AMD64 ABI and call the api table with args in
   RDI/RSI/RDX. These sysv_abi trampolines receive the SysV call and forward to
   the real (Win64) kernel callbacks, so a SysV guest reaches the right code. */
static amni_kernel_api_t* g_real_api;
static amni_kernel_api_t  g_guest_api;
static AMNI_SYSV uint64_t tramp_write(int fd, const void* buf, uint64_t len) {
    return (g_real_api && g_real_api->sys_write) ? g_real_api->sys_write(fd, buf, len) : 0;
}
static AMNI_SYSV uint64_t tramp_read(int fd, void* buf, uint64_t len) {
    return (g_real_api && g_real_api->sys_read) ? g_real_api->sys_read(fd, buf, len) : 0;
}
static AMNI_SYSV void tramp_exit(int code) { exec_sys_exit_trampoline(code); }
static AMNI_SYSV void* tramp_mmap(void* addr, uint64_t len, int prot, int flags) {
    return (g_real_api && g_real_api->sys_mmap) ? g_real_api->sys_mmap(addr, len, prot, flags) : 0;
}
static AMNI_SYSV int tramp_munmap(void* addr, uint64_t len) {
    return (g_real_api && g_real_api->sys_munmap) ? g_real_api->sys_munmap(addr, len) : -1;
}
static AMNI_SYSV void* tramp_brk(void* addr) {
    return (g_real_api && g_real_api->sys_brk) ? g_real_api->sys_brk(addr) : 0;
}

int amni_exec_elf(amni_loaded_image_t* image, amni_kernel_api_t* api) {
    if (!image || !api || !image->entry_addr || !image->stack_base) return -1;

    /* Build the SysV-callable guest table that forwards into the Win64 kernel */
    g_real_api = api;
    g_guest_api.version = api->version;
    g_guest_api.table_size = api->table_size;
    g_guest_api.sys_write  = (uint64_t(*)(int, const void*, uint64_t))tramp_write;
    g_guest_api.sys_read   = (uint64_t(*)(int, void*, uint64_t))tramp_read;
    g_guest_api.sys_exit   = (void(*)(int))tramp_exit;
    g_guest_api.sys_mmap   = (void*(*)(void*, uint64_t, int, int))tramp_mmap;
    g_guest_api.sys_munmap = (int(*)(void*, uint64_t))tramp_munmap;
    g_guest_api.sys_brk    = (void*(*)(void*))tramp_brk;
    api = &g_guest_api;

    /* Set up the initial stack (SysV ABI) */
    uint8_t* stack_top = image->stack_base + image->stack_size;
    /* Align to 16 bytes */
    stack_top = (uint8_t*)((uint64_t)stack_top & ~0xFull);

    /* Push initial stack frame:
     *   [stack_top - 8]  = 0        (end of auxv)
     *   [stack_top - 16] = 0        (end of envp)
     *   [stack_top - 24] = 0        (end of argv)
     *   [stack_top - 32] = ptr      (argv[0] = "program")
     *   [stack_top - 40] = 1        (argc)
     *
     * But since we pass the API table in RDI (first arg), many simple
     * programs will just use _start(amni_kernel_api_t* api). So we just
     * need a valid stack with 16-byte alignment.
     */
    uint64_t* sp = (uint64_t*)(stack_top - 48);
    sp[0] = 1;                        /* argc */
    sp[1] = 0;                        /* argv[0] = NULL (no real string) */
    sp[2] = 0;                        /* end of argv */
    sp[3] = 0;                        /* end of envp */
    sp[4] = 0;                        /* end of auxv */
    sp[5] = 0;                        /* padding for alignment */

    /* setjmp: if longjmp fires, we return here with non-zero */
    int jmp_val = amni_setjmp(&g_exec_jmpbuf);
    if (jmp_val != 0) {
        /* Returned from loaded binary via sys_exit */
        return g_exec_exit_code;
    }

    /* Jump to the loaded binary's entry point */
    uint64_t entry = image->entry_addr;
    uint64_t new_sp = (uint64_t)sp;
    uint64_t api_ptr = (uint64_t)api;

    __asm__ volatile(
        "movq %0, %%rsp\n"     /* set new stack (16-aligned) */
        "subq $8, %%rsp\n"     /* C-ABI crt0 entry expects RSP%16==8 (post-call); without this, callee SSE spills fault */
        "movq %1, %%rdi\n"     /* first arg = api table */
        "xorq %%rbp, %%rbp\n"  /* clear frame pointer */
        "jmpq *%2\n"           /* jump to entry */
        :
        : "r"(new_sp), "r"(api_ptr), "r"(entry)
        : "memory"
    );

    __builtin_unreachable();
}

int amni_exec_pe(amni_loaded_image_t* image, amni_nt_ctx_t* ctx) {
    if (!image || !ctx || !image->entry_addr || !image->stack_base) return -1;

    uint8_t* stack_top = image->stack_base + image->stack_size;
    stack_top = (uint8_t*)((uint64_t)stack_top & ~0xFull);

    /* Windows x64 ABI (RCX, RDX, R8, R9)
       We pass the NT Context pointer in RCX.
    */
    
    int jmp_val = amni_setjmp(&g_exec_jmpbuf);
    if (jmp_val != 0) {
        return g_exec_exit_code;
    }

    uint64_t entry = image->entry_addr;
    uint64_t new_sp = (uint64_t)stack_top;
    uint64_t ctx_ptr = (uint64_t)ctx;

    /* Set up a TEB+PEB so a real MSVC-CRT app can read its command line via
       GS:[0x60]->PEB->ProcessParameters->CommandLine (real apps need this, not just imports). */
    extern uint16_t* amni_win32_cmdlineW(void);
    static uint8_t s_teb[0x2000] __attribute__((aligned(64)));
    static uint8_t s_peb[0x400] __attribute__((aligned(64)));
    static uint8_t s_rupp[0x400] __attribute__((aligned(64)));
    static uint8_t s_tls_block[0x8000] __attribute__((aligned(64)));
    static uint64_t s_tls_array[64];
    for (int i=0;i<0x2000;i++) s_teb[i]=0;
    for (int i=0;i<0x400;i++) { s_peb[i]=0; s_rupp[i]=0; }
    *(uint64_t*)(s_teb+0x08) = new_sp;
    *(uint64_t*)(s_teb+0x10) = (uint64_t)(uintptr_t)image->stack_base;
    *(uint64_t*)(s_teb+0x30) = (uint64_t)(uintptr_t)s_teb;
    *(uint64_t*)(s_teb+0x60) = (uint64_t)(uintptr_t)s_peb;
    *(uint64_t*)(s_peb+0x10) = (uint64_t)(uintptr_t)image->load_base;
    *(uint64_t*)(s_peb+0x20) = (uint64_t)(uintptr_t)s_rupp;
    uint16_t* cmdw = amni_win32_cmdlineW();
    int cl=0; while (cmdw && cmdw[cl]) cl++;
    *(uint32_t*)(s_rupp+0x00) = 0x400;
    *(uint32_t*)(s_rupp+0x04) = 0x400;
    *(uint16_t*)(s_rupp+0x60) = (uint16_t)(cl*2);
    *(uint16_t*)(s_rupp+0x62) = (uint16_t)(cl*2+2);
    *(uint64_t*)(s_rupp+0x68) = (uint64_t)(uintptr_t)cmdw;
    *(uint16_t*)(s_rupp+0x70) = (uint16_t)(cl*2);
    *(uint16_t*)(s_rupp+0x72) = (uint16_t)(cl*2+2);
    *(uint64_t*)(s_rupp+0x78) = (uint64_t)(uintptr_t)cmdw;
    /* PE TLS setup: real MSVC C++ apps need __declspec(thread) TLS (magic-static epochs, errno) read via TEB+0x58. */
    uint64_t tls_cbva = 0;
    { uint8_t* lb=(uint8_t*)(uintptr_t)image->load_base; uint32_t e_lfanew=*(uint32_t*)(lb+0x3c); uint8_t* pe=lb+e_lfanew;
      if (*(uint16_t*)(pe+0x18)==0x20b) { uint32_t tls_va=*(uint32_t*)(pe+0x18+0x70+9*8);
        if (tls_va) { uint8_t* td=lb+tls_va;
          uint64_t start=*(uint64_t*)(td+0x00), end=*(uint64_t*)(td+0x08), idxva=*(uint64_t*)(td+0x10);
          tls_cbva=*(uint64_t*)(td+0x18); uint32_t zfill=*(uint32_t*)(td+0x20);
          uint64_t tdsz=(end>start)?(end-start):0; (void)zfill;
          for (uint64_t i=0;i<sizeof(s_tls_block);i++) s_tls_block[i]=0;
          if (tdsz){ uint8_t* src=(uint8_t*)(uintptr_t)start; for(uint64_t i=0;i<tdsz&&i<sizeof(s_tls_block);i++) s_tls_block[i]=src[i]; }
          for (int i=0;i<64;i++) s_tls_array[i]=0;
          s_tls_array[0]=(uint64_t)(uintptr_t)s_tls_block;
          if (idxva) *(uint32_t*)(uintptr_t)idxva=0;
          *(uint64_t*)(s_teb+0x58)=(uint64_t)(uintptr_t)s_tls_array;
        } } }
    { uint64_t tebA=(uint64_t)(uintptr_t)s_teb;
#if defined(__linux__) && defined(__x86_64__)
      long syscall(long number, ...);
      syscall(158 /* SYS_arch_prctl */, 0x1001 /* ARCH_SET_GS */, tebA);
#elif defined(WASM_KERNEL)
      uint32_t lo=(uint32_t)tebA, hi=(uint32_t)(tebA>>32);
      __asm__ volatile("wrmsr"::"c"(0xC0000101u),"a"(lo),"d"(hi));
#endif
    }
    if (tls_cbva) { uint64_t* cbs=(uint64_t*)(uintptr_t)tls_cbva;
      for (int i=0;i<64&&cbs[i];i++){ void(*cb)(void*,uint32_t,void*)=(void(*)(void*,uint32_t,void*))(uintptr_t)cbs[i]; cb((void*)(uintptr_t)image->load_base,1,0); } }
    __asm__ volatile(
        "movq %0, %%rsp\n"
        "movq %1, %%rcx\n"     /* RCX = arg 1 */
        "xorq %%rbp, %%rbp\n"
        "subq $40, %%rsp\n"    /* 32B shadow space + 8B so RSP%16==8 at entry (simulates the call return-addr push; required for aligned SSE on stack locals) */
        "jmpq *%2\n"
        :
        : "r"(new_sp), "r"(ctx_ptr), "r"(entry)
        : "memory", "rcx", "rbp"
    );

    __builtin_unreachable();
}

void AMNI_MS_ABI amni_exec_exit(int code) {
    g_exec_exit_code = code;
    amni_longjmp(&g_exec_jmpbuf, code + 1);
}
