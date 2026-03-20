#ifndef IDT_H
#define IDT_H

#include "kernel.h"

/* Entrada de la IDT (8 bytes) */
typedef struct __attribute__((packed)) {
    uint16_t offset_lo;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_hi;
} idt_entry_t;

/* Puntero a la IDT para LIDT */
typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint32_t base;
} idt_ptr_t;

/* Registros guardados al entrar en un ISR */
typedef struct {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; /* pushad */
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;            /* guardados por CPU */
} registers_t;

void idt_init(void);
void isr_handler(registers_t *regs);
void isr_default_handler(void);

/* Declaraciones de ISR (implementadas en isr.asm) */
void isr_default(void);

#endif
