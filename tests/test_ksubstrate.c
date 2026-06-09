#include <stdio.h>
#include <stdint.h>
#include "amni_core/ksubstrate.h"
int main(void){
    uint8_t g[24]; amni_sub_build_gdt(g);
    uint64_t nul=0,code=0,data=0;
    for(int i=0;i<8;i++){nul|=(uint64_t)g[i]<<(i*8);code|=(uint64_t)g[8+i]<<(i*8);data|=(uint64_t)g[16+i]<<(i*8);}
    int ok=1;
    if(nul!=0){printf("FAIL null descriptor %016llx\n",(unsigned long long)nul);ok=0;}else printf("PASS null descriptor\n");
    if(code!=0x00AF9A000000FFFFull){printf("FAIL code desc %016llx\n",(unsigned long long)code);ok=0;}else printf("PASS 64-bit code descriptor 0x00AF9A000000FFFF\n");
    if(data!=0x00CF92000000FFFFull){printf("FAIL data desc %016llx\n",(unsigned long long)data);ok=0;}else printf("PASS data descriptor 0x00CF92000000FFFF\n");
    if(!(g[8+6]&0x20)){printf("FAIL code L (long-mode) bit not set\n");ok=0;}else printf("PASS code descriptor L (long-mode) bit set\n");
    if(!(g[8+5]&0x80)){printf("FAIL code present bit not set\n");ok=0;}else printf("PASS code descriptor present + DPL0 executable\n");
    uint8_t e[16]; amni_sub_make_idt_gate(e,0x1122334455667788ull,0x0038,0x8E);
    uint64_t off=(uint64_t)e[0]|((uint64_t)e[1]<<8)|((uint64_t)e[6]<<16)|((uint64_t)e[7]<<24)|((uint64_t)e[8]<<32)|((uint64_t)e[9]<<40)|((uint64_t)e[10]<<48)|((uint64_t)e[11]<<56);
    uint16_t sel=(uint16_t)(e[2]|(e[3]<<8));
    if(off!=0x1122334455667788ull){printf("FAIL IDT gate offset split %016llx\n",(unsigned long long)off);ok=0;}else printf("PASS IDT gate 64-bit offset split (lo16/mid16/hi32)\n");
    if(sel!=0x0038){printf("FAIL IDT gate selector %04x\n",sel);ok=0;}else printf("PASS IDT gate selector field\n");
    if(e[4]!=0){printf("FAIL IDT gate IST != 0\n");ok=0;}else printf("PASS IDT gate IST=0 (current stack)\n");
    if(e[5]!=0x8E){printf("FAIL IDT gate type %02x (want 0x8E)\n",e[5]);ok=0;}else printf("PASS IDT gate type 0x8E (present, DPL0, 64-bit interrupt gate)\n");
    if(e[12]||e[13]||e[14]||e[15]){printf("FAIL IDT gate reserved nonzero\n");ok=0;}else printf("PASS IDT gate reserved zero\n");
    uint64_t pe=amni_sub_pte(0x12345000ull,1ull|2ull);
    if(pe!=(0x12345000ull|3ull)){printf("FAIL PTE present|rw %016llx\n",(unsigned long long)pe);ok=0;}else printf("PASS PTE present|rw + 4KiB-aligned address\n");
    uint64_t pg=amni_sub_pte(0x40000000ull,1ull|2ull|0x80ull);
    if(pg!=(0x40000000ull|0x83ull)){printf("FAIL PTE 1GiB page %016llx\n",(unsigned long long)pg);ok=0;}else printf("PASS PTE large-page (PS) entry\n");
    uint64_t pm=amni_sub_pte(0x12345678ull,1ull);
    if(pm!=(0x12345000ull|1ull)){printf("FAIL PTE low-bit mask %016llx\n",(unsigned long long)pm);ok=0;}else printf("PASS PTE masks low 12 address bits (flags isolated)\n");
    if(amni_sub_pit_divisor(1000)!=1193u){printf("FAIL PIT divisor 1000Hz =%u\n",amni_sub_pit_divisor(1000));ok=0;}else printf("PASS PIT divisor 1000Hz = 1193\n");
    if(amni_sub_pit_divisor(100)!=11931u){printf("FAIL PIT divisor 100Hz =%u\n",amni_sub_pit_divisor(100));ok=0;}else printf("PASS PIT divisor 100Hz = 11931\n");
    if(amni_sub_pit_divisor(0)!=0u){printf("FAIL PIT divisor 0 guard\n");ok=0;}else printf("PASS PIT divisor 0 guard (no div-by-zero)\n");
    uint32_t pb=amni_sub_pack_pixel(0x12,0x34,0x56,1);
    if(pb!=0xFF123456u){printf("FAIL pack BGRX %08x\n",pb);ok=0;}else printf("PASS pack_pixel BGRX (b|g<<8|r<<16|FF)\n");
    uint32_t pr=amni_sub_pack_pixel(0x12,0x34,0x56,0);
    if(pr!=0xFF563412u){printf("FAIL pack RGBX %08x\n",pr);ok=0;}else printf("PASS pack_pixel RGBX byte order\n");
    static uint8_t stk[4096] __attribute__((aligned(16)));
    uint64_t rsp=amni_sub_seed_stack(stk,sizeof(stk),(void(*)(void))0xABCDEF12340ull);
    uint64_t* sp=(uint64_t*)(uintptr_t)rsp;
    int seedok=1;
    for(int i=0;i<8;i++)if(sp[i]!=0){seedok=0;}
    if(!seedok){printf("FAIL seed_stack saved regs not zero\n");ok=0;}else printf("PASS seed_stack 8 callee-saved slots zeroed\n");
    if(sp[8]!=0xABCDEF12340ull){printf("FAIL seed_stack entry slot %016llx\n",(unsigned long long)sp[8]);ok=0;}else printf("PASS seed_stack entry at the ret slot (pop x8 -> ret -> entry)\n");
    if((rsp&0xFull)!=0){printf("FAIL seed_stack rsp not 16-aligned %016llx\n",(unsigned long long)rsp);ok=0;}else printf("PASS seed_stack rsp 16-aligned (entry sees rsp%%16==8 after ret)\n");
    if(rsp<(uint64_t)(uintptr_t)stk||rsp>=(uint64_t)(uintptr_t)stk+sizeof(stk)){printf("FAIL seed_stack rsp out of bounds\n");ok=0;}else printf("PASS seed_stack rsp within the thread stack\n");
    static uint8_t pstk[8192] __attribute__((aligned(16)));
    uint64_t pf=amni_sub_seed_preempt(pstk,sizeof(pstk),(void(*)(void))0xCAFE1000ull,0x08ull,0x10ull);
    uint64_t* fp=(uint64_t*)(uintptr_t)pf;
    uint64_t run_top=((((uint64_t)(uintptr_t)pstk)+sizeof(pstk))&~0xFull)-8ull;
    int pz=1; for(int i=0;i<15;i++)if(fp[i]!=0)pz=0;
    if(!pz){printf("FAIL seed_preempt 15 GP regs not zero\n");ok=0;}else printf("PASS seed_preempt 15 GP-reg slots zeroed (ISR pop layout)\n");
    if(fp[15]!=0xCAFE1000ull){printf("FAIL seed_preempt RIP %016llx\n",(unsigned long long)fp[15]);ok=0;}else printf("PASS seed_preempt iret RIP = entry\n");
    if(fp[16]!=0x08ull){printf("FAIL seed_preempt CS %016llx\n",(unsigned long long)fp[16]);ok=0;}else printf("PASS seed_preempt iret CS = 0x08\n");
    if(fp[17]!=0x202ull){printf("FAIL seed_preempt RFLAGS %016llx\n",(unsigned long long)fp[17]);ok=0;}else printf("PASS seed_preempt iret RFLAGS = 0x202 (IF set)\n");
    if(fp[18]!=run_top){printf("FAIL seed_preempt RSP %016llx want %016llx\n",(unsigned long long)fp[18],(unsigned long long)run_top);ok=0;}else printf("PASS seed_preempt iret RSP = run_top (16-aligned-8)\n");
    if(fp[19]!=0x10ull){printf("FAIL seed_preempt SS %016llx\n",(unsigned long long)fp[19]);ok=0;}else printf("PASS seed_preempt iret SS = 0x10\n");
    if(amni_pci_cfg_addr(0,1,0,0x00)!=0x80000800u){printf("FAIL pci_cfg_addr(0,1,0,0) %08x\n",amni_pci_cfg_addr(0,1,0,0));ok=0;}else printf("PASS pci_cfg_addr enable+dev<<11\n");
    if(amni_pci_cfg_addr(0,2,0,0x10)!=0x80001010u){printf("FAIL pci_cfg_addr(0,2,0,0x10) %08x\n",amni_pci_cfg_addr(0,2,0,0x10));ok=0;}else printf("PASS pci_cfg_addr dev2 reg0x10\n");
    if(amni_pci_cfg_addr(5,3,1,0x09)!=(0x80000000u|(5u<<16)|(3u<<11)|(1u<<8)|0x08u)){printf("FAIL pci_cfg_addr reg-align\n");ok=0;}else printf("PASS pci_cfg_addr reg aligned to dword (0x09->0x08)\n");
    if(amni_pci_bar_base(0x80000004u)!=0x80000000ull){printf("FAIL bar_base\n");ok=0;}else printf("PASS pci_bar_base masks low 4 bits\n");
    if(amni_pci_bar_is_mem64(0x8000000Cu)!=1){printf("FAIL bar_is_mem64 true\n");ok=0;}else printf("PASS pci_bar_is_mem64 detects 64-bit memory BAR\n");
    if(amni_pci_bar_is_mem64(0x80000000u)!=0){printf("FAIL bar_is_mem64 false (32-bit)\n");ok=0;}else printf("PASS pci_bar_is_mem64 false for 32-bit BAR\n");
    printf(ok?"\nALL KSUBSTRATE TESTS PASS (GDT + IDT-gate + PTE + PIT-divisor + pixel-pack + stack-seed + preempt-frame + pci-decode)\n":"\nFAILED\n");
    return ok?0:1;
}
