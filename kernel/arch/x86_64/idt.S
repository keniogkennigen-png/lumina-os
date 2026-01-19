/*
 * LuminaOS Interrupt Descriptor Table (IDT)
 * x86_64 Architecture - 64-bit Interrupt Gates
 */

#include "kernel/arch/x86_64/cpu_bits.h"

.section .data
.align 8

/*
 * IDT Pointer (for LIDT instruction)
 */
.global idt_ptr
idt_ptr:
    .short  IDT_ENTRIES * 16 - 1   /* IDT limit */
    .quad   idt                     /* IDT base address */

/*
 * IDT Entry Structure (64-bit):
 *   Bits 0-15:  Offset (bits 0-15)
 *   Bits 16-31: Selector
 *   Bits 32-39: Reserved (IST or zero)
 *   Bits 40-47: Type/attributes
 *   Bits 48-55: Offset (bits 16-23)
 *   Bits 56-63: Offset (bits 24-31)
 *   Bits 64-95: Offset (bits 32-63)
 *   Bits 96-127: Reserved (must be 0)
 */

/* Macro to create IDT entry */
.macro idt_entry index, handler
    .word   \handler & 0xFFFF           /* Offset (bits 0-15) */
    .word   0x08                         /* Code selector */
    .byte   0x00                         /* IST (0 = default) */
    .byte   IDT_TYPE_INTERRUPT | IDT_DPL_0 | IDT_PRESENT
    .word   (\handler >> 16) & 0xFFFF    /* Offset (bits 16-23) */
    .long   (\handler >> 32) & 0xFFFFFFFF /* Offset (bits 32-63) */
    .long   0x00000000                   /* Reserved */
.endm

/*
 * IDT Entries (256 entries for x86_64)
 */
idt:
    /* CPU Exceptions (0-31) */
    idt_entry 0, isr0_handler        /* #DE - Divide Error */
    idt_entry 1, isr1_handler        /* #DB - Debug Exception */
    idt_entry 2, isr2_handler        /* NMI */
    idt_entry 3, isr3_handler        /* #BP - Breakpoint */
    idt_entry 4, isr4_handler        /* #OF - Overflow */
    idt_entry 5, isr5_handler        /* #BR - Bound Range Exceeded */
    idt_entry 6, isr6_handler        /* #UD - Invalid Opcode */
    idt_entry 7, isr7_handler        /* #NM - Device Not Available */
    idt_entry 8, isr8_handler        /* #DF - Double Fault */
    idt_entry 9, isr9_handler        /* Coprocessor Segment Overrun */
    idt_entry 10, isr10_handler       /* #TS - Invalid TSS */
    idt_entry 11, isr11_handler       /* #NP - Segment Not Present */
    idt_entry 12, isr12_handler       /* #SS - Stack-Segment Fault */
    idt_entry 13, isr13_handler       /* #GP - General Protection Fault */
    idt_entry 14, isr14_handler       /* #PF - Page Fault */
    idt_entry 15, isr15_handler       /* Reserved */
    idt_entry 16, isr16_handler       /* #MF - x87 FPU Floating-Point Error */
    idt_entry 17, isr17_handler       /* #AC - Alignment Check */
    idt_entry 18, isr18_handler       /* #MC - Machine Check */
    idt_entry 19, isr19_handler       /* #XM - SIMD Floating-Point Exception */
    idt_entry 20, isr20_handler       /* #VE - Virtualization Exception */
    idt_entry 21, isr21_handler       /* Reserved (21-31) */
    idt_entry 22, isr22_handler
    idt_entry 23, isr23_handler
    idt_entry 24, isr24_handler
    idt_entry 25, isr25_handler
    idt_entry 26, isr26_handler
    idt_entry 27, isr27_handler
    idt_entry 28, isr28_handler
    idt_entry 29, isr29_handler
    idt_entry 30, isr30_handler
    idt_entry 31, isr31_handler

    /* Hardware Interrupts (32-47) */
    idt_entry 32, irq0_handler       /* PIT Timer */
    idt_entry 33, irq1_handler       /* Keyboard */
    idt_entry 34, irq2_handler       /* Cascaded IRQ2 */
    idt_entry 35, irq3_handler       /* COM2/COM4 */
    idt_entry 36, irq4_handler       /* COM1/COM3 */
    idt_entry 37, irq5_handler       /* LPT2 */
    idt_entry 38, irq6_handler       /* Floppy Disk */
    idt_entry 39, irq7_handler       /* LPT1/Realtime Clock */
    idt_entry 40, irq8_handler       /* CMOS RTC */
    idt_entry 41, irq9_handler       /* ACPI SCI */
    idt_entry 42, irq10_handler      /* Reserved */
    idt_entry 43, irq11_handler      /* Reserved */
    idt_entry 44, irq12_handler      /* PS/2 Mouse */
    idt_entry 45, irq13_handler      /* FPU / Coprocessor */
    idt_entry 46, irq14_handler      /* Primary ATA */
    idt_entry 47, irq15_handler      /* Secondary ATA */

    /* Syscall and additional vectors (48-255) */
    idt_entry 48, syscall_handler    /* System Call (user space) */
    .fill   (256 - 49) * 8, 1, 0x00 /* Fill remaining entries */

idt_end:

#define IDT_ENTRIES 256

/*
 * Interrupt Stack Table (IST) - used for reliable interrupt handling
 */
.bss
.align 16
.global ist_stacks
ist_stacks:
    .skip   IST_ENTRIES * IST_SIZE   /* IST_STACK_SIZE * 8 */

/*
 * Load IDT and initialize interrupt handling
 */
.section .text
.global idt_init
.type idt_init, @function

idt_init:
    /* Load IDT */
    leaq    idt_ptr(%rip), %rax
    lidt    (%rax)

    /* Initialize PIC if needed (for legacy IRQ handling) */
    /* Modern systems use APIC, but we support both */

    ret

/*
 * Exception handlers (ISRs)
 * These are called from the common interrupt stub
 */
.section .text
.global isr0_handler, isr1_handler, isr2_handler, isr3_handler
.global isr4_handler, isr5_handler, isr6_handler, isr7_handler
.global isr8_handler, isr9_handler, isr10_handler, isr11_handler
.global isr12_handler, isr13_handler, isr14_handler, isr15_handler
.global isr16_handler, isr17_handler, isr18_handler, isr19_handler
.global isr20_handler, isr21_handler, isr22_handler, isr23_handler
.global isr24_handler, isr25_handler, isr26_handler, isr27_handler
.global isr28_handler, isr29_handler, isr30_handler, isr31_handler

.macro isr_handler name, vector
.global \name
.type \name, @function
\name:
    /* Push error code (if applicable) */
    pushq   $\vector
    jmp     common_interrupt_handler
.endm

isr_handler isr0_handler, 0
isr_handler isr1_handler, 1
isr_handler isr2_handler, 2
isr_handler isr3_handler, 3
isr_handler isr4_handler, 4
isr_handler isr5_handler, 5
isr_handler isr6_handler, 6
isr_handler isr7_handler, 7
isr_handler isr8_handler, 8   /* Has error code, but we push our own */
isr_handler isr9
isr_handler isr10_handler, 109_handler, 
isr_handler isr11_handler, 11
isr_handler isr12_handler, 12
isr_handler isr13_handler, 13
isr_handler isr14_handler, 14
isr_handler isr15_handler, 15
isr_handler isr16_handler, 16
isr_handler isr17_handler, 17
isr_handler isr18_handler, 18
isr_handler isr19_handler, 19
isr_handler isr20_handler, 20
isr_handler isr21_handler, 21
isr_handler isr22_handler, 22
isr_handler isr23_handler, 23
isr_handler isr24_handler, 24
isr_handler isr25_handler, 25
isr_handler isr26_handler, 26
isr_handler isr27_handler, 27
isr_handler isr28_handler, 28
isr_handler isr29_handler, 29
isr_handler isr30_handler, 30
isr_handler isr31_handler, 31

/*
 * IRQ Handlers (32-47)
 */
.global irq0_handler, irq1_handler, irq2_handler, irq3_handler
.global irq4_handler, irq5_handler, irq6_handler, irq7_handler
.global irq8_handler, irq9_handler, irq10_handler, irq11_handler
.global irq12_handler, irq13_handler, irq14_handler, irq15_handler

.macro irq_handler num
.global irq\num\_handler
.type irq\num\_handler, @function
irq\num\_handler:
    pushq   $\num
    jmp     common_interrupt_handler
.endm

irq_handler 0
irq_handler 1
irq_handler 2
irq_handler 3
irq_handler 4
irq_handler 5
irq_handler 6
irq_handler 7
irq_handler 8
irq_handler 9
irq_handler 10
irq_handler 11
irq_handler 12
irq_handler 13
irq_handler 14
irq_handler 15

/*
 * Syscall handler (vector 64)
 */
.global syscall_handler
.type syscall_handler, @function
syscall_handler:
    pushq   $0x80    /* Vector number for syscalls */
    jmp     common_interrupt_handler

/*
 * Common interrupt handler
 * Saves all registers and calls C handler
 */
.section .text
.align 16
.global common_interrupt_handler
.type common_interrupt_handler, @function

common_interrupt_handler:
    /* Save general purpose registers */
    pushq   %rax
    pushq   %rbx
    pushq   %rcx
    pushq   %rdx
    pushq   %rsi
    pushq   %rdi
    pushq   %rbp
    pushq   %r8
    pushq   %r9
    pushq   %r10
    pushq   %r11
    pushq   %r12
    pushq   %r13
    pushq   %r14
    pushq   %r15

    /* Save error code and vector */
    movq    %rsp, %rdi      /* First arg: stack pointer */
    movq    16(%rsp), %rsi  /* Second arg: error code */
    movq    24(%rsp), %rdx  /* Third arg: vector number */

    /* Call C interrupt handler */
    call    interrupt_handler

    /* Restore registers and return from interrupt */
    popq    %r15
    popq    %r14
    popq    %r13
    popq    %r12
    popq    %r11
    popq    %r10
    popq    %r9
    popq    %r8
    popq    %rbp
    popq    %rdi
    popq    %rsi
    popq    %rdx
    popq    %rcx
    popq    %rbx
    popq    %rax

    addq    $16, %rsp       /* Remove error code and vector */
    iretq                   /* Return from interrupt */

.size idt_init, . - idt_init
