#ifndef AMNI_CORE_MATRIX_H
#define AMNI_CORE_MATRIX_H
#include <stdint.h>
#define AMNI_MATRIX_MAX_ROOMS 16u
#define AMNI_MATRIX_MAX_MEMBERS 32u
#define AMNI_MATRIX_MAX_EVENTS 32u
typedef struct { uint32_t user_id; } amni_matrix_member_t;
typedef struct { uint32_t sender; uint32_t type; } amni_matrix_event_t;
typedef struct { char name[64]; amni_matrix_member_t members[AMNI_MATRIX_MAX_MEMBERS]; uint32_t n_members; amni_matrix_event_t events[AMNI_MATRIX_MAX_EVENTS]; uint32_t n_events; } amni_matrix_room_t;
typedef struct { amni_matrix_room_t rooms[AMNI_MATRIX_MAX_ROOMS]; uint32_t n_rooms; uint32_t events_total; uint32_t rejected_not_member; } amni_matrix_t;
void amni_matrix_init(amni_matrix_t*);
uint32_t amni_matrix_create_room(amni_matrix_t*, const char*);
uint32_t amni_matrix_join(amni_matrix_t*, uint32_t, uint32_t);
uint32_t amni_matrix_send_event(amni_matrix_t*, uint32_t, uint32_t, uint32_t);
#endif
