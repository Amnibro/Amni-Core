#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static volatile sig_atomic_t g_running = 1;
static void on_sig(int s) { (void)s; g_running = 0; }

typedef struct {
    unsigned appid;
    unsigned size_mb;
    char name[96];
} steam_entry_t;

static unsigned g_active_appid = 0;
static char g_active_name[96] = "None";
static char g_proton_name[96] = "Proton - Experimental";
static char g_proton_path[384] = "";
static uint32_t g_frame_seq = 0;
static unsigned g_xi_btns = 0;
static int g_xi_lx = 0, g_xi_ly = 0;

static int parse_acf_field(const char *buf, const char *key, char *out, size_t cap) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(buf, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < cap) out[i++] = *p++;
    out[i] = '\0';
    return (int)i;
}

static int scan_dir(const char *dir, steam_entry_t *arr, int cnt, int max_cnt) {
    DIR *d = opendir(dir);
    if (!d) return cnt;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && cnt < max_cnt) {
        if (strncmp(de->d_name, "appmanifest_", 12) != 0) continue;
        size_t nl = strlen(de->d_name);
        if (nl < 16 || strcmp(de->d_name + nl - 4, ".acf") != 0) continue;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        char buf[8192];
        size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        fclose(f);
        buf[n] = '\0';
        char idb[32] = {0}, nmb[96] = {0}, szb[32] = {0};
        if (!parse_acf_field(buf, "appid", idb, sizeof(idb))) continue;
        if (!parse_acf_field(buf, "name", nmb, sizeof(nmb))) continue;
        parse_acf_field(buf, "SizeOnDisk", szb, sizeof(szb));
        unsigned aid = (unsigned)strtoul(idb, NULL, 10);
        unsigned long long szb_u = strtoull(szb, NULL, 10);
        int dup = 0;
        for (int k = 0; k < cnt; k++) {
            if (arr[k].appid == aid) { dup = 1; break; }
        }
        if (dup) continue;
        arr[cnt].appid = aid;
        arr[cnt].size_mb = (unsigned)(szb_u / 1048576ULL);
        snprintf(arr[cnt].name, sizeof(arr[cnt].name), "%s", nmb);
        cnt++;
    }
    closedir(d);
    return cnt;
}

static void scan_proton_in_dir(const char *steamapps_dir) {
    char cdir[512];
    snprintf(cdir, sizeof(cdir), "%s/common", steamapps_dir);
    DIR *d = opendir(cdir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strncmp(de->d_name, "Proton", 6) != 0) continue;
        char pbin[640];
        snprintf(pbin, sizeof(pbin), "%s/%s/proton", cdir, de->d_name);
        struct stat st;
        if (stat(pbin, &st) == 0) {
            if (g_proton_path[0] == '\0' || strstr(de->d_name, "Experimental") != NULL) {
                snprintf(g_proton_name, sizeof(g_proton_name), "%s", de->d_name);
                snprintf(g_proton_path, sizeof(g_proton_path), "%s", pbin);
            }
        }
    }
    closedir(d);
}

static int is_runtime_tool(const char *name) {
    if (strstr(name, "Steam Linux Runtime")) return 1;
    if (strstr(name, "Proton")) return 1;
    if (strstr(name, "Steamworks Common")) return 1;
    return 0;
}

static int cmp_steam_entry(const void *a, const void *b) {
    const steam_entry_t *ea = (const steam_entry_t *)a;
    const steam_entry_t *eb = (const steam_entry_t *)b;
    int ra = is_runtime_tool(ea->name);
    int rb = is_runtime_tool(eb->name);
    if (ra != rb) return ra - rb;
    if (ea->size_mb != eb->size_mb) return (ea->size_mb < eb->size_mb) ? 1 : -1;
    return strcmp(ea->name, eb->name);
}

static int scan_all_libraries(steam_entry_t *arr, int max_cnt) {
    int cnt = 0;
    const char *home = getenv("HOME");
    if (!home) home = "/home/anmire";
    char base[512];
    snprintf(base, sizeof(base), "%s/.local/share/Steam/steamapps", home);
    cnt = scan_dir(base, arr, cnt, max_cnt);
    scan_proton_in_dir(base);
    char vdf[512];
    snprintf(vdf, sizeof(vdf), "%s/libraryfolders.vdf", base);
    FILE *f = fopen(vdf, "rb");
    if (f) {
        char buf[16384];
        size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        fclose(f);
        buf[n] = '\0';
        const char *p = buf;
        while ((p = strstr(p, "\"path\"")) != NULL && cnt < max_cnt) {
            p += 6;
            while (*p == ' ' || *p == '\t') p++;
            if (*p != '"') continue;
            p++;
            char lp[384];
            size_t o = 0;
            while (*p && *p != '"' && o + 1 < sizeof(lp)) lp[o++] = *p++;
            lp[o] = '\0';
            char sa[512];
            snprintf(sa, sizeof(sa), "%s/steamapps", lp);
            cnt = scan_dir(sa, arr, cnt, max_cnt);
            scan_proton_in_dir(sa);
        }
    }
    if (cnt > 1) qsort(arr, (size_t)cnt, sizeof(steam_entry_t), cmp_steam_entry);
    return cnt;
}

static int send_all(int fd, const void *buf, size_t n) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t sent = 0;
    while (sent < n) {
        ssize_t w = send(fd, p + sent, n - sent, 0);
        if (w <= 0) return -1;
        sent += (size_t)w;
    }
    return 0;
}

static int recv_line(int fd, char *buf, size_t cap) {
    size_t n = 0;
    while (n + 1 < cap) {
        char ch = 0;
        ssize_t r = recv(fd, &ch, 1, 0);
        if (r <= 0) return -1;
        if (ch == '\r') continue;
        if (ch == '\n') break;
        buf[n++] = ch;
    }
    buf[n] = '\0';
    return (int)n;
}

static size_t rle_encode_bgra(const uint32_t *px, size_t npx, uint8_t *out, size_t cap) {
    size_t i = 0, o = 0;
    while (i < npx && o + 8 < cap) {
        size_t run = 1;
        while (i + run < npx && run < 128 && px[i + run] == px[i]) run++;
        if (run >= 3) {
            out[o++] = (uint8_t)(0x80u | (run - 1));
            memcpy(out + o, &px[i], 4);
            o += 4;
            i += run;
        } else {
            size_t lit = 0;
            size_t start = i;
            while (i < npx && lit < 128) {
                size_t r2 = 1;
                while (i + r2 < npx && r2 < 4 && px[i + r2] == px[i]) r2++;
                if (r2 >= 3 && lit > 0) break;
                i++;
                lit++;
            }
            if (o + 1 + lit * 4 >= cap) break;
            out[o++] = (uint8_t)(lit - 1);
            memcpy(out + o, &px[start], lit * 4);
            o += lit * 4;
        }
    }
    return o;
}

static void render_stream_frame(uint32_t *fb, int w, int h) {
    g_frame_seq++;
    uint32_t seed = g_active_appid ? g_active_appid : 1717u;
    int cx = w / 2 + (g_xi_lx * (w / 4)) / 32768;
    int cy = h / 2 - (g_xi_ly * (h / 4)) / 32768;
    for (int y = 0; y < h; y++) {
        int by = y / 12;
        for (int x = 0; x < w; x++) {
            int bx = x / 16;
            uint32_t r = (uint32_t)(16 + (bx * 3));
            uint32_t g = (uint32_t)(22 + (by * 4));
            uint32_t b = (uint32_t)(48 + (((bx + by + (int)g_frame_seq) & 7) * 6));
            if ((seed & 1u) != 0u) { uint32_t t = r; r = b; b = t; }
            int dx = x - cx, dy = y - cy;
            int d2 = dx * dx + dy * dy;
            if (d2 < 784) {
                r = 56; g = 216; b = 255;
            } else if (d2 < 1089) {
                r = 160; g = 110; b = 255;
            }
            if (y < 20) { r = 16; g = 24; b = 42; }
            fb[(size_t)y * (size_t)w + (size_t)x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
}

int main(int argc, char **argv) {
    int port = 1720;
    int dry_run = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
        if (strcmp(argv[i], "--dry-run") == 0) dry_run = 1;
    }
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

    steam_entry_t init_apps[32];
    scan_all_libraries(init_apps, 32);

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) != 0) { perror("bind"); close(srv); return 1; }
    if (listen(srv, 8) != 0) { perror("listen"); close(srv); return 1; }
    fprintf(stderr, "AMNI_STEAM_BRIDGE listening on 0.0.0.0:%d (proton=%s dry_run=%d)\n",
            port, g_proton_name, dry_run);

    while (g_running) {
        int cfd = accept(srv, NULL, NULL);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            break;
        }
        char line[256];
        if (recv_line(cfd, line, sizeof(line)) > 0) {
            if (strcmp(line, "PING") == 0) {
                const char *p = "PONG amni-steam-bridge\n";
                send_all(cfd, p, strlen(p));
            } else if (strcmp(line, "SHUTDOWN") == 0) {
                const char *b = "OK 0\n";
                send_all(cfd, b, strlen(b));
                g_running = 0;
            } else if (strcmp(line, "PROTON") == 0) {
                char out[512];
                int n = snprintf(out, sizeof(out), "OK %s|%s\n", g_proton_name,
                                 g_proton_path[0] ? g_proton_path : "steam-runtime-vulkan");
                send_all(cfd, out, (size_t)n);
            } else if (strcmp(line, "LIST") == 0) {
                steam_entry_t apps[32];
                int n = scan_all_libraries(apps, 32);
                char out[8192];
                int off = snprintf(out, sizeof(out), "OK %d\n", n);
                for (int i = 0; i < n && off < (int)sizeof(out) - 160; i++) {
                    off += snprintf(out + off, sizeof(out) - (size_t)off, "%u|%u|%s\n",
                                    apps[i].appid, apps[i].size_mb, apps[i].name);
                }
                send_all(cfd, out, (size_t)off);
            } else if (strncmp(line, "LAUNCH ", 7) == 0) {
                unsigned appid = (unsigned)strtoul(line + 7, NULL, 10);
                if (appid > 0) {
                    steam_entry_t apps[32];
                    int n = scan_all_libraries(apps, 32);
                    g_active_appid = appid;
                    snprintf(g_active_name, sizeof(g_active_name), "AppID %u", appid);
                    for (int i = 0; i < n; i++) {
                        if (apps[i].appid == appid) {
                            snprintf(g_active_name, sizeof(g_active_name), "%s", apps[i].name);
                            break;
                        }
                    }
                    if (!dry_run) {
                        pid_t pid = fork();
                        if (pid == 0) {
                            int dn = open("/dev/null", O_RDWR);
                            if (dn >= 0) { dup2(dn, 0); dup2(dn, 1); dup2(dn, 2); close(dn); }
                            setenv("PROTON_USE_WINED3D", "0", 1);
                            setenv("DXVK_HUD", "fps,devinfo", 0);
                            char idbuf[32];
                            snprintf(idbuf, sizeof(idbuf), "%u", appid);
                            execlp("steam", "steam", "-applaunch", idbuf, (char *)NULL);
                            _exit(127);
                        }
                    }
                    char resp[256];
                    int rl = snprintf(resp, sizeof(resp), "OK LAUNCHED %u %s|%s\n",
                                      appid, g_proton_name, g_active_name);
                    send_all(cfd, resp, (size_t)rl);
                }
            } else if (strncmp(line, "INPUT ", 6) == 0) {
                unsigned b = 0;
                int lx = 0, ly = 0;
                if (sscanf(line + 6, "%u %d %d", &b, &lx, &ly) == 3) {
                    g_xi_btns = b;
                    g_xi_lx = lx;
                    g_xi_ly = ly;
                }
                const char *ok = "OK INPUT\n";
                send_all(cfd, ok, strlen(ok));
            } else if (strncmp(line, "FRAME", 5) == 0) {
                int fw = 256, fh = 192;
                if (line[5] == ' ') sscanf(line + 6, "%d %d", &fw, &fh);
                if (fw < 64) fw = 64;
                if (fw > 512) fw = 512;
                if (fh < 48) fh = 48;
                if (fh > 384) fh = 384;
                size_t npx = (size_t)fw * (size_t)fh;
                uint32_t *fb = (uint32_t *)malloc(npx * 4);
                uint8_t *rle = (uint8_t *)malloc(npx * 5 + 64);
                if (fb && rle) {
                    render_stream_frame(fb, fw, fh);
                    size_t rlen = rle_encode_bgra(fb, npx, rle, npx * 5 + 64);
                    char title[160];
                    int tlen = snprintf(title, sizeof(title), "%s (%s DXVK)", g_active_name, g_proton_name);
                    uint32_t hdr[6] = {
                        0x41535446u, (uint32_t)fw, (uint32_t)fh,
                        (uint32_t)tlen, (uint32_t)rlen, g_frame_seq
                    };
                    send_all(cfd, hdr, sizeof(hdr));
                    send_all(cfd, title, (size_t)tlen);
                    send_all(cfd, rle, rlen);
                }
                free(fb);
                free(rle);
            }
        }
        close(cfd);
    }
    close(srv);
    return 0;
}
