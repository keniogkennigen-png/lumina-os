/*
 * LuminaOS String Functions
 * Standard C library string operations
 */

#include <stddef.h>

/*
 * Get string length
 */
size_t strlen(const char *s) {
    const char *p = s;
    while (*p) {
        p++;
    }
    return (size_t)(p - s);
}

/*
 * Copy string
 */
char *strcpy(char *dest, const char *src) {
    char *d = dest;
    while ((*d++ = *src++) != '\0') {
        /* empty body */
    }
    return dest;
}

/*
 * Copy string with limit
 */
char *strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return dest;
}

/*
 * Concatenate strings
 */
char *strcat(char *dest, const char *src) {
    char *d = dest + strlen(dest);
    while ((*d++ = *src++) != '\0') {
        /* empty body */
    }
    return dest;
}

/*
 * Concatenate strings with limit
 */
char *strncat(char *dest, const char *src, size_t n) {
    size_t dest_len = strlen(dest);
    size_t i;

    for (i = 0; i < n && src[i] != '\0'; i++) {
        dest[dest_len + i] = src[i];
    }
    dest[dest_len + i] = '\0';

    return dest;
}

/*
 * Compare strings
 */
int strcmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        if (*s1 != *s2) {
            return (unsigned char)*s1 - (unsigned char)*s2;
        }
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

/*
 * Compare strings with limit
 */
int strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && *s2) {
        if (*s1 != *s2) {
            return (unsigned char)*s1 - (unsigned char)*s2;
        }
        s1++;
        s2++;
        n--;
    }
    if (n == 0) {
        return 0;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

/*
 * Find character in string
 */
char *strchr(const char *s, int c) {
    while (*s) {
        if (*s == (char)c) {
            return (char *)s;
        }
        s++;
    }
    return NULL;
}

/*
 * Find last character in string
 */
char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s) {
        if (*s == (char)c) {
            last = s;
        }
        s++;
    }
    return (char *)last;
}

/*
 * Find substring
 */
char *strstr(const char *haystack, const char *needle) {
    size_t needle_len = strlen(needle);

    if (needle_len == 0) {
        return (char *)haystack;
    }

    while (*haystack) {
        if (strncmp(haystack, needle, needle_len) == 0) {
            return (char *)haystack;
        }
        haystack++;
    }

    return NULL;
}

/*
 * Get span of characters in string
 */
size_t strspn(const char *s, const char *accept) {
    size_t count = 0;
    while (*s && strchr(accept, *s)) {
        count++;
        s++;
    }
    return count;
}

/*
 * Get span of characters not in string
 */
size_t strcspn(const char *s, const char *reject) {
    size_t count = 0;
    while (*s && !strchr(reject, *s)) {
        count++;
        s++;
    }
    return count;
}

/*
 * Tokenize string
 */
char *strtok(char *s, const char *delim) {
    static char *last = NULL;

    if (s == NULL) {
        s = last;
    }

    if (s == NULL) {
        return NULL;
    }

    /* Skip leading delimiters */
    while (*s && strchr(delim, *s)) {
        s++;
    }

    if (*s == '\0') {
        last = NULL;
        return NULL;
    }

    /* Find end of token */
    char *end = s;
    while (*end && !strchr(delim, *end)) {
        end++;
    }

    if (*end) {
        *end = '\0';
        last = end + 1;
    } else {
        last = end;
    }

    return s;
}

/*
 * Duplicate string
 */
char *strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *new = malloc(len);
    if (new) {
        memcpy(new, s, len);
    }
    return new;
}

/*
 * Memory copy
 */
void *memcpy(void *dest, const void *src, size_t n) {
    uint8_t *d = dest;
    const uint8_t *s = src;

    /* Use word-sized copies when possible */
    uint64_t *d64;
    const uint64_t *s64;

    while (n >= 8 && ((uintptr_t)d & 7) == 0 && ((uintptr_t)s & 7) == 0) {
        d64 = (uint64_t *)d;
        s64 = (const uint64_t *)s;
        *d64++ = *s64++;
        d = (uint8_t *)d64;
        s = (const uint8_t *)s64;
        n -= 8;
    }

    while (n >= 4 && ((uintptr_t)d & 3) == 0 && ((uintptr_t)s & 3) == 0) {
        uint32_t *d32 = (uint32_t *)d;
        const uint32_t *s32 = (const uint32_t *)s;
        *d32++ = *s32++;
        d = (uint8_t *)d32;
        s = (const uint8_t *)s32;
        n -= 4;
    }

    while (n--) {
        *d++ = *s++;
    }

    return dest;
}

/*
 * Memory move
 */
void *memmove(void *dest, const void *src, size_t n) {
    uint8_t *d = dest;
    const uint8_t *s = src;

    if (d < s) {
        /* Copy forward */
        while (n--) {
            *d++ = *s++;
        }
    } else {
        /* Copy backward */
        d += n;
        s += n;
        while (n--) {
            *--d = *--s;
        }
    }

    return dest;
}

/*
 * Memory set
 */
void *memset(void *s, int c, size_t n) {
    uint8_t *p = s;
    uint64_t word = (uint8_t)c;

    /* Expand to 64-bit word */
    word |= word << 8;
    word |= word << 16;
    word |= word << 32;

    /* Word-sized sets when possible */
    uint64_t *p64;

    while (n >= 8 && ((uintptr_t)p & 7) == 0) {
        p64 = (uint64_t *)p;
        *p64++ = word;
        p = (uint8_t *)p64;
        n -= 8;
    }

    while (n--) {
        *p++ = (uint8_t)c;
    }

    return s;
}

/*
 * Memory compare
 */
int memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *p1 = s1;
    const uint8_t *p2 = s2;

    while (n--) {
        if (*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++;
        p2++;
    }

    return 0;
}
