#include "amni_core/modbus.h"
void amni_modbus_init(amni_modbus_t* m){ m->n_units=0u; m->ops=0u; m->rejected_bad_scope=0u; }
uint32_t amni_modbus_add_unit(amni_modbus_t* m, uint32_t unit_id){
  if(m->n_units>=AMNI_MODBUS_MAX_UNITS) return 0u;
  amni_modbus_unit_t* u=&m->units[m->n_units++]; u->unit_id=unit_id;
  for(uint32_t i=0u;i<AMNI_MODBUS_COILS;++i) u->coils[i]=0u;
  for(uint32_t i=0u;i<AMNI_MODBUS_HOLDING;++i) u->holding[i]=0u;
  return 1u;
}
static amni_modbus_unit_t* ammb_find(amni_modbus_t* m, uint32_t uid){
  for(uint32_t i=0u;i<m->n_units;++i) if(m->units[i].unit_id==uid) return &m->units[i];
  return 0;
}
uint32_t amni_modbus_write_coil(amni_modbus_t* m, uint32_t uid, uint32_t addr, uint32_t val){
  amni_modbus_unit_t* u=ammb_find(m,uid); if(!u){ ++m->rejected_bad_scope; return 0u; }
  if(addr>=AMNI_MODBUS_COILS){ ++m->rejected_bad_scope; return 0u; }
  u->coils[addr]=val?1u:0u; ++m->ops; return 1u;
}
uint32_t amni_modbus_read_coil(amni_modbus_t* m, uint32_t uid, uint32_t addr){
  amni_modbus_unit_t* u=ammb_find(m,uid); if(!u){ ++m->rejected_bad_scope; return 2u; }
  if(addr>=AMNI_MODBUS_COILS){ ++m->rejected_bad_scope; return 2u; }
  ++m->ops; return u->coils[addr];
}
uint32_t amni_modbus_write_holding(amni_modbus_t* m, uint32_t uid, uint32_t addr, uint16_t val){
  amni_modbus_unit_t* u=ammb_find(m,uid); if(!u){ ++m->rejected_bad_scope; return 0u; }
  if(addr>=AMNI_MODBUS_HOLDING){ ++m->rejected_bad_scope; return 0u; }
  u->holding[addr]=val; ++m->ops; return 1u;
}
uint32_t amni_modbus_read_holding(amni_modbus_t* m, uint32_t uid, uint32_t addr){
  amni_modbus_unit_t* u=ammb_find(m,uid); if(!u){ ++m->rejected_bad_scope; return 0xFFFFFFFFu; }
  if(addr>=AMNI_MODBUS_HOLDING){ ++m->rejected_bad_scope; return 0xFFFFFFFFu; }
  ++m->ops; return u->holding[addr];
}
