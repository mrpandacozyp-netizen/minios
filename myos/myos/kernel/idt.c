/* ============================================================
 * MiniOS - IDT (Interrupt Descriptor Table)
 * Configura las 256 entradas de interrupciones x86
 * ============================================================ */

#include "idt.h"
#include "kernel.h"
#include "vga.h"

/* Tabla IDT: 256 entradas */
static idt_entry_t idt[256];
static idt_ptr_t   idt_ptr;

/* Declarar los ISR de la CPU (implementados en isr.asm) */
extern void isr0(void);  /* Division by zero */
extern void isr1(void);  /* Debug */
extern void isr2(void);  /* NMI */
extern void isr3(void);  /* Breakpoint */
extern void isr4(void);  /* Overflow */
extern void isr5(void);  /* Bound range exceeded */
extern void isr6(void);  /* Invalid opcode */
extern void isr7(void);  /* Device not available */
extern void isr8(void);  /* Double fault */
extern void isr13(void); /* General protection fault */
extern void isr14(void); /* Page fault */

/* IRQs del PIC (hardware) */
extern void irq0(void);  /* Timer PIT */
extern void irq1(void);  /* Teclado */

/* Establecer una entrada en la IDT */
static void idt_set_gate(uint8_t n, uint32_t handler, uint16_t sel, uint8_t flags) {
    idt[n].offset_lo = handler & 0xFFFF;
    idt[n].offset_hi = (handler >> 16) & 0xFFFF;
    idt[n].selector  = sel;
    idt[n].zero      = 0;
    idt[n].type_attr = flags;
}

/* Remap del PIC 8259 */
static void pic_remap(void) {
    /* Inicialización en cascada */
    outb(0x20, 0x11); io_wait();
    outb(0xA0, 0x11); io_wait();
    /* Vectores base: IRQ0-7 = INT 32-39, IRQ8-15 = INT 40-47 */
    outb(0x21, 0x20); io_wait();
    outb(0xA1, 0x28); io_wait();
    /* Configurar cascada */
    outb(0x21, 0x04); io_wait();
    outb(0xA1, 0x02); io_wait();
    /* Modo 8086 */
    outb(0x21, 0x01); io_wait();
    outb(0xA1, 0x01); io_wait();
    /* Desmascarar IRQ0 (timer) e IRQ1 (teclado) */
    outb(0x21, 0xFC);
    outb(0xA1, 0xFF);
}

/* Inicializar la IDT */
void idt_init(void) {
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base  = (uint32_t)&idt;

    /* Limpiar tabla */
    for (int i = 0; i < 256; i++)
        idt_set_gate(i, (uint32_t)isr_default, 0x08, 0x8E);

    /* Excepciones de la CPU (INT 0-14) */
    idt_set_gate(0,  (uint32_t)isr0,  0x08, 0x8E);
    idt_set_gate(1,  (uint32_t)isr1,  0x08, 0x8E);
    idt_set_gate(2,  (uint32_t)isr2,  0x08, 0x8E);
    idt_set_gate(3,  (uint32_t)isr3,  0x08, 0x8E);
    idt_set_gate(4,  (uint32_t)isr4,  0x08, 0x8E);
    idt_set_gate(5,  (uint32_t)isr5,  0x08, 0x8E);
    idt_set_gate(6,  (uint32_t)isr6,  0x08, 0x8E);
    idt_set_gate(7,  (uint32_t)isr7,  0x08, 0x8E);
    idt_set_gate(8,  (uint32_t)isr8,  0x08, 0x8E);
    idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E);

    /* Remap PIC y configurar IRQs */
    pic_remap();
    idt_set_gate(32, (uint32_t)irq0, 0x08, 0x8E); /* Timer */
    idt_set_gate(33, (uint32_t)irq1, 0x08, 0x8E); /* Teclado */

    /* Cargar la IDT */
    asm volatile("lidt %0" : : "m"(idt_ptr));
    sti();
}

/* Manejador de excepciones */
static const char *exception_messages[] = {
    "Division por cero",
    "Debug",
    "Interrupcion no enmascarable",
    "Breakpoint",
    "Overflow",
    "Bound range exceeded",
    "Opcode invalido",
    "Dispositivo no disponible",
    "Double fault",
    "Reservado",
    "TSS invalido",
    "Segmento no presente",
    "Fallo de segmento de pila",
    "Fallo de proteccion general",
    "Fallo de pagina"
};

void isr_handler(registers_t *regs) {
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    vga_print("\n\n *** EXCEPCION DEL SISTEMA *** \n");
    vga_print(" INT ");
    vga_print_int(regs->int_no);
    vga_print(": ");
    if (regs->int_no < 15)
        vga_print(exception_messages[regs->int_no]);
    else
        vga_print("Excepcion desconocida");
    vga_print("\n EIP=");
    vga_print_hex(regs->eip);
    vga_print("  CS=");
    vga_print_hex(regs->cs);
    vga_print("  EFLAGS=");
    vga_print_hex(regs->eflags);
    vga_print("\n Sistema detenido.\n");
    cli();
    while(1) asm volatile("hlt");
}

/* Manejador por defecto (no hace nada) */
void isr_default_handler(void) {}
