#include "proof_cache.h"

#include <stdio.h>
#include <string.h>

static uint64_t fnv1a_feed(uint64_t h, const char *s) {
    if (!s)
        return h;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= UINT64_C(1099511628211);
    }
    h ^= 0xFFu;
    h *= UINT64_C(1099511628211);
    return h;
}

uint64_t proof_cache_key(const char *qname, const char *core_sexp,
                         const char *mode_tag, uint64_t seed) {
    uint64_t h = UINT64_C(14695981039346656037);
    h = fnv1a_feed(h, qname);
    h = fnv1a_feed(h, core_sexp);
    h = fnv1a_feed(h, mode_tag);
    h ^= seed;
    h *= UINT64_C(1099511628211);
    return h;
}

bool proof_cache_lookup(const char *cache_dir, uint64_t key, int *out_ok) {
    char path[512];
    FILE *f;
    int val = 0;

    if (!cache_dir || !cache_dir[0])
        return false;
    snprintf(path, sizeof path, "%s/%016llx.pfc", cache_dir, (unsigned long long)key);
    f = fopen(path, "r");
    if (!f)
        return false;
    if (fscanf(f, "%d", &val) != 1) {
        fclose(f);
        return false;
    }
    fclose(f);
    if (out_ok)
        *out_ok = val;
    return true;
}

bool proof_cache_store(const char *cache_dir, uint64_t key, int ok) {
    char path[512];
    FILE *f;

    if (!cache_dir || !cache_dir[0])
        return false;
    snprintf(path, sizeof path, "%s/%016llx.pfc", cache_dir, (unsigned long long)key);
    f = fopen(path, "w");
    if (!f)
        return false;
    fprintf(f, "%d\n", ok ? 1 : 0);
    fclose(f);
    return true;
}
