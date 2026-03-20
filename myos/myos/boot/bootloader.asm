; ============================================================
; MiniOS - Bootloader x86 (Stage 1)
; Se carga en 0x7C00, pasa a modo protegido y salta al kernel
; Compilar: nasm -f bin bootloader.asm -o bootloader.bin
; ============================================================

[BITS 16]
[ORG 0x7C00]

; ── Segmentos en modo real ────────────────────────────────
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    ; Guardar unidad de arranque
    mov [boot_drive], dl

    ; Mensaje de bienvenida
    mov si, msg_boot
    call print_string_rm

    ; Cargar el kernel desde disco (sectores 2-50)
    call load_kernel

    ; Habilitar línea A20
    call enable_a20

    ; Cargar la GDT
    lgdt [gdt_descriptor]

    ; Pasar a modo protegido de 32 bits
    mov eax, cr0
    or  eax, 1
    mov cr0, eax

    ; Salto lejano para limpiar la pipeline
    jmp CODE_SEG:protected_mode_start

; ── Cargar kernel desde disco ─────────────────────────────
load_kernel:
    mov si, msg_loading
    call print_string_rm

    mov ah, 0x02        ; Función: leer sectores
    mov al, 49          ; Número de sectores a leer
    mov ch, 0           ; Cilindro 0
    mov cl, 2           ; Sector 2 (el 1 es el bootloader)
    mov dh, 0           ; Cabeza 0
    mov dl, [boot_drive]
    mov bx, 0x1000      ; Dirección destino (ES:BX = 0x0000:0x1000)
    int 0x13
    jc  disk_error
    ret

disk_error:
    mov si, msg_disk_err
    call print_string_rm
    hlt

; ── Habilitar línea A20 ───────────────────────────────────
enable_a20:
    in  al, 0x92
    or  al, 2
    out 0x92, al
    ret

; ── Imprimir cadena (modo real, INT 10h) ──────────────────
print_string_rm:
    mov ah, 0x0E
.loop:
    lodsb
    cmp al, 0
    je  .done
    int 0x10
    jmp .loop
.done:
    ret

; ── GDT (Global Descriptor Table) ────────────────────────
gdt_start:
    ; Descriptor nulo (obligatorio)
    dd 0x00000000
    dd 0x00000000

    ; Segmento de código (base=0, límite=4GB, ejecutable, lectura)
gdt_code:
    dw 0xFFFF       ; Límite bits 0-15
    dw 0x0000       ; Base bits 0-15
    db 0x00         ; Base bits 16-23
    db 10011010b    ; Flags de acceso
    db 11001111b    ; Granularidad + límite 16-19
    db 0x00         ; Base bits 24-31

    ; Segmento de datos (base=0, límite=4GB, lectura/escritura)
gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Tamaño GDT - 1
    dd gdt_start                 ; Dirección lineal de la GDT

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ── Modo protegido de 32 bits ─────────────────────────────
[BITS 32]
protected_mode_start:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ebp, 0x90000
    mov esp, ebp

    ; Saltar al kernel cargado en 0x1000
    jmp CODE_SEG:0x1000

; ── Datos ─────────────────────────────────────────────────
[BITS 16]
boot_drive:    db 0
msg_boot:      db "MiniOS Bootloader v1.0", 13, 10, 0
msg_loading:   db "Cargando kernel...", 13, 10, 0
msg_disk_err:  db "ERROR: fallo al leer el disco!", 13, 10, 0

; ── Firma de arranque (obligatoria en byte 510-511) ───────
times 510 - ($ - $$) db 0
dw 0xAA55
