extern int pthread_create(unsigned long*,const void*,void*(*)(void*),void*);
extern int pthread_join(unsigned long,void**);
extern long write(int,const void*,unsigned long);
static volatile int g_shared=0;
static volatile int g_ran=0;
static void* worker(void* a){(void)a;g_ran=1;g_shared=g_shared+17;return (void*)0;}
static void emit(const char* m){int n=0;while(m[n])n++;write(1,m,(unsigned long)n);}
int main(void){unsigned long th=0;g_shared=0;int rc=pthread_create(&th,0,worker,0);if(rc!=0){emit("glibcthread-BAD create-failed\n");return 1;}void* rv=0;int jr=pthread_join(th,&rv);(void)jr;(void)rv;
unsigned long th2=0;int rc2=pthread_create(&th2,0,worker,0);if(rc2==0)pthread_join(th2,0);
(g_ran&&g_shared==34)?emit("glibcthread-17 pthread-2-workers-ran-and-joined shared=34 ok\n"):emit("glibcthread-BAD shared-wrong\n");
return 0;}
