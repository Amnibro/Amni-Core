#include "amni_core/linux32.h"
#include "amni_core/seg32.h"
#include "amni_core/exec.h"
#include "amni_core/linuxabi.h"
#include <stdint.h>
extern void amni_sub_make_idt_gate(uint8_t* e, uint64_t handler, uint16_t sel, uint8_t type);
extern void amni_l32_isr_int80(void);
extern void amni_l32_isr_def(void);
extern void amni_l32_isr_ud(void);
extern void amni_l32_isr_gp(void);
extern void amni_l32_isr_pf(void);
extern void amni_l32_isr_de(void);
extern void amni_l32_isr_df(void);
extern void amni_l32_isr_ts(void);
extern void amni_l32_isr_np(void);
extern void amni_l32_isr_ss(void);
extern void amni_l32_isr_mf(void);
extern void amni_l32_isr_ac(void);
extern void amni_l32_isr_nm(void);
extern void amni_l32_isr_xf(void);
extern uint64_t amni_sub_map_window(uint64_t vaddr_base, uint64_t size, uint64_t phys_base);
extern int amni_efi_fd_blocking(int fd);
uint64_t amni_linux32_last_cr2(void);
int amni_linux32_last_faultvec(void);
uint64_t g_l32_procr3, g_l32_fwcr3;
amni_jmpbuf_t g_l32_jmp;
uint32_t g_l32_arg6;
int g_l32_code;
volatile int g_l32_fault;
volatile int g_l32_faultvec;
volatile uint64_t g_l32_cr2;
uint64_t g_l32_frame[3];
uint8_t g_l32_oldgdtr[10], g_l32_oldidtr[10], g_l32_newgdtr[10], g_l32_newidtr[10], g_l32_farjmp[6];
uint16_t g_l32_savds, g_l32_saves, g_l32_savss, g_l32_sel32d;
uint64_t g_l32_isrframe;
static int g_l32_zpid, g_l32_zstatus;
#define L32_NTHR 64
#define L32_NOSW ((int64_t)0x4000000000000000ull)
static struct { int used, runnable, exited, blocked; uint32_t fuaddr; uint64_t frame[12]; uint64_t cr3; uint16_t gs; int tid; uint32_t ctid; int rblkn; int fdgrp; } g_l32t[L32_NTHR];
static int g_l32_cur = -1, g_l32_threaded = 0;
uint16_t g_l32_loadgs; uint8_t g_l32_dogs;
extern uint64_t amni_sub_fork2_cr3n(int idx, uint64_t vb1, uint64_t pp1, uint64_t cp1, uint64_t vb2, uint64_t pp2, uint64_t cp2);
extern void amni_efi_fdtab_save(int ctx); extern void amni_efi_fdtab_load(int ctx); extern void amni_efi_fdtab_fork(int child);
static uint64_t (*g_l32_lowalloc)(uint64_t) = 0;
void amni_linux32_set_lowalloc(uint64_t (*f)(uint64_t)) { g_l32_lowalloc = f; }
static uint64_t g_l32_imgbase, g_l32_imgsize, g_l32_stkbase, g_l32_stksize; static int g_l32_forkidx;
static uint64_t g_l32_rgn[64][2]; static int g_l32_nrgn;
static uint64_t g_l32_brk0, g_l32_brkc;
static int (*g_l32_execve)(const char*, char**, char**, amni_l32_exec_t*) = 0;
void amni_linux32_set_execve(int (*f)(const char*, char**, char**, amni_l32_exec_t*)) { g_l32_execve = f; }
static const char* const L32_DEFENV[] = { "HOME=/home", "PATH=/usr/bin:/bin:/", "USER=user", "PWD=/", "LANG=C", "SSL_CERT_FILE=/usr/local/ssl/cert.pem", "SSL_CERT_DIR=/usr/local/ssl/certs", "DISPLAY=:0" };
#define L32_NDEFENV 8
void amni_linux32_reset_regions(void) { g_l32_nrgn = 0; }
void amni_linux32_add_region(uint64_t v, uint64_t s) { if (g_l32_nrgn < 64 && v && s) { g_l32_rgn[g_l32_nrgn][0] = v; g_l32_rgn[g_l32_nrgn][1] = s; g_l32_nrgn++; } }
static uint64_t l32_low2m(uint64_t sz) { if (!g_l32_lowalloc) return 0; uint64_t r = (uint64_t)(uintptr_t)g_l32_lowalloc(sz + 0x200000ull); return r ? ((r + 0x1FFFFFull) & ~0x1FFFFFull) : 0; }
static void l32_copy(uint64_t d, uint64_t s, uint64_t n) { uint8_t* dp = (uint8_t*)(uintptr_t)d; const uint8_t* sp = (const uint8_t*)(uintptr_t)s; for (uint64_t i = 0; i < n; i++) dp[i] = sp[i]; }
static uint64_t l32_build_cow_cr3(uint64_t* rv, uint64_t* rs, uint64_t* rc, int n) {
    if (!g_l32_lowalloc) return 0;
    const uint64_t P = 1, RW = 2, PS = 0x80;
    uint64_t* pml4 = (uint64_t*)(uintptr_t)g_l32_lowalloc(4096); if (!pml4) return 0; for (int i = 0; i < 512; i++) pml4[i] = 0;
    uint64_t* pdpt = (uint64_t*)(uintptr_t)g_l32_lowalloc(4096); if (!pdpt) return 0; for (int i = 0; i < 512; i++) pdpt[i] = 0;
    pml4[0] = ((uint64_t)(uintptr_t)pdpt) | P | RW;
    uint64_t* pd[16];
    for (int i = 0; i < 16; i++) { pd[i] = (uint64_t*)(uintptr_t)g_l32_lowalloc(4096); if (!pd[i]) return 0; pdpt[i] = ((uint64_t)(uintptr_t)pd[i]) | P | RW; for (int j = 0; j < 512; j++) pd[i][j] = (((uint64_t)i << 30) | ((uint64_t)j << 21)) | P | RW | PS; }
    for (int r = 0; r < n; r++) {
        uint64_t v0 = rv[r] & ~0xFFFull, vend = (rv[r] + rs[r] + 0xFFFull) & ~0xFFFull;
        for (uint64_t p = v0; p < vend; p += 0x1000) {
            uint64_t gi = (p >> 30) & 0x1FF, gj = (p >> 21) & 0x1FF, gk = (p >> 12) & 0x1FF;
            if (gi >= 16) continue;
            if (pd[gi][gj] & PS) { uint64_t* pt = (uint64_t*)(uintptr_t)g_l32_lowalloc(4096); if (!pt) return 0; uint64_t b2 = ((uint64_t)gi << 30) | ((uint64_t)gj << 21); for (int kk = 0; kk < 512; kk++) pt[kk] = (b2 | ((uint64_t)kk << 12)) | P | RW; pd[gi][gj] = ((uint64_t)(uintptr_t)pt) | P | RW; }
            uint64_t* pt = (uint64_t*)(uintptr_t)(pd[gi][gj] & 0x000FFFFFFFFFF000ull);
            pt[gk] = (rc[r] + (p - v0)) | P | RW;
        }
    }
    return (uint64_t)(uintptr_t)pml4;
}
static uint8_t g_l32_tss[128] __attribute__((aligned(16)));
static uint8_t g_l32_iststk[0x70000] __attribute__((aligned(16)));
uint16_t g_l32_tsssel; uint16_t g_l32_oldtr;
static int64_t l32_switch(uint32_t cur_eax) {
    if (g_l32_cur < 0) { g_l32_cur = 0; g_l32t[0].used = 1; g_l32t[0].runnable = 1; g_l32t[0].cr3 = g_l32_procr3; }
    uint8_t* fr = (uint8_t*)(uintptr_t)g_l32_isrframe;
    for (int i = 0; i < 12; i++) g_l32t[g_l32_cur].frame[i] = *(uint64_t*)(void*)(fr + i * 8);
    g_l32t[g_l32_cur].frame[0] = cur_eax;
    int n = -1; for (int o = 1; o <= L32_NTHR; o++) { int c = (g_l32_cur + o) % L32_NTHR; if (g_l32t[c].used && g_l32t[c].runnable && !g_l32t[c].exited) { n = c; break; } }
    if (n < 0) return L32_NOSW;
    if (g_l32t[n].fdgrp != g_l32t[g_l32_cur].fdgrp) { amni_efi_fdtab_save(g_l32t[g_l32_cur].fdgrp); amni_efi_fdtab_load(g_l32t[n].fdgrp); }
    { uint16_t cg; __asm__ volatile("mov %%gs,%0" : "=r"(cg)); g_l32t[g_l32_cur].gs = cg; }
    if (g_l32t[n].cr3) __asm__ volatile("mov %0,%%cr3" :: "r"(g_l32t[n].cr3) : "memory");
    g_l32_loadgs = g_l32t[n].gs; g_l32_dogs = 1;
    for (int i = 1; i < 12; i++) *(uint64_t*)(void*)(fr + i * 8) = g_l32t[n].frame[i];
    g_l32_cur = n;
    return (int64_t)(int)(uint32_t)g_l32t[n].frame[0];
}
static int64_t l32_block_restart(uint32_t nr) {
    if (g_l32_cur < 0) return L32_NOSW;
    uint8_t* fr = (uint8_t*)(uintptr_t)g_l32_isrframe;
    *(uint64_t*)(void*)(fr + 7 * 8) -= 2;
    g_l32t[g_l32_cur].blocked = 1; g_l32t[g_l32_cur].fuaddr = 0; g_l32t[g_l32_cur].runnable = 0;
    int64_t sw = l32_switch(nr);
    if (sw == L32_NOSW) { g_l32t[g_l32_cur].blocked = 0; g_l32t[g_l32_cur].runnable = 1; *(uint64_t*)(void*)(fr + 7 * 8) += 2; }
    return sw;
}
static void l32_wake_readers(void) { for (int i = 0; i < L32_NTHR; i++) if (g_l32t[i].used && g_l32t[i].blocked && !g_l32t[i].exited && g_l32t[i].fuaddr == 0) { g_l32t[i].blocked = 0; g_l32t[i].runnable = 1; } }
#define L32_TLS_SLOTS 8
uint32_t g_l32_tlsbase, g_l32_tlsn;
static void (*g_l32_ser)(char) = 0;
int g_l32_trace = 0;
void amni_linux32_set_log(void (*s)(char)) { g_l32_ser = s; }
void amni_linux32_set_trace(int on) { g_l32_trace = on; }
static void l32_logn(uint32_t v) { if (!g_l32_trace || !g_l32_ser) return; char b[12]; int i = 0; if (!v) b[i++] = '0'; while (v) { b[i++] = (char)('0' + v % 10); v /= 10; } while (i) g_l32_ser(b[--i]); g_l32_ser(' '); }
uint8_t g_l32_gdt[4096] __attribute__((aligned(16)));
uint8_t g_l32_idt[4096] __attribute__((aligned(16)));
int amni_linux32_last_fault(void) { return g_l32_fault; }
uint64_t amni_linux32_last_cr2(void) { return g_l32_cr2; }
int amni_linux32_last_faultvec(void) { return g_l32_faultvec; }
uint64_t amni_linux32_last_frame(int i) { return g_l32_frame[(i < 0 || i > 2) ? 0 : i]; }
static void wr32le(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t rd32le(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint8_t g_l32_stx[256];
static int l32_patheq(const char* p, const char* q) { if (!p) return 0; int i = 0; for (; p[i] && q[i]; i++) if (p[i] != q[i]) return 0; return p[i] == 0 && q[i] == 0; }
static void l32_wr64(uint8_t* p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = (uint8_t)(v >> (i * 8)); }
static void l32_fill_stat64(uint8_t* d, uint32_t mode, uint64_t size, uint64_t ino) { for (int i = 0; i < 96; i++) d[i] = 0; l32_wr64(d + 0, 1); wr32le(d + 16, mode); wr32le(d + 20, 1); l32_wr64(d + 44, size); wr32le(d + 52, 4096); l32_wr64(d + 88, ino ? ino : 1); }
static uint32_t l32_stack_build(uint8_t* sbase, uint32_t base32, uint32_t stack_size, int argc, char** argv, const char* const* envv, uint32_t nenv, const amni_l32_aux_t* aux, uint32_t entry32) {
    if (argc < 1) argc = 1; if (argc > 16) argc = 16;
    uint32_t cur = (base32 + stack_size - 2048u) & ~15u;
    uint32_t argp[16]; uint32_t li = 0;
    for (int ai = 0; ai < argc; ai++) { argp[ai] = cur; const char* s = (argv && argv[ai]) ? argv[ai] : ""; uint32_t j = 0; for (; s[j] && j < 127; j++) sbase[cur - base32 + j] = (uint8_t)s[j]; sbase[cur - base32 + j] = 0; cur += j + 1; li += j; }
    uint32_t envp[48]; if (nenv > 48) nenv = 48; for (uint32_t e = 0; e < nenv; e++) { envp[e] = cur; const char* s = envv[e]; uint32_t j = 0; for (; s[j]; j++) sbase[cur - base32 + j] = (uint8_t)s[j]; sbase[cur - base32 + j] = 0; cur += j + 1; }
    uint32_t rnd32 = (cur + 15u) & ~15u; for (int r = 0; r < 16; r++) sbase[rnd32 - base32 + r] = (uint8_t)(0x5A + r * 7 + li);
    static const uint32_t AT[] = { 3, 4, 5, 6, 7, 9, 25, 11, 12, 13, 14, 23, 8, 0 };
    uint32_t na = sizeof(AT) / sizeof(AT[0]);
    uint32_t words = 1 + ((uint32_t)argc + 1) + (nenv + 1) + 2 * na;
    uint32_t sp = (base32 + stack_size - 2048u - words * 4u - 32u) & ~15u;
    uint32_t o = sp - base32;
    wr32le(sbase + o, (uint32_t)argc);
    uint32_t aof = o + 4; for (int ai = 0; ai < argc; ai++) wr32le(sbase + aof + (uint32_t)ai * 4, argp[ai]); wr32le(sbase + aof + (uint32_t)argc * 4, 0);
    uint32_t eo = aof + ((uint32_t)argc + 1) * 4; for (uint32_t e = 0; e < nenv; e++) wr32le(sbase + eo + e * 4, envp[e]); wr32le(sbase + eo + nenv * 4, 0);
    uint32_t ao = eo + (nenv + 1) * 4;
    uint32_t pv[14]; pv[0] = aux ? aux->phdr : 0; pv[1] = 32; pv[2] = aux ? aux->phnum : 0; pv[3] = 4096; pv[4] = aux ? aux->base : 0; pv[5] = aux ? aux->entry : entry32; pv[6] = rnd32; pv[7] = 0; pv[8] = 0; pv[9] = 0; pv[10] = 0; pv[11] = 0; pv[12] = 0; pv[13] = 0;
    for (uint32_t k = 0; k < na; k++) { wr32le(sbase + ao + k * 8, AT[k]); wr32le(sbase + ao + k * 8 + 4, pv[k]); }
    return sp;
}
#define L32_DATALINK "/home/.steam/steam"
#define L32_DATATGT "/home/Steam"
static int64_t l32_xlat(uint32_t nr) {
    switch (nr) {
        case 3: return 0; case 4: return 1; case 5: return 2; case 6: return 3;
        case 19: return 8; case 20: return 39; case 33: return 21; case 45: return 12;
        case 54: return 16; case 78: return 96; case 85: return 89; case 91: return 11;
        case 122: return 63; case 125: return 10; case 145: return 19; case 146: return 20;
        case 174: return 13; case 175: return 14; case 183: return 79; case 191: return 97;
        case 199: return 102; case 200: return 104; case 201: return 107; case 202: return 108;
        case 220: return 217; case 221: return 72; case 224: return 186; case 258: return 218;
        case 295: return 257; case 383: return 332; case 240: return 202; case 311: return 273;
        case 254: return 213; case 329: return 291; case 255: return 233; case 256: return 232;
        case 319: return 281; case 323: return 290; case 328: return 290; case 331: return 293;
        case 42: return 22; case 168: return 7; case 309: return 271;
        case 10: return 87; case 38: return 82; case 39: return 83;
        case 403: return 228; case 360: return 53; case 359: return 41; case 362: return 42;
        default: return -1;
    }
}
static struct { int used; int key; int n; int val[16]; } g_l32_sem[32];
static int64_t l32_sem_get(int key, int nsems, int flg) {
    if (key != 0) { for (int i = 0; i < 32; i++) if (g_l32_sem[i].used && g_l32_sem[i].key == key) return i + 1; if (!(flg & 0x200)) return -2; }
    for (int i = 0; i < 32; i++) if (!g_l32_sem[i].used) { g_l32_sem[i].used = 1; g_l32_sem[i].key = key; g_l32_sem[i].n = (nsems > 16) ? 16 : (nsems < 1 ? 1 : nsems); for (int j = 0; j < 16; j++) g_l32_sem[i].val[j] = 0; return i + 1; }
    return -28;
}
static int64_t l32_sem_ctl(int semid, int semnum, int cmd, uint32_t ptr) {
    int i = semid - 1; if (i < 0 || i >= 32 || !g_l32_sem[i].used) return -22;
    switch (cmd & 0xFF) {
        case 0: g_l32_sem[i].used = 0; return 0;
        case 16: if (semnum >= 0 && semnum < 16) g_l32_sem[i].val[semnum] = ptr ? *(int*)(uintptr_t)ptr : 0; return 0;
        case 12: return (semnum >= 0 && semnum < 16) ? g_l32_sem[i].val[semnum] : 0;
        case 17: if (ptr) { const uint16_t* a = (const uint16_t*)(uintptr_t)ptr; for (int j = 0; j < g_l32_sem[i].n; j++) g_l32_sem[i].val[j] = a[j]; } return 0;
        case 13: if (ptr) { uint16_t* a = (uint16_t*)(uintptr_t)ptr; for (int j = 0; j < g_l32_sem[i].n; j++) a[j] = (uint16_t)g_l32_sem[i].val[j]; } return 0;
        default: return 0;
    }
}
static int64_t l32_sem_op(int semid, uint32_t sops, uint32_t nsops) {
    int i = semid - 1; if (i < 0 || i >= 32 || !g_l32_sem[i].used) return -22; const uint8_t* s = (const uint8_t*)(uintptr_t)sops; if (!s) return -14;
    for (uint32_t k = 0; k < nsops; k++) { uint16_t num = *(const uint16_t*)(const void*)(s + k * 6); int16_t op = *(const int16_t*)(const void*)(s + k * 6 + 2); if (num >= 16) continue; int v = g_l32_sem[i].val[num]; if (op < 0) { if (v + op >= 0) g_l32_sem[i].val[num] = v + op; else return -11; } else if (op > 0) g_l32_sem[i].val[num] = v + op; else if (v != 0) return -11; }
    return 0;
}
static int64_t l32_sockmsg(int fd, uint32_t umsg, uint32_t flags, int snd) {
    const uint8_t* m = (const uint8_t*)(uintptr_t)umsg; if (!m) return -14;
    uint32_t mname = rd32le(m + 0), mnamelen = rd32le(m + 4), miov = rd32le(m + 8), miovlen = rd32le(m + 12), mctl = rd32le(m + 16), mctllen = rd32le(m + 20);
    if (miovlen > 32) return -22;
    static uint64_t xiov[64]; const uint8_t* iv = (const uint8_t*)(uintptr_t)miov;
    for (uint32_t i = 0; i < miovlen; i++) { xiov[i * 2] = (uint64_t)rd32le(iv + i * 8); xiov[i * 2 + 1] = (uint64_t)rd32le(iv + i * 8 + 4); }
    static uint64_t xm[7]; xm[0] = (uint64_t)mname; xm[1] = (uint64_t)mnamelen; xm[2] = (uint64_t)(uintptr_t)xiov; xm[3] = (uint64_t)miovlen; xm[4] = (uint64_t)mctl; xm[5] = (uint64_t)mctllen; xm[6] = 0;
    int64_t r = amni_linux_dispatch(snd ? 46 : 47, (uint64_t)fd, (uint64_t)(uintptr_t)xm, (uint64_t)flags, 0, 0, 0);
    if (snd && r >= 0) l32_wake_readers();
    if (!snd && r >= 0) { wr32le((uint8_t*)(uintptr_t)(m + 4), (uint32_t)xm[1]); wr32le((uint8_t*)(uintptr_t)(m + 24), (uint32_t)xm[6]); }
    return r;
}
static int64_t (*g_l32_winhook)(uint32_t, uint32_t*) = 0; static uint32_t g_l32_winteb = 0;
void amni_linux32_set_winhook(int64_t (*h)(uint32_t, uint32_t*), uint32_t teb32) { g_l32_winhook = h; g_l32_winteb = teb32; }
void amni_linux32_exit(int code) { g_l32_code = code; amni_longjmp(&g_l32_jmp, 1); }
uint16_t g_l32_sel32c; static uint64_t g_l32_cbsp[8]; static int g_l32_cbdepth = 0; static uint32_t g_l32_stubaddr = 0;
AMNI_SYSV int64_t amni_l32_cb_enter(uint32_t fn, uint32_t esp32, uint64_t* spslot);
AMNI_SYSV void amni_l32_cb_leave(uint64_t sp, uint64_t ret);
__asm__(
".text\n"
".globl amni_l32_cb_enter\n"
"amni_l32_cb_enter:\n\t"
"push %rbx\n\t push %rbp\n\t push %r12\n\t push %r13\n\t push %r14\n\t push %r15\n\t"
"mov %rsp, (%rdx)\n\t"
"lgdt g_l32_newgdtr(%rip)\n\t lidt g_l32_newidtr(%rip)\n\t"
"movw g_l32_sel32d(%rip), %ax\n\t mov %ax, %ds\n\t mov %ax, %es\n\t"
"movzwl g_l32_sel32d(%rip), %eax\n\t push %rax\n\t mov %esi, %eax\n\t push %rax\n\t push $2\n\t movzwl g_l32_sel32c(%rip), %eax\n\t push %rax\n\t mov %edi, %eax\n\t push %rax\n\t"
"iretq\n"
".globl amni_l32_cb_leave\n"
"amni_l32_cb_leave:\n\t"
"mov %rdi, %rsp\n\t mov %rsi, %rax\n\t"
"pop %r15\n\t pop %r14\n\t pop %r13\n\t pop %r12\n\t pop %rbp\n\t pop %rbx\n\t"
"ret\n"
);
int64_t amni_linux32_callback(uint32_t fn, const uint32_t* args, int n) {
    uint64_t* of = (uint64_t*)(uintptr_t)g_l32_isrframe; uint64_t* ist = (uint64_t*)(void*)(g_l32_tss + 0x24); uint64_t oist = *ist, nist = ((uint64_t)(uintptr_t)__builtin_frame_address(0) - 4096u) & ~15ull;
    if (!g_l32_winhook || !fn || !of || g_l32_cbdepth >= 7 || nist < (uint64_t)(uintptr_t)g_l32_iststk + 32768u || nist > (uint64_t)(uintptr_t)g_l32_iststk + sizeof(g_l32_iststk)) return 0;
    uint32_t esp = (((uint32_t)of[10] - 256u) & ~15u) - (uint32_t)(n + 1) * 4u; uint32_t* st = (uint32_t*)(uintptr_t)esp;
    st[0] = g_l32_stubaddr + 80u; for (int i = 0; i < n; i++) st[1 + i] = args[i];
    int d = g_l32_cbdepth++; *ist = nist;
    int64_t r = amni_l32_cb_enter(fn, esp, &g_l32_cbsp[d]);
    g_l32_cbdepth = d; *ist = oist; g_l32_isrframe = (uint64_t)(uintptr_t)of;
    return r;
}
AMNI_SYSV int64_t l32_dispatch(uint32_t nr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
AMNI_SYSV int64_t l32_dispatch(uint32_t nr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) {
    uint32_t a6 = g_l32_arg6;
    if (g_l32_winhook && nr == 0x58000000u && g_l32_cbdepth > 0) amni_l32_cb_leave(g_l32_cbsp[g_l32_cbdepth - 1], (uint64_t)a1);
    if (g_l32_winhook && (nr >> 24) == 0x57u) { uint64_t* wf = (uint64_t*)(uintptr_t)g_l32_isrframe; int64_t wr = g_l32_winhook(nr & 0xFFFFFFu, (uint32_t*)(uintptr_t)(uint32_t)wf[10]); wf[3] = (uint64_t)wr >> 32; return (int64_t)(uint32_t)wr; }
    l32_logn(nr);
    if (g_l32_trace && (nr == 295 || nr == 5) && g_l32_ser) { const char* pp = (const char*)(uintptr_t)((nr == 295) ? a2 : a1); g_l32_ser('['); for (int q = 0; pp && pp[q] && q < 72; q++) g_l32_ser(pp[q]); g_l32_ser(']'); }
    if (nr == 1 || nr == 252) { if (g_l32_threaded && g_l32_cur >= 0) { uint32_t ct = g_l32t[g_l32_cur].ctid; if (ct) { *(volatile int*)(uintptr_t)ct = 0; for (int i = 0; i < L32_NTHR; i++) if (g_l32t[i].used && g_l32t[i].blocked && g_l32t[i].fuaddr == ct) { g_l32t[i].blocked = 0; g_l32t[i].runnable = 1; } } g_l32_zpid = g_l32t[g_l32_cur].tid; g_l32_zstatus = (int)a1; g_l32t[g_l32_cur].exited = 1; g_l32t[g_l32_cur].runnable = 0; int64_t r = l32_switch(0); if (r != L32_NOSW) return r; } g_l32_code = (int)a1; amni_longjmp(&g_l32_jmp, 1); return 0; }
    if ((nr == 120) && g_l32_trace && g_l32_ser) { g_l32_ser('C'); g_l32_ser('L'); l32_logn(a1); g_l32_ser('\n'); }
    if ((nr == 2) || (nr == 120 && !(a1 & 0x100u))) { if (g_l32_cur < 0) { g_l32_cur = 0; g_l32t[0].used = 1; g_l32t[0].runnable = 1; g_l32t[0].cr3 = g_l32_procr3; g_l32t[0].tid = 1000; } int k = -1; for (int i = 0; i < L32_NTHR; i++) if (!g_l32t[i].used || g_l32t[i].exited) { k = i; break; } if (k < 0) return -11; int m = g_l32_nrgn; if (m > 64) m = 64; uint64_t rv[65], rs[65], rc[65]; for (int r = 0; r < m; r++) { rv[r] = g_l32_rgn[r][0]; rs[r] = g_l32_rgn[r][1]; } if (g_l32_brk0 && g_l32_brkc > g_l32_brk0) { rv[m] = g_l32_brk0; rs[m] = (g_l32_brkc - g_l32_brk0 + 0xFFFull) & ~0xFFFull; m++; } for (int r = 0; r < m; r++) { rc[r] = (uint64_t)(uintptr_t)g_l32_lowalloc(rs[r]); if (!rc[r]) return -12; l32_copy(rc[r], rv[r], rs[r]); } uint64_t ccr3 = l32_build_cow_cr3(rv, rs, rc, m); if (!ccr3) return -12; uint8_t* fr = (uint8_t*)(uintptr_t)g_l32_isrframe; for (int i = 0; i < 12; i++) g_l32t[k].frame[i] = *(uint64_t*)(void*)(fr + i * 8); g_l32t[k].frame[0] = 0; g_l32t[k].cr3 = ccr3; { uint16_t pg; __asm__ volatile("mov %%gs,%0" : "=r"(pg)); g_l32t[k].gs = pg; } g_l32t[k].used = 1; g_l32t[k].runnable = 1; g_l32t[k].exited = 0; g_l32t[k].blocked = 0; g_l32t[k].rblkn = 0; g_l32t[k].fuaddr = 0; g_l32t[k].tid = 1000 + k; g_l32t[k].ctid = 0; g_l32t[k].fdgrp = k; amni_efi_fdtab_fork(k); g_l32_threaded = 1; return 1000 + k; }
    if (nr == 120 && (a1 & 0x100u)) { if (g_l32_cur < 0) { g_l32_cur = 0; g_l32t[0].used = 1; g_l32t[0].runnable = 1; g_l32t[0].cr3 = g_l32_procr3; g_l32t[0].tid = 1000; } g_l32_threaded = 1; int k = -1; for (int i = 0; i < L32_NTHR; i++) if (!g_l32t[i].used || g_l32t[i].exited) { k = i; break; } if (k < 0) return -11; uint8_t* fr = (uint8_t*)(uintptr_t)g_l32_isrframe; for (int i = 0; i < 12; i++) g_l32t[k].frame[i] = *(uint64_t*)(void*)(fr + i * 8); g_l32t[k].frame[0] = 0; g_l32t[k].frame[10] = (uint64_t)a2; g_l32t[k].cr3 = g_l32t[g_l32_cur].cr3; { uint16_t pg; __asm__ volatile("mov %%gs,%0" : "=r"(pg)); g_l32t[k].gs = pg; } if ((a1 & 0x80000u) && a4) { uint8_t* u = (uint8_t*)(uintptr_t)a4; uint32_t base = rd32le(u + 4), limit = rd32le(u + 8); if (g_l32_tlsn < L32_TLS_SLOTS) { uint32_t descoff = g_l32_tlsbase + g_l32_tlsn * 8u; g_l32_tlsn++; seg32_make_desc(g_l32_gdt + descoff, base, limit ? limit : 0xFFFFF, 0xF2, 0xC0); g_l32t[k].gs = (uint16_t)(descoff | 3u); } } int ntid = 1000 + k; g_l32t[k].tid = ntid; g_l32t[k].ctid = 0; if ((a1 & 0x100000u) && a3) wr32le((uint8_t*)(uintptr_t)a3, (uint32_t)ntid); if ((a1 & 0x1000000u) && a5) wr32le((uint8_t*)(uintptr_t)a5, (uint32_t)ntid); if ((a1 & 0x200000u) && a5) g_l32t[k].ctid = (uint32_t)a5; g_l32t[k].fdgrp = (g_l32_cur >= 0) ? g_l32t[g_l32_cur].fdgrp : 0; g_l32t[k].used = 1; g_l32t[k].runnable = 1; g_l32t[k].exited = 0; g_l32t[k].blocked = 0; g_l32t[k].rblkn = 0; g_l32t[k].fuaddr = 0; return ntid; }
    if ((nr == 158 || nr == 162 || nr == 267 || nr == 407) && g_l32_threaded) { int64_t r = l32_switch(0); return (r == L32_NOSW) ? 0 : r; }
    if (nr == 4 && g_l32_threaded) { int64_t r = amni_linux_dispatch(1, a1, a2, a3, a4, a5, a6); l32_wake_readers(); return r; }
    if (nr == 3 && g_l32_threaded && g_l32_cur >= 0) { int64_t r = amni_linux_dispatch(0, a1, a2, a3, a4, a5, a6); if (r != -11 || !amni_efi_fd_blocking((int)a1)) { g_l32t[g_l32_cur].rblkn = 0; return r; } if (++g_l32t[g_l32_cur].rblkn > 16) { g_l32t[g_l32_cur].rblkn = 0; return -11; } int64_t sw = l32_block_restart(3); return (sw == L32_NOSW) ? -11 : sw; }
    if (nr == 265) { uint8_t tb[16]; for (int i = 0; i < 16; i++) tb[i] = 0; amni_linux_dispatch(228, a1, (uint64_t)(uintptr_t)tb, 0, 0, 0, 0); uint8_t* u = (uint8_t*)(uintptr_t)a2; if (u) { wr32le(u, (uint32_t)(*(uint64_t*)(void*)tb)); wr32le(u + 4, (uint32_t)(*(uint64_t*)(void*)(tb + 8))); } return 0; }
    if (nr == 266 || nr == 406) { uint8_t* u = (uint8_t*)(uintptr_t)a2; if (u) { (nr == 406) ? ({ for (int i = 0; i < 16; i++) u[i] = 0; u[8] = 1; 0; }) : ({ wr32le(u, 0); wr32le(u + 4, 1); 0; }); } return 0; }
    if (nr == 240 && g_l32_threaded) { uint32_t uaddr = a1; int bop = (int)(a2 & 0x7f); if (bop == 1 || bop == 10) { int w = (int)a3, n = 0; for (int i = 0; i < L32_NTHR; i++) if (g_l32t[i].used && g_l32t[i].blocked && g_l32t[i].fuaddr == uaddr) { g_l32t[i].blocked = 0; g_l32t[i].runnable = 1; n++; if (w > 0 && n >= w) break; } return n; } if (bop == 0 || bop == 9) { if (!uaddr || *(volatile int*)(uintptr_t)uaddr != (int)a3) return -11; g_l32t[g_l32_cur].blocked = 1; g_l32t[g_l32_cur].fuaddr = uaddr; g_l32t[g_l32_cur].runnable = 0; int64_t r = l32_switch(0); if (r == L32_NOSW) { g_l32t[g_l32_cur].blocked = 0; g_l32t[g_l32_cur].runnable = 1; return 0; } return r; } return 0; }
    if (nr == 7 || nr == 114) { int* st = (int*)(uintptr_t)((nr == 7) ? a2 : a3); if (g_l32_zpid) { int z = g_l32_zpid; if (st) *st = (g_l32_zstatus & 0xff) << 8; g_l32_zpid = 0; return z; } return -10; }
    if (nr == 224) return (g_l32_cur >= 0 && g_l32t[g_l32_cur].used) ? g_l32t[g_l32_cur].tid : 1000;
    if (nr == 20) return 1000;
    if (nr == 11) { if (!g_l32_execve) return -38; const char* path = (const char*)(uintptr_t)a1; if (g_l32_trace && g_l32_ser) { g_l32_ser('E'); g_l32_ser('X'); g_l32_ser('='); for (int q = 0; path && path[q] && q < 60; q++) g_l32_ser(path[q]); g_l32_ser('\n'); } static char ab[2048]; static char* ap[33]; int ac = 0, bi = 0; const uint8_t* av = (const uint8_t*)(uintptr_t)a2; if (av) { while (ac < 32) { uint32_t pp = rd32le(av + ac * 4); if (!pp) break; ap[ac] = &ab[bi]; const char* s = (const char*)(uintptr_t)pp; int j = 0; while (s[j] && bi < 2046) ab[bi++] = s[j++]; ab[bi++] = 0; ac++; } } ap[ac] = 0; if (g_l32_trace && g_l32_ser) { for (int q = 0; q < ac; q++) { g_l32_ser('A'); g_l32_ser('V'); g_l32_ser('0' + (q % 10)); g_l32_ser('='); for (int z = 0; ap[q][z] && z < 120; z++) g_l32_ser(ap[q][z]); g_l32_ser('\n'); } } static char eb[4096]; static char* ep[49]; int ec = 0, ei = 0; const uint8_t* ev = (const uint8_t*)(uintptr_t)a3; if (ev) { while (ec < 48) { uint32_t pp = rd32le(ev + ec * 4); if (!pp) break; ep[ec] = &eb[ei]; const char* s = (const char*)(uintptr_t)pp; int j = 0; while (s[j] && ei < 4094) eb[ei++] = s[j++]; eb[ei++] = 0; ec++; } } ep[ec] = 0; amni_l32_exec_t ex; for (unsigned z = 0; z < sizeof(ex); z++) ((uint8_t*)&ex)[z] = 0; if (g_l32_execve(path, ap, ec ? ep : 0, &ex) < 0) return -2; uint64_t cur_cr3 = (g_l32_cur >= 0) ? g_l32t[g_l32_cur].cr3 : g_l32_procr3; uint64_t ncr3 = cur_cr3 ? cur_cr3 : amni_sub_map_window(0x200000ull, 0x200000ull, 0x200000ull); amni_linux32_reset_regions(); amni_linux32_add_region(ex.img_base, ex.img_size); amni_linux32_add_region(ex.stack_base, ex.stack_size); if (ex.interp_base && ex.interp_size) amni_linux32_add_region(ex.interp_base, ex.interp_size); g_l32_brk0 = 0; g_l32_brkc = 0; uint32_t sp = l32_stack_build((uint8_t*)(uintptr_t)ex.stack_base, (uint32_t)ex.stack_base, ex.stack_size, ac, ap, ec ? (const char* const*)ep : L32_DEFENV, ec ? (uint32_t)ec : L32_NDEFENV, &ex.aux, (uint32_t)ex.entry); uint8_t* fr = (uint8_t*)(uintptr_t)g_l32_isrframe; for (int i = 0; i < 7; i++) *(uint64_t*)(void*)(fr + i * 8) = 0; *(uint64_t*)(void*)(fr + 7 * 8) = ex.entry; *(uint64_t*)(void*)(fr + 10 * 8) = sp; if (ncr3) { (g_l32_cur >= 0) ? (g_l32t[g_l32_cur].cr3 = ncr3) : (g_l32_procr3 = ncr3); __asm__ volatile("mov %0,%%cr3" :: "r"(ncr3) : "memory"); } return 0; }
    if (nr == 45) { int64_t r = amni_linux_dispatch(12, a1, a2, a3, a4, a5, a6); if (r > 0 && (uint64_t)r < 0xFFFFF000ull) { if (!g_l32_brk0) g_l32_brk0 = (uint64_t)r; if ((uint64_t)r > g_l32_brkc) g_l32_brkc = (uint64_t)r; } return r; }
    if (nr == 143) return 0;
    if (nr == 192) { int64_t r = amni_linux_dispatch(9, a1, a2, a3, a4, a5, (uint64_t)a6 * 4096ull); if (r > 0 && (uint64_t)r < 0xFFFFF000ull && !(a4 & 0x1u)) amni_linux32_add_region((uint64_t)r, (a2 + 0xFFFull) & ~0xFFFull); return r; }
    if (nr == 243 || nr == 244) { uint8_t* u = (uint8_t*)(uintptr_t)a1; if (!u) return -14; int32_t ent = (int32_t)rd32le(u); uint32_t base = rd32le(u + 4), limit = rd32le(u + 8); int slot = (ent == -1) ? ((g_l32_tlsn < L32_TLS_SLOTS) ? (int)g_l32_tlsn++ : -1) : (((uint32_t)ent * 8u >= g_l32_tlsbase) ? (int)(((uint32_t)ent * 8u - g_l32_tlsbase) / 8u) : -1); if (slot < 0 || slot >= L32_TLS_SLOTS) return -14; uint32_t descoff = g_l32_tlsbase + (uint32_t)slot * 8u; seg32_make_desc(g_l32_gdt + descoff, base, limit ? limit : 0xFFFFF, 0xF2, 0xC0); wr32le(u, descoff / 8u); return 0; }
    if (nr == 174 || nr == 175 || nr == 172) return 0;
    if (nr == 146 || nr == 145) { const uint8_t* iov = (const uint8_t*)(uintptr_t)a2; int64_t tot = 0; for (uint32_t i = 0; i < a3; i++) { uint32_t base = rd32le(iov + i * 8), len = rd32le(iov + i * 8 + 4); if (!len) continue; int64_t r = amni_linux_dispatch((nr == 146) ? 1 : 0, a1, base, len, 0, 0, 0); if (r < 0) { tot = tot ? tot : r; break; } tot += r; if ((uint32_t)r < len) break; } return tot; }
    if (nr == 118 || nr == 148 || nr == 40 || nr == 83 || nr == 12 || nr == 133) return 0;
    if (nr == 117) { return (a1 == 1) ? l32_sem_op((int)a2, a5, a3) : (a1 == 2) ? l32_sem_get((int)a2, (int)a3, (int)a4) : (a1 == 3) ? l32_sem_ctl((int)a2, (int)a3, (int)a4, a5) : -38; }
    if (nr == 370 || nr == 372) { int sfd = (int)a1; int64_t r = l32_sockmsg(sfd, a2, a3, nr == 370); if (nr == 372 && r == -11 && g_l32_threaded && g_l32_cur >= 0 && amni_efi_fd_blocking(sfd)) { if (++g_l32t[g_l32_cur].rblkn <= 16) { int64_t sw = l32_block_restart(nr); return (sw == L32_NOSW) ? -11 : sw; } g_l32t[g_l32_cur].rblkn = 0; } else if (nr == 372 && g_l32_cur >= 0) g_l32t[g_l32_cur].rblkn = 0; return r; }
    if (nr == 102) { const uint8_t* ar = (const uint8_t*)(uintptr_t)a2; if (!ar || a1 < 1 || a1 > 18) return -38; uint32_t p[6]; for (int i = 0; i < 6; i++) p[i] = rd32le(ar + i * 4); if (a1 == 16 || a1 == 17) { int sfd = (int)p[0]; int64_t r = l32_sockmsg(sfd, p[1], p[2], a1 == 16); if (a1 == 17 && r == -11 && g_l32_threaded && g_l32_cur >= 0 && amni_efi_fd_blocking(sfd)) { if (++g_l32t[g_l32_cur].rblkn <= 16) { int64_t sw = l32_block_restart(102); return (sw == L32_NOSW) ? -11 : sw; } g_l32t[g_l32_cur].rblkn = 0; } else if (a1 == 17 && g_l32_cur >= 0) g_l32t[g_l32_cur].rblkn = 0; return r; } static const int16_t mp[19] = { -1, 41, 49, 42, 50, 43, 51, 52, 53, 44, 45, 44, 45, 48, 54, 55, -1, -1, 288 }; int16_t x = mp[a1]; if (x < 0) return -38; return (a1 == 9 || a1 == 10) ? amni_linux_dispatch((uint64_t)x, p[0], p[1], p[2], p[3], 0, 0) : amni_linux_dispatch((uint64_t)x, p[0], p[1], p[2], p[3], p[4], p[5]); }
    if (nr == 85) { const char* path = (const char*)(uintptr_t)a1; if (l32_patheq(path, L32_DATALINK)) { char* b = (char*)(uintptr_t)a2; const char* t = L32_DATATGT; uint32_t i = 0; for (; t[i] && i < a3; i++) b[i] = t[i]; return (int)i; } return amni_linux_dispatch(89, a1, a2, a3, 0, 0, 0); }
    if (nr == 195 || nr == 196 || nr == 197) { uint8_t* d = (uint8_t*)(uintptr_t)a2; if (!d) return -14; const char* path = (nr == 197) ? 0 : (const char*)(uintptr_t)a1; if (nr == 196 && l32_patheq(path, L32_DATALINK)) { uint32_t tl = 0; const char* t = L32_DATATGT; while (t[tl]) tl++; l32_fill_stat64(d, 0xA1FFu, tl, 7); return 0; } for (int i = 0; i < 256; i++) g_l32_stx[i] = 0; int64_t r = (nr == 197) ? amni_linux_dispatch(332, a1, 0, 0x1000, 0, (uint64_t)(uintptr_t)g_l32_stx, 0) : amni_linux_dispatch(332, 0xFFFFFF9Cu, (uint64_t)(uintptr_t)path, 0, 0, (uint64_t)(uintptr_t)g_l32_stx, 0); if (r < 0) return r; uint32_t mode = (uint32_t)(g_l32_stx[28] | (g_l32_stx[29] << 8)); uint64_t size = 0; for (int i = 0; i < 8; i++) size |= ((uint64_t)g_l32_stx[40 + i]) << (i * 8); uint64_t ino = 0; for (int i = 0; i < 8; i++) ino |= ((uint64_t)g_l32_stx[32 + i]) << (i * 8); if (!mode) mode = 0x81A4u; l32_fill_stat64(d, mode, size, ino); return 0; }
    if (nr == 268 || nr == 269) { uint8_t* d = (uint8_t*)(uintptr_t)a3; if (!d) return -14; int sfsz = (int)a2; if (sfsz < 84 || sfsz > 120) sfsz = 84; for (int i = 0; i < sfsz; i++) d[i] = 0; wr32le(d + 0, 0xEF53u); wr32le(d + 4, 4096); l32_wr64(d + 8, 0x100000ull); l32_wr64(d + 16, 0x80000ull); l32_wr64(d + 24, 0x80000ull); l32_wr64(d + 32, 0x40000ull); l32_wr64(d + 40, 0x30000ull); wr32le(d + 56, 255); wr32le(d + 60, 4096); return 0; }
    int64_t x = l32_xlat(nr);
    return (x < 0) ? -38 : amni_linux_dispatch((uint64_t)x, a1, a2, a3, a4, a5, a6);
}
__asm__(
".text\n"
".globl amni_l32_isr_int80\n"
"amni_l32_isr_int80:\n\t"
"push %rbp\n\t push %rdi\n\t push %rsi\n\t push %rdx\n\t push %rcx\n\t push %rbx\n\t push %rax\n\t"
"mov 48(%rsp), %eax\n\t mov %eax, g_l32_arg6(%rip)\n\t"
"mov 0(%rsp), %edi\n\t mov 8(%rsp), %esi\n\t mov 16(%rsp), %edx\n\t mov 24(%rsp), %ecx\n\t mov 32(%rsp), %r8d\n\t mov 40(%rsp), %r9d\n\t"
"lgdt g_l32_oldgdtr(%rip)\n\t lidt g_l32_oldidtr(%rip)\n\t"
"movw g_l32_savds(%rip), %ax\n\t mov %ax, %ds\n\t mov %ax, %es\n\t movw g_l32_savss(%rip), %ax\n\t mov %ax, %ss\n\t"
"mov %rsp, %rbx\n\t mov %rbx, g_l32_isrframe(%rip)\n\t and $-16, %rsp\n\t"
"call l32_dispatch\n\t"
"mov %rbx, %rsp\n\t"
"mov %rax, 0(%rsp)\n\t"
"lgdt g_l32_newgdtr(%rip)\n\t lidt g_l32_newidtr(%rip)\n\t"
"movw g_l32_sel32d(%rip), %ax\n\t mov %ax, %ds\n\t mov %ax, %es\n\t mov %ax, %ss\n\t"
"cmpb $0, g_l32_dogs(%rip)\n\t jz 7f\n\t movw g_l32_loadgs(%rip), %ax\n\t mov %ax, %gs\n\t movb $0, g_l32_dogs(%rip)\n\t 7:\n\t"
"pop %rax\n\t pop %rbx\n\t pop %rcx\n\t pop %rdx\n\t pop %rsi\n\t pop %rdi\n\t pop %rbp\n\t"
"iretq\n"
".globl amni_l32_isr_def\n"
"amni_l32_isr_def:\n\t"
"movl $255, g_l32_faultvec(%rip)\n\t"
"amni_l32_isr_common:\n\t"
"mov %cr2, %rax\n\t mov %rax, g_l32_cr2(%rip)\n\t"
"mov 0(%rsp), %rax\n\t mov %rax, g_l32_frame+0(%rip)\n\t"
"mov 8(%rsp), %rax\n\t mov %rax, g_l32_frame+8(%rip)\n\t"
"mov 16(%rsp), %rax\n\t mov %rax, g_l32_frame+16(%rip)\n\t"
"movl $1, g_l32_fault(%rip)\n\t"
"lea g_l32_jmp(%rip), %rdi\n\t"
"mov $2, %esi\n\t"
"and $-16, %rsp\n\t"
"call amni_longjmp\n\t"
"ud2\n"
".globl amni_l32_isr_ud\n amni_l32_isr_ud:\n\t movl $6, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_gp\n amni_l32_isr_gp:\n\t movl $13, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_pf\n amni_l32_isr_pf:\n\t movl $14, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_de\n amni_l32_isr_de:\n\t movl $0, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_df\n amni_l32_isr_df:\n\t movl $8, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_ts\n amni_l32_isr_ts:\n\t movl $10, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_np\n amni_l32_isr_np:\n\t movl $11, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_ss\n amni_l32_isr_ss:\n\t movl $12, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_mf\n amni_l32_isr_mf:\n\t movl $16, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_ac\n amni_l32_isr_ac:\n\t movl $17, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_nm\n amni_l32_isr_nm:\n\t movl $7, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
".globl amni_l32_isr_xf\n amni_l32_isr_xf:\n\t movl $19, g_l32_faultvec(%rip)\n\t jmp amni_l32_isr_common\n"
);
int amni_linux32_run(uint64_t entry32, uint64_t image_base, uint32_t image_size, uint64_t stack_base, uint32_t stack_size, uint8_t* low_stub_page, uint32_t low_stub_addr, int argc, char** argv, const amni_l32_aux_t* aux) {
    (void)image_base; (void)image_size;
    uint32_t base32 = (uint32_t)(uintptr_t)stack_base;
    uint32_t sp = g_l32_winhook ? (((base32 + stack_size - 256u) & ~15u) - 4u) : l32_stack_build((uint8_t*)(uintptr_t)stack_base, base32, stack_size, argc, argv, L32_DEFENV, L32_NDEFENV, aux, (uint32_t)entry32);
    uint16_t glim = 0; uint64_t gbase = 0; seg32_read_gdtr(&glim, &gbase);
    uint64_t cs64 = seg32_read_cs();
    uint32_t gdtsz = (uint32_t)glim + 1;
    for (uint32_t k = 0; k < gdtsz && k < 4080; k++) g_l32_gdt[k] = ((uint8_t*)(uintptr_t)gbase)[k];
    seg32_make_desc(g_l32_gdt + gdtsz, 0, 0xFFFFF, SEG32_ACCESS_CODE, SEG32_FLAGS_32);
    seg32_make_desc(g_l32_gdt + gdtsz + 8, 0, 0xFFFFF, SEG32_ACCESS_DATA, SEG32_FLAGS_32);
    g_l32_tlsbase = gdtsz + 16; g_l32_tlsn = 0;
    for (uint32_t z = 0; z < L32_TLS_SLOTS * 8u; z++) g_l32_gdt[gdtsz + 16 + z] = 0;
    uint16_t sel32c = (uint16_t)gdtsz, sel32d = (uint16_t)(gdtsz + 8); g_l32_sel32d = sel32d;
    uint32_t tssoff = gdtsz + 16 + L32_TLS_SLOTS * 8;
    for (int i = 0; i < 128; i++) g_l32_tss[i] = 0;
    uint64_t iststop = (uint64_t)(uintptr_t)&g_l32_iststk[sizeof(g_l32_iststk)];
    *(uint64_t*)(void*)(g_l32_tss + 4) = iststop;
    *(uint64_t*)(void*)(g_l32_tss + 0x24) = iststop;
    *(uint16_t*)(void*)(g_l32_tss + 0x66) = 0x68;
    { uint64_t tb = (uint64_t)(uintptr_t)g_l32_tss; uint32_t tl = 0x67; uint8_t* d = g_l32_gdt + tssoff; d[0] = (uint8_t)tl; d[1] = (uint8_t)(tl >> 8); d[2] = (uint8_t)tb; d[3] = (uint8_t)(tb >> 8); d[4] = (uint8_t)(tb >> 16); d[5] = 0x89; d[6] = (uint8_t)((tl >> 16) & 0xF); d[7] = (uint8_t)(tb >> 24); d[8] = (uint8_t)(tb >> 32); d[9] = (uint8_t)(tb >> 40); d[10] = (uint8_t)(tb >> 48); d[11] = (uint8_t)(tb >> 56); d[12] = d[13] = d[14] = d[15] = 0; }
    g_l32_tsssel = (uint16_t)tssoff;
    uint16_t newglim = (uint16_t)(tssoff + 16 - 1); uint64_t newgbase = (uint64_t)(uintptr_t)g_l32_gdt;
    g_l32_newgdtr[0] = (uint8_t)newglim; g_l32_newgdtr[1] = (uint8_t)(newglim >> 8);
    for (int k = 0; k < 8; k++) g_l32_newgdtr[2 + k] = (uint8_t)(newgbase >> (k * 8));
    for (int k = 0; k < 256; k++) amni_sub_make_idt_gate(g_l32_idt + k * 16, (uint64_t)(uintptr_t)&amni_l32_isr_def, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 0 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_de, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 6 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_ud, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 8 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_df, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 10 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_ts, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 11 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_np, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 12 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_ss, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 13 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_gp, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 14 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_pf, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 16 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_mf, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 17 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_ac, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 7 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_nm, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 19 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_xf, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 0x80 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_int80, (uint16_t)cs64, 0x8E);
    for (int k = 0; k < 256; k++) g_l32_idt[k * 16 + 4] = 1;
    uint16_t newilim = (uint16_t)(256 * 16 - 1); uint64_t newibase = (uint64_t)(uintptr_t)g_l32_idt;
    g_l32_newidtr[0] = (uint8_t)newilim; g_l32_newidtr[1] = (uint8_t)(newilim >> 8);
    for (int k = 0; k < 8; k++) g_l32_newidtr[2 + k] = (uint8_t)(newibase >> (k * 8));
    uint8_t* s = low_stub_page; int p = 0;
    s[p++] = 0xB8; wr32le(s + p, sel32d); p += 4;
    s[p++] = 0x8E; s[p++] = 0xD8; s[p++] = 0x8E; s[p++] = 0xC0; s[p++] = 0x8E; s[p++] = 0xD0;
    if (g_l32_winhook) { static const uint8_t xt[9] = { 0x89, 0xC3, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xCD, 0x80 }; static const uint8_t ct[9] = { 0x89, 0xC3, 0xB8, 0x00, 0x00, 0x00, 0x58, 0xCD, 0x80 }; for (int k = 0; k < 9; k++) { s[64 + k] = xt[k]; s[80 + k] = ct[k]; } g_l32_stubaddr = low_stub_addr; g_l32_sel32c = sel32c; g_l32_cbdepth = 0; g_l32_isrframe = 0; wr32le((uint8_t*)(uintptr_t)sp, low_stub_addr + 64u); wr32le((uint8_t*)(uintptr_t)(sp + 4u), g_l32_winteb ? *(uint32_t*)(uintptr_t)(g_l32_winteb + 0x30u) : 0); }
    if (g_l32_winhook && g_l32_winteb) { uint32_t fo = gdtsz + 16u + (L32_TLS_SLOTS - 1u) * 8u; seg32_make_desc(g_l32_gdt + fo, g_l32_winteb, 0xFFFFF, SEG32_ACCESS_DATA, SEG32_FLAGS_32); s[p++] = 0xB8; wr32le(s + p, fo); p += 4; s[p++] = 0x8E; s[p++] = 0xE0; }
    s[p++] = 0xBC; wr32le(s + p, sp); p += 4;
    s[p++] = 0xB8; wr32le(s + p, (uint32_t)entry32); p += 4;
    s[p++] = 0xFF; s[p++] = 0xE0;
    wr32le(g_l32_farjmp, low_stub_addr); g_l32_farjmp[4] = (uint8_t)sel32c; g_l32_farjmp[5] = (uint8_t)(sel32c >> 8);
    g_l32_fault = 0; g_l32_code = 0;
    g_l32_procr3 = amni_sub_map_window(0x200000ull, 0x200000ull, 0x200000ull);
    __asm__ volatile("mov %%cr3,%0" : "=r"(g_l32_fwcr3));
    g_l32_imgbase = image_base; g_l32_imgsize = image_size; g_l32_stkbase = stack_base; g_l32_stksize = stack_size;
    g_l32_cur = -1; g_l32_threaded = 0; g_l32_forkidx = 0; g_l32_brk0 = 0; g_l32_brkc = 0; for (int i = 0; i < L32_NTHR; i++) g_l32t[i].used = 0;
    __asm__ volatile("mov %%ds,%0\n\t mov %%es,%1\n\t mov %%ss,%2\n\t" : "=m"(g_l32_savds), "=m"(g_l32_saves), "=m"(g_l32_savss) :: "memory");
    int jv = amni_setjmp(&g_l32_jmp);
    if (jv) { __asm__ volatile("movw g_l32_savds(%%rip),%%ax\n\t mov %%ax,%%ds\n\t movw g_l32_saves(%%rip),%%ax\n\t mov %%ax,%%es\n\t movw g_l32_savss(%%rip),%%ax\n\t mov %%ax,%%ss\n\t lgdt g_l32_oldgdtr(%%rip)\n\t lidt g_l32_oldidtr(%%rip)\n\t mov g_l32_fwcr3(%%rip),%%rax\n\t mov %%rax,%%cr3\n\t sti\n\t" ::: "rax", "memory"); return (jv == 1) ? g_l32_code : (-100 - g_l32_fault); }
    __asm__ volatile("cli\n\t sgdt g_l32_oldgdtr(%%rip)\n\t sidt g_l32_oldidtr(%%rip)\n\t mov %%cr0,%%rax\n\t and $-9,%%rax\n\t mov %%rax,%%cr0\n\t mov g_l32_procr3(%%rip),%%rax\n\t test %%rax,%%rax\n\t jz 8f\n\t mov %%rax,%%cr3\n\t 8:\n\t lgdt g_l32_newgdtr(%%rip)\n\t lidt g_l32_newidtr(%%rip)\n\t movw g_l32_tsssel(%%rip),%%ax\n\t ltr %%ax\n\t ljmp *g_l32_farjmp(%%rip)\n\t" ::: "rax", "memory");
    return 0;
}
