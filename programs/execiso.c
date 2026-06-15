void _start(void){
__asm__ volatile(
"mov %%esp,%%ebp\n sub $128,%%esp\n"
"mov $120,%%eax\n mov $17,%%ebx\n xor %%ecx,%%ecx\n int $0x80\n"
"test %%eax,%%eax\n jnz 1f\n"
"movb $0x2f,-16(%%ebp)\n movb $0x78,-15(%%ebp)\n movb $0,-14(%%ebp)\n"
"lea -16(%%ebp),%%eax\n mov %%eax,-32(%%ebp)\n movl $0,-28(%%ebp)\n"
"lea -16(%%ebp),%%ebx\n lea -32(%%ebp),%%ecx\n xor %%edx,%%edx\n mov $11,%%eax\n int $0x80\n"
"movb $0x46,-8(%%ebp)\n movb $0x0a,-7(%%ebp)\n mov $4,%%eax\n mov $1,%%ebx\n lea -8(%%ebp),%%ecx\n mov $2,%%edx\n int $0x80\n"
"mov $1,%%eax\n mov $1,%%ebx\n int $0x80\n"
"1:\n"
"mov $158,%%eax\n int $0x80\n"
"mov $7,%%eax\n mov $-1,%%ebx\n xor %%ecx,%%ecx\n xor %%edx,%%edx\n int $0x80\n"
"movb $0x50,-8(%%ebp)\n movb $0x0a,-7(%%ebp)\n mov $4,%%eax\n mov $1,%%ebx\n lea -8(%%ebp),%%ecx\n mov $2,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
::: "eax","ebx","ecx","edx","ebp","memory");
}
