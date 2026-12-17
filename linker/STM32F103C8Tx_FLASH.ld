/*
 * STM32F103C8Tx 链接脚本 (Medium Density, 128K Flash, 20K RAM)
 * 适用于 GNU Arm Embedded Toolchain
 */

ENTRY(Reset_Handler)

_estack    = ORIGIN(RAM) + LENGTH(RAM);   /* 栈顶: RAM 末尾 */

_Min_Heap_Size  = 0x200;    /* 最小堆 512 B  */
_Min_Stack_Size = 0x400;    /* 最小栈 1 KB   */

MEMORY
{
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 20K
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 128K
}

/* 显式分段, 避免 .data 的 load address 让 text 段带上 W 属性 (RWX 警告) */
PHDRS
{
  flash PT_LOAD FLAGS (5);   /* R + X */
  ram   PT_LOAD FLAGS (6);   /* R + W */
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH :flash

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)

    KEEP(*(.init))
    KEEP(*(.fini))

    . = ALIGN(4);
    _etext = .;
  } >FLASH :flash

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH :flash

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH :flash
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH :flash

  .preinit_array :
  {
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN(__preinit_array_end = .);
  } >FLASH :flash

  .init_array :
  {
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
  } >FLASH :flash

  .fini_array :
  {
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN(__fini_array_end = .);
  } >FLASH :flash

  /* .data 段: 存放于 Flash, 启动时拷贝到 RAM */
  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH :ram

  /* .bss 段: 清零 */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM :ram

  /* 检查堆栈空间是否足够 */
  ._user_heap_stack (NOLOAD) :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    PROVIDE(_end = .);
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /DISCARD/ :
  {
    libc.a ( .comment.* )
    libm.a ( .comment.* )
    libgcc.a ( .comment.* )
    *(.comment)
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
