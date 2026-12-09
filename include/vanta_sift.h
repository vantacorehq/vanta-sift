#ifndef VANTA_SIFT_H
#define VANTA_SIFT_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Returns first match or NULL. Empty needle matches at haystack.
 * ASCII-only case folding; arbitrary byte spans are supported.
 * For nonzero lengths, haystack and needle must point to readable spans. */
const unsigned char *vanta_find(const unsigned char *haystack, size_t haystack_len,
                                const unsigned char *needle, size_t needle_len,
                                int ignore_case);
#ifdef __cplusplus
}
#endif
#endif
