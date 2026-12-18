/*
* Default linker script for STM32F407VET6 (512KB Flash, 192KB RAM)
*/

ENTRY(Reset_Handler)

/* Memory Spaces Definitions */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM (xrw)   : ORIGIN = 0x20000000, LENGTH = 192K
  RAM2 (xrw)  : ORIGIN = 0x2001C000, LENGTH = 64K
}

/* Section Definitions */
SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text.*)
    *(.rodata)
    *(.rodata.*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
  } >FLASH

  .ARM.extab :
  {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >FLASH

  .ARM.exidx :
  {
    . = ALIGN(4);
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    . = ALIGN(4);
  } >FLASH

  .preinit_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN(__preinit_array_end = .);
    . = ALIGN(4);
  } >FLASH

  .init_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
    . = ALIGN(4);
  } >FLASH

  .fini_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN(__fini_array_end = .);
    . = ALIGN(4);
  } >FLASH

  _etext = .;

  .data : AT ( _etext )
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__data_start__ = .);
    *(.data)
    *(.data.*)
    *(.RamFunc)
    *(.RamFunc.*)
    . = ALIGN(4);
    PROVIDE_HIDDEN(__data_end__ = .);
  } >RAM

  .bss :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN(__bss_start__ = .);
    *(.bss)
    *(.bss.*)
    *(COMMON)
    . = ALIGN(4);
    PROVIDE_HIDDEN(__bss_end__ = .);
  } >RAM

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE_HIDDEN(__HeapBase = .);
    . = . + 0x4000;
    . = ALIGN(8);
    PROVIDE_HIDDEN(__HeapLimit = .);
    . = . + 0x2000;
    . = ALIGN(8);
    PROVIDE_HIDDEN(__StackLimit = .);
    . = . + 0x4000;
    . = ALIGN(8);
    PROVIDE_HIDDEN(__StackTop = .);
  } >RAM

  .noinit (NOLOAD) :
  {
    . = ALIGN(4);
    *(.noinit)
    . = ALIGN(4);
  } >RAM2
}