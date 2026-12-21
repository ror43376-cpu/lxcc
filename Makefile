CFLAGS=-m32 -Os -ffreestanding -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -mgeneral-regs-only -Wall

lxcc.img: boot.S kernel.c commands.h linker.ld
	gcc -m32 -c boot.S -o boot.o
	ld -m elf_i386 -Ttext 0x7c00 --oformat binary boot.o -o boot.bin
	gcc $(CFLAGS) -c kernel.c -o kernel.o
	ld -m elf_i386 -T linker.ld kernel.o -o kernel.elf
	objcopy -O binary kernel.elf kernel.bin
	test $$(stat -c%s kernel.bin) -le 32768
	dd if=/dev/zero of=$@ bs=512 count=2048
	dd if=boot.bin of=$@ conv=notrunc
	dd if=kernel.bin of=$@ bs=512 seek=1 conv=notrunc

run: lxcc.img
	qemu-system-i386 -drive format=raw,file=lxcc.img -nographic -rtc base=localtime

clean:
	rm -f *.o *.bin *.elf lxcc.img
