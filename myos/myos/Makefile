# ============================================================
# MiniOS - Makefile
# Requiere: nasm, i686-elf-gcc, i686-elf-ld, qemu-system-i386
# ============================================================

# Herramientas
ASM    = nasm
CC     = i686-elf-gcc
LD     = i686-elf-ld
OBJCPY = i686-elf-objcopy

# Flags
CFLAGS  = -m32 -ffreestanding -fno-pie -fno-stack-protector \
          -nostdlib -nostdinc -fno-builtin \
          -Ikernel -Idrivers -O2 -Wall -Wextra
LDFLAGS = -T linker.ld -m elf_i386 --oformat=binary

# Archivos fuente
ASM_SOURCES = boot/bootloader.asm \
              kernel/kernel_entry.asm \
              kernel/isr.asm

C_SOURCES   = kernel/kernel.c \
              kernel/idt.c \
              kernel/timer.c \
              kernel/memory.c \
              kernel/shell.c \
              drivers/vga.c \
              drivers/keyboard.c

# Objetos
ASM_OBJECTS = $(ASM_SOURCES:.asm=.o)
C_OBJECTS   = $(C_SOURCES:.c=.o)

# ── Targets ────────────────────────────────────────────────

all: minios.img

# Imagen de disco final
minios.img: boot/bootloader.bin kernel.bin
	@echo "[IMG] Creando imagen de disco..."
	dd if=/dev/zero    of=$@ bs=512 count=2880 2>/dev/null
	dd if=boot/bootloader.bin of=$@ bs=512 seek=0 conv=notrunc 2>/dev/null
	dd if=kernel.bin   of=$@ bs=512 seek=1  conv=notrunc 2>/dev/null
	@echo "[OK]  minios.img lista"

# Bootloader (puro binario, 512 bytes)
boot/bootloader.bin: boot/bootloader.asm
	@echo "[ASM] Ensamblando bootloader..."
	$(ASM) -f bin $< -o $@

# Kernel binario
kernel.bin: $(ASM_OBJECTS) $(C_OBJECTS)
	@echo "[LD]  Enlazando kernel..."
	$(LD) $(LDFLAGS) -o $@ kernel/kernel_entry.o kernel/isr.o \
	    kernel/kernel.o kernel/idt.o kernel/timer.o \
	    kernel/memory.o kernel/shell.o \
	    drivers/vga.o drivers/keyboard.o

# Compilar .asm → .o (excepto bootloader)
kernel/kernel_entry.o: kernel/kernel_entry.asm
	$(ASM) -f elf32 $< -o $@

kernel/isr.o: kernel/isr.asm
	$(ASM) -f elf32 $< -o $@

# Compilar .c → .o
%.o: %.c
	@echo "[CC]  $<"
	$(CC) $(CFLAGS) -c $< -o $@

# ── Ejecutar en QEMU ────────────────────────────────────────
run: minios.img
	@echo "[RUN] Iniciando QEMU..."
	qemu-system-i386 -fda minios.img -boot a -m 32M

# Con salida de debug en terminal
run-debug: minios.img
	qemu-system-i386 -fda minios.img -boot a -m 32M \
	    -serial stdio -d int,cpu_reset 2>&1 | head -100

# ── Limpiar ─────────────────────────────────────────────────
clean:
	@echo "[CLN] Limpiando..."
	find . -name "*.o"   -delete
	find . -name "*.bin" -not -path "./boot/bootloader.bin" -delete
	rm -f kernel.bin minios.img

.PHONY: all run run-debug clean
