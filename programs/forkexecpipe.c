#include <unistd.h>
#include <sys/socket.h>
int main(void) {
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv)) { write(1, "sp-fail\n", 8); return 1; }
    write(1, "fxp-start\n", 10);
    pid_t p = fork();
    if (p == 0) {
        char num[8], tmp[8];
        int n = sv[1], t = 0, i = 0;
        if (!n) tmp[t++] = '0';
        while (n) { tmp[t++] = (char)('0' + n % 10); n /= 10; }
        while (t) num[i++] = tmp[--t];
        num[i] = 0;
        char* av[3] = { "sockwriter", num, 0 };
        execve("/sockwriter", av, 0);
        _exit(127);
    }
    char b = 0;
    long r = read(sv[0], &b, 1);
    write(1, (r == 1 && b == 'Z') ? "IPCX-OK\n" : "IPCX-NO\n", 8);
    return 0;
}
