/*
 * LuminaOS Physical Memory Allocator Header
 */

#ifndef __PHYSICAL_H
#define __PHYSICAL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * Memory types (from Limine)
 */
#define LIMINE_MEMMAP_USABLE             1
#define LIMINE_MEMMAP_RESERVED           2
#define LIMINE_MEMMAP_ACPI_RECLAIMABLE   3
#define LIMINE_MEMMAP_ACPI_NVS           4
#define LIMINE_MEMMAP_BAD_MEMORY         5
#define LIMINE_MEMMAP_BOOTLOADER         6
#define LIMINE_MEMMAP_KERNEL_AND_MODULES 7
#define LIMINE_MEMMAP_FRAMEBUFFER        8

/*
 * Memory region types
 */
#define MEMREGION_FREE         0
#define MEMREGION_KERNEL       1
#define MEMREGION_MODULES      2
#define MEMREGION_USER         3
#define MEMREGION_IO           4
#define MEMREGION_RESERVED     5

/*
 * Memory statistics
 */
typedef struct {
    uint64_t total_bytes;
    uint64_t free_bytes;
    uint64_t used_bytes;
    uint64_t total_pages;
    uint64_t free_pages;
    uint64_t used_pages;
    uint64_t reserved_pages;
} mem_info_t;

/*
 * Memory region
 */
typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint64_t pages;
} mem_region_t;

/*
 * Maximum number of regions
 */
#define MAX_REGIONS    64

/*
 * Physical memory functions
 */
int phys_init(void);
void *phys_alloc_page(void);
void *phys_alloc_pages(size_t count);
void phys_free_page(void *page);
void phys_free_pages(void *pages, size_t count);
void phys_set_reserved(void *addr, size_t size);
bool phys_is_allocated(void *page);
void phys_get_info(mem_info_t *info);
size_t phys_get_regions(mem_region_t *out_regions, size_t max_count);
size_t phys_count_free_pages(void);

/*
 * Small allocation for internal use
 */
void *small_alloc(size_t size);

#endif /* __PHYSICAL_H */
