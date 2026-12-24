#ifndef AMNI_HELIUM_EFI_HRT_HW_H
#define AMNI_HELIUM_EFI_HRT_HW_H
#include <stdint.h>
#if defined(__aarch64__)
static inline uint64_t hr_rdcs(void){return 0;}
static inline uint16_t hr_rdgs(void){return 0;}
static inline uint64_t hr_rdcr0(void){return 0;}
static inline void hr_wrcr0(uint64_t v){(void)v;}
static inline uint64_t hr_rdcr2(void){uint64_t v=0;__asm__ volatile("mrs %0, far_el1":"=r"(v));return v;}
static inline uint64_t hr_rdcr3(void){return 0;}
static inline void hr_wrcr3(uint64_t v){(void)v;}
static inline void hr_cli(void){__asm__ volatile("msr daifset, #2":::"memory");}
static inline void hr_sti(void){__asm__ volatile("msr daifclr, #2":::"memory");}
static inline void hr_pause(void){__asm__ volatile("yield");}
static inline void hr_invlpg(uint64_t a){(void)a;__asm__ volatile("dsb ish; isb":::"memory");}
static inline void hr_sgdt(uint64_t p){(void)p;}
static inline void hr_lgdt(uint64_t p){(void)p;}
static inline void hr_sidt(uint64_t p){(void)p;}
static inline void hr_lidt(uint64_t p){(void)p;}
static inline void hr_wrmsr(uint32_t msr,uint64_t v){(void)msr;(void)v;}
static inline void hr_fxsave(uint64_t p){(void)p;}
static inline void hr_fxrstor(uint64_t p){(void)p;}
static inline int32_t hr_cpuid_1gib(void){return 1;}
static inline uint64_t hr_frame_addr(void){return(uint64_t)(uintptr_t)__builtin_frame_address(0);}
static inline uint64_t hr_irq_sym(int32_t k){(void)k;return 0;}
static inline uint64_t hr_cr4_clear(uint64_t m){(void)m;return 0;}
static inline uint32_t hr_xcr0(void){return 0;}
static inline uint32_t hr_avx_on(void){return 0;}
static inline uint8_t hr_vld1(uint64_t p){return *(volatile uint8_t*)(uintptr_t)p;}
static inline uint32_t hr_vld4(uint64_t p){return *(volatile uint32_t*)(uintptr_t)p;}
static inline uint64_t hr_vld8(uint64_t p){return *(volatile uint64_t*)(uintptr_t)p;}
static inline void hr_vst4(uint64_t p,uint32_t v){*(volatile uint32_t*)(uintptr_t)p=v;}
static inline void hr_vst8(uint64_t p,uint64_t v){*(volatile uint64_t*)(uintptr_t)p=v;}
extern int32_t amni_setjmp(uint64_t buf);
extern void amni_longjmp(uint64_t buf,int32_t val);
extern void amni_longjmp_cr3(uint64_t buf,int32_t val,uint64_t cr3);
#else
static inline uint64_t hr_rdcs(void){uint64_t v=0;__asm__ volatile("mov %%cs,%0":"=r"(v));return v;}
static inline uint16_t hr_rdgs(void){uint16_t v=0;__asm__ volatile("mov %%gs,%0":"=r"(v));return v;}
static inline uint64_t hr_rdcr0(void){uint64_t v=0;__asm__ volatile("mov %%cr0,%0":"=r"(v));return v;}
static inline void hr_wrcr0(uint64_t v){__asm__ volatile("mov %0,%%cr0"::"r"(v):"memory");}
static inline uint64_t hr_rdcr2(void){uint64_t v=0;__asm__ volatile("mov %%cr2,%0":"=r"(v));return v;}
static inline uint64_t hr_rdcr3(void){uint64_t v=0;__asm__ volatile("mov %%cr3,%0":"=r"(v));return v;}
static inline void hr_wrcr3(uint64_t v){__asm__ volatile("mov %0,%%cr3"::"r"(v):"memory");}
static inline void hr_cli(void){__asm__ volatile("cli":::"memory");}
static inline void hr_sti(void){__asm__ volatile("sti":::"memory");}
static inline void hr_pause(void){__asm__ volatile("pause");}
static inline void hr_invlpg(uint64_t a){__asm__ volatile("invlpg (%0)"::"r"(a):"memory");}
static inline void hr_sgdt(uint64_t p){__asm__ volatile("sgdt (%0)"::"r"(p):"memory");}
static inline void hr_lgdt(uint64_t p){__asm__ volatile("lgdt (%0)"::"r"(p):"memory");}
static inline void hr_sidt(uint64_t p){__asm__ volatile("sidt (%0)"::"r"(p):"memory");}
static inline void hr_lidt(uint64_t p){__asm__ volatile("lidt (%0)"::"r"(p):"memory");}
static inline void hr_wrmsr(uint32_t msr,uint64_t v){uint32_t lo=(uint32_t)v,hi=(uint32_t)(v>>32);__asm__ volatile("wrmsr"::"c"(msr),"a"(lo),"d"(hi):"memory");}
static inline void hr_fxsave(uint64_t p){__asm__ volatile("fxsave (%0)"::"r"(p):"memory");}
static inline void hr_fxrstor(uint64_t p){__asm__ volatile("fxrstor (%0)"::"r"(p):"memory");}
static inline int32_t hr_cpuid_1gib(void){uint32_t a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000001u),"c"(0u));return(int32_t)((d>>26)&1u);}
static inline uint64_t hr_frame_addr(void){return(uint64_t)(uintptr_t)__builtin_frame_address(0);}
extern uint8_t amni_irq64_tab[],amni_irq32_tab[],amni_flt64_tab[],g_irq_fwidt[],g_irq_kidt[],g_irq_xs[],g_wbnk_lo[],g_wbnk_hi[],__ImageBase[];
static inline uint64_t hr_irq_sym(int32_t k){uint8_t*t[9]={amni_irq64_tab,amni_irq32_tab,g_irq_fwidt,g_irq_kidt,g_irq_xs,g_wbnk_lo,g_wbnk_hi,amni_flt64_tab,__ImageBase};return k>=0&&k<9?(uint64_t)(uintptr_t)t[k]:0;}
static inline uint64_t hr_cr4_clear(uint64_t m){uint64_t v;__asm__ volatile("mov %%cr4,%0":"=r"(v));if(v&m)__asm__ volatile("mov %0,%%cr4"::"r"(v&~m):"memory");return v;}
static inline uint32_t hr_xcr0(void){uint32_t a=1,b,c=0,d;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"+c"(c),"=d"(d));if(!(c&(1u<<27)))return 0;c=0;__asm__ volatile(".byte 0x0f,0x01,0xd0":"=a"(a),"=d"(d):"c"(c));return a;}
static inline uint32_t hr_avx_on(void){uint32_t a=1,b,c=0,d;uint64_t r;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"+c"(c),"=d"(d));if((c&(1u<<26))&&(c&(1u<<28))){__asm__ volatile("mov %%cr4,%0":"=r"(r));r|=(uint64_t)1<<18;__asm__ volatile("mov %0,%%cr4"::"r"(r));__asm__ volatile(".byte 0x0f,0x01,0xd1"::"a"(7u),"d"(0u),"c"(0u));}return hr_xcr0();}
static inline uint8_t hr_vld1(uint64_t p){return *(volatile uint8_t*)(uintptr_t)p;}
static inline uint32_t hr_vld4(uint64_t p){return *(volatile uint32_t*)(uintptr_t)p;}
static inline uint64_t hr_vld8(uint64_t p){return *(volatile uint64_t*)(uintptr_t)p;}
static inline void hr_vst4(uint64_t p,uint32_t v){*(volatile uint32_t*)(uintptr_t)p=v;}
static inline void hr_vst8(uint64_t p,uint64_t v){*(volatile uint64_t*)(uintptr_t)p=v;}
extern int32_t amni_setjmp(uint64_t buf) __attribute__((sysv_abi));
extern void amni_longjmp(uint64_t buf,int32_t val) __attribute__((sysv_abi));
extern void amni_longjmp_cr3(uint64_t buf,int32_t val,uint64_t cr3) __attribute__((sysv_abi));
#endif
extern void hr_jump_elf(uint64_t sp,uint64_t api,uint64_t entry);
extern void hr_jump_pe(uint64_t sp,uint64_t ctx,uint64_t entry);
extern void amni_exec_tramp_write(void);
extern void amni_exec_tramp_read(void);
extern void amni_exec_tramp_exit(void);
extern void amni_exec_tramp_mmap(void);
extern void amni_exec_tramp_munmap(void);
extern void amni_exec_tramp_brk(void);
static inline uint64_t hr_addr_tramp_write(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_write;}
static inline uint64_t hr_addr_tramp_read(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_read;}
static inline uint64_t hr_addr_tramp_exit(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_exit;}
static inline uint64_t hr_addr_tramp_mmap(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_mmap;}
static inline uint64_t hr_addr_tramp_munmap(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_munmap;}
static inline uint64_t hr_addr_tramp_brk(void){return(uint64_t)(uintptr_t)&amni_exec_tramp_brk;}
extern uint64_t amni_win32_cmdlineW(void);
extern uint8_t g_seg32_oldg[],g_seg32_newg[];
static inline uint64_t hr_ptr_seg32_oldg(void){return(uint64_t)(uintptr_t)g_seg32_oldg;}
static inline uint64_t hr_ptr_seg32_newg(void){return(uint64_t)(uintptr_t)g_seg32_newg;}
extern void hr_seg32_probe_asm(uint64_t sentbuf,uint64_t fwd6,uint64_t backptr6);
extern uint8_t g_sub_gdt[],g_sub_newgdtr[],g_sub_oldgdtr[],g_sub_idt[],g_sub_newidtr[],g_sub_oldidtr[];
extern uint64_t g_sub_cs_seen;
static inline uint64_t hr_ptr_sub_gdt(void){return(uint64_t)(uintptr_t)g_sub_gdt;}
static inline uint64_t hr_ptr_sub_newgdtr(void){return(uint64_t)(uintptr_t)g_sub_newgdtr;}
static inline uint64_t hr_ptr_sub_oldgdtr(void){return(uint64_t)(uintptr_t)g_sub_oldgdtr;}
static inline uint64_t hr_ptr_sub_idt(void){return(uint64_t)(uintptr_t)g_sub_idt;}
static inline uint64_t hr_ptr_sub_newidtr(void){return(uint64_t)(uintptr_t)g_sub_newidtr;}
static inline uint64_t hr_ptr_sub_oldidtr(void){return(uint64_t)(uintptr_t)g_sub_oldidtr;}
static inline uint64_t hr_get_sub_cs_seen(void){return g_sub_cs_seen;}
static inline void hr_set_sub_cs_seen(uint64_t v){g_sub_cs_seen=v;}
extern void amni_sub_isr_bp(void);
extern void amni_sub_isr_def(void);
extern void amni_sub_isr_timer(void);
extern void amni_sub_isr_pf(void);
extern void amni_sub_isr_timer_preempt(void);
extern void amni_sub_switch(uint64_t save_rsp,uint64_t load_rsp);
extern void amni_sub_coro_switch(uint64_t save_rsp,uint64_t load_rsp,uint64_t load_cr3);
extern void amni_wp_switch(uint64_t save_rsp,uint64_t load_rsp,uint64_t load_cr3);
extern void amni_exec_ret(int32_t code);
extern void amni_kth_exit(void);
extern void amni_kth_yield(void);
extern void efi_exec_sleep(uint32_t ms);
extern void w32_cs_enter(uint64_t cs);
extern void w32_cs_leave(uint64_t cs);
extern int32_t w32_sys_poll(uint32_t n,uint64_t hs,int32_t all);
extern void hr_sub_gdt_probe_asm(uint64_t csb);
extern void hr_sub_idt_probe_asm(void);
extern void hr_sub_takeover_asm(uint64_t cr3);
extern void amni_sub_forkkid_pic(void);
static inline uint64_t hr_addr_sub_isr_bp(void){return(uint64_t)(uintptr_t)&amni_sub_isr_bp;}
static inline uint64_t hr_addr_sub_isr_def(void){return(uint64_t)(uintptr_t)&amni_sub_isr_def;}
static inline uint64_t hr_addr_sub_isr_timer(void){return(uint64_t)(uintptr_t)&amni_sub_isr_timer;}
static inline uint64_t hr_addr_sub_isr_pf(void){return(uint64_t)(uintptr_t)&amni_sub_isr_pf;}
static inline uint64_t hr_addr_sub_isr_timer_preempt(void){return(uint64_t)(uintptr_t)&amni_sub_isr_timer_preempt;}
static inline uint64_t hr_addr_sub_forkkid(void){return(uint64_t)(uintptr_t)&amni_sub_forkkid_pic;}
extern void amni_efi_get_sourced(uint64_t ib,uint64_t isz,uint64_t stk,uint64_t mlo,uint64_t mhi);
extern uint64_t g_ud_ret0_go;
static inline uint64_t hr_ud_ret0_go(void){return g_ud_ret0_go;}
extern void amni_linux_ud_yield(void);
static inline uint64_t hr_addr_ud_yield(void){return(uint64_t)(uintptr_t)&amni_linux_ud_yield;}
extern int32_t amni_linux_reexec_on_crash(void);
extern void amni_linux_wake_all(void);
extern uint64_t amni_linux_ud_resume_rip(void);
extern int32_t amni_linux_nls_keep(void);
extern int32_t amni_linux_saw_sevent(void);
extern int32_t amni_linux_hmap_armed(void);
extern int32_t amni_linux_hrun_go(void);
extern uint64_t amni_linux_hud_rip(void);
extern uint8_t g_l32_gdt[],g_l32_idt[],g_l32_tss[],g_l32_iststk[],g_l32_jmp[];
extern uint8_t g_l32_oldgdtr[],g_l32_oldidtr[],g_l32_newgdtr[],g_l32_newidtr[],g_l32_farjmp[];
extern uint64_t g_l32_procr3,g_l32_fwcr3,g_l32_isrframe,g_l32_cr2,g_l32_frame[];
extern uint32_t g_l32_arg6;
extern int32_t g_l32_fault,g_l32_faultvec;
extern uint16_t g_l32_sel32d,g_l32_sel32c,g_l32_tsssel,g_l32_loadgs,g_l32_winfs;
extern uint8_t g_l32_dogs;
static inline uint64_t hr_ptr_l32_gdt(void){return(uint64_t)(uintptr_t)g_l32_gdt;}
static inline uint64_t hr_ptr_l32_idt(void){return(uint64_t)(uintptr_t)g_l32_idt;}
static inline uint64_t hr_ptr_l32_tss(void){return(uint64_t)(uintptr_t)g_l32_tss;}
static inline uint64_t hr_ptr_l32_iststk(void){return(uint64_t)(uintptr_t)g_l32_iststk;}
static inline uint64_t hr_ptr_l32_jmp(void){return(uint64_t)(uintptr_t)g_l32_jmp;}
static inline uint64_t hr_ptr_l32_newgdtr(void){return(uint64_t)(uintptr_t)g_l32_newgdtr;}
static inline uint64_t hr_ptr_l32_newidtr(void){return(uint64_t)(uintptr_t)g_l32_newidtr;}
static inline uint64_t hr_ptr_l32_farjmp(void){return(uint64_t)(uintptr_t)g_l32_farjmp;}
static inline uint64_t hr_ptr_l32_frame(void){return(uint64_t)(uintptr_t)g_l32_frame;}
static inline uint64_t hr_get_l32_procr3(void){return g_l32_procr3;}
static inline void hr_set_l32_procr3(uint64_t v){g_l32_procr3=v;}
static inline void hr_set_l32_fwcr3(uint64_t v){g_l32_fwcr3=v;}
static inline uint64_t hr_get_l32_isrframe(void){return g_l32_isrframe;}
static inline void hr_set_l32_isrframe(uint64_t v){g_l32_isrframe=v;}
static inline uint64_t hr_get_l32_cr2(void){return g_l32_cr2;}
static inline uint32_t hr_get_l32_arg6(void){return g_l32_arg6;}
static inline int32_t hr_get_l32_fault(void){return g_l32_fault;}
static inline void hr_set_l32_fault(int32_t v){g_l32_fault=v;}
static inline int32_t hr_get_l32_faultvec(void){return g_l32_faultvec;}
static inline void hr_set_l32_sel32d(uint16_t v){g_l32_sel32d=v;}
static inline void hr_set_l32_sel32c(uint16_t v){g_l32_sel32c=v;}
static inline void hr_set_l32_tsssel(uint16_t v){g_l32_tsssel=v;}
static inline void hr_set_l32_loadgs(uint16_t v){g_l32_loadgs=v;}
static inline void hr_set_l32_winfs(uint16_t v){g_l32_winfs=v;}
static inline void hr_set_l32_dogs(uint8_t v){g_l32_dogs=v;}
extern int64_t amni_l32_cb_enter(uint32_t fn,uint32_t esp32,uint64_t spslot) __attribute__((sysv_abi));
extern void amni_l32_cb_leave(uint64_t sp,uint64_t ret) __attribute__((sysv_abi));
extern void hr_l32_save_segs(void);
extern void hr_l32_restore_env(void);
extern void hr_l32_enter_compat(void);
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
static inline uint64_t hr_addr_l32_isr(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&amni_l32_isr_def;
		case 1:return(uint64_t)(uintptr_t)&amni_l32_isr_de;
		case 2:return(uint64_t)(uintptr_t)&amni_l32_isr_ud;
		case 3:return(uint64_t)(uintptr_t)&amni_l32_isr_nm;
		case 4:return(uint64_t)(uintptr_t)&amni_l32_isr_df;
		case 5:return(uint64_t)(uintptr_t)&amni_l32_isr_ts;
		case 6:return(uint64_t)(uintptr_t)&amni_l32_isr_np;
		case 7:return(uint64_t)(uintptr_t)&amni_l32_isr_ss;
		case 8:return(uint64_t)(uintptr_t)&amni_l32_isr_gp;
		case 9:return(uint64_t)(uintptr_t)&amni_l32_isr_pf;
		case 10:return(uint64_t)(uintptr_t)&amni_l32_isr_mf;
		case 11:return(uint64_t)(uintptr_t)&amni_l32_isr_ac;
		case 12:return(uint64_t)(uintptr_t)&amni_l32_isr_xf;
		default:return(uint64_t)(uintptr_t)&amni_l32_isr_int80;
	}
}
extern void amni_sub_make_idt_gate(uint64_t e,uint64_t handler,uint16_t sel,uint8_t tp);
extern uint64_t amni_sub_map_window(uint64_t vb,uint64_t sz,uint64_t pb);
extern void seg32_make_desc(uint64_t d,uint32_t base,uint32_t lim,uint8_t acc,uint8_t fl);
extern uint64_t seg32_read_cs(void);
extern void seg32_read_gdtr(uint64_t lim,uint64_t base);
extern int64_t amni_linux_dispatch(uint64_t nr,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t a6);
extern int32_t amni_efi_fd_blocking(int32_t fd);
extern void amni_efi_fdtab_save(int32_t ctx);
extern void amni_efi_fdtab_load(int32_t ctx);
extern void amni_efi_fdtab_fork(int32_t child);
extern uint8_t gFontMode,gFontAA,gTH_id,caps_lock,gNetUp;
extern int32_t gGlassMul,gTH_custombg,gTH_center,gTB_startX,gTB_startW,gTB_winX0,gTB_winSpace,gTB_winW;
extern int32_t gCursorStyle,g_cursor_link,g_flip_force_full,g_substrate_active;
extern uint32_t gTH_accent,gTH_tbA,gTH_tbB,gTH_title,gTH_winbody,gTH_winborder,gTH_taskfg,gTH_glass,gFlipStrips,gFlipStripTotal;
extern uint64_t gTaskGlassCache;
extern int32_t coop_active_count(void);
static inline uint64_t hr_gfx_sym(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&gFontMode;
		case 1:return(uint64_t)(uintptr_t)&gFontAA;
		case 2:return(uint64_t)(uintptr_t)&gGlassMul;
		case 3:return(uint64_t)(uintptr_t)&gTH_accent;
		case 4:return(uint64_t)(uintptr_t)&gTH_tbA;
		case 5:return(uint64_t)(uintptr_t)&gTH_tbB;
		case 6:return(uint64_t)(uintptr_t)&gTH_title;
		case 7:return(uint64_t)(uintptr_t)&gTH_winbody;
		case 8:return(uint64_t)(uintptr_t)&gTH_winborder;
		case 9:return(uint64_t)(uintptr_t)&gTH_taskfg;
		case 10:return(uint64_t)(uintptr_t)&gTH_glass;
		case 11:return(uint64_t)(uintptr_t)&gTH_id;
		case 12:return(uint64_t)(uintptr_t)&gTH_custombg;
		case 13:return(uint64_t)(uintptr_t)&gTH_center;
		case 14:return(uint64_t)(uintptr_t)&gTB_startX;
		case 15:return(uint64_t)(uintptr_t)&gTB_startW;
		case 16:return(uint64_t)(uintptr_t)&gTB_winX0;
		case 17:return(uint64_t)(uintptr_t)&gTB_winSpace;
		case 18:return(uint64_t)(uintptr_t)&gTB_winW;
		case 19:return(uint64_t)(uintptr_t)&gCursorStyle;
		case 20:return(uint64_t)(uintptr_t)&g_cursor_link;
		case 21:return(uint64_t)(uintptr_t)&gFlipStrips;
		case 22:return(uint64_t)(uintptr_t)&gFlipStripTotal;
		case 23:return(uint64_t)(uintptr_t)&g_flip_force_full;
		case 24:return(uint64_t)(uintptr_t)&gTaskGlassCache;
		case 25:return(uint64_t)(uintptr_t)&g_substrate_active;
		case 26:return(uint64_t)(uintptr_t)&caps_lock;
		default:return(uint64_t)(uintptr_t)&gNetUp;
	}
}
extern uint64_t gfx_font8x8_ptr(void);
extern uint64_t gfx_font8x16_ptr(void);
extern uint64_t gfx_fui_adv_ptr(void);
extern uint64_t gfx_fui_gw_ptr(void);
extern uint64_t gfx_fui_gh_ptr(void);
extern uint64_t gfx_fui_xoff_ptr(void);
extern uint64_t gfx_fui_yoff_ptr(void);
extern uint64_t gfx_fui_data_ptr(void);
extern uint32_t gfx_fui_off(int32_t i);
extern uint64_t gfx_fmono_adv_ptr(void);
extern uint64_t gfx_fmono_gw_ptr(void);
extern uint64_t gfx_fmono_gh_ptr(void);
extern uint64_t gfx_fmono_xoff_ptr(void);
extern uint64_t gfx_fmono_yoff_ptr(void);
extern uint64_t gfx_fmono_data_ptr(void);
extern uint32_t gfx_fmono_off(int32_t i);
extern int32_t g_unimpl_trace;
extern uint64_t g_acmdln_var,g_wcmdln_var;
static inline uint64_t hr_w32_sym(int32_t k){
	if(k==0)return(uint64_t)(uintptr_t)&g_unimpl_trace;
	if(k==1)return(uint64_t)(uintptr_t)&g_acmdln_var;
	return(uint64_t)(uintptr_t)&g_wcmdln_var;
}
static inline int32_t hr_xadd4(uint64_t p,int32_t v){return __atomic_fetch_add((volatile int32_t*)(uintptr_t)p,v,__ATOMIC_SEQ_CST);}
static inline int32_t hr_xchg4(uint64_t p,int32_t v){return __atomic_exchange_n((volatile int32_t*)(uintptr_t)p,v,__ATOMIC_SEQ_CST);}
static inline int32_t hr_cmpxchg4(uint64_t p,int32_t ex,int32_t cmp){int32_t c=cmp;__atomic_compare_exchange_n((volatile int32_t*)(uintptr_t)p,&c,ex,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);return c;}
static inline int64_t hr_xadd8(uint64_t p,int64_t v){return __atomic_fetch_add((volatile int64_t*)(uintptr_t)p,v,__ATOMIC_SEQ_CST);}
static inline int64_t hr_xchg8(uint64_t p,int64_t v){return __atomic_exchange_n((volatile int64_t*)(uintptr_t)p,v,__ATOMIC_SEQ_CST);}
static inline int64_t hr_cmpxchg8(uint64_t p,int64_t ex,int64_t cmp){int64_t c=cmp;__atomic_compare_exchange_n((volatile int64_t*)(uintptr_t)p,&c,ex,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);return c;}
extern uint64_t w32_xmalloc(uint64_t sz);
extern void w32_xfree(uint64_t p);
extern void w32_set_last_error(uint32_t e);
extern uint32_t w32_get_last_error(void);
extern uint32_t w32_get_tick(void);
extern uint64_t w32_wf_get(uint64_t h);
extern int32_t w32_close_handle(uint64_t h);
extern uint64_t w32_virtual_alloc(uint64_t a,uint64_t sz,uint32_t at,uint32_t pr);
extern int32_t w32_virtual_free(uint64_t a,uint64_t sz,uint32_t ft);
extern int32_t w32_process_prng(uint64_t buf,uint64_t sz);
extern uint64_t w32_get_guest32(void);
extern uint64_t w32_get_write(void);
extern uint32_t w32_win_fnv1a(uint64_t s);
extern int32_t w32_streq(uint64_t a,uint64_t b);
extern uint64_t w32_gui_resolve(uint64_t func);
extern uint64_t amni_win32_dc_surface(uint64_t hdc,int32_t touch);
extern void amni_win32_set_dc_hook(uint64_t f);
extern uint64_t amni_mono_ns(void);
extern void w32_gui_reset(void);
extern uint64_t w32_sys_resolve(uint64_t func);
extern void w32_sys_reset(void);
extern int32_t w32_sys_close(uint64_t h);
extern uint64_t w32_sys_create_thread(uint64_t sa,uint64_t ss,uint64_t fn,uint64_t param,uint32_t fl,uint64_t tid);
extern uint64_t w32_sys_sync_get(uint64_t h);
extern uint64_t w32_sys_create_event(uint64_t sa,int32_t mr,int32_t init,uint64_t name);
extern int32_t w32_sys_set_event(uint64_t h);
extern int32_t w32_sys_reset_event(uint64_t h);
extern uint32_t w32_sys_wait_multi(uint32_t cnt,uint64_t hs,int32_t wall,uint32_t ms,int32_t alert);
extern int32_t w32_sys_get_ver_w(uint64_t vi);
extern uint64_t w32_net_resolve(uint64_t func);
extern int32_t w32_net_close(uint64_t h);
#if defined(__aarch64__)
static inline uint64_t hr_rdmsr(uint32_t msr){(void)msr;return 0;}
static inline void hr_ltr(uint16_t sel){(void)sel;}
static inline uint16_t hr_rdss(void){return 0;}
static inline uint16_t hr_rdds(void){return 0;}
static inline uint16_t hr_rdes(void){return 0;}
static inline void hr_mfence(void){__asm__ volatile("dsb sy":::"memory");}
static inline void hr_lfence(void){__asm__ volatile("dsb ld":::"memory");}
static inline uint32_t hr_inl(uint16_t p){(void)p;return 0;}
static inline void hr_outl(uint16_t p,uint32_t v){(void)p;(void)v;}
#else
static inline uint64_t hr_rdmsr(uint32_t msr){uint32_t lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(msr));return((uint64_t)hi<<32)|lo;}
static inline void hr_ltr(uint16_t sel){__asm__ volatile("ltr %0"::"r"(sel):"memory");}
static inline uint16_t hr_rdss(void){uint16_t v=0;__asm__ volatile("mov %%ss,%0":"=r"(v));return v;}
static inline uint16_t hr_rdds(void){uint16_t v=0;__asm__ volatile("mov %%ds,%0":"=r"(v));return v;}
static inline uint16_t hr_rdes(void){uint16_t v=0;__asm__ volatile("mov %%es,%0":"=r"(v));return v;}
static inline void hr_mfence(void){__asm__ volatile("mfence":::"memory");}
static inline void hr_lfence(void){__asm__ volatile("lfence":::"memory");}
static inline uint32_t hr_inl(uint16_t p){uint32_t v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void hr_outl(uint16_t p,uint32_t v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p));}
#endif
static inline uint16_t hr_vld2(uint64_t p){return *(volatile uint16_t*)(uintptr_t)p;}
static inline void hr_vst1(uint64_t p,uint8_t v){*(volatile uint8_t*)(uintptr_t)p=v;}
static inline void hr_vst2(uint64_t p,uint16_t v){*(volatile uint16_t*)(uintptr_t)p=v;}
extern uint64_t g_syscall_ctx,g_flt_rip,g_flt_rip_ptr,g_flt_rsp,g_isr_entry_n;
extern uint64_t g_pf_rax,g_pf_rcx,g_pf_rsi,g_pf_rdi,g_pf_rbx,g_pf_rdx,g_pf_cr2_veryearly;
extern uint64_t g_pf_rbp,g_pf_r8,g_pf_r9,g_pf_r10,g_pf_r11,g_pf_r12,g_pf_r13,g_pf_r14,g_pf_r15;
extern uint64_t g_ovmf_pf_handler,g_df_rip,g_df_err,g_ovmf_df_handler,g_ud_v[];
extern uint64_t g_lx_ppvm_bump,g_lx_ppvm_hugebump;
extern uint8_t g_xmm_save[];
extern int32_t g_cow_mark_parent,g_lazy_pfdiag;
extern int32_t g_wine_test,g_lx_mmlog,g_lx_low2g,g_lx_spawned_wine,g_gui_test,g_wine_spawnbg,g_preempt_safe;
extern uint64_t g_wine_exec_gen,g_wine_img_base,g_wine_img_cur,g_wine_img_end;
extern uint64_t g_ws_pool_cur,g_ws_pool_end,g_mh_pool_cur,g_mh_pool_end,g_zp_pool_cur,g_zp_pool_end;
extern uint64_t g_zero_page_phys,g_zero_huge_phys,g_lx_high_bump;
extern uint64_t g_lx_nr,g_lx_a0,g_lx_a1,g_lx_a2,g_lx_a3,g_lx_a4,g_lx_a5;
extern uint64_t g_lx_ret_rip,g_lx_flags,g_lx_guest_rsp,g_lx_result,g_lx_ss,g_lx_win_cr3,g_lx_fw_cr3;
extern uint64_t g_lx_fk_rip,g_lx_fk_fl,g_lx_fk_cr3v,g_lx_fk_rsp,g_lx_fk_a0,g_lx_fk_a1,g_lx_fk_a2,g_lx_fk_a3,g_lx_fk_a4,g_lx_fk_a5;
extern uint64_t g_lx_fk_save,g_lx_fk_rax,g_lx_fk_rbx,g_lx_fk_rbp,g_lx_fk_r12,g_lx_fk_r13,g_lx_fk_r14,g_lx_fk_r15,g_lx_debug_resume_arg;
extern int32_t g_lx_in_program,g_lx_exited,g_lx_code,g_lx_cur_idx;
static inline uint64_t hr_esys_sym(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&g_syscall_ctx;
		case 1:return(uint64_t)(uintptr_t)&g_flt_rip;
		case 2:return(uint64_t)(uintptr_t)&g_flt_rip_ptr;
		case 3:return(uint64_t)(uintptr_t)&g_flt_rsp;
		case 4:return(uint64_t)(uintptr_t)&g_isr_entry_n;
		case 5:return(uint64_t)(uintptr_t)&g_pf_rax;
		case 6:return(uint64_t)(uintptr_t)&g_pf_rcx;
		case 7:return(uint64_t)(uintptr_t)&g_pf_rsi;
		case 8:return(uint64_t)(uintptr_t)&g_pf_rdi;
		case 9:return(uint64_t)(uintptr_t)&g_pf_rbx;
		case 10:return(uint64_t)(uintptr_t)&g_pf_rdx;
		case 11:return(uint64_t)(uintptr_t)&g_pf_cr2_veryearly;
		case 12:return(uint64_t)(uintptr_t)&g_pf_rbp;
		case 13:return(uint64_t)(uintptr_t)&g_pf_r8;
		case 14:return(uint64_t)(uintptr_t)&g_pf_r9;
		case 15:return(uint64_t)(uintptr_t)&g_pf_r10;
		case 16:return(uint64_t)(uintptr_t)&g_pf_r11;
		case 17:return(uint64_t)(uintptr_t)&g_pf_r12;
		case 18:return(uint64_t)(uintptr_t)&g_pf_r13;
		case 19:return(uint64_t)(uintptr_t)&g_pf_r14;
		case 20:return(uint64_t)(uintptr_t)&g_pf_r15;
		case 21:return(uint64_t)(uintptr_t)g_xmm_save;
		case 22:return(uint64_t)(uintptr_t)&g_ovmf_pf_handler;
		case 23:return(uint64_t)(uintptr_t)&g_df_rip;
		case 24:return(uint64_t)(uintptr_t)&g_df_err;
		case 25:return(uint64_t)(uintptr_t)&g_ovmf_df_handler;
		case 26:return(uint64_t)(uintptr_t)&g_ud_ret0_go;
		case 27:return(uint64_t)(uintptr_t)g_ud_v;
		case 28:return(uint64_t)(uintptr_t)&g_cow_mark_parent;
		case 29:return(uint64_t)(uintptr_t)&g_lazy_pfdiag;
		case 30:return(uint64_t)(uintptr_t)&g_lx_ppvm_bump;
		case 31:return(uint64_t)(uintptr_t)&g_lx_ppvm_hugebump;
		case 32:return(uint64_t)(uintptr_t)&g_wine_test;
		case 33:return(uint64_t)(uintptr_t)&g_wine_exec_gen;
		case 34:return(uint64_t)(uintptr_t)&g_wine_img_base;
		case 35:return(uint64_t)(uintptr_t)&g_wine_img_cur;
		case 36:return(uint64_t)(uintptr_t)&g_wine_img_end;
		case 37:return(uint64_t)(uintptr_t)&g_ws_pool_cur;
		case 38:return(uint64_t)(uintptr_t)&g_ws_pool_end;
		case 39:return(uint64_t)(uintptr_t)&g_mh_pool_cur;
		case 40:return(uint64_t)(uintptr_t)&g_mh_pool_end;
		case 41:return(uint64_t)(uintptr_t)&g_zp_pool_cur;
		case 42:return(uint64_t)(uintptr_t)&g_zp_pool_end;
		case 43:return(uint64_t)(uintptr_t)&g_zero_page_phys;
		case 44:return(uint64_t)(uintptr_t)&g_zero_huge_phys;
		case 45:return(uint64_t)(uintptr_t)&g_lx_mmlog;
		case 46:return(uint64_t)(uintptr_t)&g_lx_low2g;
		case 47:return(uint64_t)(uintptr_t)&g_lx_spawned_wine;
		case 48:return(uint64_t)(uintptr_t)&g_lx_high_bump;
		case 49:return(uint64_t)(uintptr_t)&g_gui_test;
		case 50:return(uint64_t)(uintptr_t)&g_wine_spawnbg;
		case 52:return(uint64_t)(uintptr_t)&g_xmm_save;
		default:return(uint64_t)(uintptr_t)&g_preempt_safe;
	}
}
extern uint32_t g_lx_xs;
extern uint64_t g_lx_kbase;
extern uint32_t g_exc_vec;extern uint8_t g_die_top[];extern void amni_exc0_isr(void);extern void amni_exc6_isr(void);extern void amni_exc13_isr(void);extern void hr_lx_die(void);
extern int32_t amni_linux_fault_die(uint64_t rp,uint64_t sig,uint64_t addr);
static inline uint64_t hr_lx_sym(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&g_lx_nr;
		case 1:return(uint64_t)(uintptr_t)&g_lx_a0;
		case 2:return(uint64_t)(uintptr_t)&g_lx_a1;
		case 3:return(uint64_t)(uintptr_t)&g_lx_a2;
		case 4:return(uint64_t)(uintptr_t)&g_lx_a3;
		case 5:return(uint64_t)(uintptr_t)&g_lx_a4;
		case 6:return(uint64_t)(uintptr_t)&g_lx_a5;
		case 7:return(uint64_t)(uintptr_t)&g_lx_ret_rip;
		case 8:return(uint64_t)(uintptr_t)&g_lx_flags;
		case 9:return(uint64_t)(uintptr_t)&g_lx_guest_rsp;
		case 10:return(uint64_t)(uintptr_t)&g_lx_result;
		case 11:return(uint64_t)(uintptr_t)&g_lx_ss;
		case 12:return(uint64_t)(uintptr_t)&g_lx_win_cr3;
		case 13:return(uint64_t)(uintptr_t)&g_lx_fw_cr3;
		case 14:return(uint64_t)(uintptr_t)&g_lx_in_program;
		case 15:return(uint64_t)(uintptr_t)&g_lx_exited;
		case 16:return(uint64_t)(uintptr_t)&g_lx_code;
		case 17:return(uint64_t)(uintptr_t)&g_lx_cur_idx;
		case 18:return(uint64_t)(uintptr_t)&g_lx_fk_rip;
		case 19:return(uint64_t)(uintptr_t)&g_lx_fk_fl;
		case 20:return(uint64_t)(uintptr_t)&g_lx_fk_cr3v;
		case 21:return(uint64_t)(uintptr_t)&g_lx_fk_rsp;
		case 22:return(uint64_t)(uintptr_t)&g_lx_fk_a0;
		case 23:return(uint64_t)(uintptr_t)&g_lx_fk_a1;
		case 24:return(uint64_t)(uintptr_t)&g_lx_fk_a2;
		case 25:return(uint64_t)(uintptr_t)&g_lx_fk_a3;
		case 26:return(uint64_t)(uintptr_t)&g_lx_fk_a4;
		case 27:return(uint64_t)(uintptr_t)&g_lx_fk_a5;
		case 28:return(uint64_t)(uintptr_t)&g_lx_fk_save;
		case 29:return(uint64_t)(uintptr_t)&g_lx_fk_rax;
		case 30:return(uint64_t)(uintptr_t)&g_lx_fk_rbx;
		case 31:return(uint64_t)(uintptr_t)&g_lx_fk_rbp;
		case 32:return(uint64_t)(uintptr_t)&g_lx_fk_r12;
		case 33:return(uint64_t)(uintptr_t)&g_lx_fk_r13;
		case 34:return(uint64_t)(uintptr_t)&g_lx_fk_r14;
		case 35:return(uint64_t)(uintptr_t)&g_lx_fk_r15;
		case 37:return(uint64_t)(uintptr_t)&g_lx_xs;
		case 47:return(uint64_t)(uintptr_t)&g_lx_kbase;
case 38:return(uint64_t)(uintptr_t)&g_exc_vec;
		default:return(uint64_t)(uintptr_t)&g_lx_debug_resume_arg;
	}
}
extern void amni_lazy_pf_isr(void);
extern void amni_df_isr(void);
extern void amni_ud_isr(void);
extern void amni_db_isr(void);
extern void amni_gp_isr(void);
extern void amni_de_isr(void);
extern void amni_linux_syscall_entry(void);
static inline uint64_t hr_esys_isr(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&amni_lazy_pf_isr;
		case 1:return(uint64_t)(uintptr_t)&amni_df_isr;
		case 2:return(uint64_t)(uintptr_t)&amni_ud_isr;
		case 3:return(uint64_t)(uintptr_t)&amni_db_isr;
		case 4:return(uint64_t)(uintptr_t)&amni_gp_isr;
		case 5:return(uint64_t)(uintptr_t)&amni_de_isr;
case 20:return(uint64_t)(uintptr_t)&amni_exc0_isr;
case 21:return(uint64_t)(uintptr_t)&amni_exc6_isr;
case 22:return(uint64_t)(uintptr_t)&amni_exc13_isr;
case 23:return(uint64_t)(uintptr_t)&hr_lx_die;
case 24:return(uint64_t)(uintptr_t)&g_die_top;
		case 6:return(uint64_t)(uintptr_t)&amni_linux_syscall_entry;
		default:return(uint64_t)(uintptr_t)&amni_linux_ud_yield;
	}
}
extern void hr_lx_fork_resume(void);
extern void hr_lx_clone_enter(uint64_t cs,uint64_t rip,uint64_t fl,uint64_t f9,uint64_t fnc,uint64_t arg);
extern void hr_lx_jump_entry(uint64_t nsp,uint64_t ent,uint64_t cr3);
extern void hr_lx_restore_segs(uint16_t ds,uint16_t es,uint16_t ss);
extern void hr_lx_sigret(uint64_t gr,uint64_t fx);
extern void kgo_text(uint64_t fb,uint32_t stride,uint32_t w,uint32_t h,int32_t x0,int32_t y0,uint64_t s,uint32_t fg,int32_t scale);
extern int32_t amni_efi_dir_create(uint64_t ctx,uint64_t wp);
extern int32_t amni_efi_file_delete(uint64_t ctx,uint64_t wp);
extern void amni_efi_file_free(uint64_t ctx,uint64_t data);
extern int32_t amni_efi_file_list(uint64_t ctx,uint64_t wp,uint64_t ents,int32_t max);
extern int32_t amni_efi_file_read(uint64_t ctx,uint64_t wp,uint64_t odata,uint64_t osz);
extern int32_t amni_efi_file_write(uint64_t ctx,uint64_t wp,uint64_t data,uint64_t sz);
extern int32_t amni_sub_cowfault_probe(uint64_t tv,uint64_t cr2);
extern int32_t amni_sub_cowfaultn_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_nodecow_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_noderegions_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_noderealcow_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_livecow_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_livecow2_probe(uint64_t tv,uint64_t lo);
extern int32_t amni_sub_forkcowlazy_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_forkcowlazyn_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_noderealfork_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_forkcow4k_probe(uint64_t tv,uint64_t nh);
extern int32_t amni_sub_fkcov_probe(uint64_t m,uint64_t rwc);
extern void amni_sub_cow2_pt_reset(void);
extern uint64_t amni_sub_dup_window(uint64_t vb,uint64_t pp,uint64_t cp);
extern uint64_t amni_sub_fork2_cr3n(int32_t idx,uint64_t vb1,uint64_t pp1,uint64_t cp1,uint64_t vb2,uint64_t pp2,uint64_t cp2);
extern uint64_t amni_ud_near_null(uint64_t rip);
extern int32_t amni_linux_cur_tid(void);
extern int32_t amni_linux_cur_idx(void);
extern int32_t amni_linux_kill_current_spawn(int32_t status);
extern void amni_linux_pump_threads(void);
extern void amni_lx_dbg_crashctx(void);
extern uint64_t amni_lx_dbg_crash_retrip(void);
extern void amni_lx_dump_pend(void);
extern void amni_lx_dump_syshist(void);
extern int32_t amni_mfs_fd_used(int32_t fd);
extern int32_t amni_lx_cache_real(uint64_t gp);
extern uint64_t amni_win32_iat(uint64_t f);
extern int32_t amni_wine_score_frames(uint64_t sp,uint64_t out);
extern int32_t amni_efi_curtable_used_count(void);
extern int32_t amni_efi_fdtab_cur(void);
extern void amni_efi_fdtab_release(uint64_t cr3,int32_t tidx);
extern void amni_efi_fdtab_restore(int32_t g);
extern void amni_efi_fdtab_switch(uint64_t cr3,int32_t tidx);
extern int32_t amni_efi_find_sockpair_fd(void);
extern int64_t amni_efi_pipe_avail(int32_t fd);
extern int32_t amni_efi_pipe_used_count(void);
extern int32_t amni_efi_scm_recv(int32_t fd,uint64_t fds,int32_t max);
extern int32_t amni_efi_scm_send(int32_t fd,uint64_t fds,int32_t n);
extern void amni_efi_setcwd(uint64_t p);
extern void amni_efi_shutdown(int32_t fd,int32_t how);
extern int32_t amni_efi_unix_exists(uint64_t p);
extern int32_t amni_efi_unixln_used_count(void);
extern void amni_efi_unix_reset_all(void);
extern uint64_t amni_fork_cow_cr3(uint64_t stack_va);
extern int32_t amni_map_zero_ro(uint64_t va);
extern void reply_stash_clear(void);
extern void reply_stash_put(int32_t fd,uint64_t p,uint32_t n);
extern int64_t reply_stash_take(int32_t fd,uint64_t buf,uint64_t len);
extern uint64_t esys_mmap(uint64_t addr,uint64_t len,int32_t prot,int32_t flags);
extern uint64_t esys_bs_fp(uint64_t addr,uint64_t pg);
extern uint64_t esys_bs_ap(int32_t ty,int32_t mt,uint64_t pg,uint64_t out);
extern uint64_t esys_fd_info(int32_t fd,uint64_t out_kind,uint64_t out_data,uint64_t out_size,uint64_t out_cap,uint64_t out_wpath);
extern void esys_fd_populate_api(uint64_t api);
extern int32_t esys_get_trc(void);
extern int32_t amni_hegfx_bind_fb(uint64_t fb,int32_t w,int32_t h,int32_t stride);
extern int32_t amni_hegfx_tex_create(int32_t w,int32_t h,uint64_t px);
extern void amni_hegfx_tex_destroy(int32_t id);
extern uint64_t amni_hegfx_tex_pixels(int32_t id);
extern void amni_hegfx_set_target(int32_t id);
extern void amni_hegfx_set_scissor(int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_hegfx_clear_scissor(void);
extern void amni_hegfx_set_blend(int32_t mode);
extern void amni_hegfx_clear(uint32_t col,int32_t clear_z);
extern void amni_hegfx_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t col);
extern void amni_hegfx_round_rect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t col);
extern void amni_hegfx_round_border(int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,int32_t thick,uint32_t col);
extern void amni_hegfx_grad_rect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t c0,uint32_t c1,uint32_t c2,uint32_t c3);
extern void amni_hegfx_circle(int32_t cx,int32_t cy,int32_t r,uint32_t col);
extern void amni_hegfx_line(int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t col);
extern void amni_hegfx_blur_rect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t rad,uint32_t tint);
extern void amni_hegfx_blit(int32_t tid,int32_t dx,int32_t dy,int32_t dw,int32_t dh,uint32_t tint,int32_t lin);
extern void amni_hegfx_tri2d(float x0,float y0,uint32_t c0,float x1,float y1,uint32_t c1,float x2,float y2,uint32_t c2);
extern void amni_hegfx_tri3d(uint64_t vbuf,int32_t tid);
extern void amni_hegfx_demo_frame(uint64_t fb,int32_t w,int32_t h,int32_t stride,int32_t vx,int32_t vy,int32_t vw,int32_t vh,uint32_t tick);
extern void amni_heui_begin(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_heui_end(void);
extern void amni_heui_row(int32_t h,int32_t gap);
extern int32_t amni_heui_next_x(int32_t w);
extern int32_t amni_heui_next_y(void);
extern void amni_heui_card(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint64_t title,uint32_t accent);
extern int32_t amni_heui_pill(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint64_t label,uint32_t accent,int32_t active);
extern int32_t amni_heui_toggle(uint64_t c,int32_t x,int32_t y,uint64_t label,int32_t state,uint32_t accent);
extern int32_t amni_heui_slider(uint64_t c,int32_t x,int32_t y,int32_t w,uint64_t label,int32_t val,int32_t vmin,int32_t vmax,uint32_t accent);
extern void amni_heui_progress(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t pct,uint32_t accent);
extern void amni_heui_sparkline(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint64_t samples,int32_t n,uint32_t col);
extern int32_t amni_heui_tabs(uint64_t c,int32_t x,int32_t y,int32_t w,uint64_t csv,int32_t cur,uint32_t accent);
extern void amni_heui_toast_push(uint64_t msg,int32_t kind,int32_t ttl);
extern void amni_heui_toast_draw(uint64_t c);
extern int32_t amni_heui_palette_draw(uint64_t c,uint64_t query,int32_t sel);
extern void amni_he_set_canvas(uint64_t fb,int32_t w,int32_t h,int32_t stride);
extern int32_t amni_he_run(uint64_t src,int32_t slen,uint64_t out,int32_t ocap);
extern int64_t amni_he_eval_i64(uint64_t src,int32_t slen);
extern int32_t amni_hegpu_init(uint64_t fb,uint64_t bb,int32_t w,int32_t h,int32_t stride,int32_t has_vgpu);
extern void amni_hegpu_mark_dirty(int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_hegpu_mark_all(void);
extern int32_t amni_hegpu_submit(int32_t cmd,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5);
extern int32_t amni_hegpu_flush(void);
extern int32_t amni_hegpu_present_tiles(void);
extern void amni_hegpu_gf17_vadd(uint64_t dst,uint64_t a,uint64_t b,int32_t n);
extern void amni_hegpu_gf17_vmul(uint64_t dst,uint64_t a,uint64_t b,int32_t n);
extern uint32_t amni_hegpu_gf17_dot(uint64_t a,uint64_t b,int32_t n);
extern void amni_hegpu_gf17_matmul(uint64_t c,uint64_t a,uint64_t b,int32_t m,int32_t k,int32_t n);
extern void amni_hegpu_stats(uint64_t cmds,uint64_t tiles,uint64_t frames,uint64_t hw);
extern int32_t amni_hegpu_tile_count(void);
extern int32_t amni_hehub_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t tick);
extern int32_t amni_hehub_exec_cmd(uint64_t cmd,int32_t clen,uint64_t out,int32_t ocap);
#if defined(__aarch64__)
static inline uint64_t hr_rdflags(void){uint64_t f=0;__asm__ volatile("mrs %0, nzcv":"=r"(f));return f;}
static inline void hr_wrflags(uint64_t f){__asm__ volatile("msr nzcv, %0"::"r"(f):"cc");}
static inline void hr_int80(void){__asm__ volatile("svc #0");}
#else
static inline uint64_t hr_rdflags(void){uint64_t f=0;__asm__ volatile("pushfq; popq %0":"=r"(f));return f;}
static inline void hr_wrflags(uint64_t f){__asm__ volatile("pushq %0; popfq"::"r"(f):"cc");}
static inline void hr_int80(void){__asm__ volatile("int $0x80");}
#endif
extern uint8_t g_os_state[];
static inline uint64_t hr_os_state(void){return(uint64_t)(uintptr_t)g_os_state;}
extern uint64_t g_flt_istack,g_lx_timer_rip,g_lx_timer_ticks,g_preempt_ticks,g_bp_lo,g_bp_hi,g_tick,g_apic_base,gKthHeartbeat,g_lx_chain;
extern uint64_t g_retfar2,g_pe_backptr,g_caller_farptr,g_gw_farptr,g_wine_img_last_phys;
extern int32_t mouse_active,g_pe_exited,g_pe_exitcode,g_pe_ret_eip,g_pe_ret_eax,g_pe_ret_esp;
static inline uint64_t hr_main_sym(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&g_flt_istack;
		case 1:return(uint64_t)(uintptr_t)&g_lx_timer_rip;
		case 2:return(uint64_t)(uintptr_t)&g_lx_timer_ticks;
		case 3:return(uint64_t)(uintptr_t)&g_preempt_ticks;
		case 4:return(uint64_t)(uintptr_t)&g_bp_lo;
		case 5:return(uint64_t)(uintptr_t)&g_bp_hi;
		case 6:return(uint64_t)(uintptr_t)&g_tick;
		case 7:return(uint64_t)(uintptr_t)&g_apic_base;
		case 8:return(uint64_t)(uintptr_t)&gKthHeartbeat;
		case 9:return(uint64_t)(uintptr_t)&g_retfar2;
		case 10:return(uint64_t)(uintptr_t)&g_pe_backptr;
		case 11:return(uint64_t)(uintptr_t)&g_caller_farptr;
		case 12:return(uint64_t)(uintptr_t)&g_gw_farptr;
		case 13:return(uint64_t)(uintptr_t)&g_wine_img_last_phys;
		case 14:return(uint64_t)(uintptr_t)&mouse_active;
		case 15:return(uint64_t)(uintptr_t)&g_pe_exited;
		case 16:return(uint64_t)(uintptr_t)&g_pe_exitcode;
		case 17:return(uint64_t)(uintptr_t)&g_pe_ret_eip;
		case 18:return(uint64_t)(uintptr_t)&g_pe_ret_eax;
		case 20:return(uint64_t)(uintptr_t)&g_lx_chain;
		default:return(uint64_t)(uintptr_t)&g_pe_ret_esp;
	}
}
extern void amni_sub_flt_de(void),amni_sub_flt_ud(void),amni_sub_flt_nm(void),amni_sub_flt_df(void),amni_sub_flt_np(void);
extern void amni_sub_flt_ss(void),amni_sub_flt_gp(void),amni_sub_flt_pf(void),amni_sub_flt_mf(void),amni_sub_flt_xf(void);
extern void amni_lx_timer_isr(void),pe32_gateway(void),bp_isr(void),tick_isr(void),timer_isr(void),preempt_isr(void);
static inline uint64_t hr_main_isr(int32_t k){
	switch(k){
		case 0:return(uint64_t)(uintptr_t)&amni_sub_flt_de;
		case 1:return(uint64_t)(uintptr_t)&amni_sub_flt_ud;
		case 2:return(uint64_t)(uintptr_t)&amni_sub_flt_nm;
		case 3:return(uint64_t)(uintptr_t)&amni_sub_flt_df;
		case 4:return(uint64_t)(uintptr_t)&amni_sub_flt_np;
		case 5:return(uint64_t)(uintptr_t)&amni_sub_flt_ss;
		case 6:return(uint64_t)(uintptr_t)&amni_sub_flt_gp;
		case 7:return(uint64_t)(uintptr_t)&amni_sub_flt_pf;
		case 8:return(uint64_t)(uintptr_t)&amni_sub_flt_mf;
		case 9:return(uint64_t)(uintptr_t)&amni_sub_flt_xf;
		case 10:return(uint64_t)(uintptr_t)&amni_lx_timer_isr;
		case 11:return(uint64_t)(uintptr_t)&pe32_gateway;
		case 12:return(uint64_t)(uintptr_t)&bp_isr;
		case 13:return(uint64_t)(uintptr_t)&tick_isr;
		case 14:return(uint64_t)(uintptr_t)&timer_isr;
		default:return(uint64_t)(uintptr_t)&preempt_isr;
	}
}
extern void efi_ser_init(void);
extern void efi_ser_putc(uint8_t c);
extern void efi_ser_puts(uint64_t s);
extern void efi_ser_hex8(uint8_t v);
extern void efi_ser_hex32(uint32_t v);
extern void efi_ser_hex64(uint64_t v);
extern void efi_ser_dec(uint64_t v);
extern void efi_kb_init(void);
extern void efi_kb_poll(void);
extern int32_t efi_kb_read(uint64_t out_key);
extern void efi_mouse_init(void);
extern void efi_mouse_poll(uint64_t gfx_ctx);
extern int32_t efi_irq0_vec(void);
extern int32_t efi_skin(void);
extern uint64_t efi_skin_wall_name(void);
extern int32_t efi_skin_apply(uint64_t c,int32_t id,int32_t wall,int32_t save_it);
extern int32_t efi_skin_next(uint64_t c);
extern void efi_skin_reapply(uint64_t c);
extern void efi_skin_off(uint64_t c);
extern void amni_wallpaper_set_mode(uint64_t ctx,uint32_t mode);
extern void amni_wallpaper_invalidate(void);
extern void gfx_theme_snap(uint64_t buf,int32_t restore);
extern void efi_skin_load(uint64_t c);
extern int32_t amni_img_decode_into(uint64_t data,int32_t ln,uint64_t out,int32_t mw,int32_t mh,uint64_t osz);
extern void amni_efi_wpath(uint64_t dst,uint64_t src,int32_t cap);
extern void efi_hid_scan(void);
extern uint8_t efi_hid_poll(uint64_t c);
extern void efi_ptr_rel(uint64_t c,int32_t dx,int32_t dy);
extern int32_t efi_ptr_speed(int32_t n);
extern int32_t efi_ptr_count(void);
extern uint64_t efi_hid_text(void);
extern int32_t efi_hid_parse(uint64_t d,int32_t n,int32_t k);
extern int32_t efi_hid_report(int32_t k,uint64_t r,int32_t len);
extern uint64_t efi_hid_irq(uint64_t data,uint64_t dlen,uint64_t ctx,uint32_t status);
extern void efi_kb_load(void);
extern int32_t efi_kb_find(uint64_t s);
extern int32_t efi_kb_apply(int32_t id,int32_t save);
extern int32_t efi_kb_layout(void);
extern uint64_t efi_kb_layout_name(int32_t id);
extern int32_t efi_boot_entry(int32_t mode,uint64_t out,int32_t cap);
extern uint32_t efi_res_mode(int32_t i);
extern int32_t efi_str_cat(uint64_t o,int32_t cap,int32_t pos,uint64_t s);
extern int32_t efi_str_dec(uint64_t o,int32_t cap,int32_t pos,int64_t v);
extern void efi_net_init(void);
extern int32_t efi_net_dhcp(void);
extern int32_t efi_net_ping(uint64_t ip4);
extern void efi_vgpu_init(void);
extern void efi_vgpu_present(uint64_t bb,int32_t w,int32_t h,int32_t stride);
extern void efi_hw_install_faults(void);
extern void efi_hw_preempt_tests(void);
extern int32_t amni_net_tcp_fetch(uint64_t ip,uint16_t port,uint64_t req,uint32_t rlen,uint64_t out,uint32_t ocap);
extern int32_t amni_net_https_req(uint64_t ip,uint16_t port,uint64_t host,uint64_t path,uint64_t meth,uint64_t body,uint32_t blen,uint64_t xhdr,int32_t trust,uint64_t out,uint32_t ocap);
extern int32_t amni_net_dns_resolve(uint64_t host,uint64_t out_ip);
extern int32_t amni_net_sock_new(int32_t nb);
extern void amni_net_sock_setnb(int32_t sid,int32_t nb);
extern int32_t amni_net_sock_connect(int32_t sid,uint64_t ip,uint16_t port);
extern int32_t amni_net_sock_send(int32_t sid,uint64_t buf,uint32_t len);
extern int32_t amni_net_sock_recv(int32_t sid,uint64_t buf,uint32_t cap);
extern int32_t amni_net_sock_poll(int32_t sid,int32_t want);
extern void amni_net_sock_close(int32_t sid);
extern int32_t amni_net_udp_new(void);
extern int32_t amni_net_udp_sendto(int32_t sid,uint32_t ip,uint16_t port,uint64_t buf,uint32_t len);
extern int32_t amni_net_udp_recvfrom(int32_t sid,uint64_t buf,uint32_t cap,uint64_t oip,uint64_t oport);
extern void amni_net_udp_close(int32_t sid);
extern void amni_net_udp_nb(int32_t sid);
extern void efi_term_prompt(uint64_t t);
extern int32_t amni_host_fetch(uint64_t url,int32_t url_len,uint64_t out,int32_t out_max);
extern int32_t amni_engine_fetch_url(uint64_t url,uint64_t out,uint32_t outcap);
extern int32_t efi_exec_file(uint64_t term,uint64_t path,uint64_t args);
extern int32_t efi_exec_start_file(uint64_t term,uint64_t path,uint64_t args);
extern void efi_exec_gui_wait(int32_t on);
extern void efi_exec_win_tick(uint64_t c);
extern void efi_exec_win_render(uint64_t c,int32_t idx);
extern void efi_exec_win_click(uint64_t c,int32_t idx,int32_t mx,int32_t my);
extern void efi_exec_win_key(uint64_t c,int32_t idx,uint16_t sc,uint16_t uc);
extern void efi_exec_win_close(uint64_t c,int32_t idx);
extern void amni_linux32_set_trace(int32_t on);
extern void amni_linux_set_trace(uint64_t p,int32_t on);
extern void amni_linux_strace(int32_t on);
extern uint64_t amni_linux_maps(uint64_t out);
extern void amni_exec_trace(int32_t on);
extern uint64_t amni_linux_sig_fault(uint64_t gr,uint64_t fx,uint64_t sig,uint64_t code,uint64_t addr);
extern void amni_vm_low_guard(int32_t on);
extern void amni_vm_low_relock(void);
extern void amni_vm_touch(uint64_t base,uint64_t end);
extern uint64_t wasm_parse(uint64_t bytes,uint64_t ln,uint64_t env,uint64_t st);
extern uint64_t wasm_instantiate(uint64_t m,uint64_t st);
extern int32_t wasm_register_import(uint64_t inst,uint64_t m,uint64_t nm,uint64_t cb,uint64_t ud);
extern int32_t wasm_call(uint64_t inst,uint64_t nm,uint64_t args,uint32_t na,uint64_t res,uint64_t nr);
extern uint64_t wasm_memory(uint64_t inst,uint32_t off,uint32_t ln);
extern uint64_t wasm_status_str(int32_t st);
extern void amni_wasm_set_budget(uint64_t b);
extern int32_t amni_pe_load(uint64_t data,uint32_t sz,uint64_t alloc,uint64_t img);
extern int32_t amni_elf_load(uint64_t data,uint32_t sz,uint64_t alloc,uint64_t img);
extern int32_t amni_macho_load(uint64_t data,uint32_t sz,uint64_t alloc,uint64_t img);
extern int32_t amni_pe_resolve_imports(uint64_t img,uint64_t data,uint32_t sz,uint64_t res);
extern uint64_t amni_pe_get_export(uint64_t img,uint64_t nm);
extern int32_t amni_exec_elf(uint64_t img,uint64_t api);
extern int32_t amni_exec_pe(uint64_t img,uint64_t ctx);
extern void amni_exec_exit(int32_t code);
extern void amni_nt_init(uint64_t ctx,uint32_t pid,uint64_t base);
extern uint64_t amni_win32_resolve(uint64_t dll,uint64_t f);
extern uint64_t amni_win32_unimpl_addr(void);
extern uint64_t crt_math_resolve(uint64_t f);
extern uint64_t crt_stdio_resolve(uint64_t f);
extern uint64_t crt_string_resolve(uint64_t f);
extern uint64_t crt_runtime_resolve(uint64_t f);
extern uint64_t win32_kernel_resolve(uint64_t f);
extern uint64_t win32_com_resolve(uint64_t f);
extern uint64_t crt_msvcrt_resolve(uint64_t f);
extern uint64_t ntdll_resolve(uint64_t f);
extern uint64_t win32_security_resolve(uint64_t f);
extern uint64_t win32_display_resolve(uint64_t f);
extern uint32_t amni_stdcall32_bytes(uint64_t f);
extern void amni_win32_set_cmdline(uint64_t s);
extern void amni_win32_set_output(uint64_t w);
extern void amni_win32_set_exit(uint64_t e);
extern void amni_win32_set_filewrite(uint64_t f);
extern void amni_win32_set_fileread(uint64_t f);
extern void amni_win32_set_pool(uint64_t a,uint64_t f);
extern void amni_win32_set_dll_loader(uint64_t ld,uint64_t sym);
extern void amni_win32_set_resolver(uint64_t r);
extern void amni_win32_proc_reset(void);
extern void amni_win32_set_guest32(uint64_t g);
extern int32_t amni_linux32_run(uint64_t entry,uint64_t ib,uint32_t isz,uint64_t sb,uint32_t ssz,uint64_t stub,uint32_t stub32,int32_t argc,uint64_t argv,uint64_t aux);
extern void amni_linux32_set_winhook(uint64_t h,uint32_t teb);
extern int64_t amni_linux32_callback(uint32_t f,uint64_t args,int32_t n);
extern void amni_linux32_exit(int32_t code);
extern void amni_linux32_set_log(uint64_t s);
extern void amni_linux32_set_lowalloc(uint64_t f);
extern void amni_linux32_set_execve(uint64_t f);
extern void amni_linux32_reset_regions(void);
extern void amni_linux32_add_region(uint64_t v,uint64_t s);
extern int32_t amni_linux32_last_faultvec(void);
extern uint64_t amni_linux32_last_cr2(void);
extern uint64_t amni_linux32_last_frame(int32_t i);
extern int32_t amni_linux_run(uint64_t entry,uint64_t sb,uint32_t ssz,uint64_t aux,int32_t argc,uint64_t argv);
extern void amni_linux_set_api(uint64_t api);
extern void amni_linux_set_self_path(uint64_t p);
extern void amni_linux_set_execve(uint64_t cb);
extern void amni_linux_exec(uint64_t entry,uint64_t sb,uint32_t ssz,uint64_t aux,int32_t argc,uint64_t argv);
extern void amni_linux_forkstyle_exec(uint64_t entry,uint64_t sb,uint32_t ssz,int32_t argc,uint64_t argv,uint64_t env,uint64_t aux);
extern int32_t amni_linux_in_cowfork_child(void);
extern void amni_linux_auxv_from_elf(uint64_t elf,uint64_t lb,uint64_t entry,uint64_t out);
extern void amni_linux_set_win_cr3(uint64_t cr3);
extern void amni_linux_set_win_phys(uint64_t vb,uint64_t phys);
extern void amni_linux_set_stack_win(uint64_t vb,uint64_t phys);
extern void amni_linux_enosys_reset(void);
extern int32_t amni_linux_enosys_count(void);
extern int32_t amni_linux_enosys_get(int32_t i);
extern uint64_t amni_mfs_get(uint64_t path,uint64_t sz);
extern void amni_elf_set_window_alloc(uint64_t f);
extern void amni_elf_set_low_alloc(uint64_t f);
extern void amni_efi_syscalls_init(uint64_t ctx,uint64_t api);
extern void amni_efi_syscalls_set_window(uint64_t lo,uint64_t hi);
extern void amni_efi_syscalls_set_pump(uint64_t p);
extern void amni_efi_exec_cloexec(void);
extern void amni_efi_record_image(uint64_t base,uint64_t sz,uint64_t stk,uint64_t ssz);
extern void amni_lazy_pf_install(void);
extern void hr_on_stack(uint64_t f,uint64_t top);
extern uint64_t amni_vm_own_pages(void);
extern void amni_fd_touch(uint64_t nr,uint64_t fd);
extern uint64_t amni_real_ns(void);
extern uint64_t amni_net_dns_ip(void);
extern uint64_t amni_vm_keep(uint64_t pages);
extern void amni_vm_unkeep(uint64_t p,uint64_t pages);
extern int32_t amni_fd_new(void);
extern int32_t amni_nic_tx(uint64_t pkt,uint32_t n);
extern int32_t amni_nic_rx(uint64_t buf,uint32_t sz,uint64_t on);
extern int32_t amni_nic_mac(uint64_t ip,uint64_t omac);
extern uint64_t amni_nic_id(void);
extern void amni_nic_stall(uint64_t ms);
extern int32_t amni_http_call(uint64_t q);
extern void amni_desk_idle(void);
extern void amni_con_cell(uint64_t c, int32_t x, int32_t y, uint32_t cp, uint32_t fg, uint32_t bg);
extern int32_t amni_chat_ready(int32_t p);
extern void amni_chat_set(int32_t p, int32_t what, uint64_t v);
extern int32_t amni_chat_cfg(uint64_t p);
extern int32_t amni_chat_prov(void);
extern void amni_chat_arm(int32_t on);
extern uint64_t amni_chat_env(void);
extern int32_t amni_chat_save(void);
extern void amni_chat_clear(void);
extern int32_t amni_chat_ask(uint64_t p, uint64_t out, int32_t cap);
extern void amni_chat_pump(void);
extern void amni_chat_key(uint16_t sc, uint16_t uc);
extern void amni_chat_draw(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t amni_agent_cfg_tail(uint64_t out, int32_t cap);
extern void efi_apps_show_agent(void);
extern int32_t efi_term_capture(uint64_t t, uint64_t cmd, uint64_t out, int32_t cap);
extern uint64_t amni_efi_file_start(uint64_t ctx, uint64_t path);
extern int32_t amni_efi_file_put(uint64_t file, uint64_t data, uint64_t sz);
extern void amni_efi_file_end(uint64_t file);
extern int64_t amni_efi_file_size(uint64_t ctx, uint64_t path);
extern int32_t amni_http_code(void);
extern int64_t amni_http_length(void);
extern int32_t amni_net_https_stream(uint64_t ip,uint16_t port,uint64_t host,uint64_t path,uint64_t meth,uint64_t body,uint32_t blen,uint64_t xhdr,uint64_t cb,uint64_t cx,uint64_t tick);
extern int32_t amni_inet_ready(int32_t kd,int32_t sid,int32_t wr);
extern int32_t amni_inet_sys(uint64_t nr,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t out);
extern int32_t amni_vfd_held(uint32_t k,uint32_t ix);
extern void amni_vfd_push(void);
extern void amni_vfd_pop(void);
extern void amni_vfd_reset(void);
extern int64_t amni_fd_close(int32_t fd);
extern uint64_t amni_fd_at(int32_t fd);
extern int32_t amni_home_sys(uint64_t nr,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t out);
extern void amni_home_put(uint64_t path,uint64_t data,uint64_t n,int32_t md);
extern void amni_home_begin(void);
extern void amni_home_end(void);
extern void amni_home_save(void);
extern uint64_t amni_linux_memtext(int32_t k,uint64_t out);
extern void efi_desk_step(void);
extern void amni_linux_signal(uint64_t sig);
extern int32_t amni_fd_con(int32_t fd);
extern int32_t amni_fd_con_nb(int32_t fd);
extern int32_t amni_con_on(void);
extern int32_t amni_con_ready(void);
extern int64_t amni_con_read(uint64_t buf,uint64_t n);
extern uint64_t amni_con_write(uint64_t buf,uint64_t n);
extern int64_t amni_con_ioctl(uint64_t cmd,uint64_t p);
extern void amni_con_tick(int32_t idle);
extern void amni_con_key(uint16_t sc,uint16_t uc);
extern void amni_con_push(uint8_t b);
extern void amni_con_scroll(int32_t d);
extern void amni_con_hangup(void);
extern int32_t amni_con_begin(void);
extern void amni_con_end(uint64_t t);
extern void amni_con_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t foc);
extern uint64_t amni_glyph_ptr(uint32_t cp);
extern uint32_t amni_box_arms(uint32_t cp);
extern void gfx_glyph4(uint64_t c,int32_t x,int32_t y,uint64_t d,uint32_t fg);
extern void efi_apps_grow(int32_t aid,int32_t w,int32_t h);
extern void amni_vm_own_begin(uint64_t cr);
extern void amni_vm_own_end(void);
extern int32_t amni_vm_drop(uint64_t a,uint64_t n);
extern int32_t amni_linux_kids(void);
uint64_t amni_linux_self_path(void);
uint64_t amni_xs8(uint64_t b,int64_t k,uint64_t v,int32_t d);
void amni_xsb(uint64_t b,uint64_t p,uint64_t n,int32_t d);
void amni_vm_state(uint64_t b,int32_t d);
void amni_fd_state(uint64_t b,int32_t d);
void amni_linux_state(uint64_t b,int32_t d);
void amni_exec_state(uint64_t b,int32_t d);
void amni_home_state(uint64_t b,int32_t d);
int32_t amni_px_cur(void);
int32_t amni_px_others(void);
int32_t amni_px_era(void);
uint64_t amni_px_files(int32_t i);
void amni_px_killed(uint64_t sig);
int32_t amni_px_step(void);
void amni_px_slice(void);
uint64_t amni_px_args(void);
void amni_px_all(uint64_t sig);
int32_t amni_px_ghost(void);
void amni_px_die(uint64_t code);
int32_t amni_px_new(uint64_t nr,uint64_t a0);
int32_t amni_px_sys(uint64_t nr,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t out);
void amni_px_fini(void);
void amni_vm_child(uint64_t ow,int32_t m);
int64_t amni_vm_extents(uint64_t e,int64_t n);
int32_t amni_vm_lazies(void);
void amni_vm_hold(int32_t m);
uint64_t amni_vm_own_map(void);
void amni_lazy_drop(void);
void amni_fd_child(void);
void amni_fd_shut(void);
void amni_linux_child(int32_t pid,int32_t vf);
void amni_linux_mt_put(uint64_t b);
int64_t amni_linux_next_pid(void);
void amni_linux_sg_raise(uint64_t sig);
uint64_t amni_linux_sg_ready(void);
void amni_linux_down(void);
void amni_linux_yield(void);
void amni_linux_note(uint64_t a,uint64_t b);
int32_t amni_linux_forks(void);
void amni_exec_child(void);
void amni_exec_down(void);
void amni_exec_drop(uint64_t data);
int64_t amni_exec_extents(uint64_t e,int64_t n);
int32_t amni_exec_open(uint64_t path,uint64_t out);
int32_t amni_exec_go(uint64_t data,uint64_t sz,uint64_t args);
void amni_sub_window_table(uint64_t p);
extern void amni_lazy_pf_uninstall(void);
extern int32_t efi_exec_wasm_file(uint64_t term,uint64_t path);
extern int32_t efi_exec_linux_file(uint64_t term,uint64_t path,uint64_t args);
extern int32_t efi_exec_trace_file(uint64_t term,uint64_t path,uint64_t args);
extern int32_t efi_exec_pe_file(uint64_t term,uint64_t path,uint64_t args);
extern void efi_exec_init(void);
extern void efi_kth_start_live(void);
extern void efi_kth_tick(void);
extern void efi_kth_demo(uint64_t term);
extern void efi_kth_idle(uint64_t till);
extern uint64_t amni_rdrand(void);
extern void amni_random(uint64_t p, uint64_t n);
extern int32_t amni_fd_kind(int32_t fd);
extern int32_t amni_x509_is_ca(uint64_t der,uint32_t len);
extern int32_t amni_rsa_pss_sha256_verify(uint64_t n,uint32_t nl,uint64_t e,uint32_t el,uint64_t s,uint32_t sl,uint64_t h);
extern int32_t amni_cert_proof(uint64_t leaf,uint32_t len,uint32_t alg,uint64_t sig,uint32_t sl,uint64_t th);
extern int32_t amni_cert_verify_chain(uint64_t chain,int32_t cnt,uint64_t host,uint64_t now,uint64_t roots,int32_t n);
extern uint64_t amni_efi_proto(uint64_t h,uint32_t a,uint16_t b,uint16_t c,uint64_t t);
extern int32_t amni_efi_file_rename(uint64_t ctx,uint64_t path,uint64_t name);
extern int32_t amni_net_ready(void);
extern int32_t amni_kth_in_thread(void);
extern void amni_wp_yield(int32_t mode,uint64_t till);
extern void amni_wp_lock(void);
extern void amni_wp_unlock(void);
extern int32_t amni_wp_held(void);
extern int32_t efi_net_dhcp(void);
extern int32_t amni_wp_thread(int32_t p,uint64_t entry,int32_t arg,int32_t pages,int32_t wide);
extern uint64_t amni_version(void);
extern void amni_upd_chain(void);
extern void amni_upd_start(void);
extern void amni_upd_open(void);
extern void amni_upd_draw(uint64_t c,int32_t idx,int32_t bx,int32_t by,int32_t bw,int32_t bh,uint32_t acc);
extern uint64_t amni_wp_shared(int32_t k);
extern int32_t amni_wp_proc(void);
extern int32_t amni_wp_guest(void);
extern void amni_wp_enter(int32_t p);
extern void amni_wp_leave(void);
extern int32_t amni_wp_state(int32_t p);
extern int32_t amni_wp_code(int32_t p);
extern uint64_t amni_wp_name(int32_t p);
extern void amni_wp_hold(int32_t p,int32_t on);
extern int32_t amni_wp_begin(uint64_t name);
extern void amni_wp_drop(int32_t p);
extern int32_t amni_wp_fixed(uint64_t va,uint64_t n);
extern void amni_wp_guest_code(uint64_t a,uint64_t n);
extern void amni_wp_own(int32_t ix,int32_t on);
extern uint64_t amni_wp_title(int32_t ix,uint64_t s);
extern int32_t amni_wp_owner(int32_t ix);
extern int32_t amni_wp_thread(int32_t p,uint64_t entry,int32_t arg,int32_t pages,int32_t wide);
extern void amni_wp_block(int32_t i,uint64_t pa,uint64_t n);
extern int32_t amni_wp_arg(void);
extern uint64_t amni_wp_mem(int32_t k);
extern void amni_wp_suspend(int32_t i,int32_t n);
extern void amni_wp_kill(int32_t i);
extern void amni_wp_yield(int32_t mode,uint64_t till);
extern void amni_wp_end(void);
extern void amni_wp_poke(void);
extern void amni_wp_finish(int32_t p,int32_t code);
extern int32_t amni_wp_wait(int32_t p,uint64_t till);
extern void efi_exec_park(int32_t mode,uint64_t till);
extern void efi_exec_win_fault(int32_t vec,uint64_t rip,uint64_t cr2);
extern void efi_exec_reap(int32_t code);
extern int32_t efi_exec_spawn(int32_t idx,uint64_t ssz);
extern void efi_exec_thread_gone(int32_t idx,int32_t last,int32_t code);
extern void efi_exec_ps(uint64_t term);
extern void efi_exec_kill(uint64_t term,uint64_t s);
extern void amni_exec_thread(uint64_t teb,uint64_t lbase,uint64_t sbase,uint64_t stop,uint32_t tid);
extern void amni_exec_tls_notify(uint32_t why);
extern void amni_linux32_set_winend(uint64_t f);
extern void amni_linux32_fault(void);
extern void amni_linux32_ctx(uint64_t b,int32_t load);
extern void amni_linux32_thread(uint64_t stub,uint32_t entry,uint32_t sp,uint32_t teb,uint64_t istlo,uint64_t isthi);
extern int32_t w32_sys_cur(void);
extern void w32_sys_set_cur(int32_t v);
extern uint32_t w32_sys_tid(void);
extern int32_t w32_sys_live(void);
extern int32_t w32_sys_by_tid(uint32_t tid);
extern uint64_t w32_sys_thread_proc(int32_t idx);
extern uint64_t w32_sys_thread_param(int32_t idx);
extern void w32_sys_thread_end(uint32_t code);
extern void efi_term_init(uint64_t t);
extern void efi_term_putc(uint64_t t,uint8_t ch);
extern void efi_term_puts(uint64_t t,uint64_t s);
extern void efi_term_dec(uint64_t t,uint64_t v);
extern void efi_term_hex(uint64_t t,uint64_t v);
extern void efi_term_key(uint64_t t,uint16_t sc,uint16_t uc);
extern void efi_term_render(uint64_t c,uint64_t w,uint64_t t);
extern void efi_term_run_line(uint64_t t,uint64_t cmd);
extern void efi_apps_init(void);
extern void efi_apps_render(uint64_t c,int32_t idx);
extern void efi_apps_key(uint64_t c,int32_t focus_idx,uint16_t sc,uint16_t uc);
extern void efi_apps_click(uint64_t c,int32_t idx,int32_t mx,int32_t my);
extern void efi_apps_open(uint64_t c,int32_t app_id);
extern void efi_apps_close(uint64_t c,int32_t idx);
extern void efi_apps_coop_tick(void);
extern uint64_t efi_apps_get_term(void);
extern void amni_he_init_all(void);
extern void amni_linux32_set_window(uint64_t vb,uint64_t sz,uint64_t pb);
extern void efi_main_frame(void);
extern void efi_apply_resolution(int32_t idx);
extern int32_t amni_efi_file_init(uint64_t ctx,uint64_t bs,uint64_t img);
extern void amni_anim_init(uint64_t ctx);
extern void amni_anim_tick(uint64_t ctx);
extern void amni_particles_init(uint64_t ctx);
extern uint32_t amni_emitter_create(uint64_t ctx,uint32_t etype,int32_t x,int32_t y,uint8_t rate,uint32_t c1,uint32_t c2,uint16_t lmin,uint16_t lmax);
extern void amni_particles_tick(uint64_t ctx,uint32_t sw,uint32_t sh);
extern void amni_particles_render(uint64_t ctx,uint64_t buf,uint32_t w,uint32_t h,uint32_t stride);
extern void amni_wallpaper_init(uint64_t ctx,uint32_t w,uint32_t h,uint64_t buf);
extern void amni_wallpaper_tick(uint64_t ctx);
extern void amni_wallpaper_render(uint64_t ctx);
extern void amni_wm_blit(uint64_t bb,uint32_t stride,uint32_t w,uint32_t h);
extern void gfx_init(uint64_t c,uint64_t gop,uint64_t ptr,uint64_t bs,uint64_t inp,uint64_t rt);
extern void gfx_set_theme(int32_t id);
extern void gfx_set_corners(int32_t mode);
extern int32_t gfx_get_corners(void);
extern void gfx_gen_wallpaper(uint64_t c);
extern void gfx_px(uint64_t c,int32_t x,int32_t y,uint32_t cl);
extern void gfx_fill(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t cl);
extern void gfx_rect(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t cl);
extern void gfx_fill_round(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t cl,uint8_t cm);
extern void gfx_rect_round(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t cl,uint8_t cm);
extern void gfx_glass_panel(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t tint,uint8_t ta);
extern void gfx_grad_v(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t top,uint32_t bot);
extern void gfx_line(uint64_t c,int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t cl);
extern void gfx_char(uint64_t c,int32_t x,int32_t y,uint8_t ch,uint32_t fg,uint32_t bg,int32_t scale);
extern void gfx_str(uint64_t c,int32_t x,int32_t y,uint64_t s,uint32_t fg,uint32_t bg,int32_t scale);
extern uint32_t gfx_blend(uint32_t bg,uint32_t fg,uint8_t alpha);
extern void gfx_str_ui(uint64_t c,int32_t x,int32_t y,uint64_t s,uint32_t fg);
extern void gfx_str_ui_h1(uint64_t c,int32_t x,int32_t y,uint64_t s,uint32_t fg);
extern int32_t gfx_str_ui_w(uint64_t s);
extern void gfx_char_mono(uint64_t c,int32_t x,int32_t y,uint8_t ch,uint32_t fg);
extern int32_t gfx_mono_w(void);
extern int32_t gfx_mono_lh(void);
extern void gfx_desktop(uint64_t c);
extern void gfx_taskbar(uint64_t c,uint64_t t);
extern void gfx_win_draw_all(uint64_t c);
extern void gfx_start_menu(uint64_t c);
extern void gfx_ctx_menu(uint64_t c);
extern void gfx_win_ctx_menu(uint64_t c);
extern void gfx_cursor(uint64_t c);
extern void gfx_flip(uint64_t c);
extern void gfx_bring_front(uint64_t c,int32_t idx);
extern int32_t gfx_win_open(uint64_t c,uint64_t title,int32_t x,int32_t y,int32_t w,int32_t h,uint8_t app_id,uint32_t tbar);
extern void gfx_win_draw(uint64_t c,int32_t idx);
extern void gfx_win_close(uint64_t c,int32_t idx);
extern int32_t gfx_hit_test(uint64_t c,int32_t x,int32_t y);
extern int32_t gfx_hit_close(uint64_t w,int32_t x,int32_t y);
extern int32_t gfx_hit_max(uint64_t w,int32_t x,int32_t y);
extern int32_t gfx_hit_min(uint64_t w,int32_t x,int32_t y);
extern int32_t gfx_hit_resize(uint64_t w,int32_t x,int32_t y);
extern int32_t gfx_hit_titlebar(uint64_t w,int32_t x,int32_t y);
extern void gfx_button(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint64_t label,uint32_t bg,int32_t hov);
extern int32_t gfx_hit_btn(int32_t bx,int32_t by,int32_t bw,int32_t bh,int32_t mx,int32_t my);
extern void evt_push(uint64_t c,uint8_t tp,uint8_t data,uint64_t t);
extern int32_t amni_dtb_parse(uint64_t dtb_addr);
extern int32_t amni_dtb_valid(void);
extern uint64_t amni_dtb_mem_base(void);
extern uint64_t amni_dtb_mem_size(void);
extern uint64_t amni_dtb_fb_base(void);
extern int32_t amni_dtb_fb_info(uint64_t ow,uint64_t oh,uint64_t ostride,uint64_t obpp);
extern uint64_t amni_dtb_uart_base(void);
extern uint64_t amni_dtb_gic_dist(void);
extern uint64_t amni_dtb_model_ptr(void);
extern int32_t amni_dtb_board_kind(void);
extern int32_t amni_dtb_summary(uint64_t out,int32_t cap);
extern void amni_conn_init(void);
extern void amni_conn_tick(void);
extern int32_t amni_conn_wifi_scan(void);
extern int32_t amni_conn_wifi_count(void);
extern int32_t amni_conn_wifi_info(int32_t idx,uint64_t ossid,int32_t cap,uint64_t orssi,uint64_t osec);
extern int32_t amni_conn_wifi_connect(uint64_t ssid,uint64_t psk);
extern int32_t amni_conn_wifi_status(uint64_t ossid,int32_t cap);
extern int32_t amni_conn_bt_scan(void);
extern int32_t amni_conn_bt_count(void);
extern int32_t amni_conn_bt_info(int32_t idx,uint64_t oname,int32_t cap,uint64_t orssi,uint64_t opaired);
extern int32_t amni_conn_bt_pair(int32_t idx);
extern int32_t amni_conn_cell_cmd(uint64_t at_cmd,uint64_t out,int32_t cap);
extern int32_t amni_conn_cell_dial(uint64_t num);
extern int32_t amni_conn_cell_hangup(void);
extern int32_t amni_conn_cell_sms_send(uint64_t num,uint64_t body);
extern int32_t amni_conn_cell_status(uint64_t obars,uint64_t ocarrier,int32_t cap);
extern int32_t amni_conn_vpn_toggle(uint64_t peer_ip,uint16_t port);
extern int32_t amni_conn_vpn_active(void);
extern int32_t amni_conn_usb_tether(int32_t enable);
extern int32_t amni_conn_status_line(uint64_t out,int32_t cap);
extern void amni_touch_init(void);
extern void amni_touch_feed(int32_t x,int32_t y,int32_t down,uint32_t tick);
extern void amni_touch_kb_toggle(void);
extern int32_t amni_touch_kb_visible(void);
extern void amni_touch_kb_set_visible(int32_t vis);
extern int32_t amni_touch_kb_draw(uint64_t c);
extern int32_t amni_touch_kb_poll_char(void);
extern int32_t amni_touch_predict(uint64_t prefix,uint64_t out,int32_t cap);
extern void amni_touch_block_word(uint64_t word);
extern int32_t amni_touch_gesture(void);
extern void amni_comms_init(void);
extern void amni_comms_tick(void);
extern uint64_t amni_comms_my_fp(void);
extern int32_t amni_chat_send(int32_t conv_idx,uint64_t text);
extern int32_t amni_chat_count(void);
extern int32_t amni_chat_get(int32_t idx,uint64_t osender,int32_t scap,uint64_t otext,int32_t tcap);
extern int32_t amni_symphony_set_host(int32_t kind,uint64_t addr);
extern int32_t amni_symphony_host_kind(void);
extern int32_t amni_symphony_post(int32_t ch_idx,uint64_t text);
extern int32_t amni_symphony_count(int32_t ch_idx);
extern int32_t amni_symphony_get(int32_t ch_idx,int32_t msg_idx,uint64_t out,int32_t cap);
extern int32_t amni_haven_linkguard(uint64_t url);
extern int32_t amni_share_beacon(void);
extern int32_t amni_share_peer_count(void);
extern int32_t amni_share_peer_info(int32_t idx,uint64_t oname,int32_t cap,uint64_t ocode,uint64_t opaired);
extern int32_t amni_share_pair(int32_t idx);
extern int32_t amni_share_send_file(int32_t idx,uint64_t path);
extern int32_t amni_connect_host_toggle(void);
extern int32_t amni_connect_join(uint64_t host_ip,uint16_t port,uint64_t room_code);
extern int32_t amni_connect_status(uint64_t out,int32_t cap);
extern int32_t amni_mail_count(void);
extern int32_t amni_mail_get(int32_t idx,uint64_t ofrom,int32_t fcap,uint64_t osubj,int32_t scap,uint64_t obody,int32_t bcap);
extern int32_t amni_mail_send(uint64_t to,uint64_t subj,uint64_t body);
extern int32_t amni_phone_dial(uint64_t digits);
extern int32_t amni_phone_hangup(void);
extern int32_t amni_phone_state(uint64_t onum,int32_t cap);
extern int32_t amni_comms_exec_cmd(uint64_t cmd,int32_t clen,uint64_t out,int32_t ocap);
extern int32_t amni_suite_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,int32_t tab,uint32_t tick);
extern void amni_suite_key(uint16_t sc,uint16_t uc);
extern int32_t amni_conn_shade_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_diag_init(void);
extern void amni_diag_log(int32_t lvl,uint64_t tag,uint64_t msg);
extern void amni_diag_log_u64(int32_t lvl,uint64_t tag,uint64_t msg,uint64_t val);
extern int32_t amni_diag_count(void);
extern int32_t amni_diag_export(uint64_t out,int32_t cap);
extern int32_t amni_diag_save_efi(void);
extern int32_t amni_diag_dump_serial(void);
extern void amni_diag_clear(void);
extern void amni_browser_init(void);
extern void amni_browser_open(uint64_t url);
extern int32_t amni_browser_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_browser_key(uint16_t sc,uint16_t uc);
extern void amni_web_reset(void);
extern int32_t amni_web_load_html(uint64_t html,int32_t ln,uint64_t base_url);
extern int32_t amni_web_eval_js(uint64_t code,int32_t clen);
extern int32_t amni_web_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern int32_t amni_web_key(uint16_t sc,uint16_t uc);
extern int32_t amni_web_has_focus(void);
extern void amni_web_blur(void);
extern void amni_web_scroll(int32_t delta);
extern int32_t amni_web_take_nav(uint64_t out,int32_t cap);
extern int32_t amni_web_get_title(uint64_t out,int32_t cap);
extern void amni_web_stats(uint64_t onodes,uint64_t ocss,uint64_t ocons,uint64_t ocv);
extern int32_t amni_web_console_get(int32_t idx,uint64_t out,int32_t cap);
extern int32_t amni_web_get_text_by_id(uint64_t id,uint64_t out,int32_t cap);
extern int32_t amni_web_click_id(uint64_t id);
extern void amni_web_add_css(uint64_t css,int32_t ln);
extern int32_t amni_web_extract_css_link(uint64_t html,int32_t ln,uint64_t base_url,int32_t idx,uint64_t out,int32_t cap);
extern int32_t amni_web_try_hydrate(uint64_t url,uint64_t html,int32_t ln,uint64_t out,int32_t cap);
extern int32_t amni_web_get_img_url(int32_t idx,uint64_t out,int32_t cap);
extern void amni_img_reset(void);
extern int32_t amni_img_find(uint64_t url);
extern int32_t amni_img_dims(int32_t slot,uint64_t ow,uint64_t oh);
extern int32_t amni_img_decode_jpeg(uint64_t url,uint64_t data,int32_t ln);
extern void amni_img_blit(uint64_t c,int32_t slot,int32_t dx,int32_t dy,int32_t dw,int32_t dh,int32_t rad,int32_t vy0,int32_t vy1);
extern int32_t amni_web_surface_open(uint64_t url,int32_t w,int32_t h);
extern int32_t amni_web_surface_blit(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern int32_t amni_web_surface_title(uint64_t out,int32_t cap);
extern void amni_web_surface_input(int32_t kind,int32_t a,int32_t b,int32_t d);
extern void amni_web_surface_set_peer(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint16_t port);
extern uint32_t amni_pci_cfg_read(uint8_t bus,uint8_t dev,uint8_t func,uint8_t reg);
extern uint64_t amni_hw_vendor_name(uint32_t ven);
extern int32_t amni_hw_class_kind(uint32_t cls_reg);
extern int32_t amni_hw_parse_nvme(uint32_t cap_lo,uint32_t cap_hi,uint32_t vs,uint32_t csts,uint64_t out_mqes,uint64_t out_ver,uint64_t out_rdy);
extern int32_t amni_hw_parse_xhci(uint32_t cap_reg0,uint32_t hcsparams1,uint64_t out_ver,uint64_t out_slots,uint64_t out_ports);
extern int32_t amni_hw_parse_ahci(uint32_t cap,uint32_t pi,uint32_t vs,uint64_t out_ports,uint64_t out_slots,uint64_t out_ver);
extern int32_t amni_pci_scan_all(void);
extern int32_t amni_pci_dev_count(void);
extern int32_t amni_hw_summary(uint64_t out,int32_t cap);
extern void amni_agent_init(void);
extern void amni_agent_set_provider(int32_t p);
extern int32_t amni_agent_get_provider(void);
extern void amni_agent_set_key(uint64_t key);
extern void amni_agent_set_peer(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint16_t port);
extern int32_t amni_agent_load_cfg(uint64_t buf,int32_t blen);
extern int32_t amni_agent_json_escape(uint64_t src,uint64_t dst,int32_t cap);
extern int32_t amni_agent_json_extract(uint64_t json,uint64_t field,uint64_t out,int32_t cap);
extern int32_t amni_agent_exec_tool(uint64_t cmd,uint64_t out,int32_t cap);
extern int32_t amni_agent_status(uint64_t out,int32_t cap);
extern int32_t amni_agent_ask(uint64_t prompt,uint64_t out,int32_t ocap);
extern void amni_agent_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h);
extern void amni_agent_key(uint16_t sc,uint16_t uc);
extern void amni_vk_spirv_init(void);
extern uint64_t amni_vk_spirv_create(uint64_t code,uint64_t byte_len);
extern void amni_vk_spirv_destroy(uint64_t mod);
extern int32_t amni_vk_spirv_info(uint64_t mod,uint64_t out_stage,uint64_t out_insns,uint64_t out_consts);
extern void amni_vk_spirv_stats(uint64_t out_mods,uint64_t out_execs,uint64_t out_px);
extern int32_t amni_vk_spirv_exec(uint64_t mod,uint64_t in_vec,uint64_t uni_vec,uint64_t out_vec);
extern void amni_vk_sc_clear(float r,float g,float b,float a);
extern int32_t amni_vk_sc_draw(uint64_t vtx,int32_t stride,int32_t vcnt,int32_t first,uint64_t vs_mod,uint64_t fs_mod,float time_f);
extern void amni_vk_sc_blit(uint64_t dst,int32_t dst_w,int32_t dst_h,int32_t dst_stride,int32_t dx,int32_t dy,int32_t dw,int32_t dh);
extern uint32_t amni_vk_sc_pixel(int32_t x,int32_t y);
extern uint64_t amni_vk_sc_checksum(void);
extern uint32_t amni_vk_build_demo_spv(int32_t is_frag,uint64_t out_buf);
extern void amni_steam_vk_init(void);
extern uint64_t amni_steam_vk_resolve(uint64_t f);
extern void amni_xinput_set_state(uint16_t btns,int16_t lx,int16_t ly);
extern void amni_vk_stats(uint64_t draws,uint64_t presents,uint64_t clears);
extern void amni_dxvk_stats(uint64_t calls,uint64_t presents);
extern int32_t amni_vk_run_spirv_demo(uint32_t tick);
extern int32_t amni_steam_add_app(uint32_t appid,uint32_t size_mb,uint64_t name);
extern int32_t amni_steam_parse_acf(uint64_t acf);
extern int32_t amni_steam_app_count(void);
extern void amni_steam_set_peer(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint16_t port);
extern int32_t amni_steam_sync_peer(void);
extern int32_t amni_steam_launch(uint32_t appid);
extern int32_t amni_steam_pull_frame(void);
extern int32_t amni_steam_send_input(void);
extern void amni_steam_stream_stats(uint64_t out_live,uint64_t out_frames,uint64_t out_appid);
extern int32_t amni_steam_status(uint64_t out,int32_t cap);
extern int32_t amni_steam_vkinfo(uint64_t out,int32_t cap);
extern void amni_steam_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t tick);
extern void amni_pqe_init(void);
extern int32_t amni_pqe_is_strict(void);
extern void amni_pqe_kdf(uint64_t ikm,uint32_t ilen,uint64_t label,uint32_t llen,uint64_t out,uint32_t olen);
extern int32_t amni_mlkem768_keygen(uint64_t seed64,uint64_t ek_out,uint64_t dk_out);
extern int32_t amni_mlkem768_encaps(uint64_t ek,uint64_t rand32,uint64_t ct_out,uint64_t ss_out);
extern int32_t amni_mlkem768_decaps(uint64_t dk,uint64_t ct,uint64_t ss_out);
extern int32_t amni_pqe_hybrid_kex(uint64_t seed_a,uint64_t seed_b,uint64_t ss_out);
extern void amni_pqe_sig_keygen(uint64_t seed32,uint64_t pk_out);
extern void amni_pqe_sig_sign(uint64_t seed32,uint64_t msg,uint32_t mlen,uint64_t sig_out);
extern int32_t amni_pqe_sig_verify(uint64_t pk32,uint64_t msg,uint32_t mlen,uint64_t sig);
extern void amni_pqe_aead_seal(uint64_t key,uint64_t nonce,uint64_t aad,uint32_t alen,uint64_t pt,uint32_t plen,uint64_t ct,uint64_t tag);
extern int32_t amni_pqe_aead_open(uint64_t key,uint64_t nonce,uint64_t aad,uint32_t alen,uint64_t ct,uint32_t clen,uint64_t tag,uint64_t pt);
extern void amni_pqe_stats(uint64_t mlkem,uint64_t hybrid,uint64_t seals,uint64_t opens,uint64_t sigs);
extern int32_t amni_pqe_status(uint64_t out,int32_t cap);
extern int32_t amni_pqe_selftest(uint64_t out,int32_t cap);
extern void amni_conn_set_hw_peer(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint16_t port);
extern int32_t amni_conn_hw_live(void);
extern int32_t amni_conn_sync_hw(void);
extern int32_t amni_conn_audio_get(uint64_t ovol,uint64_t omute,uint64_t osink,int32_t cap);
extern int32_t amni_conn_audio_set(int32_t pct,int32_t mute_tog);
extern int32_t amni_conn_power_get(uint64_t obat,uint64_t oac,uint64_t obright,uint64_t oifaces,int32_t cap);
extern int32_t amni_conn_bt_connect(int32_t idx);
extern void amni_control_init(void);
extern void amni_control_set_peer(uint8_t a,uint8_t b,uint8_t c,uint8_t d,uint16_t port);
extern int32_t amni_control_sync(void);
extern int32_t amni_control_snapshot(uint64_t desc);
extern int32_t amni_control_launch_app(uint64_t app);
extern int32_t amni_wallet_set(int32_t seat,uint64_t key);
extern int32_t amni_wallet_get(int32_t seat,uint64_t out,int32_t cap);
extern int32_t amni_ability_exec(uint64_t cmd,uint64_t out,int32_t cap);
extern int32_t amni_control_status(uint64_t out,int32_t cap);
extern void amni_control_draw(uint64_t c,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t tick);
extern void amni_hegpu_lane_reset(int32_t lane);
extern uint64_t amni_hegpu_lane_ring_ptr(int32_t lane,int32_t slot);
extern int32_t amni_hegpu_lane_submit(int32_t lane,int32_t cmd,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5);
extern int32_t amni_hegpu_lane_drain(int32_t max_rounds);
extern int32_t amni_hegpu_lane_poll(int32_t lane,uint64_t out_seq,uint64_t out_status);
extern void amni_hegpu_lane_stats(int32_t lane,uint64_t out_sub,uint64_t out_done,uint64_t out_bad,uint64_t out_bp);
extern void amni_vfs_init(void);
extern int32_t amni_vfs_reset(int32_t slot);
extern int32_t amni_vfs_seal_ns(int32_t slot);
extern int32_t amni_vfs_norm(uint64_t cwd,int32_t ncwd,uint64_t inp,int32_t nin,uint64_t out,int32_t ocap);
extern int32_t amni_vfs_write(int32_t slot,uint64_t path,uint64_t data,int32_t dlen);
extern int32_t amni_vfs_read(int32_t slot,uint64_t path,uint64_t out,int32_t cap);
extern int32_t amni_vfs_unlink(int32_t slot,uint64_t path);
extern int32_t amni_vfs_fork(int32_t src,int32_t dst);
extern int32_t amni_vfs_compact(int32_t slot);
extern int32_t amni_vfs_diff(int32_t parent,int32_t child,uint64_t out,int32_t cap);
extern int32_t amni_vfs_seal_file(int32_t slot,uint64_t path,uint64_t key32,uint64_t nonce12,uint64_t out_ct,int32_t cap,uint64_t out_tag);
extern int32_t amni_vfs_open_file(int32_t slot,uint64_t path,uint64_t key32,uint64_t nonce12,uint64_t ct,int32_t clen,uint64_t tag);
extern void amni_vfs_stats(int32_t slot,uint64_t out_files,uint64_t out_used,uint64_t out_live,uint64_t out_base);
extern int64_t amni_inflate(uint64_t src,int64_t n,uint64_t out,int64_t cap,uint64_t used);
extern int64_t amni_gunzip(uint64_t src,int64_t n,uint64_t out,int64_t cap,uint64_t tail);
extern uint64_t amni_tar_find(uint64_t p,int64_t n,uint64_t want,uint64_t size);
extern int32_t amni_install(uint64_t term,uint64_t what);
extern uint32_t amni_mix(uint32_t a,uint32_t b);
extern uint64_t amni_applet(uint64_t path);
extern uint64_t amni_shell(void);
extern void amni_agent_set_policy(int32_t pol,int32_t max_calls);
extern int32_t amni_agent_get_policy(void);
extern void amni_agent_policy_stats(uint64_t out_calls,uint64_t out_denied);
extern int32_t amni_agent_sanitize(uint64_t src,uint64_t dst,int32_t cap);
#ifdef AMNI_HOST_TEST_GLOBALS
uint8_t g_os_state[512],gNetUp=1;
uint32_t gTH_accent=0xFF3B82F6u;
static inline int32_t hr_host_puts(uint64_t s){return puts((const char*)(uintptr_t)s);}
static inline void hr_host_exit(int32_t c){exit(c);}
static inline uint64_t hr_host_alloc(uint64_t n){return (uint64_t)(uintptr_t)calloc(1,n);}
static inline int64_t hr_host_read(uint64_t p,uint64_t n){return (int64_t)fread((void*)(uintptr_t)p,1,n,stdin);}
static inline void hr_host_write(uint64_t p,uint64_t n){fwrite((void*)(uintptr_t)p,1,n,stdout);}
#endif
#endif
