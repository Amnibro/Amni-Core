#ifndef AMNI_CORE_TFTPD_H
#define AMNI_CORE_TFTPD_H
#include <stdint.h>
#define AMNI_TFTPD_MAX 8
#define AMNI_TFTPD_FILE_MAX 48
#define AMNI_TFTPD_MODE_NETASCII 0u
#define AMNI_TFTPD_MODE_OCTET    1u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char file[AMNI_TFTPD_FILE_MAX];
    uint32_t mode;
    uint32_t is_write;
    uint64_t bytes;
}amni_tftpd_sess_t;
typedef struct{
    amni_tftpd_sess_t sess[AMNI_TFTPD_MAX];
    uint32_t next_id;
    uint64_t reads;
    uint64_t writes;
    uint64_t blocks;
    uint64_t closes;
    uint64_t rejected_bad_mode;
    uint64_t rejected_empty_file;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_tftpd_ctx_t;
void amni_tftpd_init(amni_tftpd_ctx_t* ctx);
uint32_t amni_tftpd_open(amni_tftpd_ctx_t* ctx, const char* file, uint32_t mode, uint32_t is_write);
int amni_tftpd_block(amni_tftpd_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_tftpd_close(amni_tftpd_ctx_t* ctx, uint32_t id);
uint32_t amni_tftpd_active(const amni_tftpd_ctx_t* ctx);
#endif
