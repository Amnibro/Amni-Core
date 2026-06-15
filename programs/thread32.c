void _start(void){
__asm__ volatile(
"lea -16384(%%esp), %%esi\n"
"mov $120, %%eax\n mov $0x100, %%ebx\n mov %%esi, %%ecx\n int $0x80\n"
"test %%eax, %%eax\n jnz 2f\n"
"mov $0x0a6b6f2d, %%eax\n push %%eax\n mov $0x64726874, %%eax\n push %%eax\n"
"mov $4,%%eax\n mov $1,%%ebx\n mov %%esp,%%ecx\n mov $8,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
"2:\n"
"mov $158,%%eax\n int $0x80\n mov $158,%%eax\n int $0x80\n mov $158,%%eax\n int $0x80\n"
"mov $0x0a6b6f2d, %%eax\n push %%eax\n mov $0x6e69616d, %%eax\n push %%eax\n"
"mov $4,%%eax\n mov $1,%%ebx\n mov %%esp,%%ecx\n mov $8,%%edx\n int $0x80\n"
"mov $1,%%eax\n xor %%ebx,%%ebx\n int $0x80\n"
::: "eax","ebx","ecx","edx","esi","memory");
}
