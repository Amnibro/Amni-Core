#ifndef AMNI_CORE_MODBUS_H
#define AMNI_CORE_MODBUS_H
#include <stdint.h>
#define AMNI_MODBUS_MAX_UNITS 16u
#define AMNI_MODBUS_COILS 256u
#define AMNI_MODBUS_HOLDING 256u
typedef struct { uint32_t unit_id; uint8_t coils[AMNI_MODBUS_COILS]; uint16_t holding[AMNI_MODBUS_HOLDING]; } amni_modbus_unit_t;
typedef struct { amni_modbus_unit_t units[AMNI_MODBUS_MAX_UNITS]; uint32_t n_units; uint32_t ops; uint32_t rejected_bad_scope; } amni_modbus_t;
void amni_modbus_init(amni_modbus_t*);
uint32_t amni_modbus_add_unit(amni_modbus_t*, uint32_t);
uint32_t amni_modbus_write_coil(amni_modbus_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_modbus_read_coil(amni_modbus_t*, uint32_t, uint32_t);
uint32_t amni_modbus_write_holding(amni_modbus_t*, uint32_t, uint32_t, uint16_t);
uint32_t amni_modbus_read_holding(amni_modbus_t*, uint32_t, uint32_t);
#endif
