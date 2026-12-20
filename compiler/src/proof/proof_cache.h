#ifndef SC_PROOF_CACHE_H
#define SC_PROOF_CACHE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Content-addressed proof & `by test` verification cache
 * (spec/proposals/proof-and-test-cache.md). */

uint64_t proof_cache_key(const char *qname, const char *core_sexp,
                         const char *mode_tag, uint64_t seed);
bool     proof_cache_lookup(const char *cache_dir, uint64_t key, int *out_ok);
bool     proof_cache_store(const char *cache_dir, uint64_t key, int ok);

#endif
