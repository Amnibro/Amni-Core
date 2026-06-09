__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int sprintf(char*, const char*, ...);
__declspec(dllimport) void* malloc(unsigned long long);
__declspec(dllimport) void free(void*);
__declspec(dllimport) unsigned long long strlen(const char*);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) char* strcpy(char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);
int main(void) {
    const char* name = "Amni-Core";
    char* buf = (char*)malloc(128);
    sprintf(buf, "Hello from msvcrt, %s! 17*17 = %d.", name, 17 * 17);
    printf("%s\n", buf);
    printf("strlen=%llu  strcmp(name,\"Amni-Core\")=%d  strcmp(name,\"x\")=%d\n", strlen(buf), strcmp(name, "Amni-Core"), strcmp(name, "x"));
    int sum = 0;
    for (int i = 1; i <= 17; i++) sum += i;
    printf("sum 1..17 = %d (hex 0x%x)\n", sum, sum);
    char* dup = (char*)malloc(strlen(buf) + 1);
    strcpy(dup, buf);
    printf("strcpy round-trip equal=%d  heap ptr=%p\n", strcmp(buf, dup) == 0, (void*)dup);
    free(dup);
    free(buf);
    return 0;
}
void mainCRTStartup(void) { ExitProcess((unsigned)main()); }
