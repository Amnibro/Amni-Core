#ifndef AMNI_CORE_PACKAGE_H
#define AMNI_CORE_PACKAGE_H
#include <stdint.h>

#define AMNI_PKG_NAME_LEN       64u
#define AMNI_PKG_VER_LEN        32u
#define AMNI_PKG_MAX_DEPS       16u
#define AMNI_PKG_MAX_INSTALLED 256u
#define AMNI_PKG_MAX_REPO      512u
#define AMNI_PKG_MAGIC    0x414D5049u  /* "AMPI" */

typedef struct {
    char name[AMNI_PKG_NAME_LEN];
    char version[AMNI_PKG_VER_LEN];
    char deps[AMNI_PKG_MAX_DEPS][AMNI_PKG_NAME_LEN];
    uint32_t dep_count;
    uint32_t compressed_size;
    uint32_t installed_size;
    uint8_t  hash[32];          /* SHA-256 of package content */
    uint8_t  signature[64];     /* Ed25519 signature */
} amni_pkg_meta_t;

typedef enum {
    AMNI_PKG_AVAILABLE = 0,
    AMNI_PKG_INSTALLED,
    AMNI_PKG_NEEDS_UPDATE,
    AMNI_PKG_BROKEN
} amni_pkg_state_t;

typedef struct {
    amni_pkg_meta_t meta;
    amni_pkg_state_t state;
    uint64_t install_time;
    char install_path[128];
} amni_pkg_entry_t;

typedef struct {
    amni_pkg_entry_t installed[AMNI_PKG_MAX_INSTALLED];
    amni_pkg_meta_t  repo_index[AMNI_PKG_MAX_REPO];
    uint32_t installed_count;
    uint32_t repo_count;
    char repo_url[256];
} amni_pkg_ctx_t;

void amni_pkg_init(amni_pkg_ctx_t* ctx, const char* repo_url);
int amni_pkg_fetch_index(amni_pkg_ctx_t* ctx);
int amni_pkg_install(amni_pkg_ctx_t* ctx, const char* pkg_name);
int amni_pkg_remove(amni_pkg_ctx_t* ctx, const char* pkg_name);
int amni_pkg_update(amni_pkg_ctx_t* ctx, const char* pkg_name);
int amni_pkg_resolve_deps(amni_pkg_ctx_t* ctx, const char* pkg_name,
                          char out_deps[][AMNI_PKG_NAME_LEN], uint32_t* out_dep_count);
amni_pkg_entry_t* amni_pkg_find_installed(amni_pkg_ctx_t* ctx, const char* pkg_name);
int amni_pkg_verify(const amni_pkg_meta_t* meta, const uint8_t* data, uint32_t data_len);

#endif
