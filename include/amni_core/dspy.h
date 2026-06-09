#ifndef AMNI_CORE_DSPY_H
#define AMNI_CORE_DSPY_H
#include <stdint.h>
#define AMNI_DSPY_MAX_PROGRAMS 8u
#define AMNI_DSPY_MAX_INPUTS 8u
typedef struct { uint32_t n_inputs; } amni_dspy_program_t;
typedef struct { amni_dspy_program_t programs[AMNI_DSPY_MAX_PROGRAMS]; uint32_t n_programs; uint32_t calls; uint32_t rejected_signature_mismatch; } amni_dspy_t;
void amni_dspy_init(amni_dspy_t*);
uint32_t amni_dspy_define(amni_dspy_t*, uint32_t);
uint32_t amni_dspy_call(amni_dspy_t*, uint32_t, uint32_t);
#endif
