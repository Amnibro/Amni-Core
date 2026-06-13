extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern void xcb_disconnect(void*);
extern unsigned int xcb_generate_id(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    sw("xcbprobe: calling real libxcb xcb_connect(\":0\")...\n");
    int scr=-1;
    void* c=xcb_connect(":0",&scr);
    int err=c?xcb_connection_has_error(c):1;
    sw(err?"xcbprobe-17 libxcb-LOADED-and-RAN connect-result=err\n":"xcbprobe-17 libxcb-LOADED-and-RAN connect-result=ok\n");
    (!err)?sw("xcbprobe: live X connection (a server answered)\n"):0;
    c?(xcb_disconnect(c),0):0;
    sw("xcbprobe: done\n");
    return 0;
}
