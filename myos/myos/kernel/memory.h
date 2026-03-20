#ifndef MEMORY_H
#define MEMORY_H
#include "kernel.h"

void   memory_init(void);
void  *kmalloc(size_t size);
void   kfree(void *ptr);
void   memory_stats(void);

/* Utilidades de cadenas */
size_t kstrlen(const char *s);
int    kstrcmp(const char *a, const char *b);
int    kstrncmp(const char *a, const char *b, size_t n);
char  *kstrcpy(char *dst, const char *src);
void  *kmemset(void *dst, int c, size_t n);
void  *kmemcpy(void *dst, const void *src, size_t n);

#endif
