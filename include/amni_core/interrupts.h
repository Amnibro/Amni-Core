#ifndef AMNI_INTERRUPTS_H
#define AMNI_INTERRUPTS_H
#include<stdint.h>
#define AMNI_MAX_INTERRUPTS 256
typedef void(*amni_isr_t)(uint32_t,void*);
typedef struct{amni_isr_t hndlr;void*ctx;uint8_t en;}amni_idt_ent_t;
void amni_intr_init(void);
int amni_intr_register(uint32_t irq,amni_isr_t hndlr,void*ctx);
int amni_intr_enable(uint32_t irq);
int amni_intr_disable(uint32_t irq);
void amni_intr_dispatch(uint32_t irq);
#endif