#ifndef AMNI_CORE_TERMINAL_H
#define AMNI_CORE_TERMINAL_H
#include <stdint.h>
#define AMNI_TERM_COLS 80u
#define AMNI_TERM_ROWS 25u
#define AMNI_TERM_SCROLLBACK 200u
#define AMNI_TERM_CSI_PARAMS_MAX 8u
#define AMNI_TERM_CSI_DIGITS_MAX 4u
#define AMNI_TERM_ESC_BUF_MAX 32u
#define AMNI_TERM_ATTR_BOLD      0x01u
#define AMNI_TERM_ATTR_UNDERLINE 0x02u
#define AMNI_TERM_ATTR_REVERSE   0x04u
#define AMNI_TERM_ATTR_BLINK     0x08u
#define AMNI_TERM_STATE_GROUND  0u
#define AMNI_TERM_STATE_ESC     1u
#define AMNI_TERM_STATE_CSI     2u
typedef struct{
    uint32_t codepoint;
    uint8_t fg;
    uint8_t bg;
    uint8_t attr;
    uint8_t pad;
}amni_term_cell_t;
typedef struct{
    amni_term_cell_t grid[AMNI_TERM_ROWS][AMNI_TERM_COLS];
    amni_term_cell_t scrollback[AMNI_TERM_SCROLLBACK][AMNI_TERM_COLS];
    uint32_t scrollback_head;
    uint32_t scrollback_count;
    uint32_t cursor_row;
    uint32_t cursor_col;
    uint32_t saved_row;
    uint32_t saved_col;
    uint8_t cur_fg;
    uint8_t cur_bg;
    uint8_t cur_attr;
    uint8_t cursor_visible;
    uint32_t state;
    uint32_t csi_params[AMNI_TERM_CSI_PARAMS_MAX];
    uint32_t csi_param_count;
    uint32_t csi_param_digits;
    uint32_t esc_buf_len;
    uint64_t bytes_in;
    uint64_t printables;
    uint64_t controls;
    uint64_t escapes_handled;
    uint64_t escapes_rejected;
    uint64_t scroll_count;
}amni_term_t;
void amni_term_init(amni_term_t* t);
void amni_term_reset(amni_term_t* t);
void amni_term_write(amni_term_t* t, const uint8_t* bytes, uint32_t n);
void amni_term_putc(amni_term_t* t, uint8_t b);
amni_term_cell_t* amni_term_cell(amni_term_t* t, uint32_t row, uint32_t col);
void amni_term_clear(amni_term_t* t);
void amni_term_move_cursor(amni_term_t* t, uint32_t row, uint32_t col);
#endif
