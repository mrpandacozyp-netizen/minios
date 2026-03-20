#ifndef KERNEL_H
#define KERNEL_H

/* Tipos básicos (sin stdlib) */
typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;
typedef signed   int   int32_t;
typedef unsigned int   size_t;

#define NULL ((void*)0)
#define TRUE  1
#define FALSE 0

/* Puerto I/O */
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void io_wait(void) {
    outb(0x80, 0);
}

/* Habilitar/deshabilitar interrupciones */
static inline void sti(void) { asm volatile("sti"); }
static inline void cli(void) { asm volatile("cli"); }

#endif
