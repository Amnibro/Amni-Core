extern int SDL_Init(unsigned);
extern int SDL_setenv(const char*, const char*, int);
extern void* SDL_CreateWindow(const char*, int, int, int, int, unsigned);
extern void* SDL_CreateRenderer(void*, int, unsigned);
extern int SDL_SetRenderDrawColor(void*, unsigned char, unsigned char, unsigned char, unsigned char);
extern int SDL_RenderClear(void*);
extern void SDL_RenderPresent(void*);
extern void SDL_Delay(unsigned);
extern int SDL_PollEvent(void* ev);
extern void SDL_Quit(void);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    SDL_setenv("SDL_VIDEODRIVER","x11",1);
    if(SDL_Init(0x20)<0){ sw("SDLEV-INIT-FAIL\n"); return 1; }
    void* win=SDL_CreateWindow("AmniEV",0x1FFF0000,0x1FFF0000,400,300,0x4);
    if(!win){ sw("SDLEV-WIN-FAIL\n"); SDL_Quit(); return 1; }
    void* r=SDL_CreateRenderer(win,-1,0x1);
    if(!r){ sw("SDLEV-REN-FAIL\n"); SDL_Quit(); return 1; }
    sw("SDLEV-READY\n");
    unsigned char ev[256];
    int gotkey=0;
    for(int i=0;i<400;i++){
        while(SDL_PollEvent(ev)){ unsigned t=*(unsigned*)(void*)ev; if(t==0x300){ sw("SDLEV-KEYDOWN\n"); gotkey=1; } else if(t==0x301){ sw("SDLEV-KEYUP\n"); } else if(t==0x400){ sw("SDLEV-MOTION\n"); } else if(t==0x401){ sw("SDLEV-BTN\n"); } }
        SDL_SetRenderDrawColor(r,(unsigned char)(gotkey?80:210),80,(unsigned char)(gotkey?210:80),255); SDL_RenderClear(r); SDL_RenderPresent(r); SDL_Delay(40);
    }
    sw(gotkey?"SDLEV-OK\n":"SDLEV-NOKEY\n");
    SDL_Quit();
    return 0;
}
