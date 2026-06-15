#include <unistd.h>
int main(void) {
    int fds[2];
    if (pipe(fds)) { write(1, "pipe-fail\n", 10); return 1; }
    write(1, "fp-start\n", 9);
    pid_t p = fork();
    if (p == 0) { write(fds[1], "Z", 1); _exit(0); }
    char b = 0;
    long n = read(fds[0], &b, 1);
    write(1, (n == 1 && b == 'Z') ? "PIPE-OK\n" : "PIPE-NO\n", 8);
    return 0;
}
