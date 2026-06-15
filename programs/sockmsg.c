#include <unistd.h>
#include <sys/socket.h>
#include <sys/uio.h>
int main(void) {
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv)) { write(1, "sp-fail\n", 8); return 1; }
    write(1, "sm-start\n", 9);
    pid_t p = fork();
    if (p == 0) { char out[5] = {'M','S','G','O','K'}; struct iovec iov = { out, 5 }; struct msghdr m = {0}; m.msg_iov = &iov; m.msg_iovlen = 1; sendmsg(sv[1], &m, 0); _exit(0); }
    char b[8] = {0};
    struct iovec iov = { b, 5 };
    struct msghdr m = {0};
    m.msg_iov = &iov; m.msg_iovlen = 1;
    long n = recvmsg(sv[0], &m, 0);
    int ok = (n == 5 && b[0]=='M' && b[1]=='S' && b[2]=='G' && b[3]=='O' && b[4]=='K');
    write(1, ok ? "MSG-OK\n" : "MSG-NO\n", 7);
    return 0;
}
