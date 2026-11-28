/*
FLASH (image / storage)
  ├── vector table
  ├── code
  ├── constants
  └── initial .data values

RAM (runtime)
  ├── .data (copied at boot)
  ├── .bss (zeroed)
  └── stacks / heaps

Sized for the STM32F405RGT6: 1M flash / 192K RAM total. Only the 128K
contiguous SRAM1+SRAM2 block at 0x20000000 is mapped here -- the extra 64K
CCM RAM at 0x10000000 sits on a separate bus (no DMA access) and is left
unused rather than complicating the memory map for it.
*/


ENTRY(Reset_Handler)

MEMORY {
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(256);
    KEEP(*(.isr_vector))
    . = ALIGN(256);
  } > FLASH

  .text :
  {
    . = ALIGN(128);
    __text_start__ = .;
    *(.text*)
    *(.rodata*)
    *(.ARM.exidx*)
    *(.ARM.extab*)
    . = ALIGN(128);
    __text_end__ = .;
  } > FLASH

  .data :
  {
    . = ALIGN(128);
    __data_start__ = .;
    *(.data*)
    . = ALIGN(128);
    __data_end__ = .;
  } > RAM AT > FLASH
  __data_load__ = LOADADDR(.data);

  .bss (NOLOAD) :
  {
    . = ALIGN(128);
    __bss_start__ = .;
    *(.bss*)
    *(.stack.user*)
    *(COMMON)
    . = ALIGN(128);
    __bss_end__ = .;
  } > RAM

  /* Crash post-mortem block: deliberately NOT zeroed at boot (outside the
     __bss_start__/__bss_end__ window startup.c clears), so a HardFault
     record written by arch/arm_cm/crash_dump.c survives the reset and can
     be read out over the debug link afterwards. */
  .noinit (NOLOAD) :
  {
    . = ALIGN(8);
    *(.noinit*)
  } > RAM
}
