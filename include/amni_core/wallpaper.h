#ifndef AMNI_CORE_WALLPAPER_H
#define AMNI_CORE_WALLPAPER_H
#include <stdint.h>

#define AMNI_WP_MAX_STARS     200u
#define AMNI_WP_SINE_TABLE_SZ 256u
#define AMNI_WP_MATRIX_COLS   80u

typedef enum {
    AMNI_WP_AURORA = 0,
    AMNI_WP_NEBULA,
    AMNI_WP_MATRIX,
    AMNI_WP_GRADIENT_FLOW,
    AMNI_WP_MODE_COUNT
} amni_wp_mode_t;

typedef struct {
    int32_t x, y;
    uint8_t brightness;
    uint8_t twinkle_phase;  /* offset into sine table */
    uint8_t twinkle_speed;  /* how fast it twinkles */
} amni_wp_star_t;

typedef struct {
    int32_t y;              /* current y position (8.8 fixed-point) */
    int32_t speed;          /* fall speed (8.8 fixed-point) */
    uint8_t length;         /* trail length in chars */
    uint8_t char_phase;     /* cycling character offset */
    uint8_t brightness;     /* head brightness */
} amni_wp_matrix_col_t;

typedef struct {
    amni_wp_mode_t mode;
    uint32_t frame;
    uint32_t width, height;
    uint32_t* buffer;       /* pixel output buffer */

    /* Sine lookup table (8.8 fixed-point, values -256 to 256) */
    int16_t sine_table[AMNI_WP_SINE_TABLE_SZ];

    /* Stars for nebula mode */
    amni_wp_star_t stars[AMNI_WP_MAX_STARS];
    uint32_t star_count;

    /* Matrix rain columns */
    amni_wp_matrix_col_t matrix_cols[AMNI_WP_MATRIX_COLS];

    uint32_t seed;  /* PRNG state */
} amni_wallpaper_ctx_t;

void amni_wallpaper_init(amni_wallpaper_ctx_t* ctx, uint32_t w, uint32_t h, uint32_t* buffer);
void amni_wallpaper_set_mode(amni_wallpaper_ctx_t* ctx, amni_wp_mode_t mode);
void amni_wallpaper_tick(amni_wallpaper_ctx_t* ctx);
void amni_wallpaper_render(amni_wallpaper_ctx_t* ctx);
amni_wp_mode_t amni_wallpaper_get_mode(const amni_wallpaper_ctx_t* ctx);
void amni_wallpaper_invalidate(void);

#endif
