#include "vanta_sift.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char fold_ascii(unsigned char c) {
    return c >= 'A' && c <= 'Z' ? (unsigned char)(c + ('a' - 'A')) : c;
}
static const unsigned char *reference_find(const unsigned char *h, size_t hl,
    const unsigned char *n, size_t nl, int icase) {
    size_t start;
    if (nl == 0) return h;
    if (nl > hl) return NULL;
    for (start = 0; start <= hl - nl; ++start) {
        size_t j;
        for (j = 0; j < nl; ++j) {
            unsigned char a = h[start + j], b = n[j];
            if (icase) { a = fold_ascii(a); b = fold_ascii(b); }
            if (a != b) break;
        }
        if (j == nl) return h + start;
    }
    return NULL;
}
static uint32_t random_state = UINT32_C(0x91e10da5);
static uint32_t next_random(void) {
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}
static void check_case(const unsigned char *h, size_t hl, const unsigned char *n,
                       size_t nl, int icase) {
    const unsigned char *actual = vanta_find(h, hl, n, nl, icase);
    const unsigned char *expected = reference_find(h, hl, n, nl, icase);
    if (actual != expected) {
        fprintf(stderr, "mismatch: haystack=%zu needle=%zu ignore_case=%d actual=%td expected=%td\n",
                hl, nl, icase, actual ? actual - h : -1, expected ? expected - h : -1);
        abort();
    }
}
int main(void) {
    static const unsigned char sample[] = {0, 'A', 'b', 0xff, 'x', 'Y', 0};
    unsigned char *h = malloc(16384), *n = malloc(2048);
    size_t iteration;
    assert(h != NULL && n != NULL);
    check_case(sample, sizeof(sample), sample + 1, 3, 0);
    check_case(sample, sizeof(sample), sample + 1, 3, 1);
    check_case(sample, sizeof(sample), sample + 3, 2, 0);
    check_case(sample, sizeof(sample), (const unsigned char *)"", 0, 0);
    check_case(sample, sizeof(sample), (const unsigned char *)"not-present", 11, 0);
    check_case(sample, sizeof(sample), sample, sizeof(sample) + 1, 0);
    check_case((const unsigned char *)"xxAbCdyy", 8, (const unsigned char *)"aBcD", 4, 1);
    check_case((const unsigned char *)"xxAbCdyy", 8, (const unsigned char *)"aBcD", 4, 0);
    check_case((const unsigned char *)"0123456789abcdefZ0123456789abcdef", 33,
               (const unsigned char *)"Z", 1, 0);
    check_case((const unsigned char *)"0123456789abcdef", 16,
               (const unsigned char *)"f", 1, 0);
    check_case((const unsigned char *)"0123456789abcdef", 16,
               (const unsigned char *)"z", 1, 0);
    memset(h, 'a', 64);
    h[3] = 'z';
    h[9] = 'z';
    h[32] = 'z';
    check_case(h, 64, (const unsigned char *)"z", 1, 0);
    memset(h, 'q', 8192);
    memset(n, 'q', 1024);
    n[1023] = 'z';
    h[8191] = 'z';
    check_case(h, 8192, n, 1024, 0);
    /*
     * Prefix-heavy adversarial cases: SIMD candidate filters must not turn
     * long near-matches into false positives or skip the final valid offset.
     */
    for (iteration = 1; iteration <= 4096; ++iteration) {
        size_t hl = 64U + (iteration * 37U) % 8128U;
        size_t nl = 2U + (iteration * 13U) % 2047U;
        size_t offset = iteration % 32U;
        int icase = (int)(iteration & 1U);
        if (nl > hl) nl = hl;
        memset(h + offset, 'a', hl);
        memset(n, 'a', nl);
        n[nl - 1U] = 'b';
        check_case(h + offset, hl, n, nl, icase);
        h[offset + hl - 1U] = 'b';
        check_case(h + offset, hl, n, nl, icase);
        h[offset + hl - 1U] = 'a';
        memcpy(h + offset + hl - nl, n, nl);
        check_case(h + offset, hl, n, nl, icase);
    }
    for (iteration = 0; iteration < 30000; ++iteration) {
        size_t hl = next_random() % 8192U, nl = next_random() % 1025U, j;
        int icase = (int)(next_random() & 1U);
        for (j = 0; j < hl; ++j) h[j] = (unsigned char)next_random();
        for (j = 0; j < nl; ++j) n[j] = (unsigned char)next_random();
        if (iteration % 3U == 0 && nl <= hl && nl != 0) {
            size_t at = (size_t)(next_random() % (uint32_t)(hl - nl + 1U));
            memcpy(h + at, n, nl);
        }
        check_case(h, hl, n, nl, icase);
    }
    free(n); free(h);
    puts("search engine: randomized and adversarial differential checks passed");
    return 0;
}
