#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
static unsigned char buf[8192];
static unsigned g32(const unsigned char* p) { return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24); }
int main(void) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) { write(1, "sock-fail\n", 10); return 1; }
    struct sockaddr_un a;
    memset(&a, 0, sizeof(a));
    a.sun_family = AF_UNIX;
    strcpy(a.sun_path, "/tmp/.X11-unix/X0");
    if (connect(fd, (struct sockaddr*)&a, sizeof(a)) < 0) { write(1, "conn-fail\n", 10); return 1; }
    unsigned char sr[12];
    memset(sr, 0, 12);
    sr[0] = 'l'; sr[2] = 11;
    write(fd, sr, 12);
    int n = 0;
    while (n < 8) { int r = read(fd, buf + n, sizeof(buf) - n); if (r <= 0) break; n += r; }
    if (n < 1 || buf[0] != 1) { write(1, "XCON-NO\n", 8); return 1; }
    write(1, "XCON-OK\n", 8);
    unsigned addl = buf[6] | (buf[7] << 8);
    int total = 8 + (int)addl * 4;
    while (n < total && n < (int)sizeof(buf)) { int r = read(fd, buf + n, sizeof(buf) - n); if (r <= 0) break; n += r; }
    unsigned id_base = g32(buf + 12);
    unsigned win = id_base | 1;
    unsigned root = 0x26b;
    unsigned char cw[36];
    memset(cw, 0, sizeof(cw));
    cw[0] = 1; cw[1] = 24; cw[2] = 9;
    *(unsigned*)(cw + 4) = win; *(unsigned*)(cw + 8) = root;
    *(short*)(cw + 12) = 60; *(short*)(cw + 14) = 60;
    *(unsigned short*)(cw + 16) = 320; *(unsigned short*)(cw + 18) = 200;
    *(unsigned short*)(cw + 22) = 1;
    *(unsigned*)(cw + 28) = 0x2;
    *(unsigned*)(cw + 32) = 0x3060FF;
    write(fd, cw, 36);
    unsigned char mw[8];
    memset(mw, 0, 8);
    mw[0] = 8; mw[2] = 2; *(unsigned*)(mw + 4) = win;
    write(fd, mw, 8);
    write(1, "XMAP-OK\n", 8);
    for (;;) { read(fd, buf, sizeof(buf)); for (volatile long i = 0; i < 200000; i++) {} }
    return 0;
}
