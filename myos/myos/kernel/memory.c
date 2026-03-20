/* ============================================================
 * MiniOS - Gestor de Memoria (heap simple)
 * Implementa malloc/free sin fragmentación compleja
 * Heap en 0x400000 (4 MB), tamaño: 4 MB
 * ============================================================ */

#include "memory.h"
#include "kernel.h"
#include "vga.h"

#define HEAP_START  0x400000
#define HEAP_SIZE   (4 * 1024 * 1024)  /* 4 MB */
#define MAGIC_FREE  0xDEAD
#define MAGIC_USED  0xBEEF

/* Cabecera de bloque */
typedef struct block_header {
    uint32_t magic;
    uint32_t size;              /* Tamaño del bloque (sin cabecera) */
    struct block_header *next;
    struct block_header *prev;
} block_header_t;

static block_header_t *heap_start_ptr = NULL;
static uint32_t total_alloc = 0;
static uint32_t total_free  = 0;

void memory_init(void) {
    heap_start_ptr = (block_header_t*)HEAP_START;
    heap_start_ptr->magic = MAGIC_FREE;
    heap_start_ptr->size  = HEAP_SIZE - sizeof(block_header_t);
    heap_start_ptr->next  = NULL;
    heap_start_ptr->prev  = NULL;
    total_free = heap_start_ptr->size;
}

void *kmalloc(size_t size) {
    if (size == 0) return NULL;

    /* Alinear a 4 bytes */
    size = (size + 3) & ~3;

    block_header_t *cur = heap_start_ptr;
    while (cur) {
        if (cur->magic == MAGIC_FREE && cur->size >= size) {
            /* Si el bloque es suficientemente grande, dividirlo */
            if (cur->size >= size + sizeof(block_header_t) + 4) {
                block_header_t *new_block = (block_header_t*)((uint8_t*)cur + sizeof(block_header_t) + size);
                new_block->magic = MAGIC_FREE;
                new_block->size  = cur->size - size - sizeof(block_header_t);
                new_block->next  = cur->next;
                new_block->prev  = cur;
                if (cur->next) cur->next->prev = new_block;
                cur->next = new_block;
                cur->size = size;
            }
            cur->magic = MAGIC_USED;
            total_alloc += cur->size;
            total_free  -= cur->size;
            return (void*)((uint8_t*)cur + sizeof(block_header_t));
        }
        cur = cur->next;
    }
    return NULL; /* Sin memoria */
}

void kfree(void *ptr) {
    if (!ptr) return;
    block_header_t *blk = (block_header_t*)((uint8_t*)ptr - sizeof(block_header_t));
    if (blk->magic != MAGIC_USED) return; /* Bloque inválido */

    blk->magic = MAGIC_FREE;
    total_alloc -= blk->size;
    total_free  += blk->size;

    /* Fusionar con bloque siguiente si está libre */
    if (blk->next && blk->next->magic == MAGIC_FREE) {
        blk->size += sizeof(block_header_t) + blk->next->size;
        blk->next  = blk->next->next;
        if (blk->next) blk->next->prev = blk;
    }

    /* Fusionar con bloque anterior si está libre */
    if (blk->prev && blk->prev->magic == MAGIC_FREE) {
        blk->prev->size += sizeof(block_header_t) + blk->size;
        blk->prev->next  = blk->next;
        if (blk->next) blk->next->prev = blk->prev;
    }
}

void memory_stats(void) {
    vga_print("  Heap inicio : ");
    vga_print_hex(HEAP_START);
    vga_print("\n  Heap total  : ");
    vga_print_int(HEAP_SIZE / 1024);
    vga_print(" KB\n  Usado       : ");
    vga_print_int(total_alloc / 1024);
    vga_print(" KB\n  Libre       : ");
    vga_print_int(total_free / 1024);
    vga_print(" KB\n");
}

/* Utilidades de cadenas (sin libc) */
size_t kstrlen(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

int kstrcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int kstrncmp(const char *a, const char *b, size_t n) {
    while (n && *a && *a == *b) { a++; b++; n--; }
    if (!n) return 0;
    return (unsigned char)*a - (unsigned char)*b;
}

char *kstrcpy(char *dst, const char *src) {
    char *d = dst;
    while ((*d++ = *src++));
    return dst;
}

void *kmemset(void *dst, int c, size_t n) {
    uint8_t *p = dst;
    while (n--) *p++ = (uint8_t)c;
    return dst;
}

void *kmemcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = dst;
    const uint8_t *s = src;
    while (n--) *d++ = *s++;
    return dst;
}
