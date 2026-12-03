#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static volatile int g_running = 1;

static void on_sig(int sig) {
    (void)sig;
    g_running = 0;
}

typedef struct {
    unsigned appid;
    unsigned size_mb;
    char name[96];
} steam_entry_t;

static int parse_acf_file(const char *path, steam_entry_t *out) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    memset(out, 0, sizeof(*out));
    const char *keys[3] = {"\"appid\"", "\"name\"", "\"SizeOnDisk\""};
    char vals[3][128];
    memset(vals, 0, sizeof(vals));
    for (int k = 0; k < 3; k++) {
        const char *p = strstr(buf, keys[k]);
        if (!p) continue;
        p += strlen(keys[k]);
        while (*p == ' ' || *p == '\t') p++;
        if (*p != '"') continue;
        p++;
        size_t o = 0;
        while (*p && *p != '"' && o + 1 < sizeof(vals[k])) vals[k][o++] = *p++;
        vals[k][o] = '\0';
    }
    if (!vals[0][0] || !vals[1][0]) return 0;
    out->appid = (unsigned)strtoul(vals[0], NULL, 10);
    unsigned long long sz = strtoull(vals[2], NULL, 10);
    out->size_mb = (unsigned)(sz / (1024ULL * 1024ULL));
    snprintf(out->name, sizeof(out->name), "%s", vals[1]);
    return 1;
}

static int scan_dir(const char *steamapps_dir, steam_entry_t *arr, int cnt, int max_cnt) {
    DIR *d = opendir(steamapps_dir);
    if (!d) return cnt;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && cnt < max_cnt) {
        if (strncmp(de->d_name, "appmanifest_", 12) != 0) continue;
        char full[512];
        snprintf(full, sizeof(full), "%s/%s", steamapps_dir, de->d_name);
        steam_entry_t e;
        if (parse_acf_file(full, &e)) {
            int dup = 0;
            for (int i = 0; i < cnt; i++) {
                if (arr[i].appid == e.appid) { dup = 1; break; }
            }
            if (!dup) arr[cnt++] = e;
        }
    }
    closedir(d);
    return cnt;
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
        }
    }
    if (cnt > 1) qsort(arr, (size_t)cnt, sizeof(steam_entry_t), cmp_steam_entry);
    return cnt;
}

static int send_all(int fd, const char *buf, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        ssize_t w = send(fd, buf + sent, n - sent, 0);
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

int main(int argc, char **argv) {
    int port = 1720;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
    }
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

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
    fprintf(stderr, "AMNI_STEAM_BRIDGE listening on 0.0.0.0:%d\n", port);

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
            } else if (strcmp(line, "LIST") == 0) {
                steam_entry_t apps[32];
                int n = scan_all_libraries(apps, 32);
                char out[8192];
                int off = snprintf(out, sizeof(out), "OK %d\n", n);
                for (int i = 0; i < n && off < (int)sizeof(out) - 160; i++) {
                    off += snprintf(out + off, sizeof(out) - (size_t)off, "%u|%u|%s\n", apps[i].appid, apps[i].size_mb, apps[i].name);
                }
                send_all(cfd, out, (size_t)off);
            } else if (strncmp(line, "LAUNCH ", 7) == 0) {
                unsigned appid = (unsigned)strtoul(line + 7, NULL, 10);
                if (appid > 0) {
                    pid_t pid = fork();
                    if (pid == 0) {
                        char idbuf[32];
                        snprintf(idbuf, sizeof(idbuf), "%u", appid);
                        execlp("steam", "steam", "-applaunch", idbuf, (char *)NULL);
                        _exit(127);
                    }
                    const char *ok = "OK LAUNCHED\n";
                    send_all(cfd, ok, strlen(ok));
                }
            }
        }
        close(cfd);
    }
    close(srv);
    return 0;
}
