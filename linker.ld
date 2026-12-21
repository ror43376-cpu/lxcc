ENTRY(kmain)
SECTIONS {
  . = 0x10000;
  .text : { *(.text.entry) *(.text*) }
  .rodata : { *(.rodata*) }
  .data : { *(.data*) }
  __bss_start = .;
  .bss : { *(.bss*) *(COMMON) }
  __bss_end = .;
  /DISCARD/ : { *(.note*) *(.eh_frame) *(.comment) }
}
