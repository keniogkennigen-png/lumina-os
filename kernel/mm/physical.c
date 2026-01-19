/*
 * LuminaOS Physical Memory Allocator
 * Page frame management
 */

#include <stdint.h>
 <stddef.h>
#include <stdbool.h>
#include "kernel/arch/x86_64/cpu_bits.h"
#include "kernel/mm/physical.h"
#include "kernel/mm/paging.h"

/* Memory map entry (from Limine bootloader) */
typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t reserved;
} limine_memmap_entry_t;

/* Boot memory map */
extern limine_memmap_entry_t *boot_memmap;
extern size_t boot_memmap_count;

/* Memory statistics */
static mem_info_t mem_info = {
    .total_bytes = 0,
    .free_bytes = 0,
    .used_bytes = 0,
    .total_pages = 0,
    .free_pages = 0,
    .used_pages = 0,
    .reserved_pages = 0
};

/* Page frame bitmap */
static uint64_t *page_bitmap = NULL;
static size_t bitmap_size = 0;
static size_t max_pages = 0;

/* Physical memory regions */
static mem_region_t regions[MAX_REGIONS];
static size_t region_count = 0;

/* Free list for small allocations */
#define SMALL_MAX_ORDER    10
#define SMALL_PAGE_SIZE    4096

typedef struct {
    void *pages[SMALL_MAX_ORDER];
} small_alloc_t;

static small_alloc_t small_alloc;
static spinlock_t small_lock;

/*
 * Initialize physical memory allocator
 */
int phys_init(void) {
    spinlock_init(&small_lock);

    /* Parse memory map from bootloader */
    if (!boot_memmap || boot_memmap_count == 0) {
        return -1;
    }

    /* Process memory map entries */
    uint64_t total_mem = 0;
    uint64_t max_addr = 0;

    for (size_t i = 0; i < boot_memmap_count; i++) {
        limine_memmap_entry_t *entry = &boot_memmap[i];

        if (entry->type == LIMINE_MEMMAP_USABLE) {
            /* Usable memory */
            if (region_count < MAX_REGIONS) {
                regions[region_count].base = entry->base;
                regions[region_count].length = entry->length;
                regions[region_count].type = MEMREGION_FREE;
                regions[region_count].pages = entry->length / PAGE_SIZE;
                region_count++;
            }

            total_mem += entry->length;

            if (entry->base + entry->length > max_addr) {
                max_addr = entry->base + entry->length;
            }
        } else if (entry->type == LIMINE_MEMMAP_RESERVED ||
                   entry->type == LIMINE_MEMMAP_ACPI_RECLAIMABLE ||
                   entry->type == LIMINE_MEMMAP_ACPI_NVS ||
                   entry->type == LIMINE_MEMMAP_BOOTLOADER) {
            /* Reserved memory */
            if (region_count < MAX_REGIONS) {
                regions[region_count].base = entry->base;
                regions[region_count].length = entry->length;
                regions[region_count].type = MEMREGION_RESERVED;
                regions[region_count].pages = entry->length / PAGE_SIZE;
                region_count++;
            }

            total_mem += entry->length;
        }
    }

    /* Calculate maximum pages */
    max_pages = max_addr / PAGE_SIZE;

    /* Allocate page bitmap */
    bitmap_size = (max_pages + 63) / 64 * sizeof(uint64_t);
    page_bitmap = (uint64_t *)boot_memmap[0].base;  /* Use low memory for bitmap */
    memset(page_bitmap, 0xFF, bitmap_size);

    /* Mark reserved regions in bitmap */
    for (size_t i = 0; i < boot_memmap_count; i++) {
        limine_memmap_entry_t *entry = &boot_memmap[i];

        if (entry->type != LIMINE_MEMMAP_USABLE) {
            uint64_t start_page = entry->base / PAGE_SIZE;
            uint64_t num_pages = entry->length / PAGE_SIZE;

            for (uint64_t p = 0; p < num_pages; p++) {
                page_bitmap[(start_page + p) / 64] &= ~(1ULL << ((start_page + p) % 64));
            }
        }
    }

    /* Mark kernel and modules as reserved */
    extern uint8_t _kernel_start, _kernel_end;
    uint64_t kernel_start = (uint64_t)&_kernel_start;
    uint64_t kernel_end = (uint64_t)&_kernel_end;
    uint64_t kernel_pages = (kernel_end - kernel_start + PAGE_SIZE - 1) / PAGE_SIZE;
    uint64_t kernel_start_page = kernel_start / PAGE_SIZE;

    for (uint64_t p = 0; p < kernel_pages; p++) {
        page_bitmap[(kernel_start_page + p) / 64] &= ~(1ULL << ((kernel_start_page + p) % 64));
    }

    /* Initialize statistics */
    mem_info.total_bytes = total_mem;
    mem_info.total_pages = max_pages;
    mem_info.free_pages = phys_count_free_pages();
    mem_info.used_pages = 0;
    mem_info.reserved_pages = mem_info.total_pages - mem_info.free_pages;

    /* Mark initial allocations */
    phys_set_reserved(boot_memmap[0].base, bitmap_size);

    return 0;
}

/*
 * Count free pages
 */
size_t phys_count_free_pages(void) {
    size_t free = 0;
    size_t words = bitmap_size / sizeof(uint64_t);

    for (size_t i = 0; i < words; i++) {
        free += __builtin_popcountll(~page_bitmap[i]);
    }

    return free;
}

/*
 * Allocate a single page
 */
void *phys_alloc_page(void) {
    /* Search for free page */
    size_t words = bitmap_size / sizeof(uint64_t);

    for (size_t i = 0; i < words; i++) {
        uint64_t word = page_bitmap[i];
        if (~word != 0) {
            /* Find first zero bit */
            int bit = __builtin_ctzll(~word);
            size_t page = i * 64 + bit;

            /* Mark page as allocated */
            page_bitmap[i] |= (1ULL << bit);

            void *phys = (void *)(page * PAGE_SIZE);

            /* Update statistics */
            mem_info.free_pages--;
            mem_info.used_pages++;

            return phys;
        }
    }

    return NULL;
}

/*
 * Allocate contiguous pages
 */
void *phys_alloc_pages(size_t count) {
    if (count == 0) {
        return NULL;
    }

    if (count == 1) {
        return phys_alloc_page();
    }

    /* Search for contiguous free pages */
    size_t words = bitmap_size / sizeof(uint64_t);

    for (size_t i = 0; i < words; i++) {
        uint64_t word = page_bitmap[i];

        if (~word != 0) {
            /* Check for contiguous block */
            uint64_t inv = ~word;

            for (int start_bit = 0; start_bit < 64; start_bit++) {
                if ((inv >> start_bit) & 1) {
                    /* Found start of free block */
                    int length = 0;
                    uint64_t temp = inv >> start_bit;

                    while ((temp & 1) && length < (int)count) {
                        length++;
                        temp >>= 1;
                    }

                    if (length >= (int)count) {
                        /* Found block */
                        size_t page = i * 64 + start_bit;

                        /* Mark pages as allocated */
                        for (size_t p = 0; p < count; p++) {
                            page_bitmap[(page + p) / 64] |= (1ULL << ((page + p) % 64));
                        }

                        /* Update statistics */
                        mem_info.free_pages -= count;
                        mem_info.used_pages += count;

                        return (void *)(page * PAGE_SIZE);
                    }
                }
            }
        }
    }

    return NULL;
}

/*
 * Free a single page
 */
void phys_free_page(void *page) {
    if (!page) {
        return;
    }

    uint64_t page_num = (uint64_t)page / PAGE_SIZE;
    size_t word = page_num / 64;
    int bit = page_num % 64;

    /* Check if already free */
    if ((page_bitmap[word] >> bit) & 1) {
        return;  /* Already free */
    }

    /* Mark page as free */
    page_bitmap[word] |= (1ULL << bit);

    /* Update statistics */
    mem_info.free_pages++;
    mem_info.used_pages--;
}

/*
 * Free contiguous pages
 */
void phys_free_pages(void *pages, size_t count) {
    if (!pages || count == 0) {
        return;
    }

    uint64_t start_page = (uint64_t)pages / PAGE_SIZE;

    for (size_t i = 0; i < count; i++) {
        uint64_t page = start_page + i;
        size_t word = page / 64;
        int bit = page % 64;

        page_bitmap[word] |= (1ULL << bit);
    }

    /* Update statistics */
    mem_info.free_pages += count;
    mem_info.used_pages -= count;
}

/*
 * Mark memory as reserved
 */
void phys_set_reserved(void *addr, size_t size) {
    uint64_t start = (uint64_t)addr;
    uint64_t end = start + size;
    uint64_t start_page = start / PAGE_SIZE;
    uint64_t end_page = (end + PAGE_SIZE - 1) / PAGE_SIZE;

    for (uint64_t p = start_page; p < end_page; p++) {
        size_t word = p / 64;
        int bit = p % 64;
        page_bitmap[word] &= ~(1ULL << bit);
    }

    /* Update statistics */
    mem_info.reserved_pages += (end_page - start_page);
    mem_info.free_pages = phys_count_free_pages();
}

/*
 * Check if page is allocated
 */
bool phys_is_allocated(void *page) {
    uint64_t page_num = (uint64_t)page / PAGE_SIZE;
    size_t word = page_num / 64;
    int bit = page_num % 64;

    return (page_bitmap[word] >> bit) & 1;
}

/*
 * Get physical memory statistics
 */
void phys_get_info(mem_info_t *info) {
    if (info) {
        *info = mem_info;
    }
}

/*
 * Get memory regions
 */
size_t phys_get_regions(mem_region_t *out_regions, size_t max_count) {
    size_t copied = 0;

    for (size_t i = 0; i < region_count && copied < max_count; i++) {
        out_regions[copied] = regions[i];
        copied++;
    }

    return copied;
}

/*
 * Small allocation for kernel use
 */
void *small_alloc(size_t size) {
    if (size > SMALL_PAGE_SIZE) {
        return NULL;
    }

    int order = 0;
    while ((1 << order) * 32 < size && order < SMALL_MAX_ORDER - 1) {
        order++;
    }

    spinlock_acquire(&small_lock);

    if (!small_alloc.pages[order]) {
        /* Allocate new pool */
        void *pool = phys_alloc_page();
        if (!pool) {
            spinlock_release(&small_lock);
            return NULL;
        }
        small_alloc.pages[order] = pool;
    }

    /* Simple bump allocator */
    static size_t offsets[SMALL_MAX_ORDER] = {0};
    size_t align = 32 << order;
    size_t offset = (offsets[order] + align - 1) & ~(align - 1);
    size_t block_size = 32 << order;

    if (offset + block_size > SMALL_PAGE_SIZE) {
        /* Allocate new pool */
        void *pool = phys_alloc_page();
        if (!pool) {
            spinlock_release(&small_lock);
            return NULL;
        }
        small_alloc.pages[order] = pool;
        offsets[order] = 0;
        offset = 0;
    }

    offsets[order] = offset + block_size;
    void *ptr = (uint8_t *)small_alloc.pages[order] + offset;

    spinlock_release(&small_lock);

    return ptr;
}
