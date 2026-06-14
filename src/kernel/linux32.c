#include "amni_core/linux32.h"
#include "amni_core/seg32.h"
#include "amni_core/exec.h"
#include "amni_core/linuxabi.h"
#include <stdint.h>
extern void amni_sub_make_idt_gate(uint8_t* e, uint64_t handler, uint16_t sel, uint8_t type);
extern void amni_l32_isr_int80(void);
extern void amni_l32_isr_def(void);
amni_jmpbuf_t g_l32_jmp;
uint32_t g_l32_arg6;
int g_l32_code;
volatile int g_l32_fault;
uint8_t g_l32_oldgdtr[10], g_l32_oldidtr[10], g_l32_newgdtr[10], g_l32_newidtr[10], g_l32_farjmp[6];
uint16_t g_l32_savds, g_l32_saves, g_l32_savss;
uint8_t g_l32_gdt[4096] __attribute__((aligned(16)));
uint8_t g_l32_idt[4096] __attribute__((aligned(16)));
int amni_linux32_last_fault(void) { return g_l32_fault; }
static void wr32le(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t rd32le(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static int64_t l32_xlat(uint32_t nr) {
    switch (nr) {
        case 3: return 0; case 4: return 1; case 5: return 2; case 6: return 3;
        case 19: return 8; case 20: return 39; case 33: return 21; case 45: return 12;
        case 54: return 16; case 78: return 96; case 85: return 89; case 91: return 11;
        case 122: return 63; case 125: return 10; case 145: return 19; case 146: return 20;
        case 174: return 13; case 175: return 14; case 183: return 79; case 191: return 97;
        case 199: return 102; case 200: return 104; case 201: return 107; case 202: return 108;
        case 220: return 217; case 221: return 72; case 224: return 186; case 258: return 218;
        case 295: return 257; default: return -1;
    }
}
AMNI_SYSV int64_t l32_dispatch(uint32_t nr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5);
AMNI_SYSV int64_t l32_dispatch(uint32_t nr, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5) {
    uint32_t a6 = g_l32_arg6;
    if (nr == 1 || nr == 252) { g_l32_code = (int)a1; amni_longjmp(&g_l32_jmp, 1); return 0; }
    if (nr == 192) return amni_linux_dispatch(9, a1, a2, a3, a4, a5, (uint64_t)a6 * 4096ull);
    if (nr == 146 || nr == 145) { const uint8_t* iov = (const uint8_t*)(uintptr_t)a2; int64_t tot = 0; for (uint32_t i = 0; i < a3; i++) { uint32_t base = rd32le(iov + i * 8), len = rd32le(iov + i * 8 + 4); if (!len) continue; int64_t r = amni_linux_dispatch((nr == 146) ? 1 : 0, a1, base, len, 0, 0, 0); if (r < 0) { tot = tot ? tot : r; break; } tot += r; if ((uint32_t)r < len) break; } return tot; }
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
"mov %rsp, %rbx\n\t and $-16, %rsp\n\t"
"call l32_dispatch\n\t"
"mov %rbx, %rsp\n\t"
"mov %rax, 0(%rsp)\n\t"
"pop %rax\n\t pop %rbx\n\t pop %rcx\n\t pop %rdx\n\t pop %rsi\n\t pop %rdi\n\t pop %rbp\n\t"
"iretq\n"
".globl amni_l32_isr_def\n"
"amni_l32_isr_def:\n\t"
"movl $1, g_l32_fault(%rip)\n\t"
"lea g_l32_jmp(%rip), %rdi\n\t"
"mov $2, %esi\n\t"
"and $-16, %rsp\n\t"
"call amni_longjmp\n\t"
"ud2\n"
);
int amni_linux32_run(uint64_t entry32, uint64_t image_base, uint32_t image_size, uint64_t stack_base, uint32_t stack_size, uint8_t* low_stub_page, uint32_t low_stub_addr, const char* arg0) {
    (void)image_base; (void)image_size;
    uint8_t* sbase = (uint8_t*)(uintptr_t)stack_base;
    uint32_t base32 = (uint32_t)(uintptr_t)stack_base;
    uint32_t sp = (base32 + stack_size - 256) & ~15u;
    uint32_t str32 = sp + 128;
    uint32_t so = str32 - base32; const char* a = arg0 ? arg0 : "app"; int i = 0;
    for (; a[i] && i < 31; i++) sbase[so + i] = (uint8_t)a[i]; sbase[so + i] = 0;
    uint32_t o = sp - base32;
    wr32le(sbase + o + 0, 1); wr32le(sbase + o + 4, str32); wr32le(sbase + o + 8, 0); wr32le(sbase + o + 12, 0); wr32le(sbase + o + 16, 0); wr32le(sbase + o + 20, 0);
    uint16_t glim = 0; uint64_t gbase = 0; seg32_read_gdtr(&glim, &gbase);
    uint64_t cs64 = seg32_read_cs();
    uint32_t gdtsz = (uint32_t)glim + 1;
    for (uint32_t k = 0; k < gdtsz && k < 4080; k++) g_l32_gdt[k] = ((uint8_t*)(uintptr_t)gbase)[k];
    seg32_make_desc(g_l32_gdt + gdtsz, 0, 0xFFFFF, SEG32_ACCESS_CODE, SEG32_FLAGS_32);
    seg32_make_desc(g_l32_gdt + gdtsz + 8, 0, 0xFFFFF, SEG32_ACCESS_DATA, SEG32_FLAGS_32);
    uint16_t sel32c = (uint16_t)gdtsz, sel32d = (uint16_t)(gdtsz + 8);
    uint16_t newglim = (uint16_t)(gdtsz + 16 - 1); uint64_t newgbase = (uint64_t)(uintptr_t)g_l32_gdt;
    g_l32_newgdtr[0] = (uint8_t)newglim; g_l32_newgdtr[1] = (uint8_t)(newglim >> 8);
    for (int k = 0; k < 8; k++) g_l32_newgdtr[2 + k] = (uint8_t)(newgbase >> (k * 8));
    for (int k = 0; k < 256; k++) amni_sub_make_idt_gate(g_l32_idt + k * 16, (uint64_t)(uintptr_t)&amni_l32_isr_def, (uint16_t)cs64, 0x8E);
    amni_sub_make_idt_gate(g_l32_idt + 0x80 * 16, (uint64_t)(uintptr_t)&amni_l32_isr_int80, (uint16_t)cs64, 0x8E);
    uint16_t newilim = (uint16_t)(256 * 16 - 1); uint64_t newibase = (uint64_t)(uintptr_t)g_l32_idt;
    g_l32_newidtr[0] = (uint8_t)newilim; g_l32_newidtr[1] = (uint8_t)(newilim >> 8);
    for (int k = 0; k < 8; k++) g_l32_newidtr[2 + k] = (uint8_t)(newibase >> (k * 8));
    uint8_t* s = low_stub_page; int p = 0;
    s[p++] = 0xB8; wr32le(s + p, sel32d); p += 4;
    s[p++] = 0x8E; s[p++] = 0xD8; s[p++] = 0x8E; s[p++] = 0xC0; s[p++] = 0x8E; s[p++] = 0xD0;
    s[p++] = 0xBC; wr32le(s + p, sp); p += 4;
    s[p++] = 0xB8; wr32le(s + p, (uint32_t)entry32); p += 4;
    s[p++] = 0xFF; s[p++] = 0xE0;
    wr32le(g_l32_farjmp, low_stub_addr); g_l32_farjmp[4] = (uint8_t)sel32c; g_l32_farjmp[5] = (uint8_t)(sel32c >> 8);
    g_l32_fault = 0; g_l32_code = 0;
    __asm__ volatile("mov %%ds,%0\n\t mov %%es,%1\n\t mov %%ss,%2\n\t" : "=m"(g_l32_savds), "=m"(g_l32_saves), "=m"(g_l32_savss) :: "memory");
    int jv = amni_setjmp(&g_l32_jmp);
    if (jv) { __asm__ volatile("movw g_l32_savds(%%rip),%%ax\n\t mov %%ax,%%ds\n\t movw g_l32_saves(%%rip),%%ax\n\t mov %%ax,%%es\n\t movw g_l32_savss(%%rip),%%ax\n\t mov %%ax,%%ss\n\t lgdt g_l32_oldgdtr(%%rip)\n\t lidt g_l32_oldidtr(%%rip)\n\t sti\n\t" ::: "rax", "memory"); return (jv == 1) ? g_l32_code : (-100 - g_l32_fault); }
    __asm__ volatile("cli\n\t sgdt g_l32_oldgdtr(%%rip)\n\t sidt g_l32_oldidtr(%%rip)\n\t lgdt g_l32_newgdtr(%%rip)\n\t lidt g_l32_newidtr(%%rip)\n\t ljmp *g_l32_farjmp(%%rip)\n\t" ::: "memory");
    return 0;
}
