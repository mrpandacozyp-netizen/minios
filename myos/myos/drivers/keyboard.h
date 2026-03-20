#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "kernel.h"

void keyboard_init(void);
void irq_keyboard_handler(void);
int  keyboard_available(void);
char keyboard_getchar(void);
int  keyboard_getline(char *buf, int max);

#endif
