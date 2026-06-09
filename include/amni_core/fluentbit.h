#ifndef AMNI_CORE_FLUENTBIT_H
#define AMNI_CORE_FLUENTBIT_H
#include <stdint.h>
#define AMNI_FB_MAX_PARSERS 8u
#define AMNI_FB_MAX_EVENTS 32u
typedef struct { uint32_t tag; uint32_t parser_id; } amni_fb_parser_t;
typedef struct { amni_fb_parser_t parsers[AMNI_FB_MAX_PARSERS]; uint32_t n_parsers; uint32_t parsed; uint32_t rejected_parser_mismatch; } amni_fb_t;
void amni_fb_init(amni_fb_t*);
uint32_t amni_fb_register_parser(amni_fb_t*, uint32_t, uint32_t);
uint32_t amni_fb_parse(amni_fb_t*, uint32_t, uint32_t);
#endif
