#include <string.h>
#include "amni_core/acpi.h"

void amni_acpi_init(amni_acpi_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->sleep_state = AMNI_ACPI_S0;
    ctx->thermal.temp_critical = 105000;  /* 105°C */
    ctx->thermal.temp_passive = 85000;    /* 85°C */
    ctx->battery.capacity_full = 50000;   /* 50 Wh */
}

int amni_acpi_add_table(amni_acpi_ctx_t* ctx, const char sig[4],
                        uint32_t length, uint8_t revision) {
    if (!ctx || ctx->table_count >= AMNI_ACPI_MAX_TABLES) return 0;
    amni_acpi_table_t* t = &ctx->tables[ctx->table_count++];
    memcpy(t->signature, sig, 4);
    t->length = length;
    t->revision = revision;
    t->checksum = 0;
    return 1;
}

int amni_acpi_find_table(const amni_acpi_ctx_t* ctx, const char sig[4]) {
    if (!ctx) return -1;
    for (uint32_t i = 0; i < ctx->table_count; i++) {
        if (memcmp(ctx->tables[i].signature, sig, 4) == 0)
            return (int)i;
    }
    return -1;
}

int amni_acpi_set_fadt(amni_acpi_ctx_t* ctx, const amni_acpi_fadt_t* fadt) {
    if (!ctx || !fadt) return 0;
    ctx->fadt = *fadt;
    ctx->fadt_valid = 1;
    return 1;
}

int amni_acpi_add_device(amni_acpi_ctx_t* ctx, const char* name, uint32_t hid) {
    if (!ctx || !name || ctx->device_count >= AMNI_ACPI_MAX_DEVICES) return 0;
    amni_acpi_device_t* d = &ctx->devices[ctx->device_count++];
    memset(d, 0, sizeof(*d));
    uint32_t i;
    for (i = 0; i < 7 && name[i]; i++) d->name[i] = name[i];
    d->name[i] = '\0';
    d->hid = hid;
    d->power_state = AMNI_ACPI_D0;
    d->present = 1;
    d->enabled = 1;
    return 1;
}

int amni_acpi_set_device_power(amni_acpi_ctx_t* ctx, const char* name,
                               amni_acpi_dev_power_t state) {
    if (!ctx || !name) return 0;
    amni_acpi_device_t* d = amni_acpi_find_device(ctx, name);
    if (!d) return 0;
    d->power_state = state;
    return 1;
}

amni_acpi_device_t* amni_acpi_find_device(amni_acpi_ctx_t* ctx, const char* name) {
    if (!ctx || !name) return 0;
    for (uint32_t i = 0; i < ctx->device_count; i++) {
        if (strcmp(ctx->devices[i].name, name) == 0 && ctx->devices[i].present)
            return &ctx->devices[i];
    }
    return 0;
}

int amni_acpi_sleep(amni_acpi_ctx_t* ctx, amni_acpi_sleep_t state) {
    if (!ctx) return 0;
    if (state < AMNI_ACPI_S0 || state > AMNI_ACPI_S5) return 0;
    if (ctx->sleep_state == state) return 0;

    /* Transition to sleep state */
    if (state >= AMNI_ACPI_S3) {
        /* Power down all devices to D3 for deep sleep */
        for (uint32_t i = 0; i < ctx->device_count; i++) {
            if (ctx->devices[i].enabled)
                ctx->devices[i].power_state = AMNI_ACPI_D3;
        }
    }
    ctx->sleep_state = state;
    return 1;
}

int amni_acpi_wake(amni_acpi_ctx_t* ctx) {
    if (!ctx || ctx->sleep_state == AMNI_ACPI_S0) return 0;
    /* Restore devices to D0 */
    for (uint32_t i = 0; i < ctx->device_count; i++) {
        if (ctx->devices[i].enabled)
            ctx->devices[i].power_state = AMNI_ACPI_D0;
    }
    ctx->sleep_state = AMNI_ACPI_S0;
    return 1;
}

amni_acpi_sleep_t amni_acpi_get_sleep_state(const amni_acpi_ctx_t* ctx) {
    return ctx ? ctx->sleep_state : AMNI_ACPI_S0;
}

void amni_acpi_update_thermal(amni_acpi_ctx_t* ctx, uint32_t temp_mC) {
    if (!ctx) return;
    ctx->thermal.temp_current = temp_mC;
    ctx->thermal.throttling = (temp_mC >= ctx->thermal.temp_passive) ? 1 : 0;
}

int amni_acpi_is_throttling(const amni_acpi_ctx_t* ctx) {
    return ctx ? ctx->thermal.throttling : 0;
}

void amni_acpi_update_battery(amni_acpi_ctx_t* ctx, uint32_t capacity_now,
                              uint32_t voltage, uint32_t rate, uint8_t charging) {
    if (!ctx) return;
    ctx->battery.capacity_now = capacity_now;
    ctx->battery.voltage = voltage;
    ctx->battery.rate = rate;
    ctx->battery.charging = charging;
    ctx->battery.present = 1;
    if (ctx->battery.capacity_full > 0)
        ctx->battery.percent = (uint8_t)((uint64_t)capacity_now * 100 / ctx->battery.capacity_full);
}

uint32_t amni_acpi_pm_timer_read(amni_acpi_ctx_t* ctx) {
    if (!ctx) return 0;
    /* Simulate PM timer tick (3.579545 MHz, 24-bit counter) */
    ctx->pm_timer_ticks = (ctx->pm_timer_ticks + 3580) & 0x00FFFFFFu;
    return ctx->pm_timer_ticks;
}
