.section .text.boot, "ax"
.globl _start
_start:
	b _amni_aa64_entry
	.long 0
	.quad 0x80000
	.quad _image_size
	.quad 0xA
	.quad 0
	.quad 0
	.quad 0
	.long 0x644d5241
	.long 0

_amni_aa64_entry:
	mov x19, x0
	mrs x1, mpidr_el1
	and x1, x1, #3
	cbnz x1, _amni_park_core
	mrs x1, cpacr_el1
	orr x1, x1, #(3 << 20)
	msr cpacr_el1, x1
	isb
	adrp x2, _bss_start
	add x2, x2, :lo12:_bss_start
	adrp x3, _bss_end
	add x3, x3, :lo12:_bss_end
1:
	cmp x2, x3
	b.hs 2f
	str xzr, [x2], #8
	b 1b
2:
	adrp x4, _stack_top
	add x4, x4, :lo12:_stack_top
	mov sp, x4
	mov x0, x19
	bl amni_arm64_raw_main
_amni_park_core:
	wfe
	b _amni_park_core
