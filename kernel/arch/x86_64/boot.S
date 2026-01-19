/*
 * LuminaOS Boot Code
 * x86_64 Higher-Half Kernel Entry Point
 * Designed for Limine Bootloader
 */

#include "kernel/arch/x86_64/cpu_bits.h"

/* External symbols from linker script */
.extern _kernel_start
.extern _kernel_end
.extern KERNEL_VMA

/* Multiboot2 information */
.section .boot, "ax"

.global start
.type start, @function

/*
 * Entry point called by Limine bootloader
 * Limine passes:
 *   RDI - Pointer to limine_framebuffer_response
 *   RSI - Pointer to limine_memmap_response
 *   RDX - Pointer to limine_rsdp_response
 *   RCX - Pointer to limine_smp_response
 *   R8  - Pointer to limine_kernel_address_response
 */
start:
    /* Save boot parameters (Limine passes these in registers) */
    movq    %rdi, boot_framebuffer(%rip)
    movq    %rsi, boot_memmap(%rip)
    movq    %rdx, boot_rsdp(%rip)
    movq    %rcx, boot_smp(%rip)
    movq    %r8, boot_kernel_address(%rip)

    /* Disable interrupts during early boot */
    cli

    /* Load 64-bit GDT */
    leaq    gdt64_desc(%rip), %rax
    lgdt    (%rax)

    /* Far jump to 64-bit code segment */
    leaq    .L64bit_mode(%rip), %rax
    pushq   $0x10            /* Kernel code segment selector */
    pushq   %rax
    lretq

.L64bit_mode:
    /* Now in 64-bit mode */
    movq    $0x10, %rax      /* Kernel data segment selector */
    movq    %rax, %ds
    movq    %rax, %es
    movq    %rax, %ss
    movq    %rax, %fs
    movq    %rax, %gs

    /* Set up initial stack */
    leaq    _boot_stack_top(%rip), %rsp
    leaq    _boot_stack_top(%rip), %rbp

    /* Clear RFLAGS */
    pushq   $0
    popfq

    /* Set CR4 flags */
    movq    %cr4, %rax
    orq     $(CR4_PAE | CR4_PGE | CR4_OSXMMEXCPT), %rax
    movq    %rax, %cr4

    /* Enable PAE paging (required for x86_64) */
    movq    %cr3, %rax
    movq    %rax, %cr3

    /* Set LME flag in EFER (Extended Feature Enable Register) */
    movl    $0xC0000080, %ecx   /* EFER MSR number */
    rdmsr
    orl     $(EFER_LME | EFER_LMA | EFER_NXE), %eax
    wrmsr

    /* Enable paging */
    movq    %cr0, %rax
    orq     $(CR0_PG | CR0_WP), %rax
    movq    %rax, %cr0

    /* Jump to higher-half kernel */
    leaq    kmain(%rip), %rax
    jmpq    *%rax

    /* Should never reach here */
    jmp     .

/*
 * Boot stack for early initialization
 */
.section .bss, "aw", @nobits
.align 16
_boot_stack:
    .skip 16384      /* 16KB initial stack */
_boot_stack_top:

/*
 * Boot parameters storage (Limine information)
 */
.section .data, "aw", @nobits
.align 8
boot_framebuffer:
    .quad   0
boot_memmap:
    .quad   0
boot_rsdp:
    .quad   0
boot_smp:
    .quad   0
boot_kernel_address:
    .quad   0

/*
 * 64-bit GDT
 */
.section .data
.align 8

gdt64_desc:
    .word   gdt64_end - gdt64 - 1
    .quad   gdt64

gdt64:
    .quad   0x0000000000000000    /* Null descriptor */
    .quad   0x0020980000000000    /* Kernel code (ring 0, 64-bit) */
    .quad   0x0000920000000000    /* Kernel data (ring 0, writable) */
    .quad   0x0020F80000000000    /* User code (ring 3, 64-bit) */
    .quad   0x0000F20000000000    /* User data (ring 3, writable) */
    .quad   0x0000000000000000    /* TSS lower (placeholder) */
    .quad   0x0000000000000000    /* TSS upper (placeholder) */
gdt64_end:

/*
 * TSS for task switching
 */
.global tss_descriptor
tss_descriptor:
    .quad   0x0000890000000000    /* TSS type, present, 64-bit */
    .quad   0                     /* Reserved */

.size start, . - start
.type kmain, @function
