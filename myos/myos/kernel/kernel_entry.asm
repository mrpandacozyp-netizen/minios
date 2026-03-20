; ============================================================
; MiniOS - Entrada del Kernel
; Configura la pila y llama a kernel_main() en C
; Compilar: nasm -f elf32 kernel_entry.asm -o kernel_entry.o
; ============================================================

[BITS 32]

global _start
extern kernel_main

section .text
_start:
    ; Configurar pila del kernel
    mov esp, kernel_stack_top

    ; Limpiar registros
    xor ebp, ebp
    xor eax, eax
    xor ebx, ebx

    ; Llamar al kernel principal en C
    call kernel_main

    ; Si kernel_main retorna, detener la CPU
.halt:
    cli
    hlt
    jmp .halt

section .bss
    resb 16384              ; 16 KB de pila del kernel
kernel_stack_top:
