#include <string.h>
#include "amni_core/terminal.h"
static void scroll_up(amni_term_t* t){
    memcpy(&t->scrollback[t->scrollback_head],t->grid[0],sizeof(t->scrollback[0]));
    t->scrollback_head=(t->scrollback_head+1u)%AMNI_TERM_SCROLLBACK;
    if(t->scrollback_count<AMNI_TERM_SCROLLBACK)t->scrollback_count++;
    for(uint32_t r=0;r<AMNI_TERM_ROWS-1u;r++)memcpy(t->grid[r],t->grid[r+1],sizeof(t->grid[0]));
    memset(t->grid[AMNI_TERM_ROWS-1u],0,sizeof(t->grid[0]));
    t->scroll_count++;
}
static void newline(amni_term_t* t){
    t->cursor_col=0u;
    if(t->cursor_row+1u>=AMNI_TERM_ROWS)scroll_up(t);
    else t->cursor_row++;
}
static void put_glyph(amni_term_t* t, uint32_t cp){
    if(t->cursor_col>=AMNI_TERM_COLS){newline(t);}
    amni_term_cell_t* c=&t->grid[t->cursor_row][t->cursor_col];
    c->codepoint=cp;
    c->fg=t->cur_fg;
    c->bg=t->cur_bg;
    c->attr=t->cur_attr;
    t->cursor_col++;
    t->printables++;
}
static void erase_in_display(amni_term_t* t, uint32_t mode){
    if(mode==2u||mode==3u){
        memset(t->grid,0,sizeof(t->grid));
        return;
    }
    if(mode==0u){
        for(uint32_t c=t->cursor_col;c<AMNI_TERM_COLS;c++)memset(&t->grid[t->cursor_row][c],0,sizeof(amni_term_cell_t));
        for(uint32_t r=t->cursor_row+1u;r<AMNI_TERM_ROWS;r++)memset(t->grid[r],0,sizeof(t->grid[0]));
    }else if(mode==1u){
        for(uint32_t r=0;r<t->cursor_row;r++)memset(t->grid[r],0,sizeof(t->grid[0]));
        for(uint32_t c=0;c<=t->cursor_col&&c<AMNI_TERM_COLS;c++)memset(&t->grid[t->cursor_row][c],0,sizeof(amni_term_cell_t));
    }
}
static void erase_in_line(amni_term_t* t, uint32_t mode){
    if(mode==2u){memset(t->grid[t->cursor_row],0,sizeof(t->grid[0]));return;}
    if(mode==0u){for(uint32_t c=t->cursor_col;c<AMNI_TERM_COLS;c++)memset(&t->grid[t->cursor_row][c],0,sizeof(amni_term_cell_t));}
    else if(mode==1u){for(uint32_t c=0;c<=t->cursor_col&&c<AMNI_TERM_COLS;c++)memset(&t->grid[t->cursor_row][c],0,sizeof(amni_term_cell_t));}
}
static void apply_sgr(amni_term_t* t){
    uint32_t n=t->csi_param_count?t->csi_param_count:1u;
    for(uint32_t i=0;i<n;i++){
        uint32_t p=t->csi_params[i];
        if(p==0u){t->cur_fg=7u;t->cur_bg=0u;t->cur_attr=0u;}
        else if(p==1u)t->cur_attr|=AMNI_TERM_ATTR_BOLD;
        else if(p==4u)t->cur_attr|=AMNI_TERM_ATTR_UNDERLINE;
        else if(p==5u)t->cur_attr|=AMNI_TERM_ATTR_BLINK;
        else if(p==7u)t->cur_attr|=AMNI_TERM_ATTR_REVERSE;
        else if(p==22u)t->cur_attr&=~AMNI_TERM_ATTR_BOLD;
        else if(p==24u)t->cur_attr&=~AMNI_TERM_ATTR_UNDERLINE;
        else if(p==25u)t->cur_attr&=~AMNI_TERM_ATTR_BLINK;
        else if(p==27u)t->cur_attr&=~AMNI_TERM_ATTR_REVERSE;
        else if(p>=30u&&p<=37u)t->cur_fg=(uint8_t)(p-30u);
        else if(p==39u)t->cur_fg=7u;
        else if(p>=40u&&p<=47u)t->cur_bg=(uint8_t)(p-40u);
        else if(p==49u)t->cur_bg=0u;
        else if(p>=90u&&p<=97u)t->cur_fg=(uint8_t)(p-90u+8u);
        else if(p>=100u&&p<=107u)t->cur_bg=(uint8_t)(p-100u+8u);
    }
}
static void exec_csi(amni_term_t* t, uint8_t final){
    uint32_t p0=t->csi_param_count>0u?t->csi_params[0]:0u;
    uint32_t p1=t->csi_param_count>1u?t->csi_params[1]:0u;
    if(final=='A'){uint32_t n=p0?p0:1u;t->cursor_row=t->cursor_row>n?t->cursor_row-n:0u;}
    else if(final=='B'){uint32_t n=p0?p0:1u;t->cursor_row+=n;if(t->cursor_row>=AMNI_TERM_ROWS)t->cursor_row=AMNI_TERM_ROWS-1u;}
    else if(final=='C'){uint32_t n=p0?p0:1u;t->cursor_col+=n;if(t->cursor_col>=AMNI_TERM_COLS)t->cursor_col=AMNI_TERM_COLS-1u;}
    else if(final=='D'){uint32_t n=p0?p0:1u;t->cursor_col=t->cursor_col>n?t->cursor_col-n:0u;}
    else if(final=='H'||final=='f'){
        uint32_t r=p0?p0-1u:0u;
        uint32_t c=p1?p1-1u:0u;
        if(r>=AMNI_TERM_ROWS)r=AMNI_TERM_ROWS-1u;
        if(c>=AMNI_TERM_COLS)c=AMNI_TERM_COLS-1u;
        t->cursor_row=r;
        t->cursor_col=c;
    }
    else if(final=='J')erase_in_display(t,p0);
    else if(final=='K')erase_in_line(t,p0);
    else if(final=='m')apply_sgr(t);
    else if(final=='s'){t->saved_row=t->cursor_row;t->saved_col=t->cursor_col;}
    else if(final=='u'){t->cursor_row=t->saved_row;t->cursor_col=t->saved_col;}
    else if(final=='h'||final=='l'){if(p0==25u)t->cursor_visible=(final=='h')?1u:0u;}
    else{t->escapes_rejected++;return;}
    t->escapes_handled++;
}
static void reset_csi(amni_term_t* t){
    t->csi_param_count=0u;
    t->csi_param_digits=0u;
    for(uint32_t i=0;i<AMNI_TERM_CSI_PARAMS_MAX;i++)t->csi_params[i]=0u;
    t->esc_buf_len=0u;
}
void amni_term_init(amni_term_t* t){
    if(!t)return;
    memset(t,0,sizeof(*t));
    t->cur_fg=7u;
    t->cur_bg=0u;
    t->cursor_visible=1u;
    t->state=AMNI_TERM_STATE_GROUND;
}
void amni_term_reset(amni_term_t* t){
    if(!t)return;
    memset(t->grid,0,sizeof(t->grid));
    t->cursor_row=0u;
    t->cursor_col=0u;
    t->cur_fg=7u;
    t->cur_bg=0u;
    t->cur_attr=0u;
    t->cursor_visible=1u;
    t->state=AMNI_TERM_STATE_GROUND;
    reset_csi(t);
}
void amni_term_clear(amni_term_t* t){if(t)memset(t->grid,0,sizeof(t->grid));}
void amni_term_move_cursor(amni_term_t* t, uint32_t row, uint32_t col){
    if(!t)return;
    if(row>=AMNI_TERM_ROWS)row=AMNI_TERM_ROWS-1u;
    if(col>=AMNI_TERM_COLS)col=AMNI_TERM_COLS-1u;
    t->cursor_row=row;
    t->cursor_col=col;
}
amni_term_cell_t* amni_term_cell(amni_term_t* t, uint32_t row, uint32_t col){
    if(!t||row>=AMNI_TERM_ROWS||col>=AMNI_TERM_COLS)return 0;
    return &t->grid[row][col];
}
void amni_term_putc(amni_term_t* t, uint8_t b){
    if(!t)return;
    t->bytes_in++;
    if(t->state==AMNI_TERM_STATE_GROUND){
        if(b==0x1Bu){t->state=AMNI_TERM_STATE_ESC;reset_csi(t);return;}
        if(b<0x20u){
            t->controls++;
            if(b=='\n'||b==0x0Bu||b==0x0Cu)newline(t);
            else if(b=='\r')t->cursor_col=0u;
            else if(b=='\b'&&t->cursor_col>0u)t->cursor_col--;
            else if(b=='\t'){uint32_t next=(t->cursor_col+8u)&~7u;t->cursor_col=next>=AMNI_TERM_COLS?AMNI_TERM_COLS-1u:next;}
            return;
        }
        put_glyph(t,(uint32_t)b);
        return;
    }
    if(t->state==AMNI_TERM_STATE_ESC){
        if(b=='['){t->state=AMNI_TERM_STATE_CSI;return;}
        if(b=='c'){amni_term_reset(t);t->state=AMNI_TERM_STATE_GROUND;t->escapes_handled++;return;}
        t->state=AMNI_TERM_STATE_GROUND;
        t->escapes_rejected++;
        return;
    }
    if(t->state==AMNI_TERM_STATE_CSI){
        t->esc_buf_len++;
        if(t->esc_buf_len>AMNI_TERM_ESC_BUF_MAX){t->state=AMNI_TERM_STATE_GROUND;t->escapes_rejected++;reset_csi(t);return;}
        if(b>='0'&&b<='9'){
            if(t->csi_param_digits>=AMNI_TERM_CSI_DIGITS_MAX){t->state=AMNI_TERM_STATE_GROUND;t->escapes_rejected++;reset_csi(t);return;}
            if(t->csi_param_count==0u)t->csi_param_count=1u;
            uint32_t* p=&t->csi_params[t->csi_param_count-1u];
            *p=*p*10u+(uint32_t)(b-'0');
            t->csi_param_digits++;
            return;
        }
        if(b==';'){
            if(t->csi_param_count>=AMNI_TERM_CSI_PARAMS_MAX){t->state=AMNI_TERM_STATE_GROUND;t->escapes_rejected++;reset_csi(t);return;}
            t->csi_param_count++;
            t->csi_param_digits=0u;
            return;
        }
        if(b=='?'||b=='>'||b=='='||b=='!')return;
        if(b>=0x40u&&b<=0x7Eu){
            exec_csi(t,b);
            t->state=AMNI_TERM_STATE_GROUND;
            reset_csi(t);
            return;
        }
        t->state=AMNI_TERM_STATE_GROUND;
        t->escapes_rejected++;
        reset_csi(t);
    }
}
void amni_term_write(amni_term_t* t, const uint8_t* bytes, uint32_t n){
    if(!t||!bytes)return;
    for(uint32_t i=0;i<n;i++)amni_term_putc(t,bytes[i]);
}
