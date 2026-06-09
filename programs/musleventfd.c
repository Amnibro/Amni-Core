#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/eventfd.h>
int main(void){
    int efd = eventfd(0, 0);
    printf("musleventfd: eventfd() -> fd %d\n", efd);
    if(efd < 0){ printf("musleventfd: eventfd FAILED\n"); return 1; }
    uint64_t v = 17;
    write(efd, &v, 8);
    uint64_t back = 0;
    read(efd, &back, 8);
    printf("musleventfd: wrote 17, read back %llu -> %s\n", (unsigned long long)back, back==17?"OK":"MISMATCH");
    close(efd);
    int pf[2];
    if(pipe(pf) != 0){ printf("musleventfd: pipe() FAILED\n"); return 1; }
    printf("musleventfd: pipe() -> read fd %d, write fd %d\n", pf[0], pf[1]);
    const char* msg = "Rao! through a real pipe";
    write(pf[1], msg, 24);
    char rb[64]; long n = read(pf[0], rb, sizeof(rb)-1); if(n<0)n=0; rb[n]=0;
    printf("musleventfd: pipe read %ld bytes: '%s'\n", n, rb);
    close(pf[0]); close(pf[1]);
    int allok = (back==17) && (n==24);
    printf("musleventfd: eventfd + pipe %s (sum 1..17 = %d)\n", allok?"ALL OK -- event-loop primitives live":"FAILED", 17*18/2);
    return allok?0:1;
}
