/* LuminaOS Linker Script
 * Higher-half kernel for x86_64 architecture
 * Kernel base: 0xffffffff80000000
 */

ENTRY(start)

KERNEL_VMA = 0xffffffff80000000;
KERNEL_LMA = 0x100000;

PHDRS {
    boot PT_LOAD FLAGS(0x5);
    text PT_LOAD FLAGS(0x5);
    rodata PT_LOAD FLAGS(0x4);
    data PT_LOAD FLAGS(0x6);
    bss PT_LOAD FLAGS(0x6);
}

SECTIONS {
    . = KERNEL_VMA;

    /* Boot section - loaded at low memory for early boot */
    .boot : AT(0x1000) {
        boot_start = .;
        *(.boot)
        boot_end = .;
    } : boot

    /* Text section - executable code */
    .text : AT(KERNEL_LMA + SIZEOF(.boot)) {
        *(.text)
        *(.text.*)
        *(.gnu.linkonce.t*)
    } : text

    /* Read-only data */
    .rodata : AT(KERNEL_LMA + SIZEOF(.boot) + SIZEOF(.text)) {
        *(.rodata)
        *(.rodata.*)
        *(.gnu.linkonce.r*)
    } : rodata

    /* Read-write data */
    .data : AT(KERNEL_LMA + SIZEOF(.boot) + SIZEOF(.text) + SIZEOF(.rodata)) {
        *(.data)
        *(.data.*)
        *(.gnu.linkonce.d*)
    } : data

    /* Uninitialized data (BSS) */
    .bss : AT(KERNEL_LMA + SIZEOF(.boot) + SIZEOF(.text) + SIZEOF(.rodata) + SIZEOF(.data)) {
        *(.bss)
        *(.bss.*)
        *(.gnu.linkonce.b*)
        *(COMMON)
        _bss_start = .;
        _bss_end = .;
    } : bss

    /* Kernel end marker */
    _kernel_start = .;
    _kernel_end = .;

    /* Discard other sections */
    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}

/*
 * Memory Layout:
 *
 * Virtual Address Space (0xffffffff80000000 - end):
 *   .boot    : Bootstrapping code (early boot only)
 *   .text    : Kernel code
 *   .rodata  : Read-only data (strings, constants)
 *   .data    : Initialized data
 *   .bss     : Uninitialized data
 *
 * Physical Address Space (0x100000 - end):
 *   Same layout but mapped at 1MB physical
 */
