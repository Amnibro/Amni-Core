void _start(void){
__asm__ volatile(
"mov %%esp,%%ebp\n sub $64,%%esp\n"
"movb $0x41, -1(%%ebp)\n"
"mov $120,%%eax\n mov $17,%%ebx\n xor %%ecx,%%ecx\n int $0x80\n"
"test %%eax,%%eax\n jnz 1f\n"
"movb $0x42, -1(%%ebp)\n movb $0x43, -8(%%ebp)\n movb -1(%%ebp),%%al\n movb %%al,-7(%%ebp)\n movb $0x0a,-6(%%ebp)\n"
"mov $4,%%eax\n mov $1,%%ebx\n lea -8(%%ebp),%%ecx\n mov $3,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
"1:\n"
"mov $158,%%eax\n int $0x80\n"
"movb $0x50,-8(%%ebp)\n movb -1(%%ebp),%%al\n movb %%al,-7(%%ebp)\n movb $0x0a,-6(%%ebp)\n"
"mov $4,%%eax\n mov $1,%%ebx\n lea -8(%%ebp),%%ecx\n mov $3,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
::: "eax","ebx","ecx","edx","ebp","memory");
}
