#include <string.h>
#include "amni_core/package.h"
#include "amni_core/crypto.h"

/* ------------------------------------------------------------------ */
/*  Static helpers                                                     */
/* ------------------------------------------------------------------ */

static void pkg_strncpy(char* dst, const char* src, uint32_t max)
{
    uint32_t i;
    for (i = 0; i < max - 1 && src[i]; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

static amni_pkg_meta_t* pkg_find_repo(amni_pkg_ctx_t* ctx, const char* name)
{
    uint32_t i;
    for (i = 0; i < ctx->repo_count; i++) {
        if (strcmp(ctx->repo_index[i].name, name) == 0)
            return &ctx->repo_index[i];
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Public API                                                         */
/* ------------------------------------------------------------------ */

void amni_pkg_init(amni_pkg_ctx_t* ctx, const char* repo_url)
{
    memset(ctx, 0, sizeof(*ctx));
    pkg_strncpy(ctx->repo_url, repo_url, sizeof(ctx->repo_url));
}

int amni_pkg_fetch_index(amni_pkg_ctx_t* ctx)
{
    /*
     * In a real OS this would perform a network fetch from ctx->repo_url
     * and populate ctx->repo_index / ctx->repo_count.
     * For now we simulate success -- tests populate repo_index manually.
     */
    (void)ctx;
    return 1;
}

int amni_pkg_install(amni_pkg_ctx_t* ctx, const char* pkg_name)
{
    amni_pkg_meta_t* repo_meta;
    amni_pkg_entry_t* entry;

    /* Already installed? */
    if (amni_pkg_find_installed(ctx, pkg_name) != 0)
        return 0;

    /* Find in repo index */
    repo_meta = pkg_find_repo(ctx, pkg_name);
    if (!repo_meta)
        return 0;

    /* Check capacity */
    if (ctx->installed_count >= AMNI_PKG_MAX_INSTALLED)
        return 0;

    /* Add to installed list */
    entry = &ctx->installed[ctx->installed_count];
    memcpy(&entry->meta, repo_meta, sizeof(amni_pkg_meta_t));
    entry->state = AMNI_PKG_INSTALLED;
    entry->install_time = 1;  /* simulated timestamp */

    /* Build install path: /pkg/<name> */
    pkg_strncpy(entry->install_path, "/pkg/", sizeof(entry->install_path));
    {
        uint32_t prefix_len = (uint32_t)strlen(entry->install_path);
        pkg_strncpy(entry->install_path + prefix_len, pkg_name,
                    sizeof(entry->install_path) - prefix_len);
    }

    ctx->installed_count++;
    return 1;
}

int amni_pkg_remove(amni_pkg_ctx_t* ctx, const char* pkg_name)
{
    uint32_t i;

    for (i = 0; i < ctx->installed_count; i++) {
        if (strcmp(ctx->installed[i].meta.name, pkg_name) == 0) {
            /* Shift remaining entries down */
            uint32_t remaining = ctx->installed_count - i - 1;
            if (remaining > 0) {
                memmove(&ctx->installed[i], &ctx->installed[i + 1],
                        remaining * sizeof(amni_pkg_entry_t));
            }
            ctx->installed_count--;
            return 1;
        }
    }
    return 0;
}

int amni_pkg_update(amni_pkg_ctx_t* ctx, const char* pkg_name)
{
    amni_pkg_entry_t* installed;
    amni_pkg_meta_t* repo_meta;

    installed = amni_pkg_find_installed(ctx, pkg_name);
    if (!installed)
        return 0;

    repo_meta = pkg_find_repo(ctx, pkg_name);
    if (!repo_meta)
        return 0;

    /* Only update if versions differ */
    if (strcmp(installed->meta.version, repo_meta->version) != 0) {
        memcpy(&installed->meta, repo_meta, sizeof(amni_pkg_meta_t));
        installed->state = AMNI_PKG_INSTALLED;
    }

    return 1;
}

int amni_pkg_resolve_deps(amni_pkg_ctx_t* ctx, const char* pkg_name,
                          char out_deps[][AMNI_PKG_NAME_LEN],
                          uint32_t* out_dep_count)
{
    amni_pkg_meta_t* meta;
    uint32_t i;

    meta = pkg_find_repo(ctx, pkg_name);
    if (!meta) {
        *out_dep_count = 0;
        return 0;
    }

    for (i = 0; i < meta->dep_count && i < AMNI_PKG_MAX_DEPS; i++) {
        pkg_strncpy(out_deps[i], meta->deps[i], AMNI_PKG_NAME_LEN);
    }
    *out_dep_count = meta->dep_count;
    return 1;
}

amni_pkg_entry_t* amni_pkg_find_installed(amni_pkg_ctx_t* ctx,
                                          const char* pkg_name)
{
    uint32_t i;
    for (i = 0; i < ctx->installed_count; i++) {
        if (strcmp(ctx->installed[i].meta.name, pkg_name) == 0)
            return &ctx->installed[i];
    }
    return 0;
}

int amni_pkg_verify(const amni_pkg_meta_t* meta,
                    const uint8_t* data, uint32_t data_len)
{
    uint8_t digest[AMNI_SHA256_DIGEST_SIZE];

    amni_sha256(data, data_len, digest);
    if (memcmp(digest, meta->hash, AMNI_SHA256_DIGEST_SIZE) == 0)
        return 1;
    return 0;
}
