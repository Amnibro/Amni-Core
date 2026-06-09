/*
 * hello.c — Amni-Core test program
 *
 * Build: clang -target x86_64-unknown-linux-elf -nostdlib -static -ffreestanding
 *        -e _start -o hello.elf crt0_amni.c hello.c
 */
#include "amni.h"

int main(void) {
    const char msg[] = "Hello from Amni-Core!\n";
    write(1, msg, sizeof(msg) - 1);

    const char msg2[] = "ELF binary execution is WORKING.\n";
    write(1, msg2, sizeof(msg2) - 1);

    return 0;
}
