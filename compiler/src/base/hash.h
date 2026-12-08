#ifndef SC_BASE_HASH_H
#define SC_BASE_HASH_H

#include "base.h"

uint64_t hash_bytes(const void *p, size_t n);     /* FNV-1a 64 */
uint64_t hash_u64(uint64_t x);                    /* splitmix64 finaliser */
uint64_t hash_combine(uint64_t a, uint64_t b);

typedef struct {
    uint32_t h[8];
    uint64_t len;
    uint8_t buf[64];
    size_t nbuf;
} Sha256;

void sha256_init(Sha256 *c);
void sha256_update(Sha256 *c, const void *p, size_t n);
void sha256_final(Sha256 *c, uint8_t out[32]);
void sha256_hex(const uint8_t d[32], char out[65]);   /* lowercase, NUL-terminated */

#endif
