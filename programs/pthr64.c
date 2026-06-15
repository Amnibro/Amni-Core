extern int pthread_create(unsigned long* th, void* attr, void* (*fn)(void*), void* arg);
extern int pthread_join(unsigned long th, void** ret);
static volatile int flag=0;
static void* worker(void* a){ (void)a; flag=1; return 0; }
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    sw("p64-start\n");
    unsigned long th=0;
    int rc=pthread_create(&th,0,worker,0);
    if(rc){ sw("PC-FAIL\n"); return 1; }
    sw("PC-OK\n");
    pthread_join(th,0);
    sw(flag?"PTHR64-OK\n":"PTHR64-NO\n");
    return 0;
}
