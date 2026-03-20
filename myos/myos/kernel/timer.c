/* ============================================================
 * MiniOS - Temporizador PIT (Programmable Interval Timer)
 * Chip Intel 8253/8254 — oscila a 1.193182 MHz
 * ============================================================ */

#include "timer.h"
#include "kernel.h"

#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43
#define PIT_BASE_FREQ 1193182

static volatile uint32_t tick_count = 0;

/* Llamado en cada interrupción IRQ0 */
void irq_timer_handler(void) {
    tick_count++;
}

/* Inicializar PIT a la frecuencia dada (Hz) */
void timer_init(uint32_t hz) {
    uint32_t divisor = PIT_BASE_FREQ / hz;
    outb(PIT_COMMAND, 0x36);                    /* Canal 0, modo 3, binario */
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)(divisor >> 8));
}

/* Retorna el número de ticks desde el arranque */
uint32_t timer_get_ticks(void) {
    return tick_count;
}

/* Espera aproximadamente 'ms' milisegundos */
void timer_sleep(uint32_t ms) {
    uint32_t start = tick_count;
    uint32_t target = start + ms / 10; /* 100 Hz → 1 tick = 10 ms */
    while (tick_count < target)
        asm volatile("hlt");
}
