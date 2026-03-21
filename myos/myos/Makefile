ASM    = nasm
CC     = i686-linux-gnu-gcc
LD     = i686-linux-gnu-ld
CFLAGS  = -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -nostdinc -fno-builtin -Ikernel -Idrivers -O2
LDFLAGS = -T linker.ld -m elf_i386 --oformat=binary

all: minios.img

minios.img: boot/bootloader.bin kernel.bin
	dd if=/dev/zero of=$@ bs=512 count=2880 2>/dev/null
	dd if=boot/bootloader.bin of=$@ bs=512 seek=0 conv=notrunc 2>/dev/null
	dd if=kernel.bin of=$@ bs=512 seek=1 conv=notrunc 2>/dev/null
	@echo "minios.img lista"

boot/bootloader.bin: boot/bootloader.asm
	$(ASM) -f bin $< -o $@

kernel/kernel_entry.o: kernel/kernel_entry.asm
	$(ASM) -f elf32 $< -o $@

kernel/isr.o: kernel/isr.asm
	$(ASM) -f elf32 $< -o $@

kernel/kernel.o: kernel/kernel.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel/idt.o: kernel/idt.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel/timer.o: kernel/timer.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel/memory.o: kernel/memory.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel/shell.o: kernel/shell.c
	$(CC) $(CFLAGS) -c $< -o $@

drivers/vga.o: drivers/vga.c
	$(CC) $(CFLAGS) -c $< -o $@

drivers/keyboard.o: drivers/keyboard.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel.bin: kernel/kernel_entry.o kernel/isr.o kernel/kernel.o kernel/idt.o kernel/timer.o kernel/memory.o kernel/shell.o drivers/vga.o drivers/keyboard.o
	$(LD) $(LDFLAGS) -o $@ $^

clean:
	find . -name "*.o" -delete
	rm -f kernel.bin minios.img boot/bootloader.bin
