.bss
.balign 16
.globl g_os_state
g_os_state: .skip 1024
.balign 8
.globl g_wine_exec_gen
g_wine_exec_gen: .skip 8
.globl g_wine_img_last_phys
g_wine_img_last_phys: .skip 8
.globl g_ws_pool_cur
g_ws_pool_cur: .skip 8
.globl g_ws_pool_end
g_ws_pool_end: .skip 8
.globl g_mh_pool_cur
g_mh_pool_cur: .skip 8
.globl g_mh_pool_end
g_mh_pool_end: .skip 8
.globl g_zp_pool_cur
g_zp_pool_cur: .skip 8
.globl g_zp_pool_end
g_zp_pool_end: .skip 8
.globl g_zero_page_phys
g_zero_page_phys: .skip 8
.globl g_zero_huge_phys
g_zero_huge_phys: .skip 8
.globl g_flt_istack
g_flt_istack: .skip 8
.globl g_lx_timer_rip
g_lx_timer_rip: .skip 8
.globl g_lx_timer_ticks
g_lx_timer_ticks: .skip 8
.globl g_lx_chain
g_lx_chain: .skip 8
.globl g_preempt_ticks
g_preempt_ticks: .skip 8
.globl g_bp_lo
g_bp_lo: .skip 8
.globl g_bp_hi
g_bp_hi: .skip 8
.globl g_tick
g_tick: .skip 8
.globl g_apic_base
g_apic_base: .skip 8
.globl gKthHeartbeat
gKthHeartbeat: .skip 8
.globl g_retfar2
g_retfar2: .skip 8
.globl g_pe_backptr
g_pe_backptr: .skip 8
.globl g_caller_farptr
g_caller_farptr: .skip 8
.globl g_gw_farptr
g_gw_farptr: .skip 8
.balign 4
.globl g_wine_test
g_wine_test: .skip 4
.globl g_lx_mmlog
g_lx_mmlog: .skip 4
.globl g_lx_low2g
g_lx_low2g: .skip 4
.globl g_lx_spawned_wine
g_lx_spawned_wine: .skip 4
.globl g_gui_test
g_gui_test: .skip 4
.globl g_wine_spawnbg
g_wine_spawnbg: .skip 4
.globl g_preempt_safe
g_preempt_safe: .skip 4
.globl g_substrate_active
g_substrate_active: .skip 4
.globl mouse_active
mouse_active: .skip 4
.globl g_pe_exited
g_pe_exited: .skip 4
.globl g_pe_exitcode
g_pe_exitcode: .skip 4
.globl g_pe_ret_eip
g_pe_ret_eip: .skip 4
.globl g_pe_ret_eax
g_pe_ret_eax: .skip 4
.globl g_pe_ret_esp
g_pe_ret_esp: .skip 4
.globl gNetUp
gNetUp: .skip 1
.globl caps_lock
caps_lock: .skip 1

.data
.balign 8
.globl g_lx_high_bump
g_lx_high_bump: .quad 0x10000000000
.globl g_wine_img_base
g_wine_img_base: .quad 0x18000000000
.globl g_wine_img_cur
g_wine_img_cur: .quad 0x18000000000
.globl g_wine_img_end
g_wine_img_end: .quad 0x18100000000

.text
.globl amni_sub_flt_ud
amni_sub_flt_ud:
	mov $6, %ecx
	mov (%rsp), %rdx
	xor %r8d, %r8d
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
11:
	hlt
	jmp 11b

.globl amni_sub_flt_df
amni_sub_flt_df:
	mov $8, %ecx
	mov 8(%rsp), %rdx
	mov (%rsp), %r8
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
12:
	hlt
	jmp 12b

.globl amni_sub_flt_np
amni_sub_flt_np:
	mov $11, %ecx
	mov 8(%rsp), %rdx
	mov (%rsp), %r8
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
13:
	hlt
	jmp 13b

.globl amni_sub_flt_ss
amni_sub_flt_ss:
	mov $12, %ecx
	mov 8(%rsp), %rdx
	mov (%rsp), %r8
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
14:
	hlt
	jmp 14b

.globl amni_sub_flt_gp
amni_sub_flt_gp:
	mov $13, %ecx
	mov 8(%rsp), %rdx
	mov (%rsp), %r8
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
15:
	hlt
	jmp 15b

.globl amni_sub_flt_pf
amni_sub_flt_pf:
	mov 32(%rsp), %rax
	mov %rax, g_flt_istack(%rip)
	mov $14, %ecx
	mov 8(%rsp), %rdx
	mov (%rsp), %r8
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
16:
	hlt
	jmp 16b

.globl amni_sub_flt_de
amni_sub_flt_de:
	mov $0, %ecx
	mov (%rsp), %rdx
	xor %r8d, %r8d
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
17:
	hlt
	jmp 17b

.globl amni_sub_flt_nm
amni_sub_flt_nm:
	mov $7, %ecx
	mov (%rsp), %rdx
	xor %r8d, %r8d
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
18:
	hlt
	jmp 18b

.globl amni_sub_flt_mf
amni_sub_flt_mf:
	mov $16, %ecx
	mov (%rsp), %rdx
	xor %r8d, %r8d
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
19:
	hlt
	jmp 19b

.globl amni_sub_flt_xf
amni_sub_flt_xf:
	mov $19, %ecx
	mov (%rsp), %rdx
	xor %r8d, %r8d
	mov %cr2, %r9
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_fault_log
	cli
20:
	hlt
	jmp 20b

.globl amni_lx_timer_isr
amni_lx_timer_isr:
	push %rbp
	push %rax
	push %rcx
	push %rdx
	push %rsi
	push %rdi
	push %r8
	push %r9
	push %r10
	push %r11
	lea 80(%rsp), %rcx
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_lx_timer_c
	mov %rbp, %rsp
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdi
	pop %rsi
	pop %rdx
	pop %rcx
	pop %rax
	pop %rbp
	cmpq $0, g_lx_chain(%rip)
	je 1f
	jmp *g_lx_chain(%rip)
1:
	iretq

.globl pe32_gateway
pe32_gateway:
	movl %esp, %esp
	movl %eax, %ecx
	movq %rsp, %rdx
	andq $-16, %rsp
	subq $32, %rsp
	call pe32_gateway_c
	movl g_pe_exited(%rip), %eax
	testl %eax, %eax
	jne 2f
	movl g_pe_ret_eip(%rip), %ecx
	movl %ecx, g_retfar2(%rip)
	movl g_pe_ret_eax(%rip), %eax
	movl g_pe_ret_esp(%rip), %esp
	ljmp *g_retfar2(%rip)
2:
	ljmp *g_pe_backptr(%rip)

.globl bp_isr
bp_isr:
	movq 0(%rsp), %rcx
	movq 24(%rsp), %rdx
	andq $-16, %rsp
	subq $32, %rsp
	call bp_handler
1:
	hlt
	jmp 1b

.globl tick_isr
tick_isr:
	incq g_tick(%rip)
	iretq

.globl timer_isr
timer_isr:
	push %rax
	incq g_tick(%rip)
	movq g_apic_base(%rip), %rax
	movl $0, 0xB0(%rax)
	pop %rax
	iretq

.globl preempt_isr
preempt_isr:
	push %rax
	push %rbx
	push %rcx
	push %rdx
	push %rsi
	push %rdi
	push %rbp
	push %r8
	push %r9
	push %r10
	push %r11
	push %r12
	push %r13
	push %r14
	push %r15
	movq g_apic_base(%rip), %rax
	movl $0, 0xB0(%rax)
	movq %rsp, %rcx
	movq %rsp, %rdi
	andq $-16, %rsp
	subq $32, %rsp
	call amni_pre_sched
	movq %rax, %rsp
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rbp
	pop %rdi
	pop %rsi
	pop %rdx
	pop %rcx
	pop %rbx
	pop %rax
	iretq
.section ".heini$a","dr"
.balign 8
he_ini_a: .quad 0
.section ".heini$z","dr"
.balign 8
he_ini_z: .quad 0
.text
.globl amni_he_init_all
amni_he_init_all:
	push %rbx
	push %rsi
	sub $40, %rsp
	lea he_ini_a(%rip), %rbx
	lea he_ini_z(%rip), %rsi
1:
	cmp %rsi, %rbx
	jae 2f
	mov (%rbx), %rax
	add $8, %rbx
	test %rax, %rax
	jz 1b
	call *%rax
	jmp 1b
2:
	add $40, %rsp
	pop %rsi
	pop %rbx
	ret
