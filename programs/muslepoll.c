#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/epoll.h>
int main(void){
    int ep = epoll_create1(0);
    int efd = eventfd(0, 0);
    printf("muslepoll: epoll fd=%d, eventfd fd=%d\n", ep, efd);
    if(ep < 0 || efd < 0){ printf("muslepoll: setup FAILED\n"); return 1; }
    struct epoll_event ev; memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.u64 = 0x1717;
    epoll_ctl(ep, EPOLL_CTL_ADD, efd, &ev);
    uint64_t one = 1;
    write(efd, &one, 8);
    struct epoll_event out[4]; memset(out, 0, sizeof(out));
    int n = epoll_wait(ep, out, 4, 0);
    printf("muslepoll: epoll_wait reported %d ready fd(s)\n", n);
    int ok = 0;
    if(n == 1 && (out[0].events & EPOLLIN) && out[0].data.u64 == 0x1717){
        uint64_t got = 0; read(efd, &got, 8);
        printf("muslepoll: ready fd data=0x%llx, eventfd value read = %llu\n", (unsigned long long)out[0].data.u64, (unsigned long long)got);
        ok = (got == 1);
    }
    close(efd); close(ep);
    printf("muslepoll: epoll readiness %s -- a real event loop sees the ready fd (sum 1..17 = %d)\n", ok?"ALL OK":"FAILED", 17*18/2);
    return ok?0:1;
}
