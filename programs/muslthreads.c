#include <stdio.h>
#include <pthread.h>
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static int counter;
static int results[3];
static void* worker(void* arg){
    int i = (int)(long)arg;
    results[i] = (i+1) * 17;
    pthread_mutex_lock(&mtx);
    counter += results[i];
    pthread_mutex_unlock(&mtx);
    return 0;
}
int main(void){
    pthread_t th[3];
    printf("muslthreads: spawning 3 worker threads (clone x3) + a mutex...\n");
    for(int i=0;i<3;i++){ int rc = pthread_create(&th[i], 0, worker, (void*)(long)i); if(rc){ printf("muslthreads: pthread_create[%d] FAILED rc=%d\n", i, rc); return 1; } }
    for(int i=0;i<3;i++) pthread_join(th[i], 0);
    for(int i=0;i<3;i++) printf("muslthreads: thread %d result = %d\n", i, results[i]);
    int expect = (1+2+3)*17;
    printf("muslthreads: mutex-protected counter = %d (expect %d)\n", counter, expect);
    printf("muslthreads: 3 real pthreads + mutex %s (sum 1..17 = %d)\n", counter==expect?"ALL OK":"FAILED", 17*18/2);
    return counter==expect?0:1;
}
