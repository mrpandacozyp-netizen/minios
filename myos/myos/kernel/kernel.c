/* ============================================================
 * MiniOS - Kernel Principal
 * Inicializa todos los subsistemas y arranca la shell
 * ============================================================ */

#include "kernel.h"
#include "vga.h"
#include "idt.h"
#include "keyboard.h"
#include "memory.h"
#include "shell.h"
#include "timer.h"

/* Punto de entrada del kernel (llamado desde kernel_entry.asm) */
void kernel_main(void) {

    /* 1. Inicializar pantalla VGA */
    vga_init();
    vga_clear();

    /* 2. Mostrar banner de bienvenida */
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  __  __ _       _ ___  ____  \n");
    vga_print(" |  \\/  (_)_ __ (_) _ \\/ ___| \n");
    vga_print(" | |\\/| | | '_ \\| | | | |     \n");
    vga_print(" | |  | | | | | | | |_| |___  \n");
    vga_print(" |_|  |_|_|_| |_|_|____\\____| \n\n");

    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print(" MiniOS v1.0 - Kernel x86 de 32 bits\n");
    vga_print(" Basado en arquitectura PC clasica\n\n");

    /* 3. Inicializar subsistemas */
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("[OK] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Pantalla VGA inicializada (80x25)\n");

    /* Inicializar tabla de descriptores de interrupciones */
    idt_init();
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("[OK] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("IDT cargada (256 entradas)\n");

    /* Inicializar temporizador PIT (100 Hz) */
    timer_init(100);
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("[OK] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Temporizador PIT: 100 Hz\n");

    /* Inicializar teclado PS/2 */
    keyboard_init();
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("[OK] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Teclado PS/2 listo\n");

    /* Inicializar gestor de memoria */
    memory_init();
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("[OK] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Memoria inicializada: 4 MB heap\n\n");

    /* 4. Arrancar la shell interactiva */
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print(" Escribe 'help' para ver los comandos disponibles.\n\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    shell_run();

    /* Nunca debería llegar aquí */
    while (1) { asm volatile("hlt"); }
}
