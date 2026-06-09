#ifndef AMNI_CORE_AVRCP_H
#define AMNI_CORE_AVRCP_H
#include <stdint.h>
#include "amni_core/bluetooth.h"
#define AMNI_AVRCP_CONTROLLERS_MAX 4u
#define AMNI_AVRCP_OP_PLAY 0x44u
#define AMNI_AVRCP_OP_PAUSE 0x46u
#define AMNI_AVRCP_OP_STOP 0x45u
#define AMNI_AVRCP_OP_NEXT 0x4Bu
#define AMNI_AVRCP_OP_PREV 0x4Cu
#define AMNI_AVRCP_OP_VOL_UP 0x41u
#define AMNI_AVRCP_OP_VOL_DOWN 0x42u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint8_t addr[AMNI_BT_ADDR_BYTES];
    uint32_t volume;
    uint64_t commands_received;
}amni_avrcp_controller_t;
typedef struct{
    amni_avrcp_controller_t controllers[AMNI_AVRCP_CONTROLLERS_MAX];
    uint32_t next_id;
    uint64_t rejected_unpaired;
    uint64_t rejected_unknown_op;
    uint64_t rejected_volume;
}amni_avrcp_ctx_t;
void amni_avrcp_init(amni_avrcp_ctx_t* ctx);
uint32_t amni_avrcp_attach(amni_avrcp_ctx_t* ctx, const amni_bt_ctx_t* bt, const uint8_t addr[6]);
int amni_avrcp_passthrough(amni_avrcp_ctx_t* ctx, uint32_t id, uint8_t opcode);
int amni_avrcp_set_volume(amni_avrcp_ctx_t* ctx, uint32_t id, uint32_t volume);
int amni_avrcp_detach(amni_avrcp_ctx_t* ctx, uint32_t id);
amni_avrcp_controller_t* amni_avrcp_find(amni_avrcp_ctx_t* ctx, uint32_t id);
#endif
