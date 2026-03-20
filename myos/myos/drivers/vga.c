/* ============================================================
 * MiniOS - Driver VGA (modo texto 80x25)
 * La memoria de video está en 0xB8000
 * Cada celda = 2 bytes: [atributo][carácter ASCII]
 * ============================================================ */

#include "vga.h"
#include "kernel.h"

/* Memoria de video VGA */
#define VGA_MEMORY   ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH    80
#define VGA_HEIGHT   25
#define VGA_PORT_CMD 0x3D4
#define VGA_PORT_DAT 0x3D5

static int cursor_x = 0;
static int cursor_y = 0;
static uint8_t current_color;

/* Crear entrada VGA (atributo + carácter) */
static inline uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

/* Actualizar cursor hardware */
static void update_cursor(void) {
    uint16_t pos = cursor_y * VGA_WIDTH + cursor_x;
    outb(VGA_PORT_CMD, 14);
    outb(VGA_PORT_DAT, (uint8_t)(pos >> 8));
    outb(VGA_PORT_CMD, 15);
    outb(VGA_PORT_DAT, (uint8_t)(pos & 0xFF));
}

/* Inicializar VGA */
void vga_init(void) {
    current_color = vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    cursor_x = 0;
    cursor_y = 0;
}

/* Limpiar pantalla */
void vga_clear(void) {
    uint16_t blank = vga_entry(' ', current_color);
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = blank;
    cursor_x = 0;
    cursor_y = 0;
    update_cursor();
}

/* Desplazar pantalla 1 línea hacia arriba */
static void vga_scroll(void) {
    uint16_t blank = vga_entry(' ', current_color);
    /* Mover todas las filas hacia arriba */
    for (int y = 0; y < VGA_HEIGHT - 1; y++)
        for (int x = 0; x < VGA_WIDTH; x++)
            VGA_MEMORY[y * VGA_WIDTH + x] = VGA_MEMORY[(y+1) * VGA_WIDTH + x];
    /* Limpiar la última fila */
    for (int x = 0; x < VGA_WIDTH; x++)
        VGA_MEMORY[(VGA_HEIGHT-1) * VGA_WIDTH + x] = blank;
    cursor_y = VGA_HEIGHT - 1;
}

/* Imprimir un carácter */
void vga_putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 8) & ~7;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            VGA_MEMORY[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(' ', current_color);
        }
    } else {
        VGA_MEMORY[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(c, current_color);
        cursor_x++;
    }

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    if (cursor_y >= VGA_HEIGHT)
        vga_scroll();

    update_cursor();
}

/* Imprimir cadena */
void vga_print(const char *str) {
    while (*str) vga_putchar(*str++);
}

/* Imprimir número entero */
void vga_print_int(int32_t n) {
    if (n < 0) { vga_putchar('-'); n = -n; }
    if (n == 0) { vga_putchar('0'); return; }
    char buf[12];
    int i = 0;
    while (n > 0) { buf[i++] = '0' + (n % 10); n /= 10; }
    for (int j = i - 1; j >= 0; j--) vga_putchar(buf[j]);
}

/* Imprimir número hexadecimal */
void vga_print_hex(uint32_t n) {
    vga_print("0x");
    char hex[] = "0123456789ABCDEF";
    int started = 0;
    for (int i = 28; i >= 0; i -= 4) {
        int d = (n >> i) & 0xF;
        if (d || started || i == 0) { vga_putchar(hex[d]); started = 1; }
    }
}

/* Cambiar color */
void vga_set_color(uint8_t fg, uint8_t bg) {
    current_color = vga_make_color(fg, bg);
}

uint8_t vga_make_color(uint8_t fg, uint8_t bg) {
    return fg | (bg << 4);
}

/* Posicionar cursor */
void vga_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
    update_cursor();
}

int vga_get_x(void) { return cursor_x; }
int vga_get_y(void) { return cursor_y; }
