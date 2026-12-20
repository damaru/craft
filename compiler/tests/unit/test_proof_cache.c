#include "harness.h"
#include "proof/proof_cache.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sci_item_hash(const char *kind, const char *name, const char *sig, char out[65]);

int main(void) {
    uint64_t k1 = proof_cache_key("u::law_a", "(eq i32 x x)", "proof", 0);
    uint64_t k2 = proof_cache_key("u::law_a", "(eq i32 x x)", "proof", 0);
    uint64_t k3 = proof_cache_key("u::law_a", "(eq i32 x y)", "proof", 0);
    int ok = -1;
    char h1[65], h2[65], h3[65];

    CHECK(k1 == k2);
    CHECK(k1 != k3);
    CHECK(proof_cache_store("/tmp", k1, 1));
    CHECK(proof_cache_lookup("/tmp", k1, &ok));
    CHECK_EQ_INT(ok, 1);
    {
        char path[128];
        snprintf(path, sizeof path, "/tmp/%016llx.pfc", (unsigned long long)k1);
        (void)remove(path);
    }

    sci_item_hash("fn", "add", "(i32, i32) -> i32", h1);
    sci_item_hash("fn", "add", "(i32, i32) -> i32", h2);
    sci_item_hash("fn", "add", "(i64, i64) -> i64", h3);
    CHECK(strlen(h1) == 64);
    CHECK(strcmp(h1, h2) == 0);
    CHECK(strcmp(h1, h3) != 0);
    return sc_fails != 0;
}
