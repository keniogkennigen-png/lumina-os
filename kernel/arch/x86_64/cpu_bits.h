/*
 * LuminaOS CPU Architecture Definitions
 * x86_64 Architecture Header
 */

#ifndef __CPU_BITS_H
#define __CPU_BITS_H

#include <stdint.h>

/*
 * Page Table Entry Flags (PTE)
 */
#define PTE_PRESENT      (1ULL << 0)
#define PTE_WRITABLE     (1ULL << 1)
#define PTE_USER         (1ULL << 2)
#define PTE_PWT          (1ULL << 3)
#define PTE_PCD          (1ULL << 4)
#define PTE_ACCESSED     (1ULL << 5)
#define PTE_DIRTY        (1ULL << 6)
#define PTE_SIZE         (1ULL << 7)
#define PTE_GLOBAL       (1ULL << 8)
#define PTE_PAT          (1ULL << 12)
#define PTE_NX           (1ULL << 63)

/*
 * Page Directory/Pointer Flags
 */
#define PDP_PRESENT      PTE_PRESENT
#define PDP_WRITABLE     PTE_WRITABLE
#define PDP_USER         PTE_USER
#define PDP_ACCESSED     PTE_ACCESSED
#define PDP_SIZE         (1ULL << 7)

#define PML4_PRESENT     PDP_PRESENT
#define PML4_WRITABLE    PDP_WRITABLE
#define PML4_USER        PDP_USER
#define PML4_ACCESSED    PDP_ACCESSED

/*
 * Control Register Flags
 */
#define CR0_PG           (1ULL << 31)   /* Paging */
#define CR0_WP           (1ULL << 16)   /* Write Protect */
#define CR0_NE           (1ULL << 5)    /* Numeric Error */
#define CR0_ET           (1ULL << 4)    /* Extension Type */
#define CR0_TS           (1ULL << 3)    /* Task Switched */
#define CR0_EM           (1ULL << 2)    /* Emulation */
#define CR0_MP           (1ULL << 1)    /* Monitor Coprocessor */
#define CR0_PE           (1ULL << 0)    /* Protection Enable */

#define CR4_PAE          (1ULL << 5)    /* Physical Address Extension */
#define CR4_PGE          (1ULL << 7)    /* Page Global Enable */
#define CR4_OSFXSR       (1ULL << 9)    /* FXSAVE/FXRSTOR */
#define CR4_OSXMMEXCPT   (1ULL << 10)   /* SIMD Exception */
#define CR4_VMXE         (1ULL << 13)   /* VMX Enable */
#define CR4_SMXE         (1ULL << 14)   /* SMX Enable */
#define CR4_PCIDE        (1ULL << 17)   /* PCID */
#define CR4_OSXSAVE      (1ULL << 18)   /* XSAVE */
#define CR4_SMEP         (1ULL << 25)   /* SMEP */
#define CR4_SMAP         (1ULL << 26)   /* SMAP */

#define CR3_PWT          (1ULL << 3)    /* Page Write-Through */
#define CR3_PCD          (1ULL << 4)    /* Page Cache Disable */
#define CR3_NO_FLUSH     (1ULL << 63)   /* No-flush PCID */

/*
 * EFER MSR (Extended Feature Enable Register)
 */
#define EFER_SCE         (1ULL << 0)    /* System Call Extensions */
#define EFER_LME         (1ULL << 8)    /* Long Mode Enable */
#define EFER_LMA         (1ULL << 10)   /* Long Mode Active */
#define EFER_NXE         (1ULL << 11)   /* Execute Disable */
#define EFER_SVME        (1ULL << 12)   /* Secure Virtual Machine */
#define EFER_LMSLE       (1ULL << 13)   /* Long Mode Segment Limit */
#define EFER_FFXSR       (1ULL << 14)   /* Fast FXSAVE/FXRSTOR */
#define EFER_TCE         (1ULL << 15)   /* Translation Cache Extension */

/*
 * GDT Type/Specific Flags
 */
#define GDT_TYPE_CODE    0x9
#define GDT_TYPE_DATA    0x2
#define GDT_TYPE_TSS     0x9

#define GDT_DC_CODE      (1 << 2)       /* Conforming code */
#define GDT_DC_DATA      (1 << 2)       /* Direction */
#define GDT_RW_CODE      (1 << 1)       /* Readable */
#define GDT_RW_DATA      (1 << 1)       /* Writable */
#define GDT_DPL_USER     (3 << 5)       /* User privilege */
#define GDT_PRESENT      (1 << 7)       /* Segment present */

#define GDT_GRAN_4K      (1 << 7)       /* 4K granularity */
#define GDT_SZ_32BIT     (1 << 6)       /* 32-bit segment */

/*
 * IDT Type/Attributes
 */
#define IDT_TYPE_INTERRUPT 0xE
#define IDT_TYPE_TRAP      0xF
#define IDT_PRESENT        (1 << 7)
#define IDT_DPL_0          (0 << 5)
#define IDT_DPL_3          (3 << 5)

/*
 * TSS Flags
 */
#define TSS_TYPE_BUSY      (1 << 9)

/*
 * IST Configuration
 */
#define IST_ENTRIES        8
#define IST_SIZE           4096

/*
 * CPU Features (CPUID)
 */
#define CPUID_FEAT_EDX_PAE      (1 << 6)
#define CPUID_FEAT_EDX_MSR      (1 << 5)
#define CPUID_FEAT_EDX_APIC     (1 << 9)
#define CPUID_FEAT_EDX_XSAVE    (1 << 26)
#define CPUID_FEAT_EDX_RDTSCP   (1 << 27)
#define CPUID_FEAT_EDX_64BIT    (1 << 29)

#define CPUID_FEAT_ECX_SSE3     (1 << 0)
#define CPUID_FEAT_ECX_SSSE3    (1 << 9)
#define CPUID_FEAT_ECX_SSE4_1   (1 << 19)
#define CPUID_FEAT_ECX_SSE4_2   (1 << 20)
#define CPUID_FEAT_ECX_AVX      (1 << 28)
#define CPUID_FEAT_ECX_RDRAND   (1 << 30)

#define CPUID_FEAT_EXT_EDX_LM   (1 << 29)   /* Long Mode */
#define CPUID_FEAT_EXT_EDX_NX   (1 << 20)   /* Execute Disable */

/*
 * MSR Registers
 */
#define MSR_EFER            0xC0000080
#define MSR_STAR            0xC0000081
#define MSR_LSTAR           0xC0000082
#define MSR_CSTAR           0xC0000083
#define MSR_SYSCALL_FLAG    0xC0000084
#define MSR_FS_BASE         0xC0000100
#define MSR_GS_BASE         0xC0000101
#define MSR_KERNEL_GS_BASE  0xC0000102

/*
 * Interrupt/Virtual Memory Constants
 */
#define PAGE_SIZE           4096
#define PAGE_MASK           (~(PAGE_SIZE - 1))
#define PAGE_ALIGN(addr)    (((addr) + PAGE_SIZE - 1) & PAGE_MASK)

#define PML4_SHIFT          39
#define PDP_SHIFT           30
#define PD_SHIFT            21
#define PT_SHIFT            12

#define PML4_INDEX(addr)    (((addr) >> PML4_SHIFT) & 0x1FF)
#define PDP_INDEX(addr)     (((addr) >> PDP_SHIFT) & 0x1FF)
#define PD_INDEX(addr)      (((addr) >> PD_SHIFT) & 0x1FF)
#define PT_INDEX(addr)      (((addr) >> PT_SHIFT) & 0x1FF)

#define VIRT_TO_PML4(addr)  PML4_INDEX(addr)
#define VIRT_TO_PDP(addr)   PDP_INDEX(addr)
#define VIRT_TO_PD(addr)    PD_INDEX(addr)
#define VIRT_TO_PT(addr)    PT_INDEX(addr)

/*
 * Predefined Virtual Addresses
 */
#define KERNEL_BASE         0xFFFFFFFF80000000ULL
#define KERNEL_SIZE         0x20000000          /* 512MB kernel space */
#define KERNEL_END          (KERNEL_BASE + KERNEL_SIZE)
#define HIGHER_HALF_OFFSET  0xFFFF800000000000ULL

#define VMALLOC_START       0xFFFF800000000000ULL
#define VMALLOC_END         0xFFFF880000000000ULL
#define VMAP_START          0xFFFF888000000000ULL
#define VMAP_END            0xFFFFC00000000000ULL
#define KERNEL_MODULES      0xFFFFC00000000000ULL
#define MODULES_END         0xFFFFC10000000000ULL
#define KERNEL_HEAP         0xFFFFC20000000000ULL
#define USERSPACE_START     0x0000000000400000ULL
#define USERSPACE_END       0x00007FFFFFFFFFFFULL

/*
 * Physical Memory Addresses
 */
#define LOW_MEMORY_SIZE     0x100000             /* 1MB low memory */
#define HIGH_MEMORY_START   0x100000             /* Start of high memory */

/*
 * Interrupt Numbers
 */
#define IRQ0_TIMER          32
#define IRQ1_KEYBOARD       33
#define IRQ12_MOUSE         44
#define IRQ14_ATA1          46

#define ISR_DE              0   /* Divide Error */
#define ISR_DB              1   /* Debug Exception */
#define ISR_NMI             2   /* Non-Maskable Interrupt */
#define ISR_BP              3   /* Breakpoint */
#define ISR_OF              4   /* Overflow */
#define ISR_BR              5   /* Bound Range Exceeded */
#define ISR_UD              6   /* Invalid Opcode */
#define ISR_NM              7   /* Device Not Available */
#define ISR_DF              8   /* Double Fault */
#define ISR_TS              10  /* Invalid TSS */
#define ISR_NP              11  /* Segment Not Present */
#define ISR_SS              12  /* Stack-Segment Fault */
#define ISR_GP              13  /* General Protection Fault */
#define ISR_PF              14  /* Page Fault */
#define ISR_MF              16  /* x87 FPU Floating-Point */
#define ISR_AC              17  /* Alignment Check */
#define ISR_MC              18  /* Machine Check */
#define ISR_XM              19  /* SIMD Floating-Point */
#define ISR_VE              20  /* Virtualization Exception */
#define ISR_CP              21  /* Control Protection */
#define ISR_SYSCALL         128 /* System Call */

/*
 * System V ABI Register Usage (System Call Convention)
 */
#define SYSCALL_ARG0        %rdi
#define SYSCALL_ARG1        %rsi
#define SYSCALL_ARG2        %rdx
#define SYSCALL_ARG3        %r10
#define SYSCALL_ARG4        %r8
#define SYSCALL_ARG5        %r9
#define SYSCALL_RET         %rax

/*
 * Inline Assembly Macros
 */
#define outb(port, value)   __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port))
#define inb(port)           ({ uint8_t _v; __asm__ volatile ("inb %1, %0" : "=a"(_v) : "Nd"(port)); _v; })

#define outw(port, value)   __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port))
#define inw(port)           ({ uint16_t _v; __asm__ volatile ("inw %1, %0" : "=a"(_v) : "Nd"(port)); _v; })

#define outl(port, value)   __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port))
#define inl(port)           ({ uint32_t _v; __asm__ volatile ("inl %1, %0" : "=a"(_v) : "Nd"(port)); _v; })

#define hlt()               __asm__ volatile ("hlt" : : : "memory")
#define cli()               __asm__ volatile ("cli" : : : "memory")
#define sti()               __asm__ volatile ("sti" : : : "memory")
#define nop()               __asm__ volatile ("nop")

#define rdmsr(msr, low, high) \
    __asm__ volatile ("rdmsr" : "=a"(low), "=d"(high) : "c"(msr))

#define wrmsr(msr, low, high) \
    __asm__ volatile ("wrmsr" : : "a"(low), "d"(high), "c"(msr))

#define cpuid(op, a, b, c, d) \
    __asm__ volatile ("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(op))

#define read_cr0()          ({ uint64_t _cr0; __asm__ volatile ("mov %%cr0, %0" : "=r"(_cr0)); _cr0; })
#define write_cr0(cr0)      __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0))

#define read_cr2()          ({ uint64_t _cr2; __asm__ volatile ("mov %%cr2, %0" : "=r"(_cr2)); _cr2; })
#define write_cr2(cr2)      __asm__ volatile ("mov %0, %%cr2" : : "r"(cr2))

#define read_cr3()          ({ uint64_t _cr3; __asm__ volatile ("mov %%cr3, %0" : "=r"(_cr3)); _cr3; })
#define write_cr3(cr3)      __asm__ volatile ("mov %0, %%cr3" : : "r"(cr3))

#define read_cr4()          ({ uint64_t _cr4; __asm__ volatile ("mov %%cr4, %0" : "=r"(_cr4)); _cr4; })
#define write_cr4(cr4)      __asm__ volatile ("mov %0, %%cr4" : : "r"(cr4))

#define read_eflags()       ({ uint64_t _ef; __asm__ volatile ("pushfq; pop %0" : "=r"(_ef)); _ef; })
#define write_eflags(ef)    __asm__ volatile ("push %0; popfq" : : "r"(ef))

#define read_rsp()          ({ uint64_t _rsp; __asm__ volatile ("mov %%rsp, %0" : "=r"(_rsp)); _rsp; })
#define write_rsp(rsp)      __asm__ volatile ("mov %0, %%rsp" : : "r"(rsp))

#define read_rbp()          ({ uint64_t _rbp; __asm__ volatile ("mov %%rbp, %0" : "=r"(_rbp)); _rbp; })
#define write_rbp(rbp)      __asm__ volatile ("mov %0, %%rbp" : : "r"(rbp))

/*
 * Model Specific Registers (MSR) access functions
 */
static inline uint64_t msr_read(uint32_t msr) {
    uint64_t low, high;
    rdmsr(msr, low, high);
    return (high << 32) | low;
}

static inline void msr_write(uint32_t msr, uint64_t value) {
    wrmsr(msr, value & 0xFFFFFFFF, value >> 32);
}

#endif /* __CPU_BITS_H */
