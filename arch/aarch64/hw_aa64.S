.text
.balign 4
.globl __chkstk
__chkstk:
	ret

.globl amni_setjmp
amni_setjmp:
	stp x19, x20, [x0, #0]
	stp x21, x22, [x0, #16]
	stp x23, x24, [x0, #32]
	stp x25, x26, [x0, #48]
	stp x27, x28, [x0, #64]
	stp x29, x30, [x0, #80]
	mov x2, sp
	str x2, [x0, #96]
	mov w0, #0
	ret

.globl amni_longjmp
amni_longjmp:
	ldp x19, x20, [x0, #0]
	ldp x21, x22, [x0, #16]
	ldp x23, x24, [x0, #32]
	ldp x25, x26, [x0, #48]
	ldp x27, x28, [x0, #64]
	ldp x29, x30, [x0, #80]
	ldr x2, [x0, #96]
	mov sp, x2
	cmp w1, #0
	csinc w0, w1, wzr, ne
	ret

.globl amni_longjmp_cr3
amni_longjmp_cr3:
	b amni_longjmp

.globl amni_sub_coro_switch
amni_sub_coro_switch:
	sub sp, sp, #96
	stp x19, x20, [sp, #0]
	stp x21, x22, [sp, #16]
	stp x23, x24, [sp, #32]
	stp x25, x26, [sp, #48]
	stp x27, x28, [sp, #64]
	stp x29, x30, [sp, #80]
	mov x3, sp
	str x3, [x0]
	mov sp, x1
	ldp x19, x20, [sp, #0]
	ldp x21, x22, [sp, #16]
	ldp x23, x24, [sp, #32]
	ldp x25, x26, [sp, #48]
	ldp x27, x28, [sp, #64]
	ldp x29, x30, [sp, #80]
	add sp, sp, #96
	ret

.globl amni_wm_blit
amni_wm_blit:
	ret

.globl amni_kth_tick
amni_kth_tick:
	ret

.globl efi_kth_tick
efi_kth_tick:
	ret

.globl efi_kth_start_live
efi_kth_start_live:
	ret

.globl efi_kth_demo
efi_kth_demo:
	ret

.globl efi_exec_file
efi_exec_file:
	mov w0, #0
	ret

.globl efi_exec_wasm_file
efi_exec_wasm_file:
	mov w0, #0
	ret

.globl efi_exec_linux_file
efi_exec_linux_file:
	mov w0, #0
	ret

.globl efi_exec_pe_file
efi_exec_pe_file:
	mov w0, #0
	ret

.globl efi_exec_init
efi_exec_init:
	ret

.data
.balign 8
.globl gGlassMul
gGlassMul: .long 100
.globl gFontAA
gFontAA: .byte 1
.globl gTH_id
gTH_id: .byte 0
.globl gFontMode
gFontMode: .byte 0
.globl caps_lock
caps_lock: .byte 0
.globl gNetUp
gNetUp: .byte 0

.bss
.balign 16
.globl g_os_state
g_os_state: .zero 1024
.balign 8
.globl gTaskGlassCache
gTaskGlassCache: .zero 8
.globl gKthHeartbeat
gKthHeartbeat: .zero 8
.globl g_acmdln_var
g_acmdln_var: .zero 8
.globl g_wcmdln_var
g_wcmdln_var: .zero 8
.globl g_lx_fw_cr3
g_lx_fw_cr3: .zero 8
.globl g_flt_istack
g_flt_istack: .zero 8
.globl g_lx_timer_rip
g_lx_timer_rip: .zero 8
.globl g_lx_timer_ticks
g_lx_timer_ticks: .zero 8
.globl g_preempt_ticks
g_preempt_ticks: .zero 8
.globl g_bp_lo
g_bp_lo: .zero 8
.globl g_bp_hi
g_bp_hi: .zero 8
.globl g_tick
g_tick: .zero 8
.globl g_apic_base
g_apic_base: .zero 8
.globl g_retfar2
g_retfar2: .zero 8
.globl g_pe_backptr
g_pe_backptr: .zero 8
.globl g_caller_farptr
g_caller_farptr: .zero 8
.globl g_gw_farptr
g_gw_farptr: .zero 8
.globl g_wine_img_last_phys
g_wine_img_last_phys: .zero 8
.balign 4
.globl gTH_accent
gTH_accent: .zero 4
.globl gTH_tbA
gTH_tbA: .zero 4
.globl gTH_tbB
gTH_tbB: .zero 4
.globl gTH_title
gTH_title: .zero 4
.globl gTH_winbody
gTH_winbody: .zero 4
.globl gTH_winborder
gTH_winborder: .zero 4
.globl gTH_taskfg
gTH_taskfg: .zero 4
.globl gTH_glass
gTH_glass: .zero 4
.globl gTH_custombg
gTH_custombg: .zero 4
.globl gTH_center
gTH_center: .zero 4
.globl gTB_startX
gTB_startX: .zero 4
.globl gTB_startW
gTB_startW: .zero 4
.globl gTB_winX0
gTB_winX0: .zero 4
.globl gTB_winSpace
gTB_winSpace: .zero 4
.globl gTB_winW
gTB_winW: .zero 4
.globl gCursorStyle
gCursorStyle: .zero 4
.globl g_cursor_link
g_cursor_link: .zero 4
.globl gFlipStrips
gFlipStrips: .zero 4
.globl gFlipStripTotal
gFlipStripTotal: .zero 4
.globl g_flip_force_full
g_flip_force_full: .zero 4
.globl g_substrate_active
g_substrate_active: .zero 4
.globl mouse_active
mouse_active: .zero 4
.globl g_unimpl_trace
g_unimpl_trace: .zero 4
.globl g_pe_exited
g_pe_exited: .zero 4
.globl g_pe_exitcode
g_pe_exitcode: .zero 4
.globl g_pe_ret_eip
g_pe_ret_eip: .zero 4
.globl g_pe_ret_eax
g_pe_ret_eax: .zero 4
.globl g_pe_ret_esp
g_pe_ret_esp: .zero 4
.text
.globl amni_mono_ns
amni_mono_ns:
	isb
	mrs x0, cntvct_el0
	mrs x1, cntfrq_el0
	cbz x1, 1f
	udiv x2, x0, x1
	msub x3, x2, x1, x0
	mov x4, #51712
	movk x4, #15258, lsl #16
	mul x3, x3, x4
	udiv x3, x3, x1
	madd x0, x2, x4, x3
1:	ret
.globl efi_kth_idle
efi_kth_idle:
	mov x9, x0
	mov x10, x30
2:	bl amni_mono_ns
	cmp x0, x9
	yield
	b.lo 2b
	mov x30, x10
	ret
.globl amni_he_init_all
.globl amni_upd_chain
.globl amni_upd_draw
.globl amni_upd_open
.globl amni_upd_start
.globl efi_exec_gui_wait
.globl efi_exec_kill
.globl efi_exec_ps
.globl efi_exec_win_click
.globl efi_exec_win_close
.globl efi_exec_win_key
.globl efi_exec_win_render
.globl efi_exec_win_tick
amni_he_init_all:
amni_upd_chain:
amni_upd_draw:
amni_upd_open:
amni_upd_start:
efi_exec_gui_wait:
efi_exec_kill:
efi_exec_ps:
efi_exec_win_click:
efi_exec_win_close:
efi_exec_win_key:
efi_exec_win_render:
efi_exec_win_tick:
	ret
.globl efi_exec_start_file
.globl efi_exec_trace_file
efi_exec_start_file:
efi_exec_trace_file:
	mov w0, #-1
	ret
