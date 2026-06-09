#include <stdio.h>
#include <sys/stat.h>
int main(int argc, char** argv){
    const char* path = argc>1 ? argv[1] : "hello.txt";
    struct stat st;
    int rc = stat(path, &st);
    if(rc != 0){ printf("muslstat: stat('%s') FAILED (rc=%d)\n", path, rc); return 1; }
    printf("muslstat: %s -> size=%ld bytes, %s (mode=0%o)\n", path, (long)st.st_size,
           S_ISDIR(st.st_mode) ? "DIRECTORY" : S_ISREG(st.st_mode) ? "regular file" : "other",
           (unsigned)(st.st_mode & 0xF000));
    printf("muslstat: stat() over the OS FS works (sum 1..17 = %d)\n", 17*18/2);
    return 0;
}
