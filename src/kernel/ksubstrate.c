#include "amni_core/ksubstrate.h"
uint8_t g_sub_gdt[24] __attribute__((aligned(16)));
uint8_t g_sub_newgdtr[10];
uint8_t g_sub_oldgdtr[10];
uint64_t g_sub_cs_seen;
static void wr_desc(uint8_t* d, uint64_t v){ for(int i=0;i<8;i++)d[i]=(uint8_t)(v>>(i*8)); }
void amni_sub_build_gdt(uint8_t gdt[24]){
    wr_desc(gdt+0,0ull);
    wr_desc(gdt+8,0x00AF9A000000FFFFull);
    wr_desc(gdt+16,0x00CF92000000FFFFull);
}
int amni_sub_gdt_probe(uint64_t* cs_before, uint64_t* cs_during){
    uint64_t csb=0; __asm__ volatile("mov %%cs,%0":"=r"(csb));
    if(cs_before)*cs_before=csb;
    amni_sub_build_gdt(g_sub_gdt);
    __asm__ volatile("sgdt %0":"=m"(g_sub_oldgdtr));
    uint16_t lim=23; uint64_t base=(uint64_t)(uintptr_t)g_sub_gdt;
    g_sub_newgdtr[0]=(uint8_t)lim; g_sub_newgdtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newgdtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_cs_seen=0;
    __asm__ volatile(
        "cli\n\t"
        "lgdt g_sub_newgdtr(%%rip)\n\t"
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movq %%cs, %%rax\n\t"
        "movq %%rax, g_sub_cs_seen(%%rip)\n\t"
        "lgdt g_sub_oldgdtr(%%rip)\n\t"
        "pushq %[csb]\n\t"
        "leaq 2f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "2:\n\t"
        "sti\n\t"
        :
        : [csb] "r"(csb)
        : "rax","memory","cc");
    if(cs_during)*cs_during=g_sub_cs_seen;
    return (g_sub_cs_seen==0x08)?1:0;
}
uint8_t g_sub_idt[4096] __attribute__((aligned(16)));
uint8_t g_sub_newidtr[10];
uint8_t g_sub_oldidtr[10];
volatile uint32_t g_sub_trap_count;
volatile uint32_t g_sub_trap_vec;
void amni_sub_make_idt_gate(uint8_t* e, uint64_t handler, uint16_t sel, uint8_t type){
    e[0]=(uint8_t)handler; e[1]=(uint8_t)(handler>>8);
    e[2]=(uint8_t)sel; e[3]=(uint8_t)(sel>>8);
    e[4]=0; e[5]=type;
    e[6]=(uint8_t)(handler>>16); e[7]=(uint8_t)(handler>>24);
    for(int i=0;i<4;i++)e[8+i]=(uint8_t)(handler>>(32+i*8));
    e[12]=e[13]=e[14]=e[15]=0;
}
void amni_sub_isr_dispatch(uint32_t vec){ g_sub_trap_vec=vec; g_sub_trap_count++; }
volatile uint32_t g_sub_tick;
void amni_sub_timer_dispatch(void){ g_sub_tick++; }
extern void amni_sub_isr_bp(void);
extern void amni_sub_isr_def(void);
extern void amni_sub_isr_timer(void);
__asm__(
".text\n"
".globl amni_sub_isr_bp\n"
"amni_sub_isr_bp:\n\t"
"push %rbx\n\t push %rax\n\t push %rcx\n\t push %rdx\n\t push %r8\n\t push %r9\n\t push %r10\n\t push %r11\n\t"
"mov %rsp, %rbx\n\t and $-16, %rsp\n\t sub $32, %rsp\n\t mov $3, %ecx\n\t call amni_sub_isr_dispatch\n\t mov %rbx, %rsp\n\t"
"pop %r11\n\t pop %r10\n\t pop %r9\n\t pop %r8\n\t pop %rdx\n\t pop %rcx\n\t pop %rax\n\t pop %rbx\n\t iretq\n"
".globl amni_sub_isr_def\n"
"amni_sub_isr_def:\n\t"
"push %rbx\n\t push %rax\n\t push %rcx\n\t push %rdx\n\t push %r8\n\t push %r9\n\t push %r10\n\t push %r11\n\t"
"mov %rsp, %rbx\n\t and $-16, %rsp\n\t sub $32, %rsp\n\t mov $255, %ecx\n\t call amni_sub_isr_dispatch\n\t mov %rbx, %rsp\n\t"
"pop %r11\n\t pop %r10\n\t pop %r9\n\t pop %r8\n\t pop %rdx\n\t pop %rcx\n\t pop %rax\n\t pop %rbx\n\t iretq\n"
".globl amni_sub_isr_timer\n"
"amni_sub_isr_timer:\n\t"
"push %rbx\n\t push %rax\n\t push %rcx\n\t push %rdx\n\t push %r8\n\t push %r9\n\t push %r10\n\t push %r11\n\t"
"mov %rsp, %rbx\n\t and $-16, %rsp\n\t sub $32, %rsp\n\t call amni_sub_timer_dispatch\n\t mov %rbx, %rsp\n\t"
"mov $0x20, %al\n\t out %al, $0x20\n\t"
"pop %r11\n\t pop %r10\n\t pop %r9\n\t pop %r8\n\t pop %rdx\n\t pop %rcx\n\t pop %rax\n\t pop %rbx\n\t iretq\n"
);
static void build_our_idt(uint16_t sel){
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+0x20*16,(uint64_t)(uintptr_t)&amni_sub_isr_timer,sel,0x8E);
}
int amni_sub_idt_probe(uint32_t* trap_vec, uint32_t* trap_count){
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    build_our_idt(sel);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0;
    __asm__ volatile(
        "cli\n\t"
        "lidt g_sub_newidtr(%%rip)\n\t"
        "int3\n\t"
        "lidt g_sub_oldidtr(%%rip)\n\t"
        "sti\n\t"
        ::: "memory","cc");
    if(trap_vec)*trap_vec=g_sub_trap_vec;
    if(trap_count)*trap_count=g_sub_trap_count;
    return (g_sub_trap_count==1u&&g_sub_trap_vec==3u)?1:0;
}
static uint64_t g_sub_pml4[512] __attribute__((aligned(4096)));
static uint64_t g_sub_pdpt[512] __attribute__((aligned(4096)));
static uint64_t g_sub_pd[16][512] __attribute__((aligned(4096)));
uint64_t amni_sub_pte(uint64_t addr, uint64_t flags){ return (addr&0x000FFFFFFFFFF000ull)|flags; }
static uint8_t g_pf_buf[0x600000] __attribute__((aligned(4096)));
static uint8_t g_pf_pool[0x2000000] __attribute__((aligned(4096)));
static volatile uint64_t* g_pf_pd_ent=0; static volatile uint64_t g_pf_cr2=0; static volatile int g_pf_handled=0; static volatile uint64_t g_pf_newphys=0; static volatile int g_pf_mode=0; static volatile uint64_t g_pf_pool_base=0; static volatile int g_pf_next=0; static volatile int g_pf_copy_base=3;
static volatile uint64_t* g_pf_live_pte=0; static volatile uint64_t g_pf_live_copy=0; static uint64_t g_split_pt[512] __attribute__((aligned(4096)));
void amni_sub_pf_dispatch(void){ uint64_t cr2; __asm__ volatile("mov %%cr2,%0":"=r"(cr2)); g_sub_trap_vec=14; g_sub_trap_count++; g_pf_cr2=cr2; if(g_pf_mode==2){ if(g_pf_live_pte){ uint64_t cur=(*g_pf_live_pte)&0x000FFFFFFFFFF000ull, nc=g_pf_live_copy; for(uint64_t o=0;o<0x1000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(nc+o)=*(volatile uint64_t*)(uintptr_t)(cur+o); *g_pf_live_pte=amni_sub_pte(nc,1ull|2ull); __asm__ volatile("invlpg (%0)"::"r"(cr2):"memory"); g_pf_handled++; } return; } if(g_pf_mode==1){ uint64_t wi=(cr2>>30)&0x1FFull, wj=(cr2>>21)&0x1FFull; volatile uint64_t* ent=(volatile uint64_t*)&g_sub_pd[wi][wj]; uint64_t orig=(*ent)&0x000FFFFFFFE00000ull; uint64_t np=g_pf_pool_base+(uint64_t)(g_pf_copy_base+g_pf_next)*0x200000ull; g_pf_next++; for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(np+o)=*(volatile uint64_t*)(uintptr_t)(orig+o); *ent=amni_sub_pte(np,1ull|2ull|0x80ull); __asm__ volatile("invlpg (%0)"::"r"(cr2):"memory"); g_pf_handled++; return; } if(g_pf_pd_ent){ *g_pf_pd_ent=amni_sub_pte(g_pf_newphys,1ull|2ull|0x80ull); __asm__ volatile("invlpg (%0)"::"r"(cr2):"memory"); g_pf_handled++; } }
extern void amni_sub_isr_pf(void);
__asm__(
".text\n"
".globl amni_sub_isr_pf\n"
"amni_sub_isr_pf:\n\t"
"push %rbx\n\t push %rax\n\t push %rcx\n\t push %rdx\n\t push %r8\n\t push %r9\n\t push %r10\n\t push %r11\n\t"
"mov %rsp, %rbx\n\t and $-16, %rsp\n\t sub $32, %rsp\n\t call amni_sub_pf_dispatch\n\t mov %rbx, %rsp\n\t"
"pop %r11\n\t pop %r10\n\t pop %r9\n\t pop %r8\n\t pop %rdx\n\t pop %rcx\n\t pop %rax\n\t pop %rbx\n\t"
"add $8, %rsp\n\t iretq\n"
);
int amni_sub_cowfault_probe(uint32_t* trap_vec, uint64_t* cr2out){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t va=0x40000000ull;
    uint64_t pp=((uint64_t)(uintptr_t)g_pf_buf+0x1FFFFFull)&~0x1FFFFFull, cp=pp+0x200000ull;
    if((pp&0x1FFFFFull)||(cp&0x1FFFFFull))return -2;
    for(uint64_t o=0;o<0x200000ull;o+=8){*(volatile uint64_t*)(uintptr_t)(pp+o)=0;*(volatile uint64_t*)(uintptr_t)(cp+o)=0;}
    *(volatile uint64_t*)(uintptr_t)(pp+8)=0x1717171717171717ull;
    uint64_t wi=(va>>30)&0x1FF, wj=(va>>21)&0x1FF;
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); uint64_t tgt=(i==wi&&j==wj)?pp:v; uint64_t fl=(i==wi&&j==wj)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(cp+o)=*(volatile uint64_t*)(uintptr_t)(pp+o);
    g_pf_pd_ent=(volatile uint64_t*)&g_sub_pd[wi][wj]; g_pf_newphys=cp; g_pf_mode=0;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    volatile uint64_t* pv=(volatile uint64_t*)(uintptr_t)va;
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    *pv=0xC0FFEE17ull;
    uint64_t rb=*pv;
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(cr2out)*cr2out=g_pf_cr2;
    return (g_sub_trap_count==1u&&g_sub_trap_vec==14u&&g_pf_handled==1&&rb==0xC0FFEE17ull&&*(volatile uint64_t*)(uintptr_t)cp==0xC0FFEE17ull&&*(volatile uint64_t*)(uintptr_t)(cp+8)==0x1717171717171717ull&&*(volatile uint64_t*)(uintptr_t)pp==0ull)?1:0;
}
int amni_sub_cowfaultn_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t va[3]={0x40000000ull,0x80000000ull,0xC0000000ull};
    uint64_t orig[3]={pbase,pbase+0x200000ull,pbase+0x400000ull};
    uint64_t pat[3]={0x1010101010101011ull,0x1010101010101012ull,0x1010101010101013ull};
    uint64_t sen[3]={0xC0DE0001ull,0xC0DE0002ull,0xC0DE0003ull};
    for(int k=0;k<3;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig[k]+o)=0; *(volatile uint64_t*)(uintptr_t)(orig[k]+8)=pat[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); int hit=-1; for(int k=0;k<3;k++)if(((va[k]>>30)&0x1FF)==i&&((va[k]>>21)&0x1FF)==j)hit=k; uint64_t tgt=(hit>=0)?orig[hit]:v; uint64_t fl=(hit>=0)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=3;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    volatile uint64_t* v0=(volatile uint64_t*)(uintptr_t)va[0]; volatile uint64_t* v1=(volatile uint64_t*)(uintptr_t)va[1]; volatile uint64_t* v2=(volatile uint64_t*)(uintptr_t)va[2];
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    *v0=sen[0]; uint64_t r0=*v0; *v1=sen[1]; uint64_t r1=*v1; *v2=sen[2]; uint64_t r2=*v2;
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==3u&&g_sub_trap_vec==14u&&g_pf_handled==3&&g_pf_next==3);
    ok=ok&&(r0==sen[0]&&r1==sen[1]&&r2==sen[2]);
    for(int k=0;k<3;k++){ uint64_t cpk=pbase+(uint64_t)(3+k)*0x200000ull; ok=ok&&(*(volatile uint64_t*)(uintptr_t)cpk==sen[k])&&(*(volatile uint64_t*)(uintptr_t)(cpk+8)==pat[k])&&(*(volatile uint64_t*)(uintptr_t)orig[k]==0ull)&&(*(volatile uint64_t*)(uintptr_t)(orig[k]+8)==pat[k]); }
    return ok?1:0;
}
int amni_sub_nodecow_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t va[4]={0x40000000ull,0x40200000ull,0x40400000ull,0x40600000ull};
    uint64_t orig[4]={pbase,pbase+0x200000ull,pbase+0x400000ull,pbase+0x600000ull};
    uint64_t pv[4]={0xA5A5000000000011ull,0xA5A5000000000012ull,0xA5A5000000000013ull,0xA5A5000000000014ull};
    int wr[4]={1,0,1,0}; uint64_t sen[4]={0xC0DEF00D00000011ull,0,0xC0DEF00D00000013ull,0};
    for(int k=0;k<4;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig[k]+o)=0; *(volatile uint64_t*)(uintptr_t)orig[k]=pv[k]; *(volatile uint64_t*)(uintptr_t)(orig[k]+8)=pv[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); int hit=-1; for(int k=0;k<4;k++)if(((va[k]>>30)&0x1FF)==i&&((va[k]>>21)&0x1FF)==j)hit=k; uint64_t tgt=(hit>=0)?orig[hit]:v; uint64_t fl=(hit>=0)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=4;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    volatile uint64_t* w0=(volatile uint64_t*)(uintptr_t)va[0]; volatile uint64_t* w1=(volatile uint64_t*)(uintptr_t)va[1]; volatile uint64_t* w2=(volatile uint64_t*)(uintptr_t)va[2]; volatile uint64_t* w3=(volatile uint64_t*)(uintptr_t)va[3];
    uint64_t rd0,rd1,rd2,rd3;
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    *w0=sen[0]; rd0=*w0; rd1=*w1; *w2=sen[2]; rd2=*w2; rd3=*w3;
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    uint64_t rd[4]={rd0,rd1,rd2,rd3};
    int ok=(g_sub_trap_count==2u&&g_sub_trap_vec==14u&&g_pf_handled==2&&g_pf_next==2);
    for(int k=0;k<4;k++){ uint64_t entphys=g_sub_pd[(va[k]>>30)&0x1FF][(va[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok = wr[k] ? ok&&(rd[k]==sen[k])&&(*(volatile uint64_t*)(uintptr_t)orig[k]==pv[k])&&(entphys!=orig[k])&&(*(volatile uint64_t*)(uintptr_t)entphys==sen[k])&&(*(volatile uint64_t*)(uintptr_t)(entphys+8)==pv[k]) : ok&&(rd[k]==pv[k])&&(entphys==orig[k])&&(*(volatile uint64_t*)(uintptr_t)orig[k]==pv[k]); }
    return ok?1:0;
}
int amni_sub_noderegions_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t cva[5]={0x40000000ull,0x40200000ull,0x40400000ull,0x40600000ull,0x40800000ull};
    uint64_t hva[3]={0x40A00000ull,0x40C00000ull,0x40E00000ull};
    uint64_t gva=0x41000000ull;
    uint64_t cphys[5]={pbase,pbase+0x200000ull,pbase+0x400000ull,pbase+0x600000ull,pbase+0x800000ull};
    uint64_t hphys[3]={pbase+0xA00000ull,pbase+0xC00000ull,pbase+0xE00000ull};
    uint64_t cv[5]={0xC0DE0000000000A1ull,0xC0DE0000000000A2ull,0xC0DE0000000000A3ull,0xC0DE0000000000A4ull,0xC0DE0000000000A5ull};
    uint64_t hv[3]={0x4EA9000000000051ull,0x4EA9000000000052ull,0x4EA9000000000053ull};
    int hwr[3]={1,0,1}; uint64_t hsen[3]={0x5EED000000000071ull,0,0x5EED000000000073ull};
    for(int k=0;k<5;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(cphys[k]+o)=0; *(volatile uint64_t*)(uintptr_t)cphys[k]=cv[k]; *(volatile uint64_t*)(uintptr_t)(cphys[k]+8)=cv[k]; }
    for(int k=0;k<3;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(hphys[k]+o)=0; *(volatile uint64_t*)(uintptr_t)hphys[k]=hv[k]; *(volatile uint64_t*)(uintptr_t)(hphys[k]+8)=hv[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); g_sub_pd[i][j]=amni_sub_pte(v,P|RW|PS); } }
    for(int k=0;k<5;k++)g_sub_pd[(cva[k]>>30)&0x1FF][(cva[k]>>21)&0x1FF]=amni_sub_pte(cphys[k],P|PS);
    for(int k=0;k<3;k++)g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]=amni_sub_pte(hphys[k],P|PS);
    g_sub_pd[(gva>>30)&0x1FF][(gva>>21)&0x1FF]=0ull;
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=8;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    uint64_t crd[5],hrd[3];
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    for(int k=0;k<5;k++)crd[k]=*(volatile uint64_t*)(uintptr_t)cva[k];
    for(int k=0;k<3;k++){ if(hwr[k])*(volatile uint64_t*)(uintptr_t)hva[k]=hsen[k]; hrd[k]=*(volatile uint64_t*)(uintptr_t)hva[k]; }
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==2u&&g_sub_trap_vec==14u&&g_pf_handled==2&&g_pf_next==2);
    for(int k=0;k<5;k++){ uint64_t cep=g_sub_pd[(cva[k]>>30)&0x1FF][(cva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok=ok&&(crd[k]==cv[k])&&(cep==cphys[k])&&(*(volatile uint64_t*)(uintptr_t)cphys[k]==cv[k]); }
    for(int k=0;k<3;k++){ uint64_t hep=g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok = hwr[k] ? ok&&(hrd[k]==hsen[k])&&(*(volatile uint64_t*)(uintptr_t)hphys[k]==hv[k])&&(hep!=hphys[k])&&(*(volatile uint64_t*)(uintptr_t)hep==hsen[k])&&(*(volatile uint64_t*)(uintptr_t)(hep+8)==hv[k]) : ok&&(hrd[k]==hv[k])&&(hep==hphys[k])&&(*(volatile uint64_t*)(uintptr_t)hphys[k]==hv[k]); }
    ok=ok&&(g_sub_pd[(gva>>30)&0x1FF][(gva>>21)&0x1FF]==0ull);
    return ok?1:0;
}
int amni_sub_livecow_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t va[4]={0x40000000ull,0x40200000ull,0x40400000ull,0x40600000ull};
    uint64_t orig[4]={pbase,pbase+0x200000ull,pbase+0x400000ull,pbase+0x600000ull};
    uint64_t pat[4]={0xB10C0000000000A1ull,0xB10C0000000000A2ull,0xB10C0000000000A3ull,0xB10C0000000000A4ull};
    for(int k=0;k<4;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig[k]+o)=0; *(volatile uint64_t*)(uintptr_t)(orig[k]+8)=pat[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); int hit=-1; for(int k=0;k<4;k++)if(((va[k]>>30)&0x1FF)==i&&((va[k]>>21)&0x1FF)==j)hit=k; uint64_t tgt=(hit>=0)?orig[hit]:v; uint64_t fl=(hit>=0)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=4;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    uint8_t idtr[10]; __asm__ volatile("sidt %0":"=m"(idtr));
    uint64_t idtbase=*(uint64_t*)(void*)(idtr+2);
    uint8_t* e14=(uint8_t*)(uintptr_t)(idtbase+14ull*16ull);
    uint8_t old14[16];
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    int kdone=0;
    __asm__ volatile("cli":::"memory");
    for(int i=0;i<16;i++)old14[i]=e14[i];
    amni_sub_make_idt_gate(e14,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("mov %1,%%cr0\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    for(int k=0;k<4;k++){ *(volatile uint64_t*)(uintptr_t)va[k]=0xC0FFEE00ull+(uint64_t)k; kdone++; }
    __asm__ volatile("mov %0,%%cr3\n\t mov %1,%%cr0\n\t"::"r"(saved),"r"(cr0):"memory");
    for(int i=0;i<16;i++)e14[i]=old14[i];
    __asm__ volatile("sti":::"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==4u&&g_sub_trap_vec==14u&&g_pf_handled==4&&g_pf_next==4&&kdone==4);
    for(int k=0;k<4;k++){ uint64_t cpk=pbase+(uint64_t)(4+k)*0x200000ull; ok=ok&&(*(volatile uint64_t*)(uintptr_t)cpk==(0xC0FFEE00ull+(uint64_t)k))&&(*(volatile uint64_t*)(uintptr_t)(cpk+8)==pat[k])&&(*(volatile uint64_t*)(uintptr_t)orig[k]==0ull); }
    return ok?1:0;
}
int amni_sub_livecow2_probe(uint32_t* trap_vec, int* leaf_out){
    const uint64_t P=1ull,RW=2ull,PM=0x000FFFFFFFFFF000ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t blk=pbase, tva=blk+0x10000ull, tpidx=16ull, copy=pbase+0x800000ull;
    for(uint64_t o=0;o<0x1000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(tva+o)=0;
    *(volatile uint64_t*)(uintptr_t)tva=0xABCD17ull; *(volatile uint64_t*)(uintptr_t)(tva+8)=0x1717171717171717ull;
    uint64_t cr3v; __asm__ volatile("mov %%cr3,%0":"=r"(cr3v));
    uint64_t* pml4=(uint64_t*)(uintptr_t)(cr3v&PM); uint64_t pml4e=pml4[(tva>>39)&0x1FF]; if(!(pml4e&1ull)){if(leaf_out)*leaf_out=0;return -4;}
    uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4e&PM); uint64_t pdpte=pdpt[(tva>>30)&0x1FF]; if(!(pdpte&1ull)){if(leaf_out)*leaf_out=0;return -5;}
    if(pdpte&0x80ull){if(leaf_out)*leaf_out=1;return -6;}
    uint64_t* pd=(uint64_t*)(uintptr_t)(pdpte&PM); volatile uint64_t* pde=(volatile uint64_t*)&pd[(tva>>21)&0x1FF]; uint64_t old_pde=*pde;
    if(!(old_pde&0x80ull)){if(leaf_out)*leaf_out=3;return -7;}
    if(leaf_out)*leaf_out=2;
    uint64_t base_flags=(old_pde&0xFFFull)&~0x80ull;
    for(int i=0;i<512;i++)g_split_pt[i]=amni_sub_pte(blk+(uint64_t)i*0x1000ull, base_flags|P|RW);
    g_split_pt[tpidx]=amni_sub_pte(blk+tpidx*0x1000ull, (base_flags|P)&~RW);
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    uint8_t idtr[10]; __asm__ volatile("sidt %0":"=m"(idtr)); uint64_t idtbase=*(uint64_t*)(void*)(idtr+2); uint8_t* e14=(uint8_t*)(uintptr_t)(idtbase+14ull*16ull); uint8_t old14[16];
    g_pf_mode=2; g_pf_live_pte=&g_split_pt[tpidx]; g_pf_live_copy=copy; g_pf_handled=0; g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_cr2=0;
    uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); uint64_t cr0wp=cr0|(1ull<<16);
    uint64_t splitpde=amni_sub_pte((uint64_t)(uintptr_t)g_split_pt, P|RW); uint64_t rb;
    __asm__ volatile("cli":::"memory");
    for(int i=0;i<16;i++)old14[i]=e14[i]; amni_sub_make_idt_gate(e14,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    *pde=splitpde; __asm__ volatile("invlpg (%0)"::"r"(tva):"memory");
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0wp):"memory");
    *(volatile uint64_t*)(uintptr_t)tva=0xC0FFEE17ull; rb=*(volatile uint64_t*)(uintptr_t)tva;
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    *pde=old_pde; __asm__ volatile("invlpg (%0)"::"r"(tva):"memory");
    for(int i=0;i<16;i++)e14[i]=old14[i];
    __asm__ volatile("sti":::"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec;
    int ok=(g_sub_trap_count==1u&&g_sub_trap_vec==14u&&g_pf_handled==1&&rb==0xC0FFEE17ull&&*(volatile uint64_t*)(uintptr_t)copy==0xC0FFEE17ull&&*(volatile uint64_t*)(uintptr_t)(copy+8)==0x1717171717171717ull&&*(volatile uint64_t*)(uintptr_t)(blk+tpidx*0x1000ull)==0xABCD17ull);
    return ok?1:0;
}
int amni_sub_forkcow4k_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t blk=pbase, tpidx=16ull, orig4k=blk+tpidx*0x1000ull, copy4k=pbase+0x800000ull, cva=0x40000000ull+tpidx*0x1000ull, V0=0x4B0000000000017ull, pat=0x1717171717171717ull, Vc=0xC0FFEE4Bull;
    for(uint64_t o=0;o<0x1000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig4k+o)=0;
    *(volatile uint64_t*)(uintptr_t)orig4k=V0; *(volatile uint64_t*)(uintptr_t)(orig4k+8)=pat;
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); g_sub_pd[i][j]=amni_sub_pte(v,P|RW|PS); } }
    for(int i=0;i<512;i++)g_split_pt[i]=amni_sub_pte(blk+(uint64_t)i*0x1000ull,P|RW);
    g_split_pt[tpidx]=amni_sub_pte(orig4k,P);
    g_sub_pd[1][0]=amni_sub_pte((uint64_t)(uintptr_t)g_split_pt,P|RW);
    g_pf_mode=2; g_pf_live_pte=&g_split_pt[tpidx]; g_pf_live_copy=copy4k; g_pf_handled=0;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), childcr3=(uint64_t)(uintptr_t)g_sub_pml4; uint64_t cread;
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(childcr3),"r"(cr0wp):"memory");
    *(volatile uint64_t*)(uintptr_t)cva=Vc; cread=*(volatile uint64_t*)(uintptr_t)cva;
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    uint64_t pread=*(volatile uint64_t*)(uintptr_t)orig4k;
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    uint64_t lep=(*g_pf_live_pte)&0x000FFFFFFFFFF000ull;
    int ok=(g_sub_trap_count==1u&&g_sub_trap_vec==14u&&g_pf_handled==1&&cread==Vc&&pread==V0&&*(volatile uint64_t*)(uintptr_t)copy4k==Vc&&*(volatile uint64_t*)(uintptr_t)(copy4k+8)==pat&&lep!=orig4k&&*(volatile uint64_t*)(uintptr_t)orig4k==V0);
    return ok?1:0;
}
int amni_sub_forkcowlazyn_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t cva[4]={0x40000000ull,0x40200000ull,0x40400000ull,0x40600000ull};
    uint64_t orig[4]={pbase,pbase+0x200000ull,pbase+0x400000ull,pbase+0x600000ull};
    uint64_t v0[4]={0x9A9E000000000061ull,0x9A9E000000000062ull,0x9A9E000000000063ull,0x9A9E000000000064ull};
    int wr[4]={1,0,1,0}; uint64_t vc[4]={0xC0FFEE0000000071ull,0,0xC0FFEE0000000073ull,0};
    for(int k=0;k<4;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig[k]+o)=0; *(volatile uint64_t*)(uintptr_t)orig[k]=v0[k]; *(volatile uint64_t*)(uintptr_t)(orig[k]+8)=v0[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); int hit=-1; for(int k=0;k<4;k++)if(((cva[k]>>30)&0x1FF)==i&&((cva[k]>>21)&0x1FF)==j)hit=k; uint64_t tgt=(hit>=0)?orig[hit]:v; uint64_t fl=(hit>=0)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=4;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), childcr3=(uint64_t)(uintptr_t)g_sub_pml4; uint64_t cr[4];
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(childcr3),"r"(cr0wp):"memory");
    for(int k=0;k<4;k++){ if(wr[k])*(volatile uint64_t*)(uintptr_t)cva[k]=vc[k]; cr[k]=*(volatile uint64_t*)(uintptr_t)cva[k]; }
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    uint64_t pr[4]; for(int k=0;k<4;k++)pr[k]=*(volatile uint64_t*)(uintptr_t)orig[k];
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==2u&&g_sub_trap_vec==14u&&g_pf_handled==2&&g_pf_next==2);
    for(int k=0;k<4;k++){ ok=ok&&(pr[k]==v0[k])&&(*(volatile uint64_t*)(uintptr_t)orig[k]==v0[k]); uint64_t cep=g_sub_pd[(cva[k]>>30)&0x1FF][(cva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok = wr[k] ? ok&&(cr[k]==vc[k])&&(cep!=orig[k])&&(*(volatile uint64_t*)(uintptr_t)cep==vc[k]) : ok&&(cr[k]==v0[k])&&(cep==orig[k]); }
    return ok?1:0;
}
int amni_sub_forkcowlazy_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t orig=pbase, cva=0x40000000ull, pat=0x1717171717171717ull, V0=0x9A9E000000000017ull, Vc=0xC0FFEE17ull;
    for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(orig+o)=0;
    *(volatile uint64_t*)(uintptr_t)orig=V0; *(volatile uint64_t*)(uintptr_t)(orig+8)=pat;
    uint64_t wi=(cva>>30)&0x1FF, wj=(cva>>21)&0x1FF;
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); uint64_t tgt=(i==wi&&j==wj)?orig:v; uint64_t fl=(i==wi&&j==wj)?(P|PS):(P|RW|PS); g_sub_pd[i][j]=amni_sub_pte(tgt,fl); } }
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=2;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), childcr3=(uint64_t)(uintptr_t)g_sub_pml4; uint64_t cread;
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(childcr3),"r"(cr0wp):"memory");
    *(volatile uint64_t*)(uintptr_t)cva=Vc; cread=*(volatile uint64_t*)(uintptr_t)cva;
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    uint64_t pread=*(volatile uint64_t*)(uintptr_t)orig;
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    uint64_t cpk=pbase+(uint64_t)2*0x200000ull;
    int ok=(g_sub_trap_count==1u&&g_sub_trap_vec==14u&&g_pf_handled==1&&cread==Vc&&pread==V0&&*(volatile uint64_t*)(uintptr_t)cpk==Vc&&*(volatile uint64_t*)(uintptr_t)(cpk+8)==pat&&*(volatile uint64_t*)(uintptr_t)orig==V0);
    return ok?1:0;
}
__attribute__((weak)) void amni_efi_get_sourced(uint64_t* ib, uint64_t* isz, uint64_t* stk, uint64_t* mlo, uint64_t* mhi){
    if(ib)*ib=0; if(isz)*isz=0; if(stk)*stk=0; if(mlo)*mlo=0; if(mhi)*mhi=0;
}
int amni_sub_noderealfork_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t ib=0,isz=0,stk=0,mlo=0,mhi=0; amni_efi_get_sourced(&ib,&isz,&stk,&mlo,&mhi);
    if(!ib||!isz)return -3;
    uint64_t base_al=ib&~0x1FFFFFull;
    uint64_t img[3]={base_al,base_al+0x200000ull,base_al+0x400000ull};
    uint64_t kref[3]={*(volatile uint64_t*)(uintptr_t)img[0],*(volatile uint64_t*)(uintptr_t)img[1],*(volatile uint64_t*)(uintptr_t)img[2]};
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t hva[2]={0x80000000ull,0x80200000ull}, horig[2]={pbase,pbase+0x200000ull}, hv0[2]={0x9A9E000000000081ull,0x9A9E000000000082ull}, hvc[2]={0xC0FFEE0000000091ull,0xC0FFEE0000000092ull};
    uint64_t iva[3]={0x40000000ull,0x40200000ull,0x40400000ull};
    for(int k=0;k<2;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(horig[k]+o)=0; *(volatile uint64_t*)(uintptr_t)horig[k]=hv0[k]; *(volatile uint64_t*)(uintptr_t)(horig[k]+8)=hv0[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); g_sub_pd[i][j]=amni_sub_pte(v,P|RW|PS); } }
    for(int k=0;k<3;k++)g_sub_pd[(iva[k]>>30)&0x1FF][(iva[k]>>21)&0x1FF]=amni_sub_pte(img[k],P|PS);
    for(int k=0;k<2;k++)g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]=amni_sub_pte(horig[k],P|PS);
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=2;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), childcr3=(uint64_t)(uintptr_t)g_sub_pml4; uint64_t ci[3],hr[2];
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(childcr3),"r"(cr0wp):"memory");
    for(int k=0;k<3;k++)ci[k]=*(volatile uint64_t*)(uintptr_t)iva[k];
    for(int k=0;k<2;k++){ *(volatile uint64_t*)(uintptr_t)hva[k]=hvc[k]; hr[k]=*(volatile uint64_t*)(uintptr_t)hva[k]; }
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    uint64_t pimg[3],porig[2]; for(int k=0;k<3;k++)pimg[k]=*(volatile uint64_t*)(uintptr_t)img[k]; for(int k=0;k<2;k++)porig[k]=*(volatile uint64_t*)(uintptr_t)horig[k];
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==2u&&g_sub_trap_vec==14u&&g_pf_handled==2&&g_pf_next==2);
    for(int k=0;k<3;k++){ uint64_t iep=g_sub_pd[(iva[k]>>30)&0x1FF][(iva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok=ok&&(ci[k]==kref[k])&&(iep==img[k])&&(pimg[k]==kref[k]); }
    for(int k=0;k<2;k++){ uint64_t hep=g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok=ok&&(hr[k]==hvc[k])&&(hep!=horig[k])&&(*(volatile uint64_t*)(uintptr_t)hep==hvc[k])&&(porig[k]==hv0[k]); }
    return ok?1:0;
}
int amni_sub_noderealcow_probe(uint32_t* trap_vec, int* nhandled){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    uint64_t ib=0,isz=0,stk=0,mlo=0,mhi=0; amni_efi_get_sourced(&ib,&isz,&stk,&mlo,&mhi);
    if(!ib||!isz)return -3;
    uint64_t base_al=ib&~0x1FFFFFull, off=ib&0x1FFFFFull;
    uint64_t kref=*(volatile uint64_t*)(uintptr_t)ib;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    if(pbase&0x1FFFFFull)return -2;
    uint64_t iva=0x40000000ull;
    uint64_t hva[2]={0x80000000ull,0x80200000ull};
    uint64_t hphys[2]={pbase,pbase+0x200000ull};
    uint64_t hv[2]={0x4EA9000000000061ull,0x4EA9000000000062ull};
    uint64_t hsen[2]={0x5EED000000000091ull,0x5EED000000000092ull};
    for(int k=0;k<2;k++){ for(uint64_t o=0;o<0x200000ull;o+=8)*(volatile uint64_t*)(uintptr_t)(hphys[k]+o)=0; *(volatile uint64_t*)(uintptr_t)hphys[k]=hv[k]; *(volatile uint64_t*)(uintptr_t)(hphys[k]+8)=hv[k]; }
    for(int i=0;i<512;i++)g_sub_pml4[i]=0; g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); g_sub_pd[i][j]=amni_sub_pte(v,P|RW|PS); } }
    g_sub_pd[(iva>>30)&0x1FF][(iva>>21)&0x1FF]=amni_sub_pte(base_al,P|PS);
    for(int k=0;k<2;k++)g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]=amni_sub_pte(hphys[k],P|PS);
    g_pf_mode=1; g_pf_pool_base=pbase; g_pf_next=0; g_pf_pd_ent=0; g_pf_copy_base=2;
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    for(int i=0;i<256;i++)amni_sub_make_idt_gate(g_sub_idt+i*16,(uint64_t)(uintptr_t)&amni_sub_isr_def,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+3*16,(uint64_t)(uintptr_t)&amni_sub_isr_bp,sel,0x8E);
    amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_isr_pf,sel,0x8E);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    g_sub_trap_count=0; g_sub_trap_vec=0; g_pf_handled=0; g_pf_cr2=0;
    uint64_t saved=0,cr0=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved)); __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    uint64_t cr0wp=cr0|(1ull<<16), testcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    uint64_t ciref,hr0,hr1;
    __asm__ volatile("cli\n\t mov %1,%%cr0\n\t lidt g_sub_newidtr(%%rip)\n\t mov %0,%%cr3\n\t"::"r"(testcr3),"r"(cr0wp):"memory");
    ciref=*(volatile uint64_t*)(uintptr_t)(iva+off);
    *(volatile uint64_t*)(uintptr_t)hva[0]=hsen[0]; hr0=*(volatile uint64_t*)(uintptr_t)hva[0];
    *(volatile uint64_t*)(uintptr_t)hva[1]=hsen[1]; hr1=*(volatile uint64_t*)(uintptr_t)hva[1];
    __asm__ volatile("mov %0,%%cr3\n\t lidt g_sub_oldidtr(%%rip)\n\t mov %1,%%cr0\n\t sti\n\t"::"r"(saved),"r"(cr0):"memory");
    if(trap_vec)*trap_vec=g_sub_trap_vec; if(nhandled)*nhandled=g_pf_handled;
    int ok=(g_sub_trap_count==2u&&g_sub_trap_vec==14u&&g_pf_handled==2&&g_pf_next==2);
    ok=ok&&(ciref==kref);
    uint64_t iep=g_sub_pd[(iva>>30)&0x1FF][(iva>>21)&0x1FF]&0x000FFFFFFFE00000ull;
    ok=ok&&(iep==base_al);
    uint64_t hr[2]={hr0,hr1};
    for(int k=0;k<2;k++){ uint64_t hep=g_sub_pd[(hva[k]>>30)&0x1FF][(hva[k]>>21)&0x1FF]&0x000FFFFFFFE00000ull; ok=ok&&(hr[k]==hsen[k])&&(*(volatile uint64_t*)(uintptr_t)hphys[k]==hv[k])&&(hep!=hphys[k])&&(*(volatile uint64_t*)(uintptr_t)hep==hsen[k]); }
    return ok?1:0;
}
static int cpuid_has_1gib(void){
    uint32_t a,b,c,d;
    __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000001u),"c"(0u));
    (void)a;(void)b;(void)c;
    return (int)((d>>26)&1u);
}
static int amni_sub_build_paging(void){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    for(int i=0;i<512;i++)g_sub_pml4[i]=0;
    g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    int gib=cpuid_has_1gib();
    if(gib){
        for(int i=0;i<512;i++)g_sub_pdpt[i]=amni_sub_pte((uint64_t)i<<30,P|RW|PS);
    }else{
        for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
        for(int i=0;i<16;i++){
            g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW);
            for(int j=0;j<512;j++)g_sub_pd[i][j]=amni_sub_pte(((uint64_t)i<<30)|((uint64_t)j<<21),P|RW|PS);
        }
    }
    return gib;
}
int amni_sub_paging_probe(uint64_t* our_cr3, int* using_1gib, uint64_t fb_base){
    int gib=amni_sub_build_paging();
    if(using_1gib)*using_1gib=gib;
    uint64_t ourcr3=(uint64_t)(uintptr_t)g_sub_pml4;
    if(our_cr3)*our_cr3=ourcr3;
    uint64_t saved=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    volatile uint32_t testvar=0; uint32_t readback=0; volatile uint8_t fbbyte=0;
    __asm__ volatile("cli\n\tmov %0,%%cr3\n\t"::"r"(ourcr3):"memory");
    testvar=0xA5A5A5A5u;
    readback=testvar;
    if(fb_base)fbbyte=*(volatile uint8_t*)(uintptr_t)fb_base;
    __asm__ volatile("mov %0,%%cr3\n\tsti\n\t"::"r"(saved):"memory");
    (void)fbbyte;
    return (readback==0xA5A5A5A5u)?1:0;
}
int amni_sub_map_window_probe(uint64_t vaddr, uint64_t phys){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    if((vaddr&0x1FFFFFull)||(phys&0x1FFFFFull))return -2;
    uint64_t wi=(vaddr>>30)&0x1FF, wj=(vaddr>>21)&0x1FF;
    if(wi>=16)return -3;
    for(int i=0;i<512;i++)g_sub_pml4[i]=0;
    g_sub_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pdpt,P|RW);
    for(int i=0;i<512;i++)g_sub_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){
        g_sub_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_sub_pd[i],P|RW);
        for(uint64_t j=0;j<512;j++){
            uint64_t v=(i<<30)|(j<<21);
            uint64_t tgt=(i==wi&&j==wj)?phys:v;
            g_sub_pd[i][j]=amni_sub_pte(tgt,P|RW|PS);
        }
    }
    uint64_t newcr3=(uint64_t)(uintptr_t)g_sub_pml4, saved=0;
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    volatile uint32_t* pv=(volatile uint32_t*)(uintptr_t)vaddr;
    volatile uint32_t* pp=(volatile uint32_t*)(uintptr_t)phys;
    __asm__ volatile("cli\n\tmov %0,%%cr3\n\t"::"r"(newcr3):"memory");
    *pv=0xCAFEBABEu;
    uint32_t a=*pp;
    *pp=0x12345678u;
    uint32_t b=*pv;
    __asm__ volatile("mov %0,%%cr3\n\tsti\n\t"::"r"(saved):"memory");
    return (a==0xCAFEBABEu&&b==0x12345678u)?1:0;
}
static uint64_t g_win2_pml4[512] __attribute__((aligned(4096)));
static uint64_t g_win2_pdpt[512] __attribute__((aligned(4096)));
static uint64_t g_win2_pd[16][512] __attribute__((aligned(4096)));
uint64_t amni_sub_map_window(uint64_t vaddr_base, uint64_t size, uint64_t phys_base){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull;
    if((vaddr_base&0x1FFFFFull)||(phys_base&0x1FFFFFull)||!size)return 0;
    uint64_t vend=vaddr_base+((size+0x1FFFFFull)&~0x1FFFFFull);
    if(vend>(16ull<<30))return 0;
    for(int i=0;i<512;i++)g_win2_pml4[i]=0;
    g_win2_pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)g_win2_pdpt,P|RW);
    for(int i=0;i<512;i++)g_win2_pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){
        g_win2_pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)g_win2_pd[i],P|RW);
        for(uint64_t j=0;j<512;j++){
            uint64_t v=(i<<30)|(j<<21);
            uint64_t tgt=(v>=vaddr_base&&v<vend)?(phys_base+(v-vaddr_base)):v;
            g_win2_pd[i][j]=amni_sub_pte(tgt,P|RW|PS);
        }
    }
    return (uint64_t)(uintptr_t)g_win2_pml4;
}
static void cow_build2(uint64_t* pml4, uint64_t* pdpt, uint64_t (*pd)[512], uint64_t vb1, uint64_t pb1, uint64_t vb2, uint64_t pb2);
static void cow_build(uint64_t* pml4, uint64_t* pdpt, uint64_t (*pd)[512], uint64_t vbase, uint64_t pbase){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull; uint64_t vend=vbase+0x200000ull;
    for(int i=0;i<512;i++)pml4[i]=0; pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)pdpt,P|RW);
    for(int i=0;i<512;i++)pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); uint64_t tgt=(v>=vbase&&v<vend)?(pbase+(v-vbase)):v; pd[i][j]=amni_sub_pte(tgt,P|RW|PS); } }
}
int amni_sub_cow_probe(uint64_t vaddr, uint64_t pp, uint64_t cp){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    cow_build(g_sub_pml4,g_sub_pdpt,g_sub_pd,vaddr,pp);
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,cp);
    uint64_t parentcr3=(uint64_t)(uintptr_t)g_sub_pml4, childcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    *(volatile uint32_t*)(uintptr_t)vaddr=0xAAAAAAAAu;
    __asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");
    for(uint64_t o=0;o<0x200000ull;o+=4)*(volatile uint32_t*)(uintptr_t)(cp+o)=*(volatile uint32_t*)(uintptr_t)(pp+o);
    __asm__ volatile("mov %0,%%cr3"::"r"(childcr3):"memory");
    uint32_t childsaw=*(volatile uint32_t*)(uintptr_t)vaddr;
    *(volatile uint32_t*)(uintptr_t)vaddr=0xBBBBBBBBu;
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    uint32_t parentafter=*(volatile uint32_t*)(uintptr_t)vaddr;
    __asm__ volatile("mov %0,%%cr3\n\tsti"::"r"(saved):"memory");
    return (childsaw==0xAAAAAAAAu&&parentafter==0xAAAAAAAAu)?1:0;
}
static uint64_t g_win3_pml4[512] __attribute__((aligned(4096)));
static uint64_t g_win3_pdpt[512] __attribute__((aligned(4096)));
static uint64_t g_win3_pd[16][512] __attribute__((aligned(4096)));
static uint64_t g_win4_pml4[512] __attribute__((aligned(4096)));
static uint64_t g_win4_pdpt[512] __attribute__((aligned(4096)));
static uint64_t g_win4_pd[16][512] __attribute__((aligned(4096)));
typedef struct { uint64_t pml4[512]; uint64_t pdpt[512]; uint64_t pd[16][512]; } cow2pt_t;
static cow2pt_t g_cow2pool[6] __attribute__((aligned(4096)));
static int g_cow2pool_n=0;
void amni_sub_cow2_pt_reset(void){ g_cow2pool_n=0; }
static uint64_t dup_into(uint64_t* pml4, uint64_t* pdpt, uint64_t (*pd)[512], uint64_t vbase, uint64_t pp, uint64_t cp){
    if((vbase&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vbase>=(16ull<<30)))return 0;
    for(uint64_t o=0;o<0x200000ull;o+=4)*(volatile uint32_t*)(uintptr_t)(cp+o)=*(volatile uint32_t*)(uintptr_t)(pp+o);
    cow_build(pml4,pdpt,pd,vbase,cp);
    return (uint64_t)(uintptr_t)pml4;
}
uint64_t amni_sub_dup_window(uint64_t vbase, uint64_t pp, uint64_t cp){ return dup_into(g_win3_pml4,g_win3_pdpt,g_win3_pd,vbase,pp,cp); }
uint64_t amni_sub_fork2_cr3n(int idx, uint64_t vb1, uint64_t pp1, uint64_t cp1, uint64_t vb2, uint64_t pp2, uint64_t cp2){ if((vb1&0x1FFFFFull)||(vb2&0x1FFFFFull)||(pp1&0x1FFFFFull)||(pp2&0x1FFFFFull)||(cp1&0x1FFFFFull)||(cp2&0x1FFFFFull)||(vb1>=(16ull<<30))||(vb2>=(16ull<<30)))return 0; for(uint64_t o=0;o<0x200000ull;o+=8){*(volatile uint64_t*)(uintptr_t)(cp1+o)=*(volatile uint64_t*)(uintptr_t)(pp1+o);*(volatile uint64_t*)(uintptr_t)(cp2+o)=*(volatile uint64_t*)(uintptr_t)(pp2+o);} if(idx<0)return 0; cow2pt_t* dyn=(idx>=2)?((g_cow2pool_n<6)?&g_cow2pool[g_cow2pool_n++]:0):0; if(idx>=2&&!dyn)return 0; uint64_t* pml4=(idx==0)?g_win3_pml4:(idx==1)?g_win4_pml4:dyn->pml4; uint64_t* pdpt=(idx==0)?g_win3_pdpt:(idx==1)?g_win4_pdpt:dyn->pdpt; uint64_t (*pd)[512]=(idx==0)?g_win3_pd:(idx==1)?g_win4_pd:dyn->pd; cow_build2(pml4,pdpt,pd,vb1,cp1,vb2,cp2); return (uint64_t)(uintptr_t)pml4; }
uint64_t amni_sub_fork2_cr3(uint64_t vb1, uint64_t pp1, uint64_t cp1, uint64_t vb2, uint64_t pp2, uint64_t cp2){ return amni_sub_fork2_cr3n(0,vb1,pp1,cp1,vb2,pp2,cp2); }
int amni_sub_fork_probe(uint64_t vaddr, uint64_t pp, uint64_t cp){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    static const uint8_t stub[]={0x8B,0x01,0x83,0xC0,0x01,0x89,0x01,0xC3};
    uint8_t* code=(uint8_t*)(uintptr_t)pp;
    for(unsigned i=0;i<sizeof(stub);i++)code[i]=stub[i];
    *(volatile uint32_t*)(uintptr_t)(pp+0x100000ull)=1u;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,pp);
    uint64_t parentcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    int pr=((int(*)(int*))(uintptr_t)vaddr)((int*)(uintptr_t)(vaddr+0x100000ull));
    __asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");
    uint64_t childcr3=amni_sub_dup_window(vaddr,pp,cp);
    __asm__ volatile("mov %0,%%cr3"::"r"(childcr3):"memory");
    int cr=((int(*)(int*))(uintptr_t)vaddr)((int*)(uintptr_t)(vaddr+0x100000ull));
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    uint32_t pf=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %0,%%cr3\n\tsti"::"r"(saved):"memory");
    return (pr==2&&cr==3&&pf==2u)?1:0;
}
int amni_sub_sched_fork_probe(uint64_t vaddr, uint64_t pp, uint64_t cp){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    static const uint8_t stub[]={0x8B,0x01,0x83,0xC0,0x01,0x89,0x01,0xC3};
    uint8_t* code=(uint8_t*)(uintptr_t)pp;
    for(unsigned i=0;i<sizeof(stub);i++)code[i]=stub[i];
    *(volatile uint32_t*)(uintptr_t)(pp+0x100000ull)=100u;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,pp);
    uint64_t pcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    int(*runstub)(int*)=(int(*)(int*))(uintptr_t)vaddr;
    int* g=(int*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    __asm__ volatile("mov %0,%%cr3"::"r"(pcr3):"memory");
    runstub(g);
    __asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");
    uint64_t ccr3=amni_sub_dup_window(vaddr,pp,cp);
    int pdone=0,cdone=0;
    while(pdone<3||cdone<7){
        pdone<3?({__asm__ volatile("mov %0,%%cr3"::"r"(pcr3):"memory");runstub(g);__asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");pdone++;}):0;
        cdone<7?({__asm__ volatile("mov %0,%%cr3"::"r"(ccr3):"memory");runstub(g);__asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");cdone++;}):0;
    }
    __asm__ volatile("mov %0,%%cr3"::"r"(pcr3):"memory");
    uint32_t pg=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %0,%%cr3"::"r"(ccr3):"memory");
    uint32_t cg=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %0,%%cr3\n\tsti"::"r"(saved):"memory");
    return (pg==104u&&cg==108u)?1:0;
}
typedef struct{int pid,ppid,state,remaining;uint32_t exit_status;uint64_t cr3;}amni_proc_t;
static amni_proc_t g_proc[4];
int amni_sub_proc_probe(uint64_t vaddr, uint64_t pp, uint64_t cp, uint32_t* po, uint32_t* co, uint32_t* ro){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    static const uint8_t stub[]={0x8B,0x01,0x83,0xC0,0x01,0x89,0x01,0xC3};
    uint8_t* code=(uint8_t*)(uintptr_t)pp;
    for(unsigned i=0;i<sizeof(stub);i++)code[i]=stub[i];
    *(volatile uint32_t*)(uintptr_t)(pp+0x100000ull)=100u;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,pp);
    uint64_t pcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    int(*runstub)(int*)=(int(*)(int*))(uintptr_t)vaddr;
    int* g=(int*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    uint64_t ccr3=amni_sub_dup_window(vaddr,pp,cp);
    for(int i=0;i<4;i++)g_proc[i].state=0;
    g_proc[0].pid=1;g_proc[0].ppid=0;g_proc[0].state=1;g_proc[0].remaining=3;g_proc[0].exit_status=0;g_proc[0].cr3=pcr3;
    g_proc[1].pid=2;g_proc[1].ppid=1;g_proc[1].state=1;g_proc[1].remaining=7;g_proc[1].exit_status=0;g_proc[1].cr3=ccr3;
    int active=2;
    while(active>0)for(int i=0;i<2;i++)g_proc[i].state==1?({__asm__ volatile("mov %0,%%cr3"::"r"(g_proc[i].cr3):"memory");runstub(g);g_proc[i].remaining--;g_proc[i].remaining==0?({g_proc[i].exit_status=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);g_proc[i].state=3;active--;0;}):0;__asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");0;}):0;
    uint32_t reaped=0;
    for(int i=0;i<2;i++)(g_proc[i].state==3&&g_proc[i].ppid==1)?({reaped=g_proc[i].exit_status;g_proc[i].state=4;0;}):0;
    __asm__ volatile("sti":::"memory");
    po?(*po=g_proc[0].exit_status):0;
    co?(*co=g_proc[1].exit_status):0;
    ro?(*ro=reaped):0;
    return (g_proc[0].exit_status==103u&&g_proc[1].exit_status==107u&&reaped==107u)?1:0;
}
__attribute__((noinline,used)) static int amni_sub_forkkid(int* p){ int s=*p; for(int i=1;i<=9;i++)s+=i; *p=s; return s; }
int amni_sub_exec_probe(uint64_t vaddr, uint64_t pp, uint64_t cp, uint64_t cp2, uint32_t* e1, uint32_t* e2, uint32_t* e3, uint32_t* r2, uint32_t* r3){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(cp2&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    uint8_t* psrc=(uint8_t*)(uintptr_t)&amni_sub_forkkid;
    uint8_t* pdst=(uint8_t*)(uintptr_t)pp;
    for(int i=0;i<192;i++)pdst[i]=psrc[i];
    int chk=200;
    if(amni_sub_forkkid(&chk)!=245||chk!=245)return -5;
    *(volatile uint32_t*)(uintptr_t)(pp+0x100000ull)=200u;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,pp);
    uint64_t pcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    int(*body)(int*)=(int(*)(int*))(uintptr_t)vaddr;
    int* g=(int*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    uint64_t c2=dup_into(g_win3_pml4,g_win3_pdpt,g_win3_pd,vaddr,pp,cp);
    uint64_t c3=dup_into(g_win4_pml4,g_win4_pdpt,g_win4_pd,vaddr,pp,cp2);
    for(int i=0;i<4;i++)g_proc[i].state=0;
    g_proc[0].pid=1;g_proc[0].ppid=0;g_proc[0].state=1;g_proc[0].remaining=1;g_proc[0].exit_status=0;g_proc[0].cr3=pcr3;
    g_proc[1].pid=2;g_proc[1].ppid=1;g_proc[1].state=1;g_proc[1].remaining=2;g_proc[1].exit_status=0;g_proc[1].cr3=c2;
    g_proc[2].pid=3;g_proc[2].ppid=1;g_proc[2].state=1;g_proc[2].remaining=3;g_proc[2].exit_status=0;g_proc[2].cr3=c3;
    int active=3;
    while(active>0)for(int i=0;i<3;i++)g_proc[i].state==1?({__asm__ volatile("mov %0,%%cr3"::"r"(g_proc[i].cr3):"memory");body(g);g_proc[i].remaining--;g_proc[i].remaining==0?({g_proc[i].exit_status=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);g_proc[i].state=3;active--;0;}):0;__asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");0;}):0;
    uint32_t reap2=0,reap3=0;
    for(int i=0;i<3;i++)(g_proc[i].state==3&&g_proc[i].ppid==1&&g_proc[i].pid==2)?({reap2=g_proc[i].exit_status;g_proc[i].state=4;0;}):0;
    for(int i=0;i<3;i++)(g_proc[i].state==3&&g_proc[i].ppid==1&&g_proc[i].pid==3)?({reap3=g_proc[i].exit_status;g_proc[i].state=4;0;}):0;
    __asm__ volatile("sti":::"memory");
    e1?(*e1=g_proc[0].exit_status):0;
    e2?(*e2=g_proc[1].exit_status):0;
    e3?(*e3=g_proc[2].exit_status):0;
    r2?(*r2=reap2):0;
    r3?(*r3=reap3):0;
    return (g_proc[0].exit_status==245u&&g_proc[1].exit_status==290u&&g_proc[2].exit_status==335u&&reap2==290u&&reap3==335u)?1:0;
}
extern void amni_sub_coro_switch(uint64_t* save_rsp, uint64_t load_rsp, uint64_t load_cr3);
__asm__(
".text\n"
".globl amni_sub_coro_switch\n"
"amni_sub_coro_switch:\n\t"
"push %rbx\n\t push %rbp\n\t push %rdi\n\t push %rsi\n\t push %r12\n\t push %r13\n\t push %r14\n\t push %r15\n\t"
"mov %rsp, (%rcx)\n\t"
"mov %r8, %cr3\n\t"
"mov %rdx, %rsp\n\t"
"pop %r15\n\t pop %r14\n\t pop %r13\n\t pop %r12\n\t pop %rsi\n\t pop %rdi\n\t pop %rbp\n\t pop %rbx\n\t"
"ret\n"
);
static uint64_t g_coro_rsp[3]; static uint64_t g_coro_cr3[3];
static char g_coro_order[64]; static int g_coro_oi;
static uint8_t g_coro_stack_a[16384] __attribute__((aligned(16)));
static uint8_t g_coro_stack_b[16384] __attribute__((aligned(16)));
#define CORO_VADDR 0x100000000ull
#define CORO_N 4
static void coro_log(char c){ (g_coro_oi<60)?(g_coro_order[g_coro_oi++]=c,g_coro_order[g_coro_oi]=0,0):0; }
static void coro_a(void){ for(int i=0;i<CORO_N;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=1; coro_log('A'); amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[2],g_coro_cr3[2]); } amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[0],g_coro_cr3[0]); }
static void coro_b(void){ for(int i=0;i<CORO_N;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=1; coro_log('B'); int last=(i==CORO_N-1); amni_sub_coro_switch(&g_coro_rsp[2],(last?g_coro_rsp[0]:g_coro_rsp[1]),(last?g_coro_cr3[0]:g_coro_cr3[1])); } }
int amni_sub_coro_probe(uint64_t vaddr, uint64_t ppA, uint64_t ppB, uint32_t* gA, uint32_t* gB, char** order_out, int* order_len){
    if((vaddr&0x1FFFFFull)||(ppA&0x1FFFFFull)||(ppB&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,ppA);
    cow_build(g_win3_pml4,g_win3_pdpt,g_win3_pd,vaddr,ppB);
    *(volatile uint32_t*)(uintptr_t)(ppA+0x100000ull)=0; *(volatile uint32_t*)(uintptr_t)(ppB+0x100000ull)=0;
    g_coro_oi=0; g_coro_order[0]=0;
    uint64_t saved=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    g_coro_cr3[0]=saved; g_coro_cr3[1]=(uint64_t)(uintptr_t)g_win2_pml4; g_coro_cr3[2]=(uint64_t)(uintptr_t)g_win3_pml4;
    g_coro_rsp[1]=amni_sub_seed_stack(g_coro_stack_a,sizeof(g_coro_stack_a),coro_a);
    g_coro_rsp[2]=amni_sub_seed_stack(g_coro_stack_b,sizeof(g_coro_stack_b),coro_b);
    __asm__ volatile("cli":::"memory");
    amni_sub_coro_switch(&g_coro_rsp[0],g_coro_rsp[1],g_coro_cr3[1]);
    __asm__ volatile("sti":::"memory");
    uint32_t a=*(volatile uint32_t*)(uintptr_t)(ppA+0x100000ull), b=*(volatile uint32_t*)(uintptr_t)(ppB+0x100000ull);
    gA?(*gA=a):0; gB?(*gB=b):0; order_out?(*order_out=g_coro_order):0; order_len?(*order_len=g_coro_oi):0;
    int alt=(g_coro_oi==2*CORO_N)?1:0;
    for(int i=0;i<g_coro_oi;i++)alt=(g_coro_order[i]==((i&1)?'B':'A'))?alt:0;
    return (a==(uint32_t)CORO_N&&b==(uint32_t)CORO_N&&alt)?1:0;
}
static void concur_parent(void){ for(int i=0;i<3;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=10; coro_log('P'); amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[2],g_coro_cr3[2]); } amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[0],g_coro_cr3[0]); }
static void concur_child(void){ for(int i=0;i<3;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=1; coro_log('C'); (i==2)?({g_proc[1].exit_status=(uint32_t)*(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull);g_proc[1].state=3;0;}):0; amni_sub_coro_switch(&g_coro_rsp[2],g_coro_rsp[1],g_coro_cr3[1]); } }
int amni_sub_concur_fork_probe(uint64_t vaddr, uint64_t ppP, uint64_t ppC, uint32_t* gP, uint32_t* gC, char** order_out, int* order_len, uint32_t* reaped){
    if((vaddr&0x1FFFFFull)||(ppP&0x1FFFFFull)||(ppC&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,ppP);
    *(volatile uint32_t*)(uintptr_t)(ppP+0x100000ull)=50;
    uint64_t childcr3=dup_into(g_win3_pml4,g_win3_pdpt,g_win3_pd,vaddr,ppP,ppC);
    for(int i=0;i<4;i++)g_proc[i].state=0;
    g_proc[1].pid=2;g_proc[1].ppid=1;g_proc[1].state=1;g_proc[1].remaining=0;g_proc[1].exit_status=0;g_proc[1].cr3=childcr3;
    g_coro_oi=0; g_coro_order[0]=0;
    uint64_t saved=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    g_coro_cr3[0]=saved; g_coro_cr3[1]=(uint64_t)(uintptr_t)g_win2_pml4; g_coro_cr3[2]=childcr3;
    g_coro_rsp[1]=amni_sub_seed_stack(g_coro_stack_a,sizeof(g_coro_stack_a),concur_parent);
    g_coro_rsp[2]=amni_sub_seed_stack(g_coro_stack_b,sizeof(g_coro_stack_b),concur_child);
    __asm__ volatile("cli":::"memory");
    amni_sub_coro_switch(&g_coro_rsp[0],g_coro_rsp[1],g_coro_cr3[1]);
    __asm__ volatile("sti":::"memory");
    uint32_t a=*(volatile uint32_t*)(uintptr_t)(ppP+0x100000ull), b=*(volatile uint32_t*)(uintptr_t)(ppC+0x100000ull);
    uint32_t rp=(g_proc[1].state==3)?(g_proc[1].exit_status):0; (g_proc[1].state==3)?(g_proc[1].state=4):0;
    gP?(*gP=a):0; gC?(*gC=b):0; order_out?(*order_out=g_coro_order):0; order_len?(*order_len=g_coro_oi):0; reaped?(*reaped=rp):0;
    int pc=(g_coro_oi==6)?1:0;
    for(int i=0;i<g_coro_oi;i++)pc=(g_coro_order[i]==((i&1)?'C':'P'))?pc:0;
    return (a==80u&&b==53u&&rp==53u&&pc)?1:0;
}
#define CDUAL_V2 0x140000000ull
static void concur_dual_parent(void){ for(int i=0;i<3;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=10; *(volatile int*)(uintptr_t)(CDUAL_V2+0x100000ull)+=100; coro_log('P'); amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[2],g_coro_cr3[2]); } amni_sub_coro_switch(&g_coro_rsp[1],g_coro_rsp[0],g_coro_cr3[0]); }
static void concur_dual_child(void){ for(int i=0;i<3;i++){ *(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull)+=1; *(volatile int*)(uintptr_t)(CDUAL_V2+0x100000ull)+=2; coro_log('C'); (i==2)?({g_proc[1].exit_status=(uint32_t)*(volatile int*)(uintptr_t)(CORO_VADDR+0x100000ull);g_proc[1].state=3;0;}):0; amni_sub_coro_switch(&g_coro_rsp[2],g_coro_rsp[1],g_coro_cr3[1]); } }
static uint64_t g_win4_pml4b(void){ return (uint64_t)(uintptr_t)g_win4_pml4; }
int amni_sub_concur_dual_probe(uint64_t vb1, uint64_t vb2, uint64_t pp1, uint64_t pp2, uint64_t cp1, uint64_t cp2, uint32_t* gP1, uint32_t* gP2, uint32_t* gC1, uint32_t* gC2, char** order_out, int* order_len, uint32_t* reaped){
    if((vb1&0x1FFFFFull)||(vb2&0x1FFFFFull)||(pp1&0x1FFFFFull)||(pp2&0x1FFFFFull)||(cp1&0x1FFFFFull)||(cp2&0x1FFFFFull)||(vb1>=(16ull<<30))||(vb2>=(16ull<<30)))return -2;
    cow_build2(g_win2_pml4,g_win2_pdpt,g_win2_pd,vb1,pp1,vb2,pp2);
    *(volatile uint32_t*)(uintptr_t)(pp1+0x100000ull)=50; *(volatile uint32_t*)(uintptr_t)(pp2+0x100000ull)=500;
    for(uint64_t o=0;o<0x200000ull;o+=4){*(volatile uint32_t*)(uintptr_t)(cp1+o)=*(volatile uint32_t*)(uintptr_t)(pp1+o);*(volatile uint32_t*)(uintptr_t)(cp2+o)=*(volatile uint32_t*)(uintptr_t)(pp2+o);}
    cow_build2(g_win4_pml4,g_win4_pdpt,g_win4_pd,vb1,cp1,vb2,cp2);
    for(int i=0;i<4;i++)g_proc[i].state=0;
    g_proc[1].pid=2;g_proc[1].ppid=1;g_proc[1].state=1;g_proc[1].remaining=0;g_proc[1].exit_status=0;g_proc[1].cr3=g_win4_pml4b();
    g_coro_oi=0; g_coro_order[0]=0;
    uint64_t saved=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    g_coro_cr3[0]=saved; g_coro_cr3[1]=(uint64_t)(uintptr_t)g_win2_pml4; g_coro_cr3[2]=g_win4_pml4b();
    g_coro_rsp[1]=amni_sub_seed_stack(g_coro_stack_a,sizeof(g_coro_stack_a),concur_dual_parent);
    g_coro_rsp[2]=amni_sub_seed_stack(g_coro_stack_b,sizeof(g_coro_stack_b),concur_dual_child);
    __asm__ volatile("cli":::"memory");
    amni_sub_coro_switch(&g_coro_rsp[0],g_coro_rsp[1],g_coro_cr3[1]);
    __asm__ volatile("sti":::"memory");
    uint32_t a1=*(volatile uint32_t*)(uintptr_t)(pp1+0x100000ull),a2=*(volatile uint32_t*)(uintptr_t)(pp2+0x100000ull),b1=*(volatile uint32_t*)(uintptr_t)(cp1+0x100000ull),b2=*(volatile uint32_t*)(uintptr_t)(cp2+0x100000ull);
    uint32_t rp=(g_proc[1].state==3)?(g_proc[1].exit_status):0; (g_proc[1].state==3)?(g_proc[1].state=4):0;
    gP1?(*gP1=a1):0; gP2?(*gP2=a2):0; gC1?(*gC1=b1):0; gC2?(*gC2=b2):0; order_out?(*order_out=g_coro_order):0; order_len?(*order_len=g_coro_oi):0; reaped?(*reaped=rp):0;
    int pc=(g_coro_oi==6)?1:0;
    for(int i=0;i<g_coro_oi;i++)pc=(g_coro_order[i]==((i&1)?'C':'P'))?pc:0;
    return (a1==80u&&a2==800u&&b1==53u&&b2==506u&&rp==53u&&pc)?1:0;
}
int amni_sub_forkcow_run(uint64_t vaddr, uint64_t pp, uint64_t cp, int seed, uint32_t* child_out, uint32_t* parent_out){
    if((vaddr&0x1FFFFFull)||(pp&0x1FFFFFull)||(cp&0x1FFFFFull)||(vaddr>=(16ull<<30)))return -2;
    uint8_t* psrc=(uint8_t*)(uintptr_t)&amni_sub_forkkid;
    uint8_t* pdst=(uint8_t*)(uintptr_t)pp;
    for(int i=0;i<192;i++)pdst[i]=psrc[i];
    int chk=seed;
    if(amni_sub_forkkid(&chk)!=seed+45||chk!=seed+45)return -5;
    *(volatile uint32_t*)(uintptr_t)(pp+0x100000ull)=(uint32_t)seed;
    cow_build(g_win2_pml4,g_win2_pdpt,g_win2_pd,vaddr,pp);
    uint64_t pcr3=(uint64_t)(uintptr_t)g_win2_pml4, saved=0;
    int(*body)(int*)=(int(*)(int*))(uintptr_t)vaddr;
    int* g=(int*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    uint64_t ccr3=dup_into(g_win3_pml4,g_win3_pdpt,g_win3_pd,vaddr,pp,cp);
    __asm__ volatile("mov %0,%%cr3"::"r"(ccr3):"memory");
    body(g);
    __asm__ volatile("mov %0,%%cr3"::"r"(pcr3):"memory");
    uint32_t pv=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %0,%%cr3"::"r"(ccr3):"memory");
    uint32_t cv=*(volatile uint32_t*)(uintptr_t)(vaddr+0x100000ull);
    __asm__ volatile("mov %0,%%cr3\n\tsti"::"r"(saved):"memory");
    child_out?(*child_out=cv):0;
    parent_out?(*parent_out=pv):0;
    return (pv==(uint32_t)seed&&cv==(uint32_t)(seed+45))?1:0;
}
static void cow_build2(uint64_t* pml4, uint64_t* pdpt, uint64_t (*pd)[512], uint64_t vb1, uint64_t pb1, uint64_t vb2, uint64_t pb2){
    const uint64_t P=1ull,RW=2ull,PS=0x80ull; uint64_t v1e=vb1+0x200000ull, v2e=vb2+0x200000ull;
    for(int i=0;i<512;i++)pml4[i]=0; pml4[0]=amni_sub_pte((uint64_t)(uintptr_t)pdpt,P|RW);
    for(int i=0;i<512;i++)pdpt[i]=0;
    for(uint64_t i=0;i<16;i++){ pdpt[i]=amni_sub_pte((uint64_t)(uintptr_t)pd[i],P|RW); for(uint64_t j=0;j<512;j++){ uint64_t v=(i<<30)|(j<<21); uint64_t tgt=(v>=vb1&&v<v1e)?(pb1+(v-vb1)):((v>=vb2&&v<v2e)?(pb2+(v-vb2)):v); pd[i][j]=amni_sub_pte(tgt,P|RW|PS); } }
}
int amni_sub_fkcov_probe(uint32_t* mapped, uint32_t* rwc){
    const uint64_t PM=0x000FFFFFFFFFF000ull;
    uint64_t pbase=((uint64_t)(uintptr_t)g_pf_pool+0x1FFFFFull)&~0x1FFFFFull;
    cow_build2(g_sub_pml4,g_sub_pdpt,g_sub_pd,0x40000000ull,pbase,0x60000000ull,pbase+0x200000ull);
    uint64_t targets[3]={(uint64_t)(uintptr_t)g_pf_pool,(uint64_t)(uintptr_t)g_split_pt,(uint64_t)(uintptr_t)&amni_sub_isr_pf};
    int present=0,rw=0;
    for(int k=0;k<3;k++){ uint64_t va=targets[k]; uint64_t pml4e=g_sub_pml4[(va>>39)&0x1FF]; if(!(pml4e&1ull))continue; uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4e&PM); uint64_t pdpte=pdpt[(va>>30)&0x1FF]; if(!(pdpte&1ull))continue; if(pdpte&0x80ull){ present++; (pdpte&2ull)?rw++:0; continue; } uint64_t* pd=(uint64_t*)(uintptr_t)(pdpte&PM); uint64_t pde=pd[(va>>21)&0x1FF]; if(!(pde&1ull))continue; if(pde&0x80ull){ present++; (pde&2ull)?rw++:0; continue; } uint64_t* pt=(uint64_t*)(uintptr_t)(pde&PM); uint64_t pte=pt[(va>>12)&0x1FF]; if(!(pte&1ull))continue; present++; (pte&2ull)?rw++:0; }
    if(mapped)*mapped=(uint32_t)present; if(rwc)*rwc=(uint32_t)rw;
    return (present==3&&rw==3)?1:0;
}
int amni_sub_dual_cow_probe(uint64_t vb1, uint64_t vb2, uint64_t pp1, uint64_t pp2, uint64_t cp1, uint64_t cp2, int* o1, int* o2){
    if((vb1&0x1FFFFFull)||(vb2&0x1FFFFFull)||(pp1&0x1FFFFFull)||(pp2&0x1FFFFFull)||(cp1&0x1FFFFFull)||(cp2&0x1FFFFFull)||(vb1>=(16ull<<30))||(vb2>=(16ull<<30)))return -2;
    cow_build2(g_win2_pml4,g_win2_pdpt,g_win2_pd,vb1,pp1,vb2,pp2);
    cow_build2(g_win3_pml4,g_win3_pdpt,g_win3_pd,vb1,cp1,vb2,cp2);
    uint64_t parentcr3=(uint64_t)(uintptr_t)g_win2_pml4, childcr3=(uint64_t)(uintptr_t)g_win3_pml4, saved=0;
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli":::"memory");
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    *(volatile uint32_t*)(uintptr_t)vb1=0xA1A1A1A1u; *(volatile uint32_t*)(uintptr_t)vb2=0xA2A2A2A2u;
    __asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");
    for(uint64_t o=0;o<0x200000ull;o+=4){*(volatile uint32_t*)(uintptr_t)(cp1+o)=*(volatile uint32_t*)(uintptr_t)(pp1+o);*(volatile uint32_t*)(uintptr_t)(cp2+o)=*(volatile uint32_t*)(uintptr_t)(pp2+o);}
    __asm__ volatile("mov %0,%%cr3"::"r"(childcr3):"memory");
    uint32_t c1=*(volatile uint32_t*)(uintptr_t)vb1, c2=*(volatile uint32_t*)(uintptr_t)vb2;
    *(volatile uint32_t*)(uintptr_t)vb1=0xB1B1B1B1u; *(volatile uint32_t*)(uintptr_t)vb2=0xB2B2B2B2u;
    __asm__ volatile("mov %0,%%cr3"::"r"(parentcr3):"memory");
    uint32_t p1=*(volatile uint32_t*)(uintptr_t)vb1, p2=*(volatile uint32_t*)(uintptr_t)vb2;
    __asm__ volatile("mov %0,%%cr3\n\tsti"::"r"(saved):"memory");
    o1?(*o1=(c1==0xA1A1A1A1u&&p1==0xA1A1A1A1u)):0;
    o2?(*o2=(c2==0xA2A2A2A2u&&p2==0xA2A2A2A2u)):0;
    return (c1==0xA1A1A1A1u&&c2==0xA2A2A2A2u&&p1==0xA1A1A1A1u&&p2==0xA2A2A2A2u)?1:0;
}
int amni_sub_run_window_probe(uint64_t vaddr, uint64_t phys){
    if((vaddr&0x1FFFFFull)||(phys&0x1FFFFFull))return -2;
    static const uint8_t stub[]={0x8B,0x01,0x83,0xC0,0x01,0x89,0x01,0xC3};
    uint8_t* code=(uint8_t*)(uintptr_t)phys;
    for(unsigned i=0;i<sizeof(stub);i++)code[i]=stub[i];
    volatile int s1=16; int r1=((int(*)(int*))(uintptr_t)phys)((int*)&s1);
    if(r1!=17||s1!=17)return -10;
    uint64_t cr3=amni_sub_map_window(vaddr,0x200000,phys);
    if(!cr3)return -3;
    volatile int s2=16; int r2=0;
    uint64_t saved=0; __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    __asm__ volatile("cli\n\tmov %0,%%cr3\n\t"::"r"(cr3):"memory");
    r2=((int(*)(int*))(uintptr_t)vaddr)((int*)&s2);
    __asm__ volatile("mov %0,%%cr3\n\tsti\n\t"::"r"(saved):"memory");
    return (r2==17&&s2==17)?1:(r2==0?-20:-21);
}
static void outb(uint16_t port, uint8_t val){ __asm__ volatile("outb %0,%1"::"a"(val),"Nd"(port)); }
static uint8_t inb(uint16_t port){ uint8_t r; __asm__ volatile("inb %1,%0":"=a"(r):"Nd"(port)); return r; }
uint32_t amni_sub_pit_divisor(uint32_t hz){ return hz?(1193182u/hz):0u; }
static void pic_remap(void){
    outb(0x20,0x11); outb(0xA0,0x11);
    outb(0x21,0x20); outb(0xA1,0x28);
    outb(0x21,0x04); outb(0xA1,0x02);
    outb(0x21,0x01); outb(0xA1,0x01);
}
static void pit_init(uint32_t hz){
    uint32_t d=amni_sub_pit_divisor(hz);
    outb(0x43,0x34); outb(0x40,(uint8_t)d); outb(0x40,(uint8_t)(d>>8));
}
int amni_sub_timer_probe(uint32_t* ticks){
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    build_our_idt(sel);
    __asm__ volatile("sidt %0":"=m"(g_sub_oldidtr));
    uint16_t lim=256*16-1; uint64_t base=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)lim; g_sub_newidtr[1]=(uint8_t)(lim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(base>>(i*8));
    uint8_t m0=inb(0x21), m1=inb(0xA1);
    g_sub_tick=0;
    __asm__ volatile("cli\n\tlidt g_sub_newidtr(%%rip)\n\t":::"memory");
    pic_remap();
    outb(0x21,0xFE); outb(0xA1,0xFF);
    pit_init(1000);
    __asm__ volatile("sti":::"memory");
    volatile uint32_t spins=0;
    while(g_sub_tick<3u&&spins<200000000u){ __asm__ volatile("pause"); spins++; }
    __asm__ volatile("cli":::"memory");
    outb(0x21,0xFF); outb(0xA1,0xFF);
    __asm__ volatile("lidt g_sub_oldidtr(%%rip)":::"memory");
    outb(0x21,m0); outb(0xA1,m1);
    __asm__ volatile("sti":::"memory");
    if(ticks)*ticks=g_sub_tick;
    return (g_sub_tick>=3u)?1:0;
}
uint32_t amni_sub_pack_pixel(uint8_t r, uint8_t g, uint8_t b, int bgr){
    return bgr?((uint32_t)b|((uint32_t)g<<8)|((uint32_t)r<<16)|0xFF000000u)
              :((uint32_t)r|((uint32_t)g<<8)|((uint32_t)b<<16)|0xFF000000u);
}
uint32_t amni_sub_tick(void){ return g_sub_tick; }
void amni_sub_prepare(void){
    amni_sub_build_gdt(g_sub_gdt);
    build_our_idt(0x08);
    amni_sub_build_paging();
}
void amni_sub_takeover_install(void){
    uint16_t glim=23; uint64_t gbase=(uint64_t)(uintptr_t)g_sub_gdt;
    g_sub_newgdtr[0]=(uint8_t)glim; g_sub_newgdtr[1]=(uint8_t)(glim>>8);
    for(int i=0;i<8;i++)g_sub_newgdtr[2+i]=(uint8_t)(gbase>>(i*8));
    uint16_t ilim=256*16-1; uint64_t ibase=(uint64_t)(uintptr_t)g_sub_idt;
    g_sub_newidtr[0]=(uint8_t)ilim; g_sub_newidtr[1]=(uint8_t)(ilim>>8);
    for(int i=0;i<8;i++)g_sub_newidtr[2+i]=(uint8_t)(ibase>>(i*8));
    uint64_t cr3=(uint64_t)(uintptr_t)g_sub_pml4;
    __asm__ volatile(
        "lgdt g_sub_newgdtr(%%rip)\n\t"
        "pushq $0x08\n\t leaq 1f(%%rip),%%rax\n\t pushq %%rax\n\t lretq\n\t"
        "1:\n\t movw $0x10,%%ax\n\t movw %%ax,%%ds\n\t movw %%ax,%%es\n\t movw %%ax,%%ss\n\t"
        "lidt g_sub_newidtr(%%rip)\n\t"
        "mov %0,%%cr3\n\t"
        ::"r"(cr3):"rax","memory","cc");
    pic_remap();
    outb(0x21,0xFE); outb(0xA1,0xFF);
    pit_init(1000);
}
uint64_t amni_sub_seed_stack(uint8_t* stack, uint32_t size, void(*entry)(void)){
    uint64_t top=(((uint64_t)(uintptr_t)stack+size)&~0xFull)-8u;
    uint64_t* sp=(uint64_t*)(uintptr_t)top;
    *(--sp)=(uint64_t)(uintptr_t)entry;
    for(int i=0;i<8;i++)*(--sp)=0;
    return (uint64_t)(uintptr_t)sp;
}
__asm__(
".text\n"
".globl amni_sub_switch\n"
"amni_sub_switch:\n\t"
"push %rbx\n\t push %rbp\n\t push %rdi\n\t push %rsi\n\t push %r12\n\t push %r13\n\t push %r14\n\t push %r15\n\t"
"mov %rsp, (%rcx)\n\t"
"mov %rdx, %rsp\n\t"
"pop %r15\n\t pop %r14\n\t pop %r13\n\t pop %r12\n\t pop %rsi\n\t pop %rdi\n\t pop %rbp\n\t pop %rbx\n\t"
"ret\n"
);
static amni_kthread_t g_kt[3];
static int g_cur;
static char g_sched_log[256];
static int g_sched_logn;
static uint8_t g_stack_a[16384] __attribute__((aligned(16)));
static uint8_t g_stack_b[16384] __attribute__((aligned(16)));
static void sched_emit(char c, int n){ if(g_sched_logn<250){ g_sched_log[g_sched_logn++]=c; g_sched_log[g_sched_logn++]=(char)('0'+n); g_sched_log[g_sched_logn++]=' '; g_sched_log[g_sched_logn]=0; } }
static void yield_to(int next){ int prev=g_cur; g_cur=next; amni_sub_switch(&g_kt[prev].rsp,g_kt[next].rsp); }
static void thread_a(void){ for(int i=0;i<5;i++){ sched_emit('A',i); yield_to(2); } yield_to(0); }
static void thread_b(void){ for(int i=0;i<5;i++){ sched_emit('B',i); yield_to(1); } yield_to(0); }
int amni_sub_sched_demo(char** out_log){
    g_sched_logn=0; g_sched_log[0]=0;
    g_kt[1].rsp=amni_sub_seed_stack(g_stack_a,sizeof(g_stack_a),thread_a);
    g_kt[2].rsp=amni_sub_seed_stack(g_stack_b,sizeof(g_stack_b),thread_b);
    g_cur=0;
    yield_to(1);
    if(out_log)*out_log=g_sched_log;
    return g_sched_logn;
}
static amni_kthread_t g_pt[4];
static int g_pcur, g_pn;
volatile uint32_t g_ptick;
static uint8_t g_pstack_b[16384] __attribute__((aligned(16)));
static uint8_t g_pstack_c[16384] __attribute__((aligned(16)));
static uint8_t g_pfpu[3][512] __attribute__((aligned(16)));
uint64_t amni_sub_seed_preempt(uint8_t* stack, uint32_t size, void(*entry)(void), uint64_t cs, uint64_t ss){
    uint64_t top16=((uint64_t)(uintptr_t)stack+size)&~0xFull;
    uint64_t run_top=top16-8u;
    uint64_t* p=(uint64_t*)(uintptr_t)run_top;
    *(--p)=ss;
    *(--p)=run_top;
    *(--p)=0x202ull;
    *(--p)=cs;
    *(--p)=(uint64_t)(uintptr_t)entry;
    for(int i=0;i<15;i++)*(--p)=0;
    return (uint64_t)(uintptr_t)p;
}
uint64_t amni_sub_preempt(uint64_t frame_top){
    g_ptick++;
    g_pt[g_pcur].rsp=frame_top;
    __asm__ volatile("fxsave %0":"=m"(g_pfpu[g_pcur][0])::"memory");
    g_pcur=(g_pcur+1)%g_pn;
    __asm__ volatile("fxrstor %0"::"m"(g_pfpu[g_pcur][0]):"memory");
    return g_pt[g_pcur].rsp;
}
extern void amni_sub_isr_timer_preempt(void);
__asm__(
".text\n"
".globl amni_sub_isr_timer_preempt\n"
"amni_sub_isr_timer_preempt:\n\t"
"push %rax\n\t mov $0x20,%al\n\t out %al,$0x20\n\t pop %rax\n\t"
"push %rax\n\t push %rcx\n\t push %rdx\n\t push %rbx\n\t push %rbp\n\t push %rsi\n\t push %rdi\n\t"
"push %r8\n\t push %r9\n\t push %r10\n\t push %r11\n\t push %r12\n\t push %r13\n\t push %r14\n\t push %r15\n\t"
"mov %rsp,%rcx\n\t and $-16,%rsp\n\t sub $32,%rsp\n\t call amni_sub_preempt\n\t mov %rax,%rsp\n\t"
"pop %r15\n\t pop %r14\n\t pop %r13\n\t pop %r12\n\t pop %r11\n\t pop %r10\n\t pop %r9\n\t pop %r8\n\t"
"pop %rdi\n\t pop %rsi\n\t pop %rbp\n\t pop %rbx\n\t pop %rdx\n\t pop %rcx\n\t pop %rax\n\t"
"iretq\n"
);
void amni_sub_start_preempt(void(*tb)(void), void(*tc)(void)){
    uint16_t sel=0; __asm__ volatile("mov %%cs,%0":"=r"(sel));
    amni_sub_make_idt_gate(g_sub_idt+0x20*16,(uint64_t)(uintptr_t)&amni_sub_isr_timer_preempt,sel,0x8E);
    g_pt[1].rsp=amni_sub_seed_preempt(g_pstack_b,sizeof(g_pstack_b),tb,0x08,0x10);
    g_pt[2].rsp=amni_sub_seed_preempt(g_pstack_c,sizeof(g_pstack_c),tc,0x08,0x10);
    __asm__ volatile("fxsave %0":"=m"(g_pfpu[0][0])::"memory");
    __asm__ volatile("fxsave %0":"=m"(g_pfpu[1][0])::"memory");
    __asm__ volatile("fxsave %0":"=m"(g_pfpu[2][0])::"memory");
    g_pn=3; g_pcur=0; g_ptick=0;
}
uint32_t amni_pci_cfg_addr(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg){
    return 0x80000000u|((uint32_t)bus<<16)|((uint32_t)dev<<11)|((uint32_t)fn<<8)|((uint32_t)reg&0xFCu);
}
uint64_t amni_pci_bar_base(uint32_t bar){ return (uint64_t)(bar&0xFFFFFFF0u); }
int amni_pci_bar_is_mem64(uint32_t bar){ return ((bar&0x1u)==0u)&&(((bar>>1)&0x3u)==0x2u); }
