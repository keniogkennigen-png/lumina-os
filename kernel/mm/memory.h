/*
 * LuminaOS Memory Management Header
 * Unified memory interface
 */

#ifndef __MEMORY_H
#define __MEMORY_H

#include <stddef.h>
#include <stdint.h>

/*
 * Kernel memory allocation
 */
void *kmalloc(size_t size);
void *kzalloc(size_t size);
void *kmalloc_aligned(size_t size, size_t alignment);
void *krealloc(void *ptr, size_t new_size);
void kfree(void *ptr);
size_t kmalloc_size(void *ptr);

/*
 * Page allocation
 */
void *page_alloc(size_t count);
void page_free(void *pages, size_t count);

/*
 * Virtual to physical
 */
uint64_t virt_to_phys(void *virt);
void *phys_to_virt(uint64_t phys);

/*
 * Memory information
 */
typedef struct {
    uint64_t total_heap;
    uint64_t used_heap;
    uint64_t free_heap;
    uint64_t total_pages;
    uint64_t used_pages;
    uint64_t free_pages;
} memory_info_t;

void memory_get_info(memory_info_t *info);

/*
 * Heap management
 */
int heap_init(uint64_t start, uint64_t size);
void heap_expand(size_t size);

/*
 * Slab allocator
 */
#define KMALLOC_SMALL_MAX    256
#define KMALLOC_LARGE_MAX    4096

typedef struct kmalloc_chunk {
    size_t size;
    struct kmalloc_chunk *next;
} kmalloc_chunk_t;

void *kmalloc_small(size_t size);
void kfree_small(void *ptr);

/*
 * Stack allocation (for temporary buffers)
 */
#define alloca(size) __builtin_alloca(size)

/*
 * Copy and move
 */
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);
void *memset(void *s, int c, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);

/*
 * String functions
 */
size_t strlen(const char *s);
char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, size_t n);
char *strcat(char *dest, const char *src);
char *strncat(char *dest, const char *src, size_t n);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strstr(const char *haystack, const char *needle);
size_t strspn(const char *s, const char *accept);
size_t strcspn(const char *s, const char *reject);
char *strtok(char *s, const char *delim);
char *strdup(const char *s);

/*
 * Common limits
 */
#define SIZE_MAX     UINT64_MAX
#define SSIZE_MAX    INT64_MAX

/*
 * Overflow checks
 */
static inline bool check_add_overflow(size_t a, size_t b, size_t *result) {
    if (b > SIZE_MAX - a) {
        return true;
    }
    *result = a + b;
    return false;
}

static inline bool check_mul_overflow(size_t a, size_t b, size_t *result) {
    if (a == 0 || b == 0) {
        *result = 0;
        return false;
    }
    if (b > SIZE_MAX / a) {
        return true;
    }
    *result = a * b;
    return false;
}

#endif /* __MEMORY_H */
