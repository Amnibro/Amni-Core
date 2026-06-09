#include <string.h>
#include "amni_core/shell.h"
void amni_shell_init(amni_shell_ctx_t* sh, const amni_shell_cmd_t* cmds, uint32_t cmd_count, void* app_ctx){
    if(!sh)return;
    memset(sh,0,sizeof(*sh));
    sh->cmds=cmds;
    sh->cmd_count=cmd_count;
    sh->app_ctx=app_ctx;
}
void amni_shell_clear_out(amni_shell_ctx_t* sh){
    if(!sh)return;
    sh->out[0]='\0';
    sh->out_len=0u;
}
int amni_shell_print(amni_shell_ctx_t* sh, const char* text){
    if(!sh||!text)return 0;
    uint32_t i=0u;
    while(text[i]&&sh->out_len<AMNI_SHELL_OUT_MAX-1u){
        sh->out[sh->out_len++]=text[i++];
    }
    sh->out[sh->out_len]='\0';
    return (int)i;
}
int amni_shell_tokenize(const char* line, char* scratch, uint32_t scratch_cap, const char** argv, uint32_t argv_cap){
    if(!line||!scratch||!argv||scratch_cap==0u||argv_cap==0u)return 0;
    uint32_t n=0u;
    uint32_t sp=0u;
    while(*line&&n<argv_cap){
        while(*line==' '||*line=='\t')line++;
        if(!*line)break;
        argv[n++]=scratch+sp;
        while(*line&&*line!=' '&&*line!='\t'&&sp<scratch_cap-1u){
            scratch[sp++]=*line++;
        }
        if(sp<scratch_cap)scratch[sp++]='\0';
    }
    return (int)n;
}
static void history_push(amni_shell_ctx_t* sh, const char* line){
    uint32_t i=0u;
    while(line[i]&&i<AMNI_SHELL_LINE_MAX-1u){sh->history[sh->hist_head][i]=line[i];i++;}
    sh->history[sh->hist_head][i]='\0';
    sh->hist_head=(sh->hist_head+1u)%AMNI_SHELL_HISTORY;
    if(sh->hist_count<AMNI_SHELL_HISTORY)sh->hist_count++;
}
int amni_shell_exec(amni_shell_ctx_t* sh, const char* line){
    if(!sh||!line)return -1;
    amni_shell_clear_out(sh);
    char scratch[AMNI_SHELL_LINE_MAX];
    const char* argv[AMNI_SHELL_ARGS_MAX];
    int argc=amni_shell_tokenize(line,scratch,AMNI_SHELL_LINE_MAX,argv,AMNI_SHELL_ARGS_MAX);
    if(argc<=0){return 0;}
    history_push(sh,line);
    sh->lines_executed++;
    for(uint32_t i=0;i<sh->cmd_count;i++){
        if(strcmp(sh->cmds[i].name,argv[0])==0){
            return sh->cmds[i].fn(sh,argc,argv);
        }
    }
    amni_shell_print(sh,"unknown: ");
    amni_shell_print(sh,argv[0]);
    amni_shell_print(sh,"\n");
    return -2;
}
const char* amni_shell_history_at(const amni_shell_ctx_t* sh, uint32_t back){
    if(!sh||back==0u||back>sh->hist_count)return 0;
    uint32_t idx=(sh->hist_head+AMNI_SHELL_HISTORY-back)%AMNI_SHELL_HISTORY;
    return sh->history[idx];
}
