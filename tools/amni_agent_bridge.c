#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile int g_running = 1;
static int g_mock_mode = 0;

static void on_sig(int sig) {
    (void)sig;
    g_running = 0;
}

static int recv_exact(int fd, char *buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        ssize_t r = recv(fd, buf + got, n - got, 0);
        if (r <= 0) return -1;
        got += (size_t)r;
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

static int send_all(int fd, const char *buf, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        ssize_t w = send(fd, buf + sent, n - sent, 0);
        if (w <= 0) return -1;
        sent += (size_t)w;
    }
    return 0;
}

static int run_cli_cmd(const char *const argv[], const char *stdin_data, char *out, size_t ocap) {
    int in_pipe[2], out_pipe[2];
    if (pipe(in_pipe) != 0) return -1;
    if (pipe(out_pipe) != 0) {
        close(in_pipe[0]);
        close(in_pipe[1]);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        close(in_pipe[0]); close(in_pipe[1]);
        close(out_pipe[0]); close(out_pipe[1]);
        return -1;
    }
    if (pid == 0) {
        dup2(in_pipe[0], STDIN_FILENO);
        dup2(out_pipe[1], STDOUT_FILENO);
        dup2(out_pipe[1], STDERR_FILENO);
        close(in_pipe[0]); close(in_pipe[1]);
        close(out_pipe[0]); close(out_pipe[1]);
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    close(in_pipe[0]);
    close(out_pipe[1]);
    if (stdin_data && stdin_data[0]) {
        size_t len = strlen(stdin_data);
        ssize_t unused = write(in_pipe[1], stdin_data, len);
        (void)unused;
    }
    close(in_pipe[1]);
    size_t got = 0;
    while (got + 1 < ocap) {
        ssize_t r = read(out_pipe[0], out + got, ocap - 1 - got);
        if (r <= 0) break;
        got += (size_t)r;
    }
    close(out_pipe[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    out[got] = '\0';
    while (got > 0 && (out[got - 1] == '\n' || out[got - 1] == '\r' || out[got - 1] == ' ')) {
        out[--got] = '\0';
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0 || got == 0) return -1;
    return (int)got;
}

static void dispatch_agent(const char *prov, const char *ctx, const char *prompt, char *out, size_t ocap) {
    char combined[12288];
    snprintf(combined, sizeof(combined),
             "You are assisting a user booted directly into Amni-Core bare-metal OS. "
             "Keep answers concise (2-4 lines). You may emit a single directive like "
             "TOOL:PCI, TOOL:DIAG, TOOL:NET, or TOOL:HE <code> if helpful.\n"
             "System Context: %s\nUser Request: %s\n",
             ctx, prompt);

    if (g_mock_mode) {
        if (strstr(prompt, "PCI") || strstr(prompt, "pci") || strstr(prompt, "hardware")) {
            snprintf(out, ocap, "[%s bridge] Bare-metal PCIe bus healthy. Running live check:\nTOOL:PCI", prov);
        } else if (strstr(prompt, "he:") || strstr(prompt, "Helium")) {
            snprintf(out, ocap, "[%s bridge] Executing live Helium check inside Amni-Core:\nTOOL:HE println(17 * 17)", prov);
        } else {
            snprintf(out, ocap, "[%s bridge] Connected from Amni-Core (%s). Ready to debug kernel, drivers, or Helium code!", prov, ctx);
        }
        return;
    }

    if (strcmp(prov, "claude") == 0 || strcmp(prov, "claudecode") == 0) {
        const char *argv[] = {"claude", "-p", "--output-format", "text", combined, NULL};
        if (run_cli_cmd(argv, NULL, out, ocap) > 0) return;
    } else if (strcmp(prov, "agy") == 0 || strcmp(prov, "antigravity") == 0) {
        const char *argv1[] = {"agy", "-p", "--output-format", "text", combined, NULL};
        if (run_cli_cmd(argv1, NULL, out, ocap) > 0) return;
        const char *argv2[] = {"gemini", "-p", combined, NULL};
        if (run_cli_cmd(argv2, NULL, out, ocap) > 0) return;
        const char *argv3[] = {"claude", "-p", "--output-format", "text", combined, NULL};
        if (run_cli_cmd(argv3, NULL, out, ocap) > 0) return;
    } else if (strcmp(prov, "grokbot") == 0 || strcmp(prov, "grok") == 0) {
        const char *argv1[] = {"grok", "-p", combined, NULL};
        if (run_cli_cmd(argv1, NULL, out, ocap) > 0) return;
        const char *argv2[] = {"claude", "-p", "--output-format", "text", combined, NULL};
        if (run_cli_cmd(argv2, NULL, out, ocap) > 0) return;
    } else if (strcmp(prov, "cursor") == 0) {
        const char *argv1[] = {"cursor-agent", "-p", combined, NULL};
        if (run_cli_cmd(argv1, NULL, out, ocap) > 0) return;
        const char *argv2[] = {"codex", "exec", combined, NULL};
        if (run_cli_cmd(argv2, NULL, out, ocap) > 0) return;
    } else if (strcmp(prov, "gemini") == 0) {
        const char *argv[] = {"gemini", "-p", combined, NULL};
        if (run_cli_cmd(argv, NULL, out, ocap) > 0) return;
    } else if (strcmp(prov, "local") == 0) {
        const char *argv[] = {"ollama", "run", "qwen2.5-coder:7b", combined, NULL};
        if (run_cli_cmd(argv, NULL, out, ocap) > 0) return;
    }

    snprintf(out, ocap,
             "Bridge reached host for '%s', but CLI was not found on PATH. "
             "Install agy/grok/claude/cursor-agent/gemini/ollama on host or set 'agent key <API_KEY>' for direct bare-metal TLS 1.3.",
             prov);
}

int main(int argc, char **argv) {
    int port = 1719;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--mock") == 0) {
            g_mock_mode = 1;
        }
    }
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        perror("socket");
        return 1;
    }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        perror("bind");
        close(srv);
        return 1;
    }
    if (listen(srv, 8) != 0) {
        perror("listen");
        close(srv);
        return 1;
    }
    fprintf(stderr, "AMNI_AGENT_BRIDGE listening on 0.0.0.0:%d (mock=%d)\n", port, g_mock_mode);

    while (g_running) {
        int cfd = accept(srv, NULL, NULL);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            break;
        }
        char line[512];
        if (recv_line(cfd, line, sizeof(line)) > 0) {
            if (strcmp(line, "PING") == 0) {
                const char *pong = "PONG amni-agent-bridge\n";
                send_all(cfd, pong, strlen(pong));
            } else if (strcmp(line, "SHUTDOWN") == 0) {
                const char *bye = "OK 3\nBYE";
                send_all(cfd, bye, strlen(bye));
                g_running = 0;
            } else if (strncmp(line, "ASK ", 4) == 0) {
                char prov[32] = "agy";
                unsigned clen = 0, plen = 0;
                if (sscanf(line + 4, "%31s %u %u", prov, &clen, &plen) == 3 &&
                    clen <= 4096 && plen <= 4096) {
                    char ctx[4097], prompt[4097], reply[8192];
                    memset(ctx, 0, sizeof(ctx));
                    memset(prompt, 0, sizeof(prompt));
                    if (recv_exact(cfd, ctx, clen) == 0 && recv_exact(cfd, prompt, plen) == 0) {
                        ctx[clen] = '\0';
                        prompt[plen] = '\0';
                        memset(reply, 0, sizeof(reply));
                        dispatch_agent(prov, ctx, prompt, reply, sizeof(reply));
                        char hdr[64];
                        int hl = snprintf(hdr, sizeof(hdr), "OK %zu\n", strlen(reply));
                        send_all(cfd, hdr, (size_t)hl);
                        send_all(cfd, reply, strlen(reply));
                    }
                }
            }
        }
        close(cfd);
    }
    close(srv);
    return 0;
}
