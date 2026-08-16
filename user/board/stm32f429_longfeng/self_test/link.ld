/**
 * @file    link.ld
 * @brief   隆丰电子自测 ELF 专用链接脚本（STM32F429ZIT6）
 *
 * 仅用于本机自测可执行文件（TARGET_EXEC_FILE），不随交付给客户的静态库分发。
 * 客户链接本 SDK 静态库时使用自己工程原有的链接脚本，与此文件无关。
 *
 * 内存布局（STM32F429ZIT6）：
 *   Flash：2048K，起始 0x08000000
 *   RAM：SRAM1(112K)+SRAM2(16K)+SRAM3(64K) 共 192K 连续空间，起始 0x20000000
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 192K
}

/** @brief 预留栈空间大小，供 SysTick/中断使用，自测场景取较宽松的 4K */
_Min_Stack_Size = 0x1000;

/** @brief 栈顶地址（RAM 末端），启动文件 Reset_Handler 用它初始化 SP */
_estack = ORIGIN(RAM) + LENGTH(RAM);

ENTRY(Reset_Handler)

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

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
    } > FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /*
     * 注意：这几个段此前写成 ".ARM.extab (READONLY) : { ... }"
     * 这种带 (READONLY) 属性的单行形式——READONLY 不是 GNU ld 链接脚本里
     * 合法的输出段属性关键字，混进单行写法会让链接器对地址表达式的求值
     * 产生歧义，报 "non constant or forward reference address expression"。
     * 改成不带该属性的标准写法（与 ST 官方模板一致）。
     */
    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > FLASH

    .ARM :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } > FLASH

    .preinit_array :
    {
        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array*))
        PROVIDE_HIDDEN(__preinit_array_end = .);
    } > FLASH

    .init_array :
    {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        PROVIDE_HIDDEN(__init_array_end = .);
    } > FLASH

    .fini_array :
    {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT(.fini_array.*)))
        KEEP(*(.fini_array*))
        PROVIDE_HIDDEN(__fini_array_end = .);
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    ._user_heap_stack :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } > RAM

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
