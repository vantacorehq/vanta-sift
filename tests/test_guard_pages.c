#define _GNU_SOURCE
#include "vanta_sift.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void) {
    long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapping;
    unsigned char needle = 0x7f;
    size_t length;

    assert(page_size > 0);
    mapping = mmap(NULL, (size_t)page_size * 2U, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mapping != MAP_FAILED);
    assert(mprotect(mapping + page_size, (size_t)page_size, PROT_NONE) == 0);

    /* Every scan ends exactly at the inaccessible page boundary. */
    for (length = 1; length <= 128; ++length) {
        unsigned char *haystack = mapping + page_size - length;
        memset(haystack, 0x11, length);
        assert(vanta_find(haystack, length, &needle, 1, 0) == NULL);
        haystack[length - 1U] = needle;
        assert(vanta_find(haystack, length, &needle, 1, 0) ==
               haystack + length - 1U);
        haystack[0] = needle;
        assert(vanta_find(haystack, length, &needle, 1, 0) == haystack);
    }

    /* Exercise every short pattern width against the protected page. */
    for (length = 1; length <= 128; ++length) {
        unsigned char *haystack = mapping + page_size - length;
        unsigned char pattern[32];
        size_t pattern_len;

        for (pattern_len = 1; pattern_len <= sizeof(pattern) &&
             pattern_len <= length; ++pattern_len) {
            size_t i;
            for (i = 0; i < pattern_len; ++i)
                pattern[i] = (unsigned char)(0x21U + i);

            memset(haystack, 0, length);
            /* A suffix missing its first byte must never match. */
            if (pattern_len > 1U) {
                memcpy(haystack + length - (pattern_len - 1U),
                       pattern + 1, pattern_len - 1U);
            }
            assert(vanta_find(haystack, length, pattern, pattern_len, 0) == NULL);

            /* The exact same pattern is valid when fully inside the range. */
            memcpy(haystack + length - pattern_len, pattern, pattern_len);
            assert(vanta_find(haystack, length, pattern, pattern_len, 0) ==
                   haystack + length - pattern_len);
        }
    }

    assert(munmap(mapping, (size_t)page_size * 2U) == 0);
    puts("guard-page bounds checks passed");
    return 0;
}
