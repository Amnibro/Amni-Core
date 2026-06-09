#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
int main(int argc, char** argv){
    const char* path = argc>1 ? argv[1] : "amniout.txt";
    const char* msg = "Rao! Written by a REAL musl libc binary on Amni-Core via open(O_CREAT)+write().\nSeptidecimal: 17 is prime. Light over evil.\n";
    int fd = open(path, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if(fd < 0){ printf("muslwrite: create '%s' FAILED (rc=%d)\n", path, fd); return 1; }
    long w = write(fd, msg, strlen(msg));
    close(fd);
    printf("muslwrite: wrote %ld bytes to %s\n", w, path);
    int rfd = open(path, O_RDONLY);
    if(rfd < 0){ printf("muslwrite: reopen '%s' FAILED (rc=%d)\n", path, rfd); return 1; }
    char buf[512]; long n = read(rfd, buf, sizeof(buf)-1); if(n < 0) n = 0; buf[n] = 0; close(rfd);
    printf("muslwrite: read back %ld bytes ----\n%s", n, buf);
    printf("muslwrite: round-trip %s (sum 1..17 = %d)\n", (n == w) ? "OK -- real persistence on the OS FS" : "MISMATCH", 17*18/2);
    return n == w ? 0 : 1;
}
