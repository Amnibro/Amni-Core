#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_fills = 0, g_rounds = 0, g_rects = 0, g_strs = 0, g_toasts = 0;
void gfx_fill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; g_fills++; }
void gfx_rect(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; g_rects++; }
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; g_rounds++; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; g_rects++; }
void gfx_str(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg, uint32_t bg, int32_t sc) { (void)c;(void)x;(void)y;(void)s;(void)fg;(void)bg;(void)sc; g_strs++; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; g_strs++; }
int32_t gfx_str_ui_w(uint64_t s) { return s ? (int32_t)strlen((const char *)(uintptr_t)s) * 8 : 0; }
void amni_heui_toast_push(uint64_t msg, int32_t kind, int32_t ttl) { (void)msg;(void)kind;(void)ttl; g_toasts++; }
void amni_diag_log(int32_t lvl, uint64_t tag, uint64_t msg) { (void)lvl;(void)tag;(void)msg; }

extern void amni_web_reset(void);
extern int32_t amni_web_load_html(uint64_t html, int32_t ln, uint64_t base_url);
extern int32_t amni_web_eval_js(uint64_t code, int32_t clen);
extern int32_t amni_web_draw(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t amni_web_key(uint16_t sc, uint16_t uc);
extern int32_t amni_web_has_focus(void);
extern int32_t amni_web_take_nav(uint64_t out, int32_t cap);
extern int32_t amni_web_get_title(uint64_t out, int32_t cap);
extern void amni_web_stats(uint64_t onodes, uint64_t ocss, uint64_t ocons, uint64_t ocv);
extern int32_t amni_web_console_get(int32_t idx, uint64_t out, int32_t cap);
extern int32_t amni_web_get_text_by_id(uint64_t id, uint64_t out, int32_t cap);
extern int32_t amni_web_click_id(uint64_t id);
extern void amni_web_add_css(uint64_t css, int32_t ln);
extern int32_t amni_web_extract_css_link(uint64_t html, int32_t ln, uint64_t base_url, int32_t idx, uint64_t out, int32_t cap);
extern int32_t amni_web_try_hydrate(uint64_t url, uint64_t html, int32_t ln, uint64_t out, int32_t cap);

static int fails = 0, passes = 0;
static int has_sub(const char *h, const char *n) {
    size_t nl = strlen(n);
    for (size_t i = 0; h[i]; i++) if (strncmp(h + i, n, nl) == 0) return 1;
    return 0;
}
static void check(int cond, const char *name) {
    if (cond) { passes++; }
    else { fprintf(stderr, "FAIL: %s\n", name); fails++; }
}

int main(void) {
    const char *doc =
        "<html><head><title>Amni &amp; Helium</title>"
        "<style>"
        "body { background: #112233; color: white; padding: 10px; }"
        ".row { display: flex; gap: 8px; }"
        ".card { background: rgb(20, 30, 50); border: 1px solid #38bdf8; border-radius: 8px; padding: 8px; }"
        "</style></head><body>"
        "<div class=\"row\">"
        "<div class=\"card\"><h1 id=\"hdr\">A &lt; B &amp; C</h1>"
        "<p id=\"out\">init</p>"
        "<button id=\"btn\" onclick=\"bump()\">Go</button>"
        "<input id=\"chk\" type=\"checkbox\" onclick=\"onChk()\">"
        "<a id=\"lnk\" href=\"/next\">Next</a></div>"
        "<div class=\"card\">"
        "<form action=\"https://example.com/search\">"
        "<input id=\"q\" type=\"text\" name=\"q\" oninput=\"onType()\">"
        "<input id=\"sub\" type=\"submit\" value=\"Find\"></form>"
        "<canvas id=\"cv\" width=\"200\" height=\"80\"></canvas>"
        "</div></div>"
        "<script>"
        "let n = 0;"
        "function bump() { n = n + 2; document.getElementById(\"out\").textContent = \"val=\" + n; alert(\"bumped\"); console.log(\"bump=\" + n); }"
        "function onType() { let v = document.getElementById(\"q\").value; document.getElementById(\"hdr\").textContent = \"Q:\" + v; }"
        "function onChk() { let c = document.getElementById(\"chk\").checked; document.getElementById(\"out\").textContent = \"chk=\" + c; }"
        "let i = 0; let sum = 0; while (i < 5) { i++; sum = sum + i; }"
        "console.log(\"sum=\" + sum);"
        "let cv = document.getElementById(\"cv\"); let ctx = cv.getContext(\"2d\");"
        "ctx.fillStyle = \"#38bdf8\"; ctx.fillRect(0, 0, 100, 40); ctx.arc(150, 40, 12); ctx.fillText(\"Hi\", 4, 4);"
        "</script>"
        "<script type=\"text/helium\">print(17 * 17)</script>"
        "</body></html>";

    int32_t nodes = amni_web_load_html((uint64_t)(uintptr_t)doc, (int32_t)strlen(doc), (uint64_t)(uintptr_t)"https://amni.local/home");
    check(nodes >= 12, "DOM node count >= 12");

    char buf[160] = {0};
    amni_web_get_title((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "Amni"), "title extracted");

    amni_web_get_text_by_id((uint64_t)(uintptr_t)"hdr", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "A < B & C") == 0, "HTML entity decoding");

    int32_t wn = 0, wc = 0, wcons = 0, wcv = 0;
    amni_web_stats((uint64_t)(uintptr_t)&wn, (uint64_t)(uintptr_t)&wc, (uint64_t)(uintptr_t)&wcons, (uint64_t)(uintptr_t)&wcv);
    check(wc == 3, "CSS rules parsed (body, .row, .card)");
    check(wcv == 3, "Canvas 2D commands recorded (fillRect, arc, fillText)");
    check(wcons >= 2, "console.log + text/helium output logged");

    amni_web_console_get(0, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "289"), "native text/helium script executed");
    amni_web_console_get(1, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "sum=15") == 0, "JS while loop + arithmetic");

    amni_web_click_id((uint64_t)(uintptr_t)"btn");
    amni_web_click_id((uint64_t)(uintptr_t)"btn");
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"out", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "val=4") == 0, "JS onclick button mutation");
    check(g_toasts == 2, "JS alert() fired toast");

    amni_web_click_id((uint64_t)(uintptr_t)"chk");
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"out", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "chk=1") == 0, "checkbox toggle + JS .checked read");

    amni_web_click_id((uint64_t)(uintptr_t)"q");
    check(amni_web_has_focus() == 1, "input focused on click");
    const char *kw = "helium os";
    for (size_t i = 0; kw[i]; i++) amni_web_key(0, (uint16_t)kw[i]);
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"hdr", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "Q:helium os") == 0, "input oninput live JS handler");

    amni_web_click_id((uint64_t)(uintptr_t)"sub");
    amni_web_take_nav((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://example.com/search?q=helium+os") == 0, "HTML form GET query encoding");

    amni_web_click_id((uint64_t)(uintptr_t)"lnk");
    amni_web_take_nav((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://amni.local/next") == 0, "relative href URL resolution");

    uint8_t fake_ctx[128];
    memset(fake_ctx, 0, sizeof(fake_ctx));
    amni_web_draw((uint64_t)(uintptr_t)fake_ctx, 10, 10, 600, 420);
    check(g_fills > 0 && g_rounds > 0 && g_rects > 0 && g_strs > 0, "viewport layout & Helium GPU paint");

    const char *ext_css = ":root { --bg: #08090B; --accent: #C89B4E; } body { background: var(--bg); } a { color: var(--accent); }";
    amni_web_add_css((uint64_t)(uintptr_t)ext_css, (int32_t)strlen(ext_css));
    amni_web_stats((uint64_t)(uintptr_t)&wn, (uint64_t)(uintptr_t)&wc, (uint64_t)(uintptr_t)&wcons, (uint64_t)(uintptr_t)&wcv);
    check(wc >= 5, "external CSS + :root vars loaded");

    const char *link_html = "<head><link rel=\"stylesheet\" href=\"css/style.css?v=b270\"></head>";
    amni_web_extract_css_link((uint64_t)(uintptr_t)link_html, (int32_t)strlen(link_html), (uint64_t)(uintptr_t)"https://amni-scient.com/", 0, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://amni-scient.com/css/style.css?v=b270") == 0, "external stylesheet URL resolved");

    const char *yt_raw = "<html><script>var ytInitialPlayerResponse = {\"videoDetails\":{\"videoId\":\"abc12345678\",\"title\":\"Helium OS Demo\",\"lengthSeconds\":\"125\",\"author\":\"Amni\",\"viewCount\":\"42000\",\"shortDescription\":\"Pure Helium\"}}; var ytInitialData = {\"contentId\":\"xyz98765432\",\"contentType\":\"LOCKUP_CONTENT_TYPE_VIDEO\",\"title\":{\"content\":\"Next Video\"},\"metadataRows\":[{\"content\":\"Amni Channel\"}]};</script></html>";
    char hyd[4096] = {0};
    int32_t hn = amni_web_try_hydrate((uint64_t)(uintptr_t)"https://www.youtube.com/watch?v=abc12345678", (uint64_t)(uintptr_t)yt_raw, (int32_t)strlen(yt_raw), (uint64_t)(uintptr_t)hyd, sizeof(hyd));
    check(hn > 100 && has_sub(hyd, "Helium OS Demo") && has_sub(hyd, "2:05") && has_sub(hyd, "Next Video"), "YouTube watch + lockupViewModel hydrated");

    const char *gh_raw = "<html><head><meta property=\"og:title\" content=\"Amnibro/Amni-Core\"><meta property=\"og:description\" content=\"Pure Helium OS\"></head><body><a href=\"/Amnibro/Amni-Core/tree/master/helium\">helium</a><a href=\"/Amnibro/Amni-Core/tree/master/helium\">helium</a></body></html>";
    memset(hyd, 0, sizeof(hyd));
    hn = amni_web_try_hydrate((uint64_t)(uintptr_t)"https://github.com/Amnibro/Amni-Core", (uint64_t)(uintptr_t)gh_raw, (int32_t)strlen(gh_raw), (uint64_t)(uintptr_t)hyd, sizeof(hyd));
    check(hn > 100 && has_sub(hyd, "Amnibro/Amni-Core") && has_sub(hyd, "/Amnibro/Amni-Core/tree/master/helium"), "GitHub repo + deduplicated links hydrated");

    printf("test_web_dom: %d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
