#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void amni_vk_spirv_init(void);
extern uint64_t amni_vk_spirv_create(uint64_t code, uint64_t byte_len);
extern int32_t amni_vk_spirv_info(uint64_t mod, uint64_t out_stage, uint64_t out_insns, uint64_t out_consts);
extern void amni_vk_spirv_stats(uint64_t out_mods, uint64_t out_execs, uint64_t out_px);
extern int32_t amni_vk_spirv_exec(uint64_t mod, uint64_t in_vec, uint64_t uni_vec, uint64_t out_vec);
extern uint32_t amni_vk_sc_pixel(int32_t x, int32_t y);
extern uint64_t amni_vk_sc_checksum(void);
extern uint32_t amni_vk_build_demo_spv(int32_t is_frag, uint64_t out_buf);
extern void amni_steam_vk_init(void);
extern uint64_t amni_steam_vk_resolve(uint64_t f);
extern void amni_xinput_set_state(uint16_t btns, int16_t lx, int16_t ly);
extern void amni_vk_stats(uint64_t draws, uint64_t presents, uint64_t clears);
extern void amni_dxvk_stats(uint64_t calls, uint64_t presents);
extern int32_t amni_vk_run_spirv_demo(uint32_t tick);
extern int32_t amni_steam_parse_acf(uint64_t acf);
extern int32_t amni_steam_app_count(void);
extern int32_t amni_steam_status(uint64_t out, int32_t cap);
extern int32_t amni_steam_vkinfo(uint64_t out, int32_t cap);

uint32_t gTH_accent = 0xFF3B82F6u;
uint64_t hr_gfx_sym(int32_t k) { (void)k; return (uint64_t)(uintptr_t)&gTH_accent; }
int32_t amni_hw_summary(uint64_t out, int32_t cap) {
    const char *s = "PCI:6 GPU:AMD NVMe:1 AHCI:4p xHCI:16p NIC:Realtek HDA:1";
    int n = (int)strlen(s);
    if (n >= cap) n = cap - 1;
    memcpy((void *)(uintptr_t)out, s, (size_t)n);
    ((char *)(uintptr_t)out)[n] = '\0';
    return n;
}
void amni_diag_log(int32_t l, uint64_t t, uint64_t m) { (void)l;(void)t;(void)m; }
int32_t amni_net_sock_new(int32_t nb) { (void)nb; return -1; }
int32_t amni_net_sock_connect(int32_t sid, uint64_t ip, uint16_t port) { (void)sid;(void)ip;(void)port; return -1; }
int32_t amni_net_sock_send(int32_t sid, uint64_t buf, uint32_t len) { (void)sid;(void)buf;(void)len; return -1; }
int32_t amni_net_sock_recv(int32_t sid, uint64_t buf, uint32_t cap) { (void)sid;(void)buf;(void)cap; return 0; }
void amni_net_sock_close(int32_t sid) { (void)sid; }
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; }
void amni_heui_card(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t t, uint32_t a) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)t;(void)a; }
int32_t amni_heui_pill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t l, uint32_t a, int32_t act) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)l;(void)a;(void)act; return 0; }
void amni_heui_toast_push(uint64_t m, int32_t k, int32_t t) { (void)m;(void)k;(void)t; }

static int has_sub(const char *h, const char *n) {
    if (!h || !n) return 0;
    for (; *h; h++) {
        const char *a = h, *b = n;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { fprintf(stderr, "FAIL: %s\n", msg); g_fail++; } } while (0)

int main(void) {
    amni_steam_vk_init();

    int32_t (*p_st_init)(void) = (int32_t (*)(void))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_Init");
    int32_t (*p_st_run)(void) = (int32_t (*)(void))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_IsSteamRunning");
    uint64_t (*p_st_uid)(uint64_t) = (uint64_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamUser_GetSteamID");
    uint64_t (*p_st_name)(uint64_t) = (uint64_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamFriends_GetPersonaName");
    int32_t (*p_rs_w)(uint64_t, uint64_t, uint64_t, int32_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, int32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamRemoteStorage_FileWrite");
    int32_t (*p_rs_r)(uint64_t, uint64_t, uint64_t, int32_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, int32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamRemoteStorage_FileRead");
    CHECK(p_st_init && p_st_init() == 1 && p_st_run && p_st_run() == 1, "SteamAPI_Init + IsSteamRunning");
    CHECK(p_st_uid && p_st_uid(0) == 76561198000000017ULL, "SteamID valid");
    CHECK(p_st_name && strcmp((const char *)(uintptr_t)p_st_name(0), "Anthony") == 0, "Steam persona name");
    const char *save = "LEVEL=17;HP=100";
    char rsave[64] = {0};
    CHECK(p_rs_w && p_rs_w(0, (uint64_t)(uintptr_t)"save.dat", (uint64_t)(uintptr_t)save, (int32_t)strlen(save)) == 1, "Steam RemoteStorage FileWrite");
    CHECK(p_rs_r && p_rs_r(0, (uint64_t)(uintptr_t)"save.dat", (uint64_t)(uintptr_t)rsave, 63) == (int32_t)strlen(save) && strcmp(rsave, save) == 0, "Steam RemoteStorage FileRead roundtrip");

    int32_t (*p_vk_ver)(uint64_t) = (int32_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkEnumerateInstanceVersion");
    int32_t (*p_vk_ci)(uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateInstance");
    int32_t (*p_vk_epd)(uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkEnumeratePhysicalDevices");
    void (*p_vk_pdp)(uint64_t, uint64_t) = (void (*)(uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkGetPhysicalDeviceProperties");
    int32_t (*p_vk_cd)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateDevice");
    int32_t (*p_vk_csm)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateShaderModule");
    int32_t (*p_vk_cgp)(uint64_t, uint64_t, uint32_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateGraphicsPipelines");
    int32_t (*p_vk_cbuf)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateBuffer");
    int32_t (*p_vk_amem)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkAllocateMemory");
    int32_t (*p_vk_bmem)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkBindBufferMemory");
    void (*p_vk_bpipe)(uint64_t, uint32_t, uint64_t) = (void (*)(uint64_t, uint32_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCmdBindPipeline");
    void (*p_vk_bvb)(uint64_t, uint32_t, uint32_t, uint64_t, uint64_t) = (void (*)(uint64_t, uint32_t, uint32_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCmdBindVertexBuffers");
    void (*p_vk_clr)(uint64_t, uint64_t, uint32_t, uint64_t, uint32_t, uint64_t) = (void (*)(uint64_t, uint64_t, uint32_t, uint64_t, uint32_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCmdClearColorImage");
    void (*p_vk_draw)(uint64_t, uint32_t, uint32_t, uint32_t, uint32_t) = (void (*)(uint64_t, uint32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCmdDraw");
    int32_t (*p_vk_pres)(uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkQueuePresentKHR");
    uint32_t vver = 0, pcnt = 1;
    uint64_t inst = 0, pdev = 0, dev = 0;
    uint8_t props[824];
    CHECK(p_vk_ver && p_vk_ver((uint64_t)(uintptr_t)&vver) == 0 && vver == 0x00403000u, "Vulkan 1.3 instance version");
    CHECK(p_vk_ci && p_vk_ci(0, 0, (uint64_t)(uintptr_t)&inst) == 0 && inst != 0, "vkCreateInstance");
    CHECK(p_vk_epd && p_vk_epd(inst, (uint64_t)(uintptr_t)&pcnt, (uint64_t)(uintptr_t)&pdev) == 0 && pdev != 0, "vkEnumeratePhysicalDevices");
    p_vk_pdp(pdev, (uint64_t)(uintptr_t)props);
    CHECK(has_sub((const char *)(props + 20), "Amni-Core Helium Vulkan 1.3") && has_sub((const char *)(props + 20), "GPU:AMD"), "vkGetPhysicalDeviceProperties reports Helium Vulkan 1.3 + PCIe GPU");
    CHECK(p_vk_cd && p_vk_cd(pdev, 0, 0, (uint64_t)(uintptr_t)&dev) == 0 && dev != 0, "vkCreateDevice");

    uint32_t bad_spv[8] = { 0xDEADBEEFu, 0, 0, 0, 0, 0, 0, 0 };
    CHECK(amni_vk_spirv_create((uint64_t)(uintptr_t)bad_spv, sizeof(bad_spv)) == 0, "SPIR-V rejects invalid magic");

    uint32_t vs_bin[128] = {0}, fs_bin[128] = {0};
    uint32_t vs_len = amni_vk_build_demo_spv(0, (uint64_t)(uintptr_t)vs_bin);
    uint32_t fs_len = amni_vk_build_demo_spv(1, (uint64_t)(uintptr_t)fs_bin);
    uint8_t vsci[48] = {0}, fsci[48] = {0};
    *(uint64_t *)(vsci + 24) = vs_len;
    *(uint64_t *)(vsci + 32) = (uint64_t)(uintptr_t)vs_bin;
    *(uint64_t *)(fsci + 24) = fs_len;
    *(uint64_t *)(fsci + 32) = (uint64_t)(uintptr_t)fs_bin;
    uint64_t vs_mod = 0, fs_mod = 0;
    CHECK(p_vk_csm && p_vk_csm(dev, (uint64_t)(uintptr_t)vsci, 0, (uint64_t)(uintptr_t)&vs_mod) == 0 && vs_mod != 0, "vkCreateShaderModule decodes SPIR-V 1.5 VS");
    CHECK(p_vk_csm(dev, (uint64_t)(uintptr_t)fsci, 0, (uint64_t)(uintptr_t)&fs_mod) == 0 && fs_mod != 0, "vkCreateShaderModule decodes SPIR-V 1.5 FS");
    uint32_t stg = 99, insns = 0, consts = 0;
    CHECK(amni_vk_spirv_info(fs_mod, (uint64_t)(uintptr_t)&stg, (uint64_t)(uintptr_t)&insns, (uint64_t)(uintptr_t)&consts) == 0 && stg == 4 && insns >= 10 && consts >= 4, "SPIR-V FS decoded stage, instructions, and constants");

    float vin[4] = { 0.5f, 0.25f, 0.1f, 1.0f };
    float vuni[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
    float vout[4] = {0};
    CHECK(amni_vk_spirv_exec(vs_mod, (uint64_t)(uintptr_t)vin, (uint64_t)(uintptr_t)vuni, (uint64_t)(uintptr_t)vout) == 0 && vout[0] < -0.2f && vout[1] > 0.4f, "SPIR-V SSA VM executes real 2D rotation math");

    uint8_t stages[96] = {0}, pci[64] = {0};
    *(uint32_t *)(stages + 24) = 1u;
    *(uint64_t *)(stages + 32) = vs_mod;
    *(uint32_t *)(stages + 72) = 16u;
    *(uint64_t *)(stages + 80) = fs_mod;
    *(uint32_t *)(pci + 24) = 2u;
    *(uint64_t *)(pci + 32) = (uint64_t)(uintptr_t)stages;
    uint64_t pipe = 0, vbuf = 0, vmem = 0;
    CHECK(p_vk_cgp && p_vk_cgp(dev, 0, 1, (uint64_t)(uintptr_t)pci, 0, (uint64_t)(uintptr_t)&pipe) == 0 && pipe != 0, "vkCreateGraphicsPipelines binds SPIR-V VS+FS");
    p_vk_cbuf(dev, 0, 0, (uint64_t)(uintptr_t)&vbuf);
    uint8_t mai[32] = {0};
    *(uint64_t *)(mai + 16) = 256;
    p_vk_amem(dev, (uint64_t)(uintptr_t)mai, 0, (uint64_t)(uintptr_t)&vmem);
    p_vk_bmem(dev, vbuf, vmem, 0);
    float tri[18] = {
        0.0f,  0.8f, 0.0f,  1.0f, 0.2f, 0.2f,
       -0.8f, -0.8f, 0.0f,  0.2f, 1.0f, 0.2f,
        0.8f, -0.8f, 0.0f,  0.2f, 0.2f, 1.0f
    };
    memcpy((void *)(uintptr_t)vmem, tri, sizeof(tri));
    float bg[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    p_vk_clr(0, 0, 0, (uint64_t)(uintptr_t)bg, 1, 0);
    uint32_t bg_px = amni_vk_sc_pixel(128, 96);
    p_vk_bpipe(0, 0, pipe);
    uint64_t vbo = 0;
    p_vk_bvb(0, 0, 1, (uint64_t)(uintptr_t)&vbuf, (uint64_t)(uintptr_t)&vbo);
    p_vk_draw(0, 3, 1, 0, 0);
    CHECK(p_vk_pres && p_vk_pres(0, 0) == 0 && amni_vk_sc_pixel(128, 96) != bg_px, "Vulkan SPIR-V pipeline rasterizes real shaded pixels");

    int32_t (*p_d3d_sc)(uint64_t, uint32_t, uint64_t, uint32_t, uint64_t, uint32_t, uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) =
        (int32_t (*)(uint64_t, uint32_t, uint64_t, uint32_t, uint64_t, uint32_t, uint32_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"D3D11CreateDeviceAndSwapChain");
    uint64_t d3d_sc = 0, d3d_dev = 0, d3d_ctx = 0;
    uint32_t d3d_fl = 0;
    CHECK(p_d3d_sc && p_d3d_sc(0, 1, 0, 0, 0, 0, 7, 0, (uint64_t)(uintptr_t)&d3d_sc, (uint64_t)(uintptr_t)&d3d_dev, (uint64_t)(uintptr_t)&d3d_fl, (uint64_t)(uintptr_t)&d3d_ctx) == 0 && d3d_sc && d3d_dev && d3d_ctx && d3d_fl == 0xB000u, "DXVK D3D11CreateDeviceAndSwapChain returns live COM objects");

    uint64_t *dev_vt = *(uint64_t **)(uintptr_t)d3d_dev;
    uint64_t *ctx_vt = *(uint64_t **)(uintptr_t)d3d_ctx;
    uint64_t *sc_vt  = *(uint64_t **)(uintptr_t)d3d_sc;
    int32_t (*fn_create_buf)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)dev_vt[3];
    void (*fn_clear_rtv)(uint64_t, uint64_t, uint64_t) = (void (*)(uint64_t, uint64_t, uint64_t))(uintptr_t)ctx_vt[50];
    void (*fn_ia_vb)(uint64_t, uint32_t, uint32_t, uint64_t, uint64_t, uint64_t) = (void (*)(uint64_t, uint32_t, uint32_t, uint64_t, uint64_t, uint64_t))(uintptr_t)ctx_vt[18];
    void (*fn_draw)(uint64_t, uint32_t, uint32_t) = (void (*)(uint64_t, uint32_t, uint32_t))(uintptr_t)ctx_vt[13];
    int32_t (*fn_present)(uint64_t, uint32_t, uint32_t) = (int32_t (*)(uint64_t, uint32_t, uint32_t))(uintptr_t)sc_vt[8];
    uint32_t bdesc[4] = { sizeof(tri), 0, 1, 0 };
    uint64_t sdata[2] = { (uint64_t)(uintptr_t)tri, 0 };
    uint64_t d3d_vb = 0;
    uint32_t d3d_stride = 24, d3d_off = 0;
    float d3d_clr[4] = { 0.1f, 0.2f, 0.8f, 1.0f };
    fn_create_buf(d3d_dev, (uint64_t)(uintptr_t)bdesc, (uint64_t)(uintptr_t)sdata, (uint64_t)(uintptr_t)&d3d_vb);
    fn_clear_rtv(d3d_ctx, 0, (uint64_t)(uintptr_t)d3d_clr);
    uint32_t corner_px = amni_vk_sc_pixel(2, 2);
    fn_ia_vb(d3d_ctx, 0, 1, (uint64_t)(uintptr_t)&d3d_vb, (uint64_t)(uintptr_t)&d3d_stride, (uint64_t)(uintptr_t)&d3d_off);
    fn_draw(d3d_ctx, 3, 0);
    fn_present(d3d_sc, 1, 0);
    uint64_t dx_c = 0, dx_p = 0;
    amni_dxvk_stats((uint64_t)(uintptr_t)&dx_c, (uint64_t)(uintptr_t)&dx_p);
    CHECK(dx_c >= 5 && dx_p == 1 && (corner_px & 0xFFu) > 180u && amni_vk_sc_pixel(128, 96) != corner_px, "DXVK COM D3D11->Vulkan clear + draw + present renders real pixels");

    CHECK(amni_vk_run_spirv_demo(17) == 1 && amni_vk_sc_checksum() != 0, "amni_vk_run_spirv_demo executes full SPIR-V pipeline");
    uint64_t spv_m = 0, spv_e = 0, spv_p = 0;
    amni_vk_spirv_stats((uint64_t)(uintptr_t)&spv_m, (uint64_t)(uintptr_t)&spv_e, (uint64_t)(uintptr_t)&spv_p);
    CHECK(spv_m >= 4 && spv_e > 1000 && spv_p > 1000, "SPIR-V VM shaded thousands of live pixels");

    uint64_t dr = 0, pr = 0, cl = 0;
    amni_vk_stats((uint64_t)(uintptr_t)&dr, (uint64_t)(uintptr_t)&pr, (uint64_t)(uintptr_t)&cl);
    CHECK(dr >= 3 && pr >= 3 && cl >= 3, "Vulkan draw, clear, and present telemetry tracked");

    uint32_t (*p_xi_get)(uint32_t, uint64_t) = (uint32_t (*)(uint32_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"XInputGetState");
    amni_xinput_set_state(0x1000u, 12000, -4000);
    uint8_t xst[16] = {0};
    CHECK(p_xi_get && p_xi_get(0, (uint64_t)(uintptr_t)xst) == 0 && *(uint16_t *)(xst + 4) == 0x1000u && *(int16_t *)(xst + 8) == 12000, "XInputGetState live gamepad state");

    const char *acf = "\"AppState\"\n{\n\t\"appid\"\t\t\"1493710\"\n\t\"name\"\t\t\"Proton Experimental\"\n\t\"SizeOnDisk\"\t\t\"1542470558\"\n}\n";
    CHECK(amni_steam_parse_acf((uint64_t)(uintptr_t)acf) == 0 && amni_steam_app_count() == 1, "Valve ACF manifest parser");

    char info[256] = {0};
    amni_steam_vkinfo((uint64_t)(uintptr_t)info, sizeof(info));
    CHECK(has_sub(info, "Vulkan 1.3.0") && has_sub(info, "SPIR-V 1.5") && has_sub(info, "DXVK"), "vkinfo reports Vulkan 1.3 + SPIR-V 1.5 + DXVK");

    printf("test_steam_vk: %d passed, %d failed (spv_mods=%llu execs=%llu px=%llu dxvk=%llu)\n",
           g_pass, g_fail, (unsigned long long)spv_m, (unsigned long long)spv_e,
           (unsigned long long)spv_p, (unsigned long long)dx_c);
    return g_fail ? 1 : 0;
}
