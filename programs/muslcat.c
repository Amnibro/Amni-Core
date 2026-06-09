#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
int main(int argc, char** argv){
    printf("muslcat: argc=%d\n", argc);
    for(int i=0;i<argc;i++) printf("muslcat: argv[%d]=%s\n", i, argv[i]);
    const char* path = argc>1 ? argv[1] : "hello.txt";
    int fd = open(path, O_RDONLY);
    if(fd < 0){ printf("muslcat: open('%s') FAILED (rc=%d)\n", path, fd); return 1; }
    printf("muslcat: ---- contents of %s ----\n", path);
    char buf[256]; long n; int total=0;
    while((n = read(fd, buf, sizeof(buf))) > 0){ write(1, buf, (unsigned long)n); total += (int)n; }
    close(fd);
    printf("muslcat: ---- read %d bytes via real open/read/close; sum 1..17 = %d ----\n", total, 17*18/2);
    return 0;
}
