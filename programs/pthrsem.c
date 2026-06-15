#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
static sem_t g_s;
static void* thr(void* a) { (void)a; write(1, "thr-run\n", 8); sem_post(&g_s); return 0; }
int main(void) {
    sem_init(&g_s, 0, 0);
    pthread_t t;
    write(1, "main-create\n", 12);
    pthread_create(&t, 0, thr, 0);
    write(1, "main-wait\n", 10);
    sem_wait(&g_s);
    write(1, "SEM-OK\n", 7);
    pthread_join(t, 0);
    write(1, "JOIN-OK\n", 8);
    return 0;
}
