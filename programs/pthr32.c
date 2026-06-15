#include <pthread.h>
#include <unistd.h>
static volatile int g_flag = 0;
static void* thr(void* a) { (void)a; g_flag = 1; return 0; }
int main(void) {
    pthread_t t;
    write(1, "pthr-start\n", 11);
    int rc = pthread_create(&t, 0, thr, 0);
    if (rc != 0) { write(1, "create-fail\n", 12); return 1; }
    pthread_join(t, 0);
    write(1, g_flag ? "PTHR-OK\n" : "PTHR-NO\n", 8);
    return 0;
}
