#ifndef AMNI_CORE_POSTGRES_XID_H
#define AMNI_CORE_POSTGRES_XID_H
#include <stdint.h>
#define AMNI_PGX_WRAP_LIMIT 0xFFFFFFFFu
typedef struct { uint32_t next_xid; uint32_t issued; uint32_t rejected_xid_wraparound; } amni_pgx_t;
void amni_pgx_init(amni_pgx_t*, uint32_t);
uint32_t amni_pgx_issue(amni_pgx_t*);
#endif
