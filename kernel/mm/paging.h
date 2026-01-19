/*
 * LuminaOS Memory Management - Paging Header
 */

#ifndef __PAGING_H
#define __PAGING_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Page table entry counts
 */
#define PML4_ENTRIES   512
#define PDP_ENTRIES    512
#define PD_ENTRIES     512
#define PT_ENTRIES     512

/*
 * Page sizes
 */
#define PAGE_SIZE      4096
#define PAGE_MASK      (~(PAGE_SIZE - 1))

#define PD_SIZE        (2 * 1024 * 1024)  /* 2MB page */
#define PD_MASK        (~(PD_SIZE - 1))

#define PDP_SIZE       (1 * 1024 * 1024 * 1024)  /* 1GB page */
#define PDP_MASK       (~(PDP_SIZE - 1))

/*
 * Paging flags
 */
#define PTE_PRESENT    (1ULL << 0)
#define PTE_WRITABLE   (1ULL << 1)
#define PTE_USER       (1ULL << 2)
#define PTE_PWT        (1ULL << 3)
#define PTE_PCD        (1ULL << 4)
#define PTE_ACCESSED   (1ULL << 5)
#define PTE_DIRTY      (1ULL << 6)
#define PTE_SIZE       (1ULL << 7)
#define PTE_GLOBAL     (1ULL << 8)
#define PTE_PAT        (1ULL << 12)
#define PTE_NX         (1ULL << 63)

#define PDE_PRESENT    PTE_PRESENT
#define PDE_WRITABLE   PTE_WRITABLE
#define PDE_USER       PTE_USER
#define PDE_SIZE       PTE_SIZE
#define PDE_GLOBAL     PTE_GLOBAL

/*
 * Memory region types (for page attribute changes)
 */
#define MEMREGION_FREE         0
#define MEMREGION_KERNEL       1
#define MEMREGION_MODULES      2
#define MEMREGION_USER         3
#define MEMREGION_IO           4
#define MEMREGION_RESERVED     5

/*
 * Page table entry structure
 */
typedef struct {
    uint64_t present    : 1;
    uint64_t writable   : 1;
    uint64_t user       : 1;
    uint64_t pwt        : 1;
    uint64_t pcd        : 1;
    uint64_t accessed   : 1;
    uint64_t dirty      : 1;
    uint64_t size       : 1;
    uint64_t global     : 1;
    uint64_t available  : 3;
    uint64_t pat        : 1;
    uint64_t reserved   : 18;
    uint64_t addr       : 31;
    uint64_t nx         : 1;
} pte_t;

typedef struct {
    uint64_t present    : 1;
    uint64_t writable   : 1;
    uint64_t user       : 1;
    uint64_t pwt        : 1;
    uint64_t pcd        : 1;
    uint64_t accessed   : 1;
    uint64_t dirty      : 1;
    uint64_t size       : 1;
    uint64_t global     : 1;
    uint64_t available  : 3;
    uint64_t pat        : 1;
    uint64_t reserved   : 18;
    uint64_t addr       : 31;
    uint64_t nx         : 1;
} pde_t;

typedef struct {
    uint64_t present    : 1;
    uint64_t writable   : 1;
    uint64_t user       : 1;
    uint64_t pwt        : 1;
    uint64_t pcd        : 1;
    uint64_t accessed   : 1;
    uint64_t dirty      : 1;
    uint64_t size       : 1;
    uint64_t global     : 1;
    uint64_t available  : 3;
    uint64_t pat        : 1;
    uint64_t reserved   : 18;
    uint64_t addr       : 31;
    uint64_t nx         : 1;
} pdpe_t;

typedef struct {
    uint64_t present    : 1;
    uint64_t writable   : 1;
    uint64_t user       : 1;
    uint64_t pwt        : 1;
    uint64_t pcd        : 1;
    uint64_t accessed   : 1;
    uint64_t dirty      : 1;
    uint64_t size       : 1;
    uint64_t global     : 1;
    uint64_t available  : 3;
    uint64_t pat        : 1;
    uint64_t reserved   : 18;
    uint64_t addr       : 31;
    uint64_t nx         : 1;
} pml4e_t;

/*
 * Paging functions
 */
int mm_initialize(void);
int paging_map(uint64_t virt, uint64_t phys, uint64_t flags);
int paging_unmap(uint64_t virt);
uint64_t paging_virt_to_phys(uint64_t virt);
bool paging_is_mapped(uint64_t virt);
int kernel_identity_map(uint64_t virt, size_t size);
uint64_t *paging_get_kernel_pml4(void);
void paging_switch_table(uint64_t *pml4);

/*
 * TLB operations
 */
static inline void invlpg(uint64_t virt) {
    __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
}

static inline void invltlb(void) {
    __asm__ volatile ("mov %%cr3, %%rax; mov %%rax, %%cr3" : : : "rax", "memory");
}

static inline void invltlb_range(uint64_t start, size_t size) {
    uint64_t end = start + size;
    for (uint64_t addr = start; addr < end; addr += PAGE_SIZE) {
        invlpg(addr);
    }
}

#endif /* __PAGING_H */
