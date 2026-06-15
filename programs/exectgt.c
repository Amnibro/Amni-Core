void _start(void){
__asm__ volatile(
"mov %%esp,%%ebp\n sub $16,%%esp\n"
"movb $0x58,-8(%%ebp)\n movb $0x0a,-7(%%ebp)\n"
"mov $4,%%eax\n mov $1,%%ebx\n lea -8(%%ebp),%%ecx\n mov $2,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
::: "eax","ebx","ecx","edx","ebp","memory");
}
