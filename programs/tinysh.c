#include <unistd.h>
#include <string.h>
extern char** environ;
int main(int argc, char** argv) {
    char* cmd = 0;
    for (int i = 1; i < argc; i++) if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) { cmd = argv[i + 1]; break; }
    if (!cmd) { write(2, "tinysh: no -c\n", 14); return 127; }
    static char* na[64];
    int n = 0;
    char* p = cmd;
    while (*p && n < 63) { while (*p == ' ') p++; if (!*p) break; na[n++] = p; while (*p && *p != ' ') p++; if (*p) { *p = 0; p++; } }
    na[n] = 0;
    if (!n) return 127;
    execve(na[0], na, environ);
    write(2, "tinysh: exec failed\n", 20);
    return 127;
}
