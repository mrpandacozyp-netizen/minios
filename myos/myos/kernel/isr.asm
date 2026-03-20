; ============================================================
; MiniOS - ISR/IRQ stubs en ensamblador
; Guardan registros y llaman a los manejadores en C
; ============================================================

[BITS 32]

extern isr_handler
extern irq_timer_handler
extern irq_keyboard_handler
extern isr_default_handler

global isr_default
global isr0, isr1, isr2, isr3, isr4, isr5
global isr6, isr7, isr8, isr13, isr14
global irq0, irq1

; Macro para ISR sin código de error
%macro ISR_NOERRCODE 1
isr%1:
    cli
    push dword 0        ; código de error ficticio
    push dword %1       ; número de interrupción
    jmp isr_common_stub
%endmacro

; Macro para ISR con código de error (la CPU lo pone automáticamente)
%macro ISR_ERRCODE 1
isr%1:
    cli
    push dword %1
    jmp isr_common_stub
%endmacro

; Macro para IRQ
%macro IRQ 2
irq%1:
    cli
    push dword 0
    push dword %2
    jmp irq_common_stub
%endmacro

; Definir los stubs
ISR_NOERRCODE 0
ISR_NOERRCODE 1
ISR_NOERRCODE 2
ISR_NOERRCODE 3
ISR_NOERRCODE 4
ISR_NOERRCODE 5
ISR_NOERRCODE 6
ISR_NOERRCODE 7
ISR_ERRCODE   8
ISR_NOERRCODE 13
ISR_ERRCODE   14

IRQ 0, 32
IRQ 1, 33

; ISR por defecto (para todas las demás interrupciones)
isr_default:
    call isr_default_handler
    iret

; ── Stub común para excepciones ──────────────────────────
isr_common_stub:
    pusha               ; Guardar eax, ecx, edx, ebx, esp, ebp, esi, edi
    mov ax, ds
    push eax            ; Guardar segmento de datos
    mov ax, 0x10        ; Cargar segmento de datos del kernel
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    push esp            ; Pasar puntero a registros como argumento
    call isr_handler
    pop eax
    pop eax
    mov ds, ax          ; Restaurar segmento de datos
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa
    add esp, 8          ; Limpiar int_no y err_code
    sti
    iret

; ── Stub común para IRQs ─────────────────────────────────
irq_common_stub:
    pusha
    mov ax, ds
    push eax
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Despachar según número de IRQ
    mov eax, [esp + 36] ; int_no está después de push eax + pusha + ds
    cmp eax, 32
    je  .timer
    cmp eax, 33
    je  .keyboard
    jmp .eoi

.timer:
    call irq_timer_handler
    jmp .eoi

.keyboard:
    call irq_keyboard_handler
    jmp .eoi

.eoi:
    ; Enviar EOI al PIC
    mov al, 0x20
    out 0x20, al

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa
    add esp, 8
    sti
    iret
