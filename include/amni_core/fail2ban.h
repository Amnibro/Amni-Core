#ifndef AMNI_CORE_FAIL2BAN_H
#define AMNI_CORE_FAIL2BAN_H
#include <stdint.h>
#define AMNI_F2B_JAIL_MAX 8
#define AMNI_F2B_BAN_MAX 16
#define AMNI_F2B_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    char name[AMNI_F2B_NAME_MAX];
    uint32_t max_retries;
    uint32_t bantime_s;
    uint32_t fail_counts[AMNI_F2B_BAN_MAX];
    uint32_t fail_ips[AMNI_F2B_BAN_MAX];
}amni_f2b_jail_t;
typedef struct{
    uint32_t in_use;
    uint32_t jail_idx;
    uint32_t ip;
    uint64_t until_ts;
}amni_f2b_ban_t;
typedef struct{
    amni_f2b_jail_t jails[AMNI_F2B_JAIL_MAX];
    amni_f2b_ban_t bans[AMNI_F2B_BAN_MAX];
    uint64_t now_ts;
    uint64_t jail_adds;
    uint64_t fails;
    uint64_t bans_issued;
    uint64_t bans_expired;
    uint64_t rejected_dup_jail;
    uint64_t rejected_zero_retries;
    uint64_t rejected_bad_ip;
    uint64_t rejected_unknown_jail;
    uint64_t rejected_full;
}amni_f2b_ctx_t;
void amni_f2b_init(amni_f2b_ctx_t* ctx);
int amni_f2b_add_jail(amni_f2b_ctx_t* ctx, const char* name, uint32_t max_retries, uint32_t bantime_s);
int amni_f2b_report_fail(amni_f2b_ctx_t* ctx, const char* jail, uint32_t ip);
int amni_f2b_is_banned(amni_f2b_ctx_t* ctx, uint32_t ip);
void amni_f2b_tick(amni_f2b_ctx_t* ctx, uint64_t now_ts);
uint32_t amni_f2b_active_bans(const amni_f2b_ctx_t* ctx);
#endif
