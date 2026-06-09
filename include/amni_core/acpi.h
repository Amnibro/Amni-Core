#ifndef AMNI_CORE_ACPI_H
#define AMNI_CORE_ACPI_H
#include <stdint.h>

#define AMNI_ACPI_MAX_TABLES    16u
#define AMNI_ACPI_MAX_DEVICES   32u

/* Sleep states */
typedef enum {
    AMNI_ACPI_S0 = 0,  /* Working */
    AMNI_ACPI_S1,       /* Power on suspend (CPU stops, RAM refreshed) */
    AMNI_ACPI_S2,       /* CPU off, RAM refreshed */
    AMNI_ACPI_S3,       /* Suspend to RAM */
    AMNI_ACPI_S4,       /* Suspend to disk (hibernate) */
    AMNI_ACPI_S5        /* Soft off */
} amni_acpi_sleep_t;

/* Device power states */
typedef enum {
    AMNI_ACPI_D0 = 0,  /* Fully on */
    AMNI_ACPI_D1,       /* Light sleep */
    AMNI_ACPI_D2,       /* Deeper sleep */
    AMNI_ACPI_D3        /* Off */
} amni_acpi_dev_power_t;

/* ACPI table header (simplified) */
typedef struct {
    char signature[4];
    uint32_t length;
    uint8_t  revision;
    uint8_t  checksum;
    uint32_t oem_id;
} amni_acpi_table_t;

/* FADT fields (simplified) */
typedef struct {
    uint32_t pm1a_ctrl;
    uint32_t pm1b_ctrl;
    uint32_t pm_timer;
    uint16_t slp_typa_s3;   /* SLP_TYPa value for S3 */
    uint16_t slp_typa_s5;   /* SLP_TYPa value for S5 */
    uint32_t pm_timer_freq;  /* 3.579545 MHz standard */
    uint8_t  century;
    uint8_t  boot_flags;
} amni_acpi_fadt_t;

/* ACPI device */
typedef struct {
    char name[8];
    uint32_t hid;            /* hardware ID */
    amni_acpi_dev_power_t power_state;
    uint8_t  present;
    uint8_t  enabled;
} amni_acpi_device_t;

/* Thermal zone */
typedef struct {
    uint32_t temp_current;   /* millidegrees Celsius */
    uint32_t temp_critical;
    uint32_t temp_passive;
    uint8_t  throttling;
} amni_acpi_thermal_t;

/* Battery */
typedef struct {
    uint32_t capacity_full;  /* mWh */
    uint32_t capacity_now;
    uint32_t voltage;        /* mV */
    uint32_t rate;           /* mW discharge/charge rate */
    uint8_t  present;
    uint8_t  charging;
    uint8_t  percent;
} amni_acpi_battery_t;

/* ACPI context */
typedef struct {
    amni_acpi_table_t tables[AMNI_ACPI_MAX_TABLES];
    uint32_t table_count;
    amni_acpi_fadt_t fadt;
    uint8_t  fadt_valid;

    amni_acpi_device_t devices[AMNI_ACPI_MAX_DEVICES];
    uint32_t device_count;

    amni_acpi_sleep_t sleep_state;
    amni_acpi_thermal_t thermal;
    amni_acpi_battery_t battery;

    uint32_t pm_timer_ticks;
    uint8_t  sci_enabled;
} amni_acpi_ctx_t;

void amni_acpi_init(amni_acpi_ctx_t* ctx);

/* Table management */
int amni_acpi_add_table(amni_acpi_ctx_t* ctx, const char sig[4],
                        uint32_t length, uint8_t revision);
int amni_acpi_find_table(const amni_acpi_ctx_t* ctx, const char sig[4]);
int amni_acpi_set_fadt(amni_acpi_ctx_t* ctx, const amni_acpi_fadt_t* fadt);

/* Device management */
int amni_acpi_add_device(amni_acpi_ctx_t* ctx, const char* name, uint32_t hid);
int amni_acpi_set_device_power(amni_acpi_ctx_t* ctx, const char* name,
                               amni_acpi_dev_power_t state);
amni_acpi_device_t* amni_acpi_find_device(amni_acpi_ctx_t* ctx, const char* name);

/* Sleep states */
int amni_acpi_sleep(amni_acpi_ctx_t* ctx, amni_acpi_sleep_t state);
int amni_acpi_wake(amni_acpi_ctx_t* ctx);
amni_acpi_sleep_t amni_acpi_get_sleep_state(const amni_acpi_ctx_t* ctx);

/* Thermal */
void amni_acpi_update_thermal(amni_acpi_ctx_t* ctx, uint32_t temp_mC);
int amni_acpi_is_throttling(const amni_acpi_ctx_t* ctx);

/* Battery */
void amni_acpi_update_battery(amni_acpi_ctx_t* ctx, uint32_t capacity_now,
                              uint32_t voltage, uint32_t rate, uint8_t charging);

/* PM timer */
uint32_t amni_acpi_pm_timer_read(amni_acpi_ctx_t* ctx);

#endif
