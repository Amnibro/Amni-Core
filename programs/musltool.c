#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/time.h>
int main(int argc, char** argv){
    const char* in = argc>1 ? argv[1] : "hello.txt";
    const char* out = argc>2 ? argv[2] : "musltool.out";
    const char* user = getenv("USER"); const char* path = getenv("PATH"); const char* term = getenv("TERM");
    struct timeval tv; gettimeofday(&tv, 0);
    printf("musltool: getenv USER=%s TERM=%s PATH=%s  gettimeofday t=%ld\n", user?user:"(unset)", term?term:"(unset)", path?path:"(unset)", (long)tv.tv_sec);
    int fd = open(in, O_RDONLY);
    if(fd < 0){ printf("musltool: open in '%s' FAILED (%d)\n", in, fd); return 1; }
    char buf[1024]; long n = read(fd, buf, sizeof(buf)); close(fd); if(n < 0) n = 0;
    int lines = 0; for(long i=0;i<n;i++) if(buf[i]=='\n') lines++;
    for(long i=0;i<n;i++){ char c = buf[i]; if(c>='a'&&c<='z') buf[i] = c - 32; }
    int wfd = open(out, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if(wfd < 0){ printf("musltool: open out '%s' FAILED (%d)\n", out, wfd); return 1; }
    char hdr[160]; int hl = snprintf(hdr, sizeof(hdr), "musltool processed %s by %s: %d lines, %ld bytes (UPPERCASED)\n", in, user?user:"?", lines, n);
    write(wfd, hdr, hl); write(wfd, buf, n); close(wfd);
    int rfd = open(out, O_RDONLY); char rb[1280]; long rn = read(rfd, rb, sizeof(rb)-1); close(rfd); if(rn < 0) rn = 0; rb[rn] = 0;
    printf("musltool: ---- read-back %s (%ld bytes) ----\n%s", out, rn, rb);
    printf("musltool: getenv+time+read+transform+write+readback CHAINED OK (sum 1..17 = %d)\n", 17*18/2);
    return 0;
}
