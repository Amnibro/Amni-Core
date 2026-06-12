#ifndef AMNI_CORE_KSUBSTRATE_H
#define AMNI_CORE_KSUBSTRATE_H
#include <stdint.h>
void amni_sub_build_gdt(uint8_t gdt[24]);
int amni_sub_gdt_probe(uint64_t* cs_before, uint64_t* cs_during);
void amni_sub_make_idt_gate(uint8_t* e, uint64_t handler, uint16_t sel, uint8_t type);
int amni_sub_idt_probe(uint32_t* trap_vec, uint32_t* trap_count);
int amni_sub_cowfault_probe(uint32_t* trap_vec, uint64_t* cr2out);
int amni_sub_cowfaultn_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_nodecow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_noderegions_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_noderealcow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_livecow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_livecow2_probe(uint32_t* trap_vec, int* leaf_out);
uint64_t amni_sub_pte(uint64_t addr, uint64_t flags);
int amni_sub_paging_probe(uint64_t* our_cr3, int* using_1gib, uint64_t fb_base);
int amni_sub_map_window_probe(uint64_t vaddr, uint64_t phys);
uint64_t amni_sub_map_window(uint64_t vaddr_base, uint64_t size, uint64_t phys_base);
int amni_sub_run_window_probe(uint64_t vaddr, uint64_t phys);
int amni_sub_cow_probe(uint64_t vaddr, uint64_t pp, uint64_t cp);
int amni_sub_fork_probe(uint64_t vaddr, uint64_t pp, uint64_t cp);
uint64_t amni_sub_dup_window(uint64_t vbase, uint64_t pp, uint64_t cp);
uint64_t amni_sub_fork2_cr3(uint64_t vb1, uint64_t pp1, uint64_t cp1, uint64_t vb2, uint64_t pp2, uint64_t cp2);
uint64_t amni_sub_fork2_cr3n(int idx, uint64_t vb1, uint64_t pp1, uint64_t cp1, uint64_t vb2, uint64_t pp2, uint64_t cp2);
void amni_sub_cow2_pt_reset(void);
int amni_sub_sched_fork_probe(uint64_t vaddr, uint64_t pp, uint64_t cp);
int amni_sub_proc_probe(uint64_t vaddr, uint64_t pp, uint64_t cp, uint32_t* po, uint32_t* co, uint32_t* ro);
int amni_sub_exec_probe(uint64_t vaddr, uint64_t pp, uint64_t cp, uint64_t cp2, uint32_t* e1, uint32_t* e2, uint32_t* e3, uint32_t* r2, uint32_t* r3);
int amni_sub_forkcow_run(uint64_t vaddr, uint64_t pp, uint64_t cp, int seed, uint32_t* child_out, uint32_t* parent_out);
int amni_sub_coro_probe(uint64_t vaddr, uint64_t ppA, uint64_t ppB, uint32_t* gA, uint32_t* gB, char** order_out, int* order_len);
int amni_sub_concur_fork_probe(uint64_t vaddr, uint64_t ppP, uint64_t ppC, uint32_t* gP, uint32_t* gC, char** order_out, int* order_len, uint32_t* reaped);
int amni_sub_dual_cow_probe(uint64_t vb1, uint64_t vb2, uint64_t pp1, uint64_t pp2, uint64_t cp1, uint64_t cp2, int* o1, int* o2);
int amni_sub_concur_dual_probe(uint64_t vb1, uint64_t vb2, uint64_t pp1, uint64_t pp2, uint64_t cp1, uint64_t cp2, uint32_t* gP1, uint32_t* gP2, uint32_t* gC1, uint32_t* gC2, char** order_out, int* order_len, uint32_t* reaped);
uint32_t amni_sub_pit_divisor(uint32_t hz);
int amni_sub_timer_probe(uint32_t* ticks);
uint32_t amni_sub_pack_pixel(uint8_t r, uint8_t g, uint8_t b, int bgr);
uint32_t amni_sub_tick(void);
void amni_sub_prepare(void);
void amni_sub_takeover_install(void);
typedef struct{ uint64_t rsp; }amni_kthread_t;
uint64_t amni_sub_seed_stack(uint8_t* stack, uint32_t size, void(*entry)(void));
void amni_sub_switch(uint64_t* save_to, uint64_t load_from);
int amni_sub_sched_demo(char** out_log);
uint64_t amni_sub_seed_preempt(uint8_t* stack, uint32_t size, void(*entry)(void), uint64_t cs, uint64_t ss);
void amni_sub_start_preempt(void(*tb)(void), void(*tc)(void));
uint32_t amni_pci_cfg_addr(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg);
uint64_t amni_pci_bar_base(uint32_t bar);
int amni_pci_bar_is_mem64(uint32_t bar);
#endif
