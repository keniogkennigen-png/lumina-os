/*
 * LuminaOS Global Descriptor Table (GDT)
 * x86_64 Architecture
 */

#include "kernel/arch/x86_64/cpu_bits.h"

.section .data
.align 8

/*
 * GDT Pointer (for LGDT instruction)
 */
.global gdt_ptr
gdt_ptr:
    .short  gdt_end - gdt - 1      /* GDT limit */
    .quad   gdt                     /* GDT base address */

/*
 * GDT Entries
 *
 * Format (64-bit):
 *   Bits 0-15:  Segment limit (bits 0-15)
 *   Bits 16-31: Base address (bits 0-15)
 *   Bits 32-39: Base address (bits 16-23)
 *   Bits 40-47: Type/specific flags
 *   Bits 48-55: Flags + Segment limit (bits 16-19)
 *   Bits 56-63: Base address (bits 24-31)
 *   Bits 64-95: Base address (bits 32-63) - for 64-bit
 *   Bits 96-127: Reserved (must be 0)
 */

/* Null descriptor - required as first entry */
gdt:
    .quad   0x0000000000000000    /* NULL descriptor */

/* Kernel Code Segment */
    .word   0xFFFF                /* Segment limit (0xFFFFF) */
    .word   0x0000                /* Base (bits 0-15) */
    .byte   0x00                  /* Base (bits 16-23) */
    .byte   GDT_TYPE_CODE | GDT_DC_CODE | GDT_RW_CODE
    .byte   GDT_GRAN_4K | GDT_SZ_32BIT | 0x0F /* Flags + limit (bits 16-19) */
    .byte   0x00                  /* Base (bits 24-31) */
    .quad   0x0000000000000000    /* Base (bits 32-63) */

/* Kernel Data Segment */
    .word   0xFFFF
    .word   0x0000
    .byte   0x00
    .byte   GDT_TYPE_DATA | GDT_RW_DATA
    .byte   GDT_GRAN_4K | GDT_SZ_32BIT | 0x0F
    .byte   0x00
    .quad   0x0000000000000000

/* User Code Segment */
    .word   0xFFFF
    .word   0x0000
    .byte   0x00
    .byte   GDT_TYPE_CODE | GDT_DC_CODE | GDT_RW_CODE | GDT_DPL_USER
    .byte   GDT_GRAN_4K | GDT_SZ_32BIT | 0x0F
    .byte   0x00
    .quad   0x0000000000000000

/* User Data Segment */
    .word   0xFFFF
    .word   0x0000
    .byte   0x00
    .byte   GDT_TYPE_DATA | GDT_RW_DATA | GDT_DPL_USER
    .byte   GDT_GRAN_4K | GDT_SZ_32BIT | 0x0F
    .byte   0x00
    .quad   0x0000000000000000

/* TSS Descriptor (64-bit) */
    .word   0x0068                /* TSS size (104 bytes) */
    .word   0x0000                /* Base (bits 0-15) */
    .byte   0x00                  /* Base (bits 16-23) */
    .byte   0x89                  /* Type (64-bit TSS busy) + DPL 0 */
    .byte   0x00                  /* Granularity */
    .byte   0x00                  /* Base (bits 24-31) */
    .long   0x00000000            /* Base (bits 32-63) */
    .long   0x00000000            /* Reserved */

gdt_end:

/*
 * TSS (Task State Segment) - used for interrupt handling
 */
.bss
.align 16
.global tss
tss:
    .skip   104                   /* TSS size for 64-bit */

/*
 * Initialize GDT
 */
.section .text
.global gdt_init
.type gdt_init, @function

gdt_init:
    /* Load GDT */
    leaq    gdt_ptr(%rip), %rax
    lgdt    (%rax)

    /* Reload segment selectors */
    movw    $0x10, %ax    /* Kernel data selector */
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movw    %ax, %fs
    movw    %ax, %gs

    /* Far jump to reload CS */
    leaq    .Lreload_cs(%rip), %rax
    pushq   $0x08         /* Kernel code selector */
    pushq   %rax
    lretq

.Lreload_cs:
    /* Initialize TSS */
    leaq    tss(%rip), %rax
    movq    %rax, tss_base(%rip)

    /* Load TSS */
    movw    $0x28, %ax    /* TSS selector */
    ltr     %ax

    ret

/*
 * TSS base address (for TSS descriptor update)
 */
.section .data
.align 8
tss_base:
    .quad   0

.size gdt_init, . - gdt_init
