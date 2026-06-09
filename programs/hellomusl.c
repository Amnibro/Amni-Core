#include <stdio.h>
int main(int argc, char** argv){
    printf("hellomusl: hello from a REAL static-musl libc binary on Amni-Core!\n");
    printf("hellomusl: argc=%d argv0=%s\n", argc, argv && argv[0] ? argv[0] : "(null)");
    int sum=0; for(int i=1;i<=17;i++) sum+=i;
    printf("hellomusl: sum 1..17 = %d (the septidecimal triangular number)\n", sum);
    puts("hellomusl: puts works too -- libc stdio is LIVE on Amni-Core");
    return 0;
}
