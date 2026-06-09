#include"amni_core/interrupts.h"
#include<stddef.h>
static amni_idt_ent_t g_idt[AMNI_MAX_INTERRUPTS];
void amni_intr_init(void){for(int i=0;i<AMNI_MAX_INTERRUPTS;i++){g_idt[i].hndlr=NULL;g_idt[i].ctx=NULL;g_idt[i].en=0;}}
int amni_intr_register(uint32_t irq,amni_isr_t hndlr,void*ctx){return(irq>=AMNI_MAX_INTERRUPTS)?-1:(g_idt[irq].hndlr=hndlr,g_idt[irq].ctx=ctx,0);}
int amni_intr_enable(uint32_t irq){return(irq>=AMNI_MAX_INTERRUPTS||!g_idt[irq].hndlr)?-1:(g_idt[irq].en=1,0);}
int amni_intr_disable(uint32_t irq){return(irq>=AMNI_MAX_INTERRUPTS)?-1:(g_idt[irq].en=0,0);}
void amni_intr_dispatch(uint32_t irq){(irq<AMNI_MAX_INTERRUPTS&&g_idt[irq].en&&g_idt[irq].hndlr)?g_idt[irq].hndlr(irq,g_idt[irq].ctx):(void)0;}