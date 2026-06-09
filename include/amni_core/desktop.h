#ifndef AMNI_CORE_DESKTOP_H
#define AMNI_CORE_DESKTOP_H
#include <stdint.h>

#define AMNI_DESKTOP_MAX_TRAY_ICONS     8u
#define AMNI_DESKTOP_MAX_NOTIFICATIONS 32u
#define AMNI_DESKTOP_MAX_MIME_ASSOC    64u
#define AMNI_DESKTOP_MAX_NAME_LEN      64u

/* Notification priority */
typedef enum {
    AMNI_NOTIFY_LOW = 0,
    AMNI_NOTIFY_NORMAL,
    AMNI_NOTIFY_HIGH,
    AMNI_NOTIFY_URGENT
} amni_notify_priority_t;

/* System tray icon */
typedef struct {
    uint32_t id;
    uint32_t owner_pid;
    char tooltip[AMNI_DESKTOP_MAX_NAME_LEN];
    uint32_t icon_resource;  /* VRAM offset to icon data */
    uint8_t  visible;
    uint8_t  active;
} amni_tray_icon_t;

/* Notification */
typedef struct {
    uint32_t id;
    uint32_t source_pid;
    char title[AMNI_DESKTOP_MAX_NAME_LEN];
    char body[128];
    amni_notify_priority_t priority;
    uint32_t timestamp;
    uint8_t  read;
    uint8_t  active;
} amni_notification_t;

/* Theme */
typedef struct {
    uint32_t accent_color;      /* ARGB */
    uint32_t bg_color;
    uint32_t text_color;
    uint32_t selection_color;
    uint32_t border_color;
    uint8_t  font_scale;        /* percent, 100 = normal */
    uint8_t  dark_mode;
    uint8_t  high_contrast;
    uint8_t  animations_enabled;
} amni_theme_t;

/* MIME association */
typedef struct {
    char extension[16];
    char mime_type[48];
    uint32_t handler_pid;   /* default app PID */
    uint8_t  active;
} amni_mime_assoc_t;

/* Desktop context */
typedef struct {
    amni_tray_icon_t tray[AMNI_DESKTOP_MAX_TRAY_ICONS];
    uint32_t tray_count;
    uint32_t next_tray_id;

    amni_notification_t notifications[AMNI_DESKTOP_MAX_NOTIFICATIONS];
    uint32_t notify_count;
    uint32_t next_notify_id;
    uint32_t unread_count;

    amni_theme_t theme;

    amni_mime_assoc_t mime[AMNI_DESKTOP_MAX_MIME_ASSOC];
    uint32_t mime_count;

    uint32_t screen_width;
    uint32_t screen_height;
    uint8_t  taskbar_visible;
    uint8_t  desktop_locked;
} amni_desktop_ctx_t;

void amni_desktop_init(amni_desktop_ctx_t* ctx, uint32_t width, uint32_t height);

/* System tray */
uint32_t amni_tray_add(amni_desktop_ctx_t* ctx, uint32_t pid,
                       const char* tooltip, uint32_t icon_res);
int amni_tray_remove(amni_desktop_ctx_t* ctx, uint32_t id);
int amni_tray_set_tooltip(amni_desktop_ctx_t* ctx, uint32_t id, const char* tooltip);
int amni_tray_set_visible(amni_desktop_ctx_t* ctx, uint32_t id, uint8_t visible);

/* Notifications */
uint32_t amni_notify(amni_desktop_ctx_t* ctx, uint32_t pid,
                     const char* title, const char* body,
                     amni_notify_priority_t priority, uint32_t timestamp);
int amni_notify_dismiss(amni_desktop_ctx_t* ctx, uint32_t id);
int amni_notify_read(amni_desktop_ctx_t* ctx, uint32_t id);
uint32_t amni_notify_unread_count(const amni_desktop_ctx_t* ctx);

/* Theme */
void amni_theme_set(amni_desktop_ctx_t* ctx, const amni_theme_t* theme);
void amni_theme_set_dark_mode(amni_desktop_ctx_t* ctx, uint8_t enable);
const amni_theme_t* amni_theme_get(const amni_desktop_ctx_t* ctx);

/* MIME associations */
int amni_mime_register(amni_desktop_ctx_t* ctx, const char* ext,
                       const char* mime_type, uint32_t handler_pid);
int amni_mime_unregister(amni_desktop_ctx_t* ctx, const char* ext);
const amni_mime_assoc_t* amni_mime_lookup(const amni_desktop_ctx_t* ctx, const char* ext);

/* Desktop state */
void amni_desktop_lock(amni_desktop_ctx_t* ctx);
void amni_desktop_unlock(amni_desktop_ctx_t* ctx);

#endif
