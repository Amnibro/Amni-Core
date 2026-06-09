#include <stdio.h>
#include <pthread.h>
static int g_val;
static void* worker(void* a){ g_val = 17 + (int)(long)a; return 0; }
int main(void){
    printf("muslthread: spawning a pthread (clone/futex probe)...\n");
    pthread_t th;
    int rc = pthread_create(&th, 0, worker, (void*)(long)136);
    printf("muslthread: pthread_create rc=%d\n", rc);
    if(rc==0){ pthread_join(th, 0); printf("muslthread: joined g_val=%d (expect 153)\n", g_val); }
    printf("muslthread: done\n");
    return 0;
}
