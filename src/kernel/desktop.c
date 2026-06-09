#include <string.h>
#include "amni_core/desktop.h"

static void safe_strncpy(char* dst, const char* src, uint32_t max) {
    uint32_t i;
    for (i = 0; i < max - 1 && src[i]; i++) dst[i] = src[i];
    dst[i] = '\0';
}

void amni_desktop_init(amni_desktop_ctx_t* ctx, uint32_t width, uint32_t height) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->screen_width = width;
    ctx->screen_height = height;
    ctx->next_tray_id = 1;
    ctx->next_notify_id = 1;
    ctx->taskbar_visible = 1;

    /* Default theme */
    ctx->theme.accent_color = 0xFF0078D4u;    /* Windows blue */
    ctx->theme.bg_color = 0xFF1E1E1Eu;        /* dark bg */
    ctx->theme.text_color = 0xFFFFFFFFu;
    ctx->theme.selection_color = 0xFF264F78u;
    ctx->theme.border_color = 0xFF333333u;
    ctx->theme.font_scale = 100;
    ctx->theme.dark_mode = 1;
    ctx->theme.animations_enabled = 1;
}

/* --- System Tray --- */

uint32_t amni_tray_add(amni_desktop_ctx_t* ctx, uint32_t pid,
                       const char* tooltip, uint32_t icon_res) {
    if (!ctx || ctx->tray_count >= AMNI_DESKTOP_MAX_TRAY_ICONS) return 0;
    amni_tray_icon_t* t = &ctx->tray[ctx->tray_count++];
    memset(t, 0, sizeof(*t));
    t->id = ctx->next_tray_id++;
    t->owner_pid = pid;
    if (tooltip) safe_strncpy(t->tooltip, tooltip, AMNI_DESKTOP_MAX_NAME_LEN);
    t->icon_resource = icon_res;
    t->visible = 1;
    t->active = 1;
    return t->id;
}

int amni_tray_remove(amni_desktop_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->tray_count; i++) {
        if (ctx->tray[i].id == id && ctx->tray[i].active) {
            ctx->tray[i].active = 0;
            return 1;
        }
    }
    return 0;
}

int amni_tray_set_tooltip(amni_desktop_ctx_t* ctx, uint32_t id, const char* tooltip) {
    if (!ctx || !tooltip) return 0;
    for (uint32_t i = 0; i < ctx->tray_count; i++) {
        if (ctx->tray[i].id == id && ctx->tray[i].active) {
            safe_strncpy(ctx->tray[i].tooltip, tooltip, AMNI_DESKTOP_MAX_NAME_LEN);
            return 1;
        }
    }
    return 0;
}

int amni_tray_set_visible(amni_desktop_ctx_t* ctx, uint32_t id, uint8_t visible) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->tray_count; i++) {
        if (ctx->tray[i].id == id && ctx->tray[i].active) {
            ctx->tray[i].visible = visible;
            return 1;
        }
    }
    return 0;
}

/* --- Notifications --- */

uint32_t amni_notify(amni_desktop_ctx_t* ctx, uint32_t pid,
                     const char* title, const char* body,
                     amni_notify_priority_t priority, uint32_t timestamp) {
    if (!ctx || ctx->notify_count >= AMNI_DESKTOP_MAX_NOTIFICATIONS) return 0;
    amni_notification_t* n = &ctx->notifications[ctx->notify_count++];
    memset(n, 0, sizeof(*n));
    n->id = ctx->next_notify_id++;
    n->source_pid = pid;
    if (title) safe_strncpy(n->title, title, AMNI_DESKTOP_MAX_NAME_LEN);
    if (body) safe_strncpy(n->body, body, sizeof(n->body));
    n->priority = priority;
    n->timestamp = timestamp;
    n->active = 1;
    ctx->unread_count++;
    return n->id;
}

int amni_notify_dismiss(amni_desktop_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->notify_count; i++) {
        if (ctx->notifications[i].id == id && ctx->notifications[i].active) {
            if (!ctx->notifications[i].read && ctx->unread_count > 0)
                ctx->unread_count--;
            ctx->notifications[i].active = 0;
            return 1;
        }
    }
    return 0;
}

int amni_notify_read(amni_desktop_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->notify_count; i++) {
        if (ctx->notifications[i].id == id && ctx->notifications[i].active) {
            if (!ctx->notifications[i].read) {
                ctx->notifications[i].read = 1;
                if (ctx->unread_count > 0) ctx->unread_count--;
            }
            return 1;
        }
    }
    return 0;
}

uint32_t amni_notify_unread_count(const amni_desktop_ctx_t* ctx) {
    return ctx ? ctx->unread_count : 0;
}

/* --- Theme --- */

void amni_theme_set(amni_desktop_ctx_t* ctx, const amni_theme_t* theme) {
    if (ctx && theme) ctx->theme = *theme;
}

void amni_theme_set_dark_mode(amni_desktop_ctx_t* ctx, uint8_t enable) {
    if (!ctx) return;
    ctx->theme.dark_mode = enable;
    if (enable) {
        ctx->theme.bg_color = 0xFF1E1E1Eu;
        ctx->theme.text_color = 0xFFFFFFFFu;
    } else {
        ctx->theme.bg_color = 0xFFF0F0F0u;
        ctx->theme.text_color = 0xFF000000u;
    }
}

const amni_theme_t* amni_theme_get(const amni_desktop_ctx_t* ctx) {
    return ctx ? &ctx->theme : 0;
}

/* --- MIME --- */

int amni_mime_register(amni_desktop_ctx_t* ctx, const char* ext,
                       const char* mime_type, uint32_t handler_pid) {
    if (!ctx || !ext || !mime_type) return 0;
    /* Check for existing */
    for (uint32_t i = 0; i < ctx->mime_count; i++) {
        if (ctx->mime[i].active && strcmp(ctx->mime[i].extension, ext) == 0) {
            safe_strncpy(ctx->mime[i].mime_type, mime_type, sizeof(ctx->mime[i].mime_type));
            ctx->mime[i].handler_pid = handler_pid;
            return 1;
        }
    }
    if (ctx->mime_count >= AMNI_DESKTOP_MAX_MIME_ASSOC) return 0;
    amni_mime_assoc_t* m = &ctx->mime[ctx->mime_count++];
    safe_strncpy(m->extension, ext, sizeof(m->extension));
    safe_strncpy(m->mime_type, mime_type, sizeof(m->mime_type));
    m->handler_pid = handler_pid;
    m->active = 1;
    return 1;
}

int amni_mime_unregister(amni_desktop_ctx_t* ctx, const char* ext) {
    if (!ctx || !ext) return 0;
    for (uint32_t i = 0; i < ctx->mime_count; i++) {
        if (ctx->mime[i].active && strcmp(ctx->mime[i].extension, ext) == 0) {
            ctx->mime[i].active = 0;
            return 1;
        }
    }
    return 0;
}

const amni_mime_assoc_t* amni_mime_lookup(const amni_desktop_ctx_t* ctx, const char* ext) {
    if (!ctx || !ext) return 0;
    for (uint32_t i = 0; i < ctx->mime_count; i++) {
        if (ctx->mime[i].active && strcmp(ctx->mime[i].extension, ext) == 0)
            return &ctx->mime[i];
    }
    return 0;
}

/* --- Desktop state --- */

void amni_desktop_lock(amni_desktop_ctx_t* ctx) {
    if (ctx) ctx->desktop_locked = 1;
}

void amni_desktop_unlock(amni_desktop_ctx_t* ctx) {
    if (ctx) ctx->desktop_locked = 0;
}
