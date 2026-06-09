#include "amni.h"
int main(void) {
    const char msg[] = "Hello from a real macOS Mach-O running on Amni-Core!\n";
    write(1, msg, sizeof(msg) - 1);
    const char msg2[] = "Mach-O binary execution is WORKING.\n";
    write(1, msg2, sizeof(msg2) - 1);
    return 0;
}
