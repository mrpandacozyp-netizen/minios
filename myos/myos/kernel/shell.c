/* ============================================================
 * MiniOS - Shell interactiva
 * Interpreta comandos escritos por el usuario
 * ============================================================ */

#include "shell.h"
#include "kernel.h"
#include "vga.h"
#include "memory.h"
#include "timer.h"
#include "keyboard.h"

#define MAX_CMD_LEN  256
#define MAX_ARGS     16

/* ── Sistema de archivos en RAM ─────────────────────────── */
#define MAX_FILES    32
#define MAX_FILENAME 32
#define MAX_FILECONT 512

typedef struct {
    int  used;
    char name[MAX_FILENAME];
    char content[MAX_FILECONT];
    int  size;
} file_t;

static file_t fs[MAX_FILES];
static int    fs_initialized = 0;

static void fs_init(void) {
    if (fs_initialized) return;
    for (int i = 0; i < MAX_FILES; i++) fs[i].used = 0;
    /* Crear archivos de ejemplo */
    kstrcpy(fs[0].name, "README.TXT");
    kstrcpy(fs[0].content, "Bienvenido a MiniOS v1.0\nEscribe 'help' para ver los comandos.\n");
    fs[0].size = kstrlen(fs[0].content);
    fs[0].used = 1;

    kstrcpy(fs[1].name, "AUTOEXEC.BAT");
    kstrcpy(fs[1].content, "@echo off\necho MiniOS arrancado correctamente.\n");
    fs[1].size = kstrlen(fs[1].content);
    fs[1].used = 1;

    fs_initialized = 1;
}

static file_t *fs_find(const char *name) {
    for (int i = 0; i < MAX_FILES; i++)
        if (fs[i].used && kstrcmp(fs[i].name, name) == 0)
            return &fs[i];
    return NULL;
}

static file_t *fs_new(void) {
    for (int i = 0; i < MAX_FILES; i++)
        if (!fs[i].used) return &fs[i];
    return NULL;
}

/* ── Parsear argumentos ──────────────────────────────────── */
static int parse_args(char *line, char *argv[], int max_args) {
    int argc = 0;
    char *p = line;
    while (*p && argc < max_args) {
        while (*p == ' ') p++;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
        if (*p) { *p = '\0'; p++; }
    }
    return argc;
}

/* ── Comandos ─────────────────────────────────────────────── */

static void cmd_help(void) {
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print("\n Comandos disponibles:\n\n");
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  help          ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Muestra esta ayuda\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  cls           ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Limpia la pantalla\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  echo <texto>  ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Imprime texto en pantalla\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  dir           ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Lista los archivos\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  type <file>   ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Muestra el contenido de un archivo\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  write <file>  ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Escribe texto en un archivo\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  del <file>    ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Elimina un archivo\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  mem           ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Muestra el uso de memoria\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  time          ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Muestra los ticks del sistema\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  ver           ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Version del sistema\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("  reboot        ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print("Reinicia el sistema\n\n");
}

static void cmd_dir(void) {
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print("\n Directorio de C:\\\n\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (!fs[i].used) continue;
        vga_print("  ");
        vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
        vga_print(fs[i].name);
        vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
        /* Alinear tamaño */
        int len = kstrlen(fs[i].name);
        for (int j = len; j < 20; j++) vga_putchar(' ');
        vga_print_int(fs[i].size);
        vga_print(" bytes\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        count++;
    }
    if (!count) {
        vga_set_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
        vga_print("  (sin archivos)\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
    vga_print("\n  ");
    vga_print_int(count);
    vga_print(" archivo(s)\n\n");
}

static void cmd_type(const char *name) {
    if (!name) { vga_print("Uso: type <archivo>\n"); return; }
    file_t *f = fs_find(name);
    if (!f) {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_print("Error: archivo no encontrado: ");
        vga_print(name);
        vga_print("\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        return;
    }
    vga_print("\n");
    vga_print(f->content);
    vga_print("\n");
}

static void cmd_write(const char *name) {
    if (!name) { vga_print("Uso: write <archivo>\n"); return; }
    file_t *f = fs_find(name);
    if (!f) {
        f = fs_new();
        if (!f) { vga_print("Error: sin espacio en disco\n"); return; }
        kstrcpy(f->name, name);
        f->content[0] = '\0';
        f->size = 0;
        f->used = 1;
    }
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_print("Escribe el contenido (linea vacia para terminar):\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    char line[128];
    f->content[0] = '\0';
    f->size = 0;

    while (1) {
        vga_print("> ");
        int len = keyboard_getline(line, sizeof(line));
        if (len <= 0 || line[0] == '\0') break;
        int cur = kstrlen(f->content);
        if (cur + len + 1 < MAX_FILECONT) {
            /* Concatenar línea + newline */
            for (int i = 0; line[i]; i++) f->content[cur + i] = line[i];
            f->content[cur + len] = '\n';
            f->content[cur + len + 1] = '\0';
        }
    }
    f->size = kstrlen(f->content);
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("Archivo guardado: ");
    vga_print(name);
    vga_print(" (");
    vga_print_int(f->size);
    vga_print(" bytes)\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

static void cmd_del(const char *name) {
    if (!name) { vga_print("Uso: del <archivo>\n"); return; }
    file_t *f = fs_find(name);
    if (!f) {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_print("Error: archivo no encontrado\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        return;
    }
    f->used = 0;
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("Eliminado: ");
    vga_print(name);
    vga_print("\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

static void cmd_ver(void) {
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print("\n MiniOS Version 1.0\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_print(" Kernel x86 de 32 bits\n");
    vga_print(" Arquitectura: IA-32 (modo protegido)\n");
    vga_print(" Compilado con GCC + NASM\n\n");
}

static void cmd_reboot(void) {
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print("Reiniciando...\n");
    timer_sleep(500);
    /* Reinicio por teclado controller */
    uint8_t good = 0x02;
    while (good & 0x02)
        good = inb(0x64);
    outb(0x64, 0xFE);
    while (1) asm volatile("hlt");
}

/* ── Bucle principal de la shell ─────────────────────────── */
void shell_run(void) {
    char line[MAX_CMD_LEN];
    char *argv[MAX_ARGS];

    fs_init();

    while (1) {
        /* Prompt */
        vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        vga_print("C:\\> ");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

        int len = keyboard_getline(line, MAX_CMD_LEN);
        if (len <= 0) continue;

        int argc = parse_args(line, argv, MAX_ARGS);
        if (argc == 0) continue;

        /* Comandos */
        if (kstrcmp(argv[0], "help") == 0 || kstrcmp(argv[0], "?") == 0) {
            cmd_help();
        } else if (kstrcmp(argv[0], "cls") == 0 || kstrcmp(argv[0], "clear") == 0) {
            vga_clear();
        } else if (kstrcmp(argv[0], "echo") == 0) {
            for (int i = 1; i < argc; i++) {
                if (i > 1) vga_putchar(' ');
                vga_print(argv[i]);
            }
            vga_putchar('\n');
        } else if (kstrcmp(argv[0], "dir") == 0 || kstrcmp(argv[0], "ls") == 0) {
            cmd_dir();
        } else if (kstrcmp(argv[0], "type") == 0 || kstrcmp(argv[0], "cat") == 0) {
            cmd_type(argc > 1 ? argv[1] : NULL);
        } else if (kstrcmp(argv[0], "write") == 0) {
            cmd_write(argc > 1 ? argv[1] : NULL);
        } else if (kstrcmp(argv[0], "del") == 0 || kstrcmp(argv[0], "rm") == 0) {
            cmd_del(argc > 1 ? argv[1] : NULL);
        } else if (kstrcmp(argv[0], "mem") == 0) {
            vga_print("\n");
            memory_stats();
            vga_print("\n");
        } else if (kstrcmp(argv[0], "time") == 0) {
            vga_print("Ticks desde arranque: ");
            vga_print_int(timer_get_ticks());
            vga_print("\n");
        } else if (kstrcmp(argv[0], "ver") == 0) {
            cmd_ver();
        } else if (kstrcmp(argv[0], "reboot") == 0) {
            cmd_reboot();
        } else {
            vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
            vga_print("Comando no reconocido: '");
            vga_print(argv[0]);
            vga_print("'\nEscribe 'help' para ver los comandos.\n");
            vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        }
    }
}
