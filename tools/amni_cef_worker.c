#define CEF_API_VERSION 15200
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "include/cef_api_hash.h"
#include "include/capi/cef_app_capi.h"
#include "include/capi/cef_browser_capi.h"
#include "include/capi/cef_client_capi.h"
#include "include/capi/cef_display_handler_capi.h"
#include "include/capi/cef_life_span_handler_capi.h"
#include "include/capi/cef_load_handler_capi.h"
#include "include/capi/cef_render_handler_capi.h"
#include "include/internal/cef_string.h"

static int g_vw = 996, g_vh = 484;
static uint8_t *g_bgra = NULL;
static int g_pw = 0, g_ph = 0;
static int g_paints = 0;
static int g_loading = 1;
static int g_load_done = 0;
static char g_title[256] = {0};
static cef_browser_t *g_browser = NULL;

typedef struct {
    int w, h;
    char outp[512];
    char url[512];
} Job;

static void CEF_CALLBACK rc_add(cef_base_ref_counted_t *self) { (void)self; }
static int CEF_CALLBACK rc_rel(cef_base_ref_counted_t *self) { (void)self; return 0; }
static int CEF_CALLBACK rc_one(cef_base_ref_counted_t *self) { (void)self; return 1; }
static int CEF_CALLBACK rc_atleast(cef_base_ref_counted_t *self) { (void)self; return 1; }
static void init_base(cef_base_ref_counted_t *b, size_t sz) {
    b->size = sz;
    b->add_ref = rc_add;
    b->release = rc_rel;
    b->has_one_ref = rc_one;
    b->has_at_least_one_ref = rc_atleast;
}

static void CEF_CALLBACK on_get_view_rect(cef_render_handler_t *self, cef_browser_t *b, cef_rect_t *r) {
    (void)self; (void)b;
    r->x = 0; r->y = 0; r->width = g_vw; r->height = g_vh;
}
static int CEF_CALLBACK on_get_screen_info(cef_render_handler_t *self, cef_browser_t *b, cef_screen_info_t *si) {
    (void)self; (void)b;
    memset(si, 0, sizeof(*si));
    si->device_scale_factor = 1.0f;
    si->depth = 24;
    si->depth_per_component = 8;
    si->rect.width = g_vw; si->rect.height = g_vh;
    si->available_rect.width = g_vw; si->available_rect.height = g_vh;
    return 1;
}
static void CEF_CALLBACK on_paint(cef_render_handler_t *self, cef_browser_t *b, cef_paint_element_type_t type,
                                  size_t dirty_cnt, const cef_rect_t *dirty, const void *buf, int w, int h) {
    (void)self; (void)b; (void)dirty_cnt; (void)dirty;
    if (type != PET_VIEW || !buf || w <= 0 || h <= 0) return;
    size_t need = (size_t)w * (size_t)h * 4;
    if (w != g_pw || h != g_ph || !g_bgra) {
        free(g_bgra);
        g_bgra = (uint8_t *)malloc(need);
        g_pw = w; g_ph = h;
    }
    if (g_bgra) {
        memcpy(g_bgra, buf, need);
        g_paints++;
    }
}

static void CEF_CALLBACK on_title_change(cef_display_handler_t *self, cef_browser_t *b, const cef_string_t *title) {
    (void)self; (void)b;
    if (!title || !title->str || title->length == 0) return;
    cef_string_utf8_t u8 = {0};
    if (cef_string_utf16_to_utf8(title->str, title->length, &u8) && u8.str) {
        size_t n = u8.length < sizeof(g_title) - 1 ? u8.length : sizeof(g_title) - 1;
        memcpy(g_title, u8.str, n);
        g_title[n] = 0;
        cef_string_utf8_clear(&u8);
    }
}

static void CEF_CALLBACK on_loading_state_change(cef_load_handler_t *self, cef_browser_t *b, int is_loading, int can_back, int can_fwd) {
    (void)self; (void)b; (void)can_back; (void)can_fwd;
    g_loading = is_loading;
    if (!is_loading) g_load_done = 1;
}

static void CEF_CALLBACK on_after_created(cef_life_span_handler_t *self, cef_browser_t *b) {
    (void)self;
    g_browser = b;
}

static cef_render_handler_t g_rh;
static cef_display_handler_t g_dh;
static cef_load_handler_t g_lh;
static cef_life_span_handler_t g_lsh;
static cef_client_t g_client;

static cef_render_handler_t *CEF_CALLBACK get_rh(cef_client_t *s) { (void)s; return &g_rh; }
static cef_display_handler_t *CEF_CALLBACK get_dh(cef_client_t *s) { (void)s; return &g_dh; }
static cef_load_handler_t *CEF_CALLBACK get_lh(cef_client_t *s) { (void)s; return &g_lh; }
static cef_life_span_handler_t *CEF_CALLBACK get_lsh(cef_client_t *s) { (void)s; return &g_lsh; }

static int64_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void pump_ms(int ms) {
    int64_t end = now_ms() + ms;
    while (now_ms() < end) {
        cef_do_message_loop_work();
        usleep(4000);
    }
}

static int save_surface(const char *path) {
    if (!g_bgra || g_pw <= 0 || g_ph <= 0) return -1;
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    uint32_t hdr[4];
    hdr[0] = 0x41434546u;
    hdr[1] = (uint32_t)g_pw;
    hdr[2] = (uint32_t)g_ph;
    hdr[3] = (uint32_t)strlen(g_title);
    fwrite(hdr, sizeof(uint32_t), 4, fp);
    if (hdr[3] > 0) fwrite(g_title, 1, hdr[3], fp);
    fwrite(g_bgra, 1, (size_t)g_pw * (size_t)g_ph * 4, fp);
    fclose(fp);
    return 0;
}

int main(int argc, char **argv) {
    cef_api_hash(CEF_API_VERSION, 0);
    cef_main_args_t proc_args = { argc, argv };
    int ec = cef_execute_process(&proc_args, NULL, NULL);
    if (ec >= 0) return ec;

    Job jobs[16];
    int njobs = 0;
    for (int i = 1; i + 3 < argc && njobs < 16; i += 4) {
        if (argv[i][0] == '-') break;
        jobs[njobs].w = atoi(argv[i]);
        jobs[njobs].h = atoi(argv[i + 1]);
        if (jobs[njobs].w < 64) jobs[njobs].w = 996;
        if (jobs[njobs].h < 64) jobs[njobs].h = 484;
        snprintf(jobs[njobs].outp, sizeof(jobs[njobs].outp), "%s", argv[i + 2]);
        snprintf(jobs[njobs].url, sizeof(jobs[njobs].url), "%s", argv[i + 3]);
        njobs++;
    }
    if (njobs == 0) {
        fprintf(stderr, "usage: amni_cef_worker <w> <h> <out.bgra> <url> [...]\n");
        return 2;
    }
    g_vw = jobs[0].w;
    g_vh = jobs[0].h;

    char *cargv[16];
    int cargc = 0;
    cargv[cargc++] = argv[0];
    cargv[cargc++] = "--no-first-run";
    cargv[cargc++] = "--no-default-browser-check";
    cargv[cargc++] = "--disable-extensions";
    cargv[cargc++] = "--no-zygote";
    cargv[cargc++] = "--ozone-platform=x11";
    cargv[cargc++] = "--mute-audio";
    cargv[cargc++] = "--disable-accelerated-video-decode";
    cargv[cargc++] = "--disable-features=VaapiVideoDecoder,VaapiVideoDecodeLinuxGL,AcceleratedVideoDecodeLinuxGL,VaapiIgnoreDriverChecks";
    cargv[cargc] = NULL;
    cef_main_args_t init_args = { cargc, cargv };

    memset(&g_rh, 0, sizeof(g_rh)); init_base(&g_rh.base, sizeof(g_rh));
    g_rh.get_view_rect = on_get_view_rect;
    g_rh.get_screen_info = on_get_screen_info;
    g_rh.on_paint = on_paint;

    memset(&g_dh, 0, sizeof(g_dh)); init_base(&g_dh.base, sizeof(g_dh));
    g_dh.on_title_change = on_title_change;

    memset(&g_lh, 0, sizeof(g_lh)); init_base(&g_lh.base, sizeof(g_lh));
    g_lh.on_loading_state_change = on_loading_state_change;

    memset(&g_lsh, 0, sizeof(g_lsh)); init_base(&g_lsh.base, sizeof(g_lsh));
    g_lsh.on_after_created = on_after_created;

    memset(&g_client, 0, sizeof(g_client)); init_base(&g_client.base, sizeof(g_client));
    g_client.get_render_handler = get_rh;
    g_client.get_display_handler = get_dh;
    g_client.get_load_handler = get_lh;
    g_client.get_life_span_handler = get_lsh;

    char self_exe[1024] = {0};
    ssize_t rl = readlink("/proc/self/exe", self_exe, sizeof(self_exe) - 1);
    if (rl <= 0) strncpy(self_exe, argv[0], sizeof(self_exe) - 1);

    const char *cef_dir = getenv("HELIUM_CEF_DIR");
    if (!cef_dir || !cef_dir[0]) cef_dir = "/usr/lib/amni-browse";
    char loc_dir[1024];
    snprintf(loc_dir, sizeof(loc_dir), "%s/locales", cef_dir);

    cef_settings_t st;
    memset(&st, 0, sizeof(st));
    st.size = sizeof(st);
    st.no_sandbox = 1;
    st.windowless_rendering_enabled = 1;
    st.log_severity = LOGSEVERITY_ERROR;
    st.background_color = 0xFF0E1422u;
    cef_string_utf8_to_utf16(self_exe, strlen(self_exe), &st.browser_subprocess_path);
    cef_string_utf8_to_utf16(cef_dir, strlen(cef_dir), &st.resources_dir_path);
    cef_string_utf8_to_utf16(loc_dir, strlen(loc_dir), &st.locales_dir_path);
    const char *cache = "/tmp/amni-core-cef-cache";
    cef_string_utf8_to_utf16(cache, strlen(cache), &st.root_cache_path);

    if (!cef_initialize(&init_args, &st, NULL, NULL)) {
        fprintf(stderr, "CEF init failed\n");
        return 1;
    }

    cef_window_info_t wi;
    memset(&wi, 0, sizeof(wi));
    wi.size = sizeof(wi);
    wi.windowless_rendering_enabled = 1;
    wi.runtime_style = CEF_RUNTIME_STYLE_ALLOY;

    cef_browser_settings_t bs;
    memset(&bs, 0, sizeof(bs));
    bs.size = sizeof(bs);
    bs.windowless_frame_rate = 60;
    bs.background_color = 0xFF0E1422u;

    cef_string_t u0 = {0};
    cef_string_utf8_to_utf16(jobs[0].url, strlen(jobs[0].url), &u0);
    cef_browser_host_create_browser(&wi, &g_client, &u0, &bs, NULL, NULL);
    cef_string_utf16_clear(&u0);

    for (int j = 0; j < njobs; j++) {
        g_title[0] = 0;
        g_load_done = 0;
        g_loading = 1;
        int start_paints = g_paints;
        if (j > 0 && g_browser) {
            if (jobs[j].w != g_vw || jobs[j].h != g_vh) {
                g_vw = jobs[j].w; g_vh = jobs[j].h;
                cef_browser_host_t *h = g_browser->get_host(g_browser);
                if (h) h->was_resized(h);
            }
            cef_frame_t *fr = g_browser->get_main_frame(g_browser);
            if (fr) {
                cef_string_t us = {0};
                cef_string_utf8_to_utf16(jobs[j].url, strlen(jobs[j].url), &us);
                fr->load_url(fr, &us);
                cef_string_utf16_clear(&us);
            }
        }
        int64_t t0 = now_ms();
        while (now_ms() - t0 < 12000) {
            cef_do_message_loop_work();
            usleep(4000);
            if (g_browser && g_load_done && g_title[0] != 0 && g_paints > start_paints && now_ms() - t0 > 2400) break;
        }
        if (g_browser) {
            cef_browser_host_t *h = g_browser->get_host(g_browser);
            if (h) h->invalidate(h, PET_VIEW);
        }
        pump_ms(1400);
        if (save_surface(jobs[j].outp) == 0) {
            fprintf(stdout, "CEF_OK %s -> %dx%d paints=%d title='%s'\n", jobs[j].url, g_pw, g_ph, g_paints, g_title);
            fflush(stdout);
        } else {
            fprintf(stderr, "CEF_FAIL %s (paints=%d)\n", jobs[j].url, g_paints);
        }
    }

    if (g_browser) {
        cef_browser_host_t *h = g_browser->get_host(g_browser);
        if (h) h->close_browser(h, 1);
    }
    pump_ms(200);
    cef_shutdown();
    free(g_bgra);
    return 0;
}
