#include <unistd.h>
int main(int argc, char** argv) {
    if (argc < 2) return 1;
    int fd = 0;
    for (char* p = argv[1]; *p >= '0' && *p <= '9'; p++) fd = fd * 10 + (*p - '0');
    write(fd, "Z", 1);
    return 0;
}
