#ifndef AMNI_CORE_RTC_H
#define AMNI_CORE_RTC_H
#include <stdint.h>
#define AMNI_RTC_PORT_ADDR 0x70u
#define AMNI_RTC_PORT_DATA 0x71u
#define AMNI_RTC_REG_SECONDS 0x00u
#define AMNI_RTC_REG_MINUTES 0x02u
#define AMNI_RTC_REG_HOURS   0x04u
#define AMNI_RTC_REG_DOW     0x06u
#define AMNI_RTC_REG_DOM     0x07u
#define AMNI_RTC_REG_MONTH   0x08u
#define AMNI_RTC_REG_YEAR    0x09u
#define AMNI_RTC_REG_CENTURY 0x32u
#define AMNI_RTC_REG_STATUS_A 0x0Au
#define AMNI_RTC_REG_STATUS_B 0x0Bu
#define AMNI_RTC_STATUS_A_UIP 0x80u
#define AMNI_RTC_STATUS_B_24H 0x02u
#define AMNI_RTC_STATUS_B_BIN 0x04u
typedef struct{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t dow;
}amni_rtc_time_t;
typedef uint8_t(*amni_rtc_read_fn)(uint8_t reg, void* priv);
typedef struct{
    amni_rtc_read_fn read;
    void* priv;
    uint8_t century_reg;
    uint8_t have_century;
    uint64_t reads;
    uint64_t uip_retries;
    uint64_t errors;
}amni_rtc_ctx_t;
void amni_rtc_init(amni_rtc_ctx_t* ctx, amni_rtc_read_fn read, void* priv);
void amni_rtc_set_century_reg(amni_rtc_ctx_t* ctx, uint8_t reg);
uint8_t amni_rtc_bcd_to_bin(uint8_t v);
int amni_rtc_read(amni_rtc_ctx_t* ctx, amni_rtc_time_t* out);
uint64_t amni_rtc_to_epoch_ms(const amni_rtc_time_t* t);
#endif
