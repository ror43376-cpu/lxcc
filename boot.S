/* lxcc bootloader: BIOS -> protected mode -> kernel */
.code16
.globl _start
_start:
    jmp  start
    nop
    .ascii "LXCCBOOT"
start:
    cli
    xorw %ax,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw $0x7c00,%sp
    sti
    movw $dap,%si
    movb $0x42,%ah          /* read disk (LBA), DL = boot drive */
    int  $0x13
    jc   fail
    movw $0x0003,%ax        /* 80x25 text mode */
    int  $0x10
    inb  $0x92,%al          /* enable A20 */
    orb  $2,%al
    andb $0xfe,%al
    outb %al,$0x92
    cli
    lgdt gdtr
    movl %cr0,%eax
    orl  $1,%eax
    movl %eax,%cr0
    ljmp $0x08,$pm
fail:
    movw $0x0e45,%ax        /* 'E' = disk read error */
    int  $0x10
1:  hlt
    jmp 1b
.code32
pm:
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw %ax,%fs
    movw %ax,%gs
    movl $0x90000,%esp
    movl $0x10000,%eax
    jmp  *%eax
.align 8
gdt:  .quad 0
      .quad 0x00cf9a000000ffff
      .quad 0x00cf92000000ffff
gdtr: .word 23
      .long gdt
dap:  .byte 16,0
      .word 64              /* kernel sectors */
      .word 0, 0x1000       /* target 0x1000:0000 */
      .quad 1               /* from LBA 1 */
.org 510
.word 0xaa55
