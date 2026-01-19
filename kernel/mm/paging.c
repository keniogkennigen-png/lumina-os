/*
 * LuminaOS Memory Management - Paging
 * x86_64 4-level paging implementation
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "kernel/arch/x86_64/cpu_bits.h"
#include "kernel/mm/paging.h"
#include "kernel/mm/physical.h"

/* Page table structures */
static uint64_t pml4_table[PML4_ENTRIES] __attribute__((aligned(PAGE_SIZE)));
static uint64_t pdp_table[PDP_ENTRIES] __attribute__((aligned(PAGE_SIZE)));
static uint64_t *pd_tables[PDP_ENTRIES] = {NULL};
static uint64_t *pt_tables[PDP_ENTRIES * PD_ENTRIES] = {NULL};

/* Kernel page table root */
static uint64_t *kernel_pml4 = pml4_table;

/*
 * Get a PML4 entry index from virtual address
 */
static inline size_t get_pml4_index(uint64_t virt) {
    return (virt >> PML4_SHIFT) & 0x1FF;
}

/*
 * Get a PDP entry index from virtual address
 */
static inline size_t get_pdp_index(uint64_t virt) {
    return (virt >> PDP_SHIFT) & 0x1FF;
}

/*
 * Get a PD entry index from virtual address
 */
static inline size_t get_pd_index(uint64_t virt) {
    return (virt >> PD_SHIFT) & 0x1FF;
}

/*
 * Get a PT entry index from virtual address
 */
static inline size_t get_pt_index(uint64_t virt) {
    return (virt >> PT_SHIFT) & 0x1FF;
}

/*
 * Initialize paging system
 */
int mm_initialize(void) {
    /* Clear PML4 table */
    for (size_t i = 0; i < PML4_ENTRIES; i++) {
        pml4_table[i] = 0;
    }

    /* Set up identity mapping for low 1GB (for early boot) */
    /* This allows us to access physical memory directly during init */
    pml4_table[0] = ((uint64_t)pdp_table) | PTE_PRESENT | PTE_WRITABLE | PTE_USER;

    /* Clear PDP table */
    for (size_t i = 0; i < PDP_ENTRIES; i++) {
        pdp_table[i] = 0;
    }

    /* Set up identity mapping for first 1GB */
    pdp_table[0] = ((uint64_t)pd_tables[0]) | PTE_PRESENT | PTE_WRITABLE | PTE_USER;

    /* Create page directory for first 1GB */
    pd_tables[0] = (uint64_t *)phys_alloc_page();
    if (!pd_tables[0]) {
        return -1;
    }

    /* Clear PD table */
    for (size_t i = 0; i < PD_ENTRIES; i++) {
        pd_tables[0][i] = 0;
    }

    /* Map first 1GB using 2MB pages */
    for (size_t i = 0; i < PD_ENTRIES; i++) {
        pd_tables[0][i] = (i * PD_SIZE) | PTE_PRESENT | PTE_WRITABLE |
                          PTE_SIZE | PTE_ACCESSED | PTE_DIRTY;
    }

    /* Map kernel at higher half */
    kernel_identity_map(KERNEL_BASE, KERNEL_SIZE);

    /* Load PML4 into CR3 */
    write_cr3((uint64_t)pml4_table);

    return 0;
}

/*
 * Map a virtual address to a physical address with given flags
 */
int paging_map(uint64_t virt, uint64_t phys, uint64_t flags) {
    size_t pml4_idx = get_pml4_index(virt);
    size_t pdp_idx = get_pdp_index(virt);
    size_t pd_idx = get_pd_index(virt);
    size_t pt_idx = get_pt_index(virt);

    /* Check if PDP entry exists */
    if (!(pml4_table[pml4_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pdp = (uint64_t *)(pml4_table[pml4_idx] & PAGE_MASK);

    /* Check if PD entry exists */
    if (!(pdp[pdp_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pd = (uint64_t *)(pdp[pdp_idx] & PAGE_MASK);

    /* Check if PT entry exists */
    if (!(pd[pd_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pt = (uint64_t *)(pd[pd_idx] & PAGE_MASK);

    /* Set the mapping */
    pt[pt_idx] = (phys & PAGE_MASK) | flags | PTE_PRESENT;

    /* Invalidate TLB for this page */
    invlpg(virt);

    return 0;
}

/*
 * Unmap a virtual address
 */
int paging_unmap(uint64_t virt) {
    size_t pml4_idx = get_pml4_index(virt);
    size_t pdp_idx = get_pdp_index(virt);
    size_t pd_idx = get_pd_index(virt);
    size_t pt_idx = get_pt_index(virt);

    /* Check if mapping exists */
    if (!(pml4_table[pml4_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pdp = (uint64_t *)(pml4_table[pml4_idx] & PAGE_MASK);

    if (!(pdp[pdp_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pd = (uint64_t *)(pdp[pdp_idx] & PAGE_MASK);

    if (!(pd[pd_idx] & PTE_PRESENT)) {
        return -1;
    }

    uint64_t *pt = (uint64_t *)(pd[pd_idx] & PAGE_MASK);

    /* Clear the mapping */
    pt[pt_idx] = 0;

    /* Invalidate TLB */
    invlpg(virt);

    return 0;
}

/*
 * Get physical address for a virtual address
 */
uint64_t paging_virt_to_phys(uint64_t virt) {
    size_t pml4_idx = get_pml4_index(virt);
    size_t pdp_idx = get_pdp_index(virt);
    size_t pd_idx = get_pd_index(virt);
    size_t pt_idx = get_pt_index(virt);

    /* Check PML4 */
    if (!(pml4_table[pml4_idx] & PTE_PRESENT)) {
        return 0;
    }

    uint64_t *pdp = (uint64_t *)(pml4_table[pml4_idx] & PAGE_MASK);

    /* Check PDP */
    if (!(pdp[pdp_idx] & PTE_PRESENT)) {
        return 0;
    }

    /* Check for large page (1GB) */
    if (pdp[pdp_idx] & PTE_SIZE) {
        return (pdp[pdp_idx] & PAGE_MASK & ~(PDP_SIZE - 1)) |
               (virt & (PDP_SIZE - 1));
    }

    uint64_t *pd = (uint64_t *)(pdp[pdp_idx] & PAGE_MASK);

    /* Check PD */
    if (!(pd[pd_idx] & PTE_PRESENT)) {
        return 0;
    }

    /* Check for large page (2MB) */
    if (pd[pd_idx] & PTE_SIZE) {
        return (pd[pd_idx] & PAGE_MASK & ~(PD_SIZE - 1)) |
               (virt & (PD_SIZE - 1));
    }

    uint64_t *pt = (uint64_t *)(pd[pd_idx] & PAGE_MASK);

    /* Check PT */
    if (!(pt[pt_idx] & PTE_PRESENT)) {
        return 0;
    }

    return (pt[pt_idx] & PAGE_MASK) | (virt & (PAGE_SIZE - 1));
}

/*
 * Check if a virtual address is mapped
 */
bool paging_is_mapped(uint64_t virt) {
    return paging_virt_to_phys(virt) != 0;
}

/*
 * Identity map a region of memory
 */
int kernel_identity_map(uint64_t virt, size_t size) {
    uint64_t aligned_virt = PAGE_ALIGN(virt);
    uint64_t end = virt + size;
    uint64_t aligned_end = PAGE_ALIGN(end);
    uint64_t offset = virt & ~PAGE_MASK;

    /* Use 2MB pages for kernel mapping */
    for (uint64_t addr = aligned_virt; addr < aligned_end; addr += PD_SIZE) {
        size_t pml4_idx = get_pml4_index(addr);
        size_t pdp_idx = get_pdp_index(addr);
        size_t pd_idx = get_pd_index(addr);

        /* Allocate PDP if needed */
        if (!(pml4_table[pml4_idx] & PTE_PRESENT)) {
            uint64_t *pdp = (uint64_t *)phys_alloc_page();
            if (!pdp) {
                return -1;
            }
            for (size_t i = 0; i < PDP_ENTRIES; i++) {
                pdp[i] = 0;
            }
            pml4_table[pml4_idx] = (uint64_t)pdp | PTE_PRESENT |
                                    PTE_WRITABLE | PTE_USER;
        }

        uint64_t *pdp = (uint64_t *)(pml4_table[pml4_idx] & PAGE_MASK);

        /* Allocate PD if needed */
        if (!(pdp[pdp_idx] & PTE_PRESENT)) {
            uint64_t *pd = (uint64_t *)phys_alloc_page();
            if (!pd) {
                return -1;
            }
            for (size_t i = 0; i < PD_ENTRIES; i++) {
                pd[i] = 0;
            }
            pdp[pdp_idx] = (uint64_t)pd | PTE_PRESENT |
                           PTE_WRITABLE | PTE_USER;
        }

        uint64_t *pd = (uint64_t *)(pdp[pdp_idx] & PAGE_MASK);

        /* Create 2MB page mapping */
        pd[pd_idx] = (addr) | PTE_PRESENT | PTE_WRITABLE |
                     PTE_SIZE | PTE_ACCESSED | PTE_DIRTY | PTE_GLOBAL;
    }

    /* Flush TLB for mapped region */
    invltlb_range(aligned_virt, aligned_end - aligned_virt);

    return 0;
}

/*
 * Get kernel page table root
 */
uint64_t *paging_get_kernel_pml4(void) {
    return kernel_pml4;
}

/*
 * Switch to a new page table
 */
void paging_switch_table(uint64_t *pml4) {
    write_cr3((uint64_t)pml4);
    kernel_pml4 = pml4;
}
