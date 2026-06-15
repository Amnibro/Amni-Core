extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_query_keymap(void*);
extern void* xcb_query_keymap_reply(void*, unsigned, void**);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XKB-ERR\n"); return 1; }
    sw("XKB-CONN\n");
    unsigned ck=xcb_query_keymap(c);
    void* e=0; void* r=xcb_query_keymap_reply(c,ck,&e);
    sw(r?"XKB-OK\n":"XKB-NULL\n");
    sw("XKB-NOHANG\n");
    return 0;
}
