ENTRY(_start)
SECTIONS
{
	. = 0x80000;
	_image_start = .;
	.text : {
		KEEP(*(.text.boot))
		*(.text .text.*)
	}
	.rodata : ALIGN(4096) {
		*(.rodata .rodata.*)
	}
	.data : ALIGN(4096) {
		*(.data .data.*)
	}
	.bss : ALIGN(4096) {
		_bss_start = .;
		*(.bss .bss.*)
		*(COMMON)
		. = ALIGN(16);
		_bss_end = .;
	}
	. = ALIGN(16);
	. += 0x40000;
	_stack_top = .;
	_image_size = . - _image_start;
}
