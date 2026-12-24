.bss
.balign 16
.globl g_sub_gdt
g_sub_gdt: .skip 24
.globl g_sub_newgdtr
g_sub_newgdtr: .skip 10
.globl g_sub_oldgdtr
g_sub_oldgdtr: .skip 10
.balign 16
.globl g_sub_idt
g_sub_idt: .skip 4096
.globl g_sub_newidtr
g_sub_newidtr: .skip 10
.globl g_sub_oldidtr
g_sub_oldidtr: .skip 10
.balign 8
.globl g_sub_cs_seen
g_sub_cs_seen: .skip 8
.globl g_seg32_savedrsp
g_seg32_savedrsp: .skip 8
.globl g_seg32_oldg
g_seg32_oldg: .skip 10
.globl g_seg32_newg
g_seg32_newg: .skip 10
.balign 16
.section .wbnk$a,"bw"
.p2align 12
.globl g_wbnk_lo
g_wbnk_lo: .skip 64
.section .wbnk$z,"bw"
.p2align 12
.globl g_wbnk_hi
g_wbnk_hi: .skip 64
.section .wbnk$m,"bw"
.p2align 6
.globl g_l32_gdt
g_l32_gdt: .skip 4096
.balign 16
.globl g_l32_idt
g_l32_idt: .skip 4096
.balign 16
.globl g_l32_tss
g_l32_tss: .skip 128
.balign 16
.globl g_l32_iststk
g_l32_iststk: .skip 0x70000
.balign 8
.globl g_l32_jmp
g_l32_jmp: .skip 64
.globl g_l32_procr3
g_l32_procr3: .skip 8
.globl g_l32_fwcr3
g_l32_fwcr3: .skip 8
.globl g_l32_isrframe
g_l32_isrframe: .skip 8
.globl g_l32_cr2
g_l32_cr2: .skip 8
.globl g_l32_frame
g_l32_frame: .skip 24
.globl g_l32_arg6
g_l32_arg6: .skip 4
.globl g_l32_fault
g_l32_fault: .skip 4
.globl g_l32_faultvec
g_l32_faultvec: .skip 4
.globl g_l32_oldgdtr
g_l32_oldgdtr: .skip 10
.globl g_l32_oldidtr
g_l32_oldidtr: .skip 10
.globl g_l32_newgdtr
g_l32_newgdtr: .skip 10
.globl g_l32_newidtr
g_l32_newidtr: .skip 10
.globl g_l32_farjmp
g_l32_farjmp: .skip 6
.globl g_l32_savds
g_l32_savds: .skip 2
.globl g_l32_saves
g_l32_saves: .skip 2
.globl g_l32_savss
g_l32_savss: .skip 2
.globl g_l32_sel32d
g_l32_sel32d: .skip 2
.globl g_l32_sel32c
g_l32_sel32c: .skip 2
.globl g_l32_tsssel
g_l32_tsssel: .skip 2
.globl g_l32_winfs
g_l32_winfs: .skip 2
.globl g_l32_loadgs
g_l32_loadgs: .skip 2
.globl g_l32_dogs
g_l32_dogs: .skip 1
.bss
.globl gTH_id
gTH_id: .skip 1
.balign 4
.globl gTH_custombg
gTH_custombg: .skip 4
.globl gTH_center
gTH_center: .skip 4
.globl gCursorStyle
gCursorStyle: .skip 4
.globl g_cursor_link
g_cursor_link: .skip 4
.globl gFlipStrips
gFlipStrips: .skip 4
.globl gFlipStripTotal
gFlipStripTotal: .skip 4
.globl g_flip_force_full
g_flip_force_full: .skip 4
.balign 8
.globl gTaskGlassCache
gTaskGlassCache: .skip 8
.section .wbnk$m,"bw"
.p2align 3
.globl g_acmdln_var
g_acmdln_var: .skip 8
.globl g_wcmdln_var
g_wcmdln_var: .skip 8
.balign 4
.bss
.globl g_irq_fwidt
g_irq_fwidt: .skip 16
.globl g_irq_kidt
.p2align 4
g_irq_kidt: .skip 4096
.globl g_irq_xs
g_irq_xs: .skip 8
.globl g_unimpl_trace
g_unimpl_trace: .skip 4
.globl g_cow_mark_parent
g_cow_mark_parent: .skip 4
.globl g_lazy_pfdiag
g_lazy_pfdiag: .skip 4
.globl g_lx_in_program
g_lx_in_program: .skip 4
.globl g_lx_exited
g_lx_exited: .skip 4
.globl g_lx_code
g_lx_code: .skip 4
.balign 8
.globl g_syscall_ctx
g_syscall_ctx: .skip 8
.globl g_flt_rip
g_flt_rip: .skip 8
.globl g_flt_rip_ptr
g_flt_rip_ptr: .skip 8
.globl g_flt_rsp
g_flt_rsp: .skip 8
.globl g_isr_entry_n
g_isr_entry_n: .skip 8
.globl g_pf_rax
g_pf_rax: .skip 8
.globl g_pf_rcx
g_pf_rcx: .skip 8
.globl g_pf_rsi
g_pf_rsi: .skip 8
.globl g_pf_rdi
g_pf_rdi: .skip 8
.globl g_pf_rbx
g_pf_rbx: .skip 8
.globl g_pf_rdx
g_pf_rdx: .skip 8
.globl g_pf_cr2_veryearly
g_pf_cr2_veryearly: .skip 8
.globl g_pf_rbp
g_pf_rbp: .skip 8
.globl g_pf_r8
g_pf_r8: .skip 8
.globl g_pf_r9
g_pf_r9: .skip 8
.globl g_pf_r10
g_pf_r10: .skip 8
.globl g_pf_r11
g_pf_r11: .skip 8
.globl g_pf_r12
g_pf_r12: .skip 8
.globl g_pf_r13
g_pf_r13: .skip 8
.globl g_pf_r14
g_pf_r14: .skip 8
.globl g_pf_r15
g_pf_r15: .skip 8
.globl g_ovmf_pf_handler
g_ovmf_pf_handler: .skip 8
.globl g_df_rip
g_df_rip: .skip 8
.globl g_df_err
g_df_err: .skip 8
.globl g_ovmf_df_handler
g_ovmf_df_handler: .skip 8
.globl g_ud_ret0_go
g_ud_ret0_go: .skip 8
.globl g_ud_v
g_ud_v: .skip 64
.globl g_lx_nr
g_lx_nr: .skip 8
.globl g_lx_a0
g_lx_a0: .skip 8
.globl g_lx_a1
g_lx_a1: .skip 8
.globl g_lx_a2
g_lx_a2: .skip 8
.globl g_lx_a3
g_lx_a3: .skip 8
.globl g_lx_a4
g_lx_a4: .skip 8
.globl g_lx_a5
g_lx_a5: .skip 8
.globl g_lx_ret_rip
g_lx_ret_rip: .skip 8
.globl g_lx_flags
g_lx_flags: .skip 8
.globl g_lx_guest_rsp
g_lx_guest_rsp: .skip 8
.globl g_lx_result
g_lx_result: .skip 8
.globl g_lx_ss
g_lx_ss: .skip 8
.globl g_lx_win_cr3
g_lx_win_cr3: .skip 8
.globl g_lx_fw_cr3
g_lx_fw_cr3: .skip 8
.globl g_lx_fk_rip
g_lx_fk_rip: .skip 8
.globl g_lx_fk_fl
g_lx_fk_fl: .skip 8
.globl g_lx_fk_cr3v
g_lx_fk_cr3v: .skip 8
.globl g_lx_fk_rsp
g_lx_fk_rsp: .skip 8
.globl g_lx_fk_a0
g_lx_fk_a0: .skip 8
.globl g_lx_fk_a1
g_lx_fk_a1: .skip 8
.globl g_lx_fk_a2
g_lx_fk_a2: .skip 8
.globl g_lx_fk_a3
g_lx_fk_a3: .skip 8
.globl g_lx_fk_a4
g_lx_fk_a4: .skip 8
.globl g_lx_fk_a5
g_lx_fk_a5: .skip 8
.globl g_lx_fk_save
g_lx_fk_save: .skip 8
.globl g_lx_fk_rax
g_lx_fk_rax: .skip 8
.globl g_lx_fk_rbx
g_lx_fk_rbx: .skip 8
.globl g_lx_fk_rbp
g_lx_fk_rbp: .skip 8
.globl g_lx_fk_r12
g_lx_fk_r12: .skip 8
.globl g_lx_fk_r13
g_lx_fk_r13: .skip 8
.globl g_lx_fk_r14
g_lx_fk_r14: .skip 8
.globl g_lx_fk_r15
g_lx_fk_r15: .skip 8
.globl g_lx_debug_resume_arg
g_lx_debug_resume_arg: .skip 8
.balign 16
.globl g_xmm_save
g_xmm_save: .skip 512
.balign 16
.globl g_lx_xs
g_lx_xs: .skip 4
.balign 16
.globl g_lx_kstacks
g_lx_kstacks: .skip 1114112

.data
.balign 8
.globl g_lx_kbase
g_lx_kbase: .quad g_lx_kstacks
.globl g_lx_ppvm_bump
g_lx_ppvm_bump: .quad 0x40000000
.globl g_lx_ppvm_hugebump
g_lx_ppvm_hugebump: .quad 0x4000000000
.balign 4
.globl g_lx_cur_idx
g_lx_cur_idx: .long -1
.globl gFontMode
gFontMode: .byte 1
.globl gFontAA
gFontAA: .byte 1
.balign 4
.globl gGlassMul
gGlassMul: .long 100
.globl gTH_accent
gTH_accent: .byte 126, 116, 112, 255
.globl gTH_tbA
gTH_tbA: .byte 26, 20, 22, 255
.globl gTH_tbB
gTH_tbB: .byte 18, 14, 15, 255
.globl gTH_title
gTH_title: .byte 30, 25, 28, 255
.globl gTH_winbody
gTH_winbody: .byte 18, 14, 15, 255
.globl gTH_winborder
gTH_winborder: .byte 48, 55, 70, 255
.globl gTH_taskfg
gTH_taskfg: .byte 255, 255, 255, 255
.globl gTH_glass
gTH_glass: .byte 54, 48, 46, 170
.globl gTB_startX
gTB_startX: .long 4
.globl gTB_startW
gTB_startW: .long 84
.globl gTB_winX0
gTB_winX0: .long 94
.globl gTB_winSpace
gTB_winSpace: .long 134
.globl gTB_winW
gTB_winW: .long 130

.text

.globl __chkstk
__chkstk:
	retq

.globl amni_setjmp
amni_setjmp:
	movq %rbx,  0(%rdi)
	movq %rbp,  8(%rdi)
	movq %r12, 16(%rdi)
	movq %r13, 24(%rdi)
	movq %r14, 32(%rdi)
	movq %r15, 40(%rdi)
	leaq 8(%rsp), %rax
	movq %rax, 48(%rdi)
	movq (%rsp), %rax
	movq %rax, 56(%rdi)
	xorl %eax, %eax
	retq

.globl amni_longjmp
amni_longjmp:
	movl %esi, %eax
	testl %eax, %eax
	jnz 1f
	incl %eax
1:
	movq  0(%rdi), %rbx
	movq  8(%rdi), %rbp
	movq 16(%rdi), %r12
	movq 24(%rdi), %r13
	movq 32(%rdi), %r14
	movq 40(%rdi), %r15
	movq 48(%rdi), %rsp
	jmpq *56(%rdi)

.globl amni_longjmp_cr3
amni_longjmp_cr3:
	movq %rdx, %cr3
	movl %esi, %eax
	testl %eax, %eax
	jnz 1f
	incl %eax
1:
	movq  0(%rdi), %rbx
	movq  8(%rdi), %rbp
	movq 16(%rdi), %r12
	movq 24(%rdi), %r13
	movq 32(%rdi), %r14
	movq 40(%rdi), %r15
	movq 48(%rdi), %rsp
	jmpq *56(%rdi)

.globl hr_jump_elf
hr_jump_elf:
	movq %rcx, %rsp
	subq $8, %rsp
	movq %rdx, %rdi
	xorq %rbp, %rbp
	jmpq *%r8

.globl hr_jump_pe
hr_jump_pe:
	movq %rcx, %rsp
	movq %rdx, %rcx
	xorq %rbp, %rbp
	andq $-16, %rsp
	subq $32, %rsp
	callq *%r8
	movl %eax, %ecx
	callq amni_exec_ret
	ud2

.globl amni_exec_tramp_write
amni_exec_tramp_write:
	subq $40, %rsp
	movq %rdi, %rcx
	movq %rdx, %r8
	movq %rsi, %rdx
	call amni_exec_fwd_write
	addq $40, %rsp
	ret

.globl amni_exec_tramp_read
amni_exec_tramp_read:
	subq $40, %rsp
	movq %rdi, %rcx
	movq %rdx, %r8
	movq %rsi, %rdx
	call amni_exec_fwd_read
	addq $40, %rsp
	ret

.globl amni_exec_tramp_exit
amni_exec_tramp_exit:
	subq $40, %rsp
	movq %rdi, %rcx
	call amni_exec_exit
	addq $40, %rsp
	ret

.globl amni_exec_tramp_mmap
amni_exec_tramp_mmap:
	subq $40, %rsp
	movq %rcx, %r9
	movq %rdx, %r8
	movq %rsi, %rdx
	movq %rdi, %rcx
	call amni_exec_fwd_mmap
	addq $40, %rsp
	ret

.globl amni_exec_tramp_munmap
amni_exec_tramp_munmap:
	subq $40, %rsp
	movq %rdi, %rcx
	movq %rsi, %rdx
	call amni_exec_fwd_munmap
	addq $40, %rsp
	ret

.globl amni_exec_tramp_brk
amni_exec_tramp_brk:
	subq $40, %rsp
	movq %rdi, %rcx
	call amni_exec_fwd_brk
	addq $40, %rsp
	ret

.globl hr_seg32_probe_asm
hr_seg32_probe_asm:
	pushq %rbx
	pushq %rdi
	pushq %rsi
	pushq %r12
	cli
	lgdt g_seg32_newg(%rip)
	movq %rsp, g_seg32_savedrsp(%rip)
	leaq 1f(%rip), %rax
	movl %eax, (%r8)
	movq %rcx, %rdi
	ljmp *(%rdx)
1:
	movq g_seg32_savedrsp(%rip), %rsp
	lgdt g_seg32_oldg(%rip)
	sti
	popq %r12
	popq %rsi
	popq %rdi
	popq %rbx
	ret

.globl amni_sub_isr_bp
amni_sub_isr_bp:
	push %rbx
	push %rax
	push %rcx
	push %rdx
	push %r8
	push %r9
	push %r10
	push %r11
	mov %rsp, %rbx
	and $-16, %rsp
	sub $32, %rsp
	mov $3, %ecx
	call amni_sub_isr_dispatch
	mov %rbx, %rsp
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdx
	pop %rcx
	pop %rax
	pop %rbx
	iretq

.globl amni_sub_isr_def
amni_sub_isr_def:
	push %rbx
	push %rax
	push %rcx
	push %rdx
	push %r8
	push %r9
	push %r10
	push %r11
	mov %rsp, %rbx
	and $-16, %rsp
	sub $32, %rsp
	mov $255, %ecx
	call amni_sub_isr_dispatch
	mov %rbx, %rsp
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdx
	pop %rcx
	pop %rax
	pop %rbx
	iretq

.globl amni_sub_isr_timer
amni_sub_isr_timer:
	push %rbx
	push %rax
	push %rcx
	push %rdx
	push %r8
	push %r9
	push %r10
	push %r11
	mov %rsp, %rbx
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_timer_dispatch
	mov %rbx, %rsp
	mov $0x20, %al
	out %al, $0x20
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdx
	pop %rcx
	pop %rax
	pop %rbx
	iretq

.globl amni_sub_isr_pf
amni_sub_isr_pf:
	push %rbx
	push %rax
	push %rcx
	push %rdx
	push %r8
	push %r9
	push %r10
	push %r11
	mov %rsp, %rbx
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_pf_dispatch
	mov %rbx, %rsp
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdx
	pop %rcx
	pop %rax
	pop %rbx
	add $8, %rsp
	iretq

.globl amni_sub_isr_timer_preempt
amni_sub_isr_timer_preempt:
	push %rax
	mov $0x20, %al
	out %al, $0x20
	pop %rax
	push %rax
	push %rcx
	push %rdx
	push %rbx
	push %rbp
	push %rsi
	push %rdi
	push %r8
	push %r9
	push %r10
	push %r11
	push %r12
	push %r13
	push %r14
	push %r15
	mov %rsp, %rcx
	and $-16, %rsp
	sub $32, %rsp
	call amni_sub_preempt
	mov %rax, %rsp
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdi
	pop %rsi
	pop %rbp
	pop %rbx
	pop %rdx
	pop %rcx
	pop %rax
	iretq

.globl amni_sub_switch
amni_sub_switch:
	push %rbx
	push %rbp
	push %rdi
	push %rsi
	push %r12
	push %r13
	push %r14
	push %r15
	mov %rsp, (%rcx)
	mov %rdx, %rsp
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %rsi
	pop %rdi
	pop %rbp
	pop %rbx
	ret

.globl amni_sub_coro_switch
amni_sub_coro_switch:
	push %rbx
	push %rbp
	push %rdi
	push %rsi
	push %r12
	push %r13
	push %r14
	push %r15
	sub $160, %rsp
	movups %xmm6, 0(%rsp)
	movups %xmm7, 16(%rsp)
	movups %xmm8, 32(%rsp)
	movups %xmm9, 48(%rsp)
	movups %xmm10, 64(%rsp)
	movups %xmm11, 80(%rsp)
	movups %xmm12, 96(%rsp)
	movups %xmm13, 112(%rsp)
	movups %xmm14, 128(%rsp)
	movups %xmm15, 144(%rsp)
	mov %rsp, (%rcx)
	mov %r8, %cr3
	mov %rdx, %rsp
	movups 0(%rsp), %xmm6
	movups 16(%rsp), %xmm7
	movups 32(%rsp), %xmm8
	movups 48(%rsp), %xmm9
	movups 64(%rsp), %xmm10
	movups 80(%rsp), %xmm11
	movups 96(%rsp), %xmm12
	movups 112(%rsp), %xmm13
	movups 128(%rsp), %xmm14
	movups 144(%rsp), %xmm15
	add $160, %rsp
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %rsi
	pop %rdi
	pop %rbp
	pop %rbx
	ret

.globl amni_wp_switch
amni_wp_switch:
	sub $24, %rsp
	stmxcsr 0(%rsp)
	fnstcw 8(%rsp)
	call amni_sub_coro_switch
	ldmxcsr 0(%rsp)
	fnclex
	fldcw 8(%rsp)
	add $24, %rsp
	ret

.globl hr_sub_gdt_probe_asm
hr_sub_gdt_probe_asm:
	cli
	lgdt g_sub_newgdtr(%rip)
	pushq $0x08
	leaq 1f(%rip), %rax
	pushq %rax
	lretq
1:
	movq %cs, %rax
	movq %rax, g_sub_cs_seen(%rip)
	lgdt g_sub_oldgdtr(%rip)
	pushq %rcx
	leaq 2f(%rip), %rax
	pushq %rax
	lretq
2:
	sti
	ret

.globl hr_sub_idt_probe_asm
hr_sub_idt_probe_asm:
	cli
	lidt g_sub_newidtr(%rip)
	int3
	lidt g_sub_oldidtr(%rip)
	sti
	ret

.globl hr_sub_takeover_asm
hr_sub_takeover_asm:
	lgdt g_sub_newgdtr(%rip)
	pushq $0x08
	leaq 1f(%rip), %rax
	pushq %rax
	lretq
1:
	movw $0x10, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss
	lidt g_sub_newidtr(%rip)
	mov %rcx, %cr3
	ret

.globl amni_sub_forkkid_pic
amni_sub_forkkid_pic:
	movl (%rcx), %eax
	addl $45, %eax
	movl %eax, (%rcx)
	ret

.macro WINFS
	movw g_l32_winfs(%rip), %ax
	test %ax, %ax
	jz 9f
	mov %ax, %fs
9:
.endm
.globl amni_l32_cb_enter
amni_l32_cb_enter:
	push %rbx
	push %rbp
	push %r12
	push %r13
	push %r14
	push %r15
	mov %rsp, (%rdx)
	cli
	lgdt g_l32_newgdtr(%rip)
	lidt g_l32_newidtr(%rip)
	movw g_l32_sel32d(%rip), %ax
	mov %ax, %ds
	mov %ax, %es
	WINFS
	movzwl g_l32_sel32d(%rip), %eax
	push %rax
	mov %esi, %eax
	push %rax
	push $0x202
	movzwl g_l32_sel32c(%rip), %eax
	push %rax
	mov %edi, %eax
	push %rax
	iretq

.globl amni_l32_cb_leave
amni_l32_cb_leave:
	mov %rdi, %rsp
	mov %rsi, %rax
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %rbp
	pop %rbx
	ret

.globl amni_l32_isr_int80
amni_l32_isr_int80:
	push %rbp
	push %rdi
	push %rsi
	push %rdx
	push %rcx
	push %rbx
	push %rax
	mov 48(%rsp), %eax
	mov %eax, g_l32_arg6(%rip)
	lgdt g_l32_oldgdtr(%rip)
	lidt g_l32_oldidtr(%rip)
	movw g_l32_savds(%rip), %ax
	mov %ax, %ds
	mov %ax, %es
	movw g_l32_savss(%rip), %ax
	mov %ax, %ss
	mov %rsp, %rbx
	mov %rbx, g_l32_isrframe(%rip)
	and $-16, %rsp
	sub $48, %rsp
	mov 0(%rbx), %ecx
	mov 8(%rbx), %edx
	mov 16(%rbx), %r8d
	mov 24(%rbx), %r9d
	mov 32(%rbx), %eax
	mov %eax, 32(%rsp)
	mov 40(%rbx), %eax
	mov %eax, 40(%rsp)
	call l32_dispatch
	cli
	mov %rbx, %rsp
	mov %rax, 0(%rsp)
	lgdt g_l32_newgdtr(%rip)
	lidt g_l32_newidtr(%rip)
	movw g_l32_sel32d(%rip), %ax
	mov %ax, %ds
	mov %ax, %es
	mov %ax, %ss
	WINFS
	cmpb $0, g_l32_dogs(%rip)
	jz 7f
	movw g_l32_loadgs(%rip), %ax
	mov %ax, %gs
	movb $0, g_l32_dogs(%rip)
7:
	pop %rax
	pop %rbx
	pop %rcx
	pop %rdx
	pop %rsi
	pop %rdi
	pop %rbp
	iretq

.globl amni_l32_isr_def
amni_l32_isr_def:
	movl $255, g_l32_faultvec(%rip)
amni_l32_isr_common:
	mov %cr2, %rax
	mov %rax, g_l32_cr2(%rip)
	mov 0(%rsp), %rax
	mov %rax, g_l32_frame+0(%rip)
	mov 8(%rsp), %rax
	mov %rax, g_l32_frame+8(%rip)
	mov 16(%rsp), %rax
	mov %rax, g_l32_frame+16(%rip)
	movl $1, g_l32_fault(%rip)
	and $-16, %rsp
	sub $32, %rsp
	call amni_linux32_fault
	ud2

.globl amni_l32_isr_ud
amni_l32_isr_ud:
	movl $6, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_gp
amni_l32_isr_gp:
	movl $13, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_pf
amni_l32_isr_pf:
	movl $14, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_de
amni_l32_isr_de:
	movl $0, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_df
amni_l32_isr_df:
	movl $8, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_ts
amni_l32_isr_ts:
	movl $10, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_np
amni_l32_isr_np:
	movl $11, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_ss
amni_l32_isr_ss:
	movl $12, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_mf
amni_l32_isr_mf:
	movl $16, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_ac
amni_l32_isr_ac:
	movl $17, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_nm
amni_l32_isr_nm:
	movl $7, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common
.globl amni_l32_isr_xf
amni_l32_isr_xf:
	movl $19, g_l32_faultvec(%rip)
	jmp amni_l32_isr_common

.globl hr_l32_save_segs
hr_l32_save_segs:
	mov %ds, g_l32_savds(%rip)
	mov %es, g_l32_saves(%rip)
	mov %ss, g_l32_savss(%rip)
	ret

.globl hr_l32_restore_env
hr_l32_restore_env:
	movw g_l32_savds(%rip), %ax
	mov %ax, %ds
	movw g_l32_saves(%rip), %ax
	mov %ax, %es
	movw g_l32_savss(%rip), %ax
	mov %ax, %ss
	lgdt g_l32_oldgdtr(%rip)
	lidt g_l32_oldidtr(%rip)
	mov g_l32_fwcr3(%rip), %rax
	mov %rax, %cr3
	sti
	ret

.globl hr_l32_enter_compat
hr_l32_enter_compat:
	cli
	sgdt g_l32_oldgdtr(%rip)
	sidt g_l32_oldidtr(%rip)
	mov %cr0, %rax
	and $-9, %rax
	mov %rax, %cr0
	mov g_l32_procr3(%rip), %rax
	test %rax, %rax
	jz 8f
	mov %rax, %cr3
8:
	lgdt g_l32_newgdtr(%rip)
	lidt g_l32_newidtr(%rip)
	movw g_l32_tsssel(%rip), %ax
	ltr %ax
	ljmp *g_l32_farjmp(%rip)

.globl amni_lazy_pf_isr
amni_lazy_pf_isr:
	push %rax
	mov %cr2, %rax
	mov %rax, g_pf_cr2_veryearly(%rip)
	pop %rax
	mov %rbx, g_pf_rbx(%rip)
	mov %rdx, g_pf_rdx(%rip)
	mov %rbp, g_pf_rbp(%rip)
	mov %r8, g_pf_r8(%rip)
	mov %r9, g_pf_r9(%rip)
	mov %r10, g_pf_r10(%rip)
	mov %r11, g_pf_r11(%rip)
	mov %r12, g_pf_r12(%rip)
	mov %r13, g_pf_r13(%rip)
	mov %r14, g_pf_r14(%rip)
	mov %r15, g_pf_r15(%rip)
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
	mov g_pf_cr2_veryearly(%rip), %rcx
	mov 80(%rsp), %rdx
	mov 88(%rsp), %rax
	mov %rax, g_flt_rip(%rip)
	mov 112(%rsp), %rax
	mov %rax, g_flt_rsp(%rip)
	lea 88(%rsp), %rax
	mov %rax, g_flt_rip_ptr(%rip)
	mov 64(%rsp), %rax
	mov %rax, g_pf_rax(%rip)
	mov 56(%rsp), %rax
	mov %rax, g_pf_rcx(%rip)
	mov 40(%rsp), %rax
	mov %rax, g_pf_rsi(%rip)
	mov 32(%rsp), %rax
	mov %rax, g_pf_rdi(%rip)
	fxsave g_xmm_save(%rip)
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_lazy_pf
	mov %rbp, %rsp
	test %eax, %eax
	jz 1f
	fxrstor g_xmm_save(%rip)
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
	add $8, %rsp
	iretq
1:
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
	jmp *g_ovmf_pf_handler(%rip)

.globl amni_df_isr
amni_df_isr:
	push %rax
	mov 16(%rsp), %rax
	mov %rax, g_df_rip(%rip)
	mov 8(%rsp), %rax
	mov %rax, g_df_err(%rip)
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_df_log
	mov %rbp, %rsp
	pop %rax
	jmp *g_ovmf_df_handler(%rip)

.globl amni_ud_isr
amni_ud_isr:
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
	mov 80(%rsp), %rax
	mov %rax, g_ud_v+0(%rip)
	mov 88(%rsp), %rax
	mov %rax, g_ud_v+8(%rip)
	mov 96(%rsp), %rax
	mov %rax, g_ud_v+16(%rip)
	mov 104(%rsp), %rax
	mov %rax, g_ud_v+24(%rip)
	mov 112(%rsp), %rax
	mov %rax, g_ud_v+32(%rip)
	mov 56(%rsp), %rax
	mov %rax, g_ud_v+40(%rip)
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	mov g_ud_v+0(%rip), %rax
	cmp $0x100000, %rax
	jae 1f
	mov %rax, %rcx
	call amni_ud_near_null
	jmp 4f
1:
	call amni_ud_dump
4:
	mov %rbp, %rsp
	test %rax, %rax
	jz 2f
	mov %rax, 80(%rsp)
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
	iretq
2:
	cli
3:
	hlt
	jmp 3b

.globl amni_db_isr
amni_db_isr:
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
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_db_fix
	mov %rbp, %rsp
	test %rax, %rax
	jz 1f
	mov %rax, 80(%rsp)
	andq $-257, 96(%rsp)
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
	iretq
1:
	cli
2:
	hlt
	jmp 2b

.globl amni_gp_isr
amni_gp_isr:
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
	mov %rsp, %rcx
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_gp_fix
	mov %rbp, %rsp
	test %rax, %rax
	jz 1f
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
	add $8, %rsp
	iretq
1:
	cli
2:
	hlt
	jmp 2b

.globl amni_de_isr
amni_de_isr:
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
	mov %rsp, %rcx
	mov %rsp, %rbp
	and $-16, %rsp
	sub $32, %rsp
	call amni_de_fix
	mov %rbp, %rsp
	test %rax, %rax
	jz 1f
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
	iretq
1:
	cli
2:
	hlt
	jmp 2b

.globl amni_linux_syscall_entry
amni_linux_syscall_entry:
	movq %rcx, g_lx_ret_rip(%rip)
	movq %r11, g_lx_flags(%rip)
	movq %rax, g_lx_nr(%rip)
	movq %rdi, g_lx_a0(%rip)
	movq %rsi, g_lx_a1(%rip)
	movq %rdx, g_lx_a2(%rip)
	movq %r10, g_lx_a3(%rip)
	movq %r8, g_lx_a4(%rip)
	movq %r9, g_lx_a5(%rip)
	movw g_lx_ss(%rip), %cx
	movw %cx, %ss
	movq %rsp, g_lx_guest_rsp(%rip)
	movq %rbx, -136(%rsp)
	movq %rbp, -144(%rsp)
	movq %r12, -152(%rsp)
	movq %r13, -160(%rsp)
	movq %r14, -168(%rsp)
	movq %r15, -176(%rsp)
	movq %rdi, -184(%rsp)
	movq %rsi, -192(%rsp)
	movq %rdx, -200(%rsp)
	movq %r10, -208(%rsp)
	movq %r8, -216(%rsp)
	movq %r9, -224(%rsp)
	movslq g_lx_cur_idx(%rip), %rax
	incq %rax
	shlq $16, %rax
	movq g_lx_kbase(%rip), %r11
	addq %rax, %r11
	addq $65536, %r11
	andq $-64, %r11
	subq $1088, %r11
	movq %r11, %rsp
	leaq 64(%rsp), %rcx
	movl g_lx_xs(%rip), %eax
	testl %eax, %eax
	jz 1f
	xorl %edx, %edx
	movq %rdx, 512(%rcx)
	movq %rdx, 520(%rcx)
	movq %rdx, 528(%rcx)
	movq %rdx, 536(%rcx)
	movq %rdx, 544(%rcx)
	movq %rdx, 552(%rcx)
	movq %rdx, 560(%rcx)
	movq %rdx, 568(%rcx)
	xsave64 (%rcx)
	jmp 2f
1:
	fxsave64 (%rcx)
2:
	call amni_linux_syscall0
	leaq 64(%rsp), %rcx
	movl g_lx_xs(%rip), %eax
	testl %eax, %eax
	jz 1f
	xorl %edx, %edx
	xrstor64 (%rcx)
	jmp 2f
1:
	fxrstor64 (%rcx)
2:
	movq g_lx_guest_rsp(%rip), %rsp
	movq -136(%rsp), %rbx
	movq -144(%rsp), %rbp
	movq -152(%rsp), %r12
	movq -160(%rsp), %r13
	movq -168(%rsp), %r14
	movq -176(%rsp), %r15
	movq g_lx_result(%rip), %rax
	movq -184(%rsp), %rdi
	movq -192(%rsp), %rsi
	movq -200(%rsp), %rdx
	movq -208(%rsp), %r10
	movq -216(%rsp), %r8
	movq -224(%rsp), %r9
	movq g_lx_flags(%rip), %r11
	pushq %r11
	popfq
	movq g_lx_ret_rip(%rip), %rcx
	jmpq *%rcx

.globl amni_linux_ud_yield
amni_linux_ud_yield:
	sti
	hlt
	jmp amni_linux_ud_yield

.globl hr_lx_fork_resume
hr_lx_fork_resume:
	movq g_lx_fk_cr3v(%rip), %rax
	movq %rax, %cr3
	movq g_lx_fk_rsp(%rip), %rsp
	movq (%rsp), %rax
	movq %rax, g_lx_debug_resume_arg(%rip)
	movq g_lx_fk_fl(%rip), %r11
	pushq %r11
	popfq
	movq g_lx_fk_a0(%rip), %rdi
	movq g_lx_fk_a1(%rip), %rsi
	movq g_lx_fk_a2(%rip), %rdx
	movq g_lx_fk_a3(%rip), %r10
	movq g_lx_fk_a4(%rip), %r8
	movq g_lx_fk_a5(%rip), %r9
	movq g_lx_fk_rbx(%rip), %rbx
	movq g_lx_fk_rbp(%rip), %rbp
	movq g_lx_fk_r12(%rip), %r12
	movq g_lx_fk_r13(%rip), %r13
	movq g_lx_fk_r14(%rip), %r14
	movq g_lx_fk_r15(%rip), %r15
	movq g_lx_fk_rax(%rip), %rax
	jmpq *g_lx_fk_rip(%rip)

.globl hr_lx_clone_enter
hr_lx_clone_enter:
	movq %rdx, %r10
	movq 40(%rsp), %rdx
	movq 48(%rsp), %rax
	movq %r8, %r11
	pushq %r11
	popfq
	movq %rax, %r8
	movq %rcx, %rsp
	xorq %rax, %rax
	xorq %rbp, %rbp
	jmpq *%r10

.globl hr_lx_jump_entry
hr_lx_jump_entry:
	cli
	testq %r8, %r8
	jz 1f
	movq %r8, %cr3
1:
	movq %rcx, %rsp
	xorq %rbp, %rbp
	movq %rdx, %rax
	xorl %edx, %edx
	jmpq *%rax

.globl hr_lx_sigret
hr_lx_sigret:
	fxrstor64 (%rdx)
	movl %ss, %eax
	pushq %rax
	pushq 120(%rcx)
	pushq 136(%rcx)
	movl %cs, %eax
	pushq %rax
	pushq 128(%rcx)
	movq 0(%rcx), %r8
	movq 8(%rcx), %r9
	movq 16(%rcx), %r10
	movq 24(%rcx), %r11
	movq 32(%rcx), %r12
	movq 40(%rcx), %r13
	movq 48(%rcx), %r14
	movq 56(%rcx), %r15
	movq 64(%rcx), %rdi
	movq 72(%rcx), %rsi
	movq 80(%rcx), %rbp
	movq 88(%rcx), %rbx
	movq 96(%rcx), %rdx
	movq 104(%rcx), %rax
	movq 112(%rcx), %rcx
	iretq
.globl hr_lx_restore_segs
hr_lx_restore_segs:
	movw %cx, %ds
	movw %dx, %es
	movw %r8w, %ss
	sti
	retq
.globl amni_l32_fs
amni_l32_fs:
	lgdt g_l32_newgdtr(%rip)
	mov %ecx, %fs
	lgdt g_l32_oldgdtr(%rip)
	ret
.macro IRQ_SAVE
	push %rax
	push %rcx
	push %rdx
	push %rbx
	push %rbp
	push %rsi
	push %rdi
	push %r8
	push %r9
	push %r10
	push %r11
	push %r12
	push %r13
	push %r14
	push %r15
	cld
	mov %rsp, %rbx
	sub $2816, %rsp
	and $-64, %rsp
	mov %rsp, %r12
	mov g_irq_xs(%rip), %eax
	test %eax, %eax
	jz 1f
	xor %edx, %edx
	mov %rdx, 512(%rsp)
	mov %rdx, 520(%rsp)
	mov %rdx, 528(%rsp)
	mov %rdx, 536(%rsp)
	mov %rdx, 544(%rsp)
	mov %rdx, 552(%rsp)
	mov %rdx, 560(%rsp)
	mov %rdx, 568(%rsp)
	xsave64 (%rsp)
	jmp 2f
1:	fxsave64 (%rsp)
2:
.endm
.macro IRQ_REST
	mov %r12, %rsp
	mov g_irq_xs(%rip), %eax
	test %eax, %eax
	jz 1f
	xor %edx, %edx
	xrstor64 (%rsp)
	jmp 2f
1:	fxrstor64 (%rsp)
2:	mov %rbx, %rsp
.endm
.macro IRQ_POP
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdi
	pop %rsi
	pop %rbp
	pop %rbx
	pop %rdx
	pop %rcx
	pop %rax
	add $8, %rsp
	iretq
.endm
amni_irq_chain:
	pop %r13
	mov 120(%rbx), %rax
	shl $4, %rax
	add g_irq_fwidt+2(%rip), %rax
	movzwl 0(%rax), %ecx
	movzwl 6(%rax), %edx
	shl $16, %edx
	or %edx, %ecx
	mov 8(%rax), %edx
	shl $32, %rdx
	or %rdx, %rcx
	mov %ss, %eax
	push %rax
	push %r12
	pushfq
	mov %cs, %eax
	push %rax
	lea 1f(%rip), %rax
	push %rax
	jmp *%rcx
1:	jmp *%r13
.macro IRQ_REGS
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %r11
	pop %r10
	pop %r9
	pop %r8
	pop %rdi
	pop %rsi
	pop %rbp
	pop %rbx
	pop %rdx
	pop %rcx
	pop %rax
.endm
amni_irq_fw:
	mov 120(%rbx), %rax
	shl $4, %rax
	add g_irq_fwidt+2(%rip), %rax
	movzwl 0(%rax), %ecx
	movzwl 6(%rax), %edx
	shl $16, %edx
	or %edx, %ecx
	mov 8(%rax), %edx
	shl $32, %rdx
	or %rdx, %rcx
	ret
amni_irq64_common:
	IRQ_SAVE
	mov 128(%rbx), %rcx
	sub $32, %rsp
	call amni_irq_guest
	add $32, %rsp
	test %eax, %eax
	jz 3f
	call amni_irq_chain
	mov 128(%rbx), %rcx
	mov 120(%rbx), %rdx
	sub $32, %rsp
	call amni_irq_preempt
	IRQ_REST
	IRQ_POP
3:
	call amni_irq_fw
	mov %rcx, 120(%rbx)
	IRQ_REST
	IRQ_REGS
	ret
amni_flt64_common:
	IRQ_SAVE
	mov 136(%rbx), %rcx
	mov 120(%rbx), %rdx
	mov 128(%rbx), %r8
	mov %cr2, %r9
	sub $32, %rsp
	call amni_flt_guest
	add $32, %rsp
	call amni_irq_fw
	mov 120(%rbx), %eax
	mov $0x60227d00, %edx
	bt %eax, %edx
	jc 4f
	mov %rcx, 128(%rbx)
	IRQ_REST
	IRQ_REGS
	add $8, %rsp
	ret
4:
	mov %rcx, 120(%rbx)
	IRQ_REST
	IRQ_REGS
	ret
amni_irq32_common:
	IRQ_SAVE
	lgdt g_l32_oldgdtr(%rip)
	lidt g_l32_oldidtr(%rip)
	movw g_l32_savds(%rip), %ax
	mov %ax, %ds
	mov %ax, %es
	movw g_l32_savss(%rip), %ax
	mov %ax, %ss
	call amni_irq_chain
	xor %ecx, %ecx
	mov 120(%rbx), %rdx
	sub $32, %rsp
	call amni_irq_preempt
	IRQ_REST
	lgdt g_l32_newgdtr(%rip)
	lidt g_l32_newidtr(%rip)
	movw g_l32_sel32d(%rip), %ax
	mov %ax, %ds
	mov %ax, %es
	mov %ax, %ss
	WINFS
	IRQ_POP
.p2align 4
.globl amni_flt64_tab
amni_flt64_tab:
.set irqv, 0
.rept 32
.p2align 4
.if ((0x60227d00 >> irqv) & 1) == 0
	pushq $0
.endif
	pushq $irqv
	jmp amni_flt64_common
.set irqv, irqv+1
.endr
.p2align 4
.globl amni_irq64_tab
amni_irq64_tab:
.set irqv, 32
.rept 224
	.p2align 4
	pushq $irqv
	jmp amni_irq64_common
	.set irqv, irqv+1
.endr
.p2align 4
.globl amni_irq32_tab
amni_irq32_tab:
.set irqv, 32
.rept 224
	.p2align 4
	pushq $irqv
	jmp amni_irq32_common
	.set irqv, irqv+1
.endr
.text
.globl amni_rdrand
amni_rdrand:
	pushq %rbx
	movl $1, %eax
	xorl %ecx, %ecx
	cpuid
	movl $14, %r8d
	btl $30, %ecx
	jnc 2f
1:	rdrand %rax
	jc 3f
	decl %r8d
	jnz 1b
2:	rdtsc
	shlq $32, %rdx
	orq %rdx, %rax
3:	popq %rbx
	ret
.text
.globl amni_exc0_isr
amni_exc0_isr:
	pushq $0
	movl $1, g_exc_vec(%rip)
	jmp amni_lazy_pf_isr
.globl amni_exc6_isr
amni_exc6_isr:
	pushq $0
	movl $7, g_exc_vec(%rip)
	jmp amni_lazy_pf_isr
.globl amni_exc13_isr
amni_exc13_isr:
	movl $14, g_exc_vec(%rip)
	jmp amni_lazy_pf_isr
.globl hr_lx_die
hr_lx_die:
	movl $231, %eax
	syscall
1:
	hlt
	jmp 1b
.bss
.globl g_exc_vec
g_exc_vec: .skip 8
.balign 16
g_die_stk: .skip 4096
.globl g_die_top
g_die_top: .skip 16
.text
.globl hr_on_stack
hr_on_stack:
	pushq %rbx
	movq %rsp, %rbx
	movq %rdx, %rsp
	andq $-16, %rsp
	subq $32, %rsp
	callq *%rcx
	movq %rbx, %rsp
	popq %rbx
	ret
