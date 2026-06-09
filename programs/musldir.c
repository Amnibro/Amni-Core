#include <stdio.h>
#include <dirent.h>
int main(int argc, char** argv){
    const char* path = argc>1 ? argv[1] : ".";
    printf("musldir: listing directory '%s' via opendir/readdir(getdents64)\n", path);
    DIR* d = opendir(path);
    if(!d){ printf("musldir: opendir('%s') FAILED\n", path); return 1; }
    struct dirent* e; int n = 0;
    while((e = readdir(d))){ printf("musldir:  [%c] %s\n", e->d_type == 4 ? 'd' : 'f', e->d_name); n++; }
    closedir(d);
    printf("musldir: %d entries listed (sum 1..17 = %d)\n", n, 17*18/2);
    return 0;
}
