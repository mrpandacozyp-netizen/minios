/* ============================================================
 * MiniOS - Driver de Teclado PS/2
 * Lee scancodes del puerto 0x60 y los traduce a ASCII
 * ============================================================ */

#include "keyboard.h"
#include "kernel.h"
#include "vga.h"

#define KEYBOARD_DATA_PORT   0x60
#define KEYBOARD_STATUS_PORT 0x64
#define KEYBOARD_BUFFER_SIZE 256

/* Buffer circular de teclas */
static char    kb_buffer[KEYBOARD_BUFFER_SIZE];
static int     kb_buf_head = 0;
static int     kb_buf_tail = 0;
static int     shift_pressed = 0;
static int     ctrl_pressed  = 0;

/* Mapa de scancodes (US layout) → ASCII */
static const char scancode_map[128] = {
    0,   27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']', '\n',
    0,   'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,   '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    '7','8','9','-','4','5','6','+','1','2','3','0','.', 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* Mapa con Shift */
static const char scancode_shift_map[128] = {
    0,   27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}', '\n',
    0,   'A','S','D','F','G','H','J','K','L',':','"','~',
    0,   '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

void keyboard_init(void) {
    kb_buf_head  = 0;
    kb_buf_tail  = 0;
    shift_pressed = 0;
    ctrl_pressed  = 0;
}

/* Llamado desde irq1 (IRQ del teclado) */
void irq_keyboard_handler(void) {
    uint8_t scancode = inb(KEYBOARD_DATA_PORT);

    /* Teclas modificadoras */
    if (scancode == 0x2A || scancode == 0x36) { shift_pressed = 1; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_pressed = 0; return; }
    if (scancode == 0x1D) { ctrl_pressed = 1; return; }
    if (scancode == 0x9D) { ctrl_pressed = 0; return; }

    /* Ignorar teclas sueltas (bit 7 set = key release) */
    if (scancode & 0x80) return;

    char c = shift_pressed ? scancode_shift_map[scancode] : scancode_map[scancode];
    if (!c) return;

    /* Ctrl+C → carácter especial 0x03 */
    if (ctrl_pressed && (c == 'c' || c == 'C')) c = 0x03;

    /* Añadir al buffer circular */
    int next = (kb_buf_head + 1) % KEYBOARD_BUFFER_SIZE;
    if (next != kb_buf_tail) {
        kb_buffer[kb_buf_head] = c;
        kb_buf_head = next;
    }
}

/* Retorna 1 si hay un carácter disponible */
int keyboard_available(void) {
    return kb_buf_head != kb_buf_tail;
}

/* Leer un carácter (bloqueante) */
char keyboard_getchar(void) {
    while (!keyboard_available())
        asm volatile("hlt");
    char c = kb_buffer[kb_buf_tail];
    kb_buf_tail = (kb_buf_tail + 1) % KEYBOARD_BUFFER_SIZE;
    return c;
}

/* Leer una línea completa (con eco en pantalla) */
int keyboard_getline(char *buf, int max) {
    int i = 0;
    while (i < max - 1) {
        char c = keyboard_getchar();
        if (c == '\n') {
            vga_putchar('\n');
            break;
        } else if (c == '\b') {
            if (i > 0) { i--; vga_putchar('\b'); }
        } else if (c == 0x03) {
            /* Ctrl+C: cancelar línea */
            vga_print("^C\n");
            buf[0] = 0;
            return -1;
        } else {
            buf[i++] = c;
            vga_putchar(c);
        }
    }
    buf[i] = '\0';
    return i;
}
