#ifndef SC_PROOF_TESTGEN_H
#define SC_PROOF_TESTGEN_H

#include "base.h"
#include "core.h"
#include "eval.h"
#include "obl.h"
#include "pcx.h"

/* Deterministic property-test generator (spec/rules.md §B.2, Q92):
 * SplitMix64 stream seeded with build_seed ^ fnv1a64(qname), boundary inputs
 * first, ascending enumeration for all() (capped at 2^20). */

typedef struct Rng {
    uint64_t s;
} Rng;

typedef enum DomKind {
    D_ALL = 0,
    D_RANGE,
    D_SAMPLE
} DomKind;

typedef struct Domain {
    DomKind k;
    int64_t lo;
    int64_t hi;
    bool incl;
    uint64_t n;
} Domain;

#define TESTGEN_ALL_CAP (UINT64_C(1) << 20)

uint64_t rng_next(Rng *r);
uint64_t fnv1a64(const char *bytes, size_t n);
Rng      rng_for_obl(uint64_t build_seed, const char *qname);

bool     dom_size(const Core *c, const CId *ptys, uint32_t np, uint64_t *out);
uint32_t boundary_count(const Core *c, const CId *ptys, uint32_t np);
Val     *gen_boundary(ProofCx *pcx, CId ty, uint32_t index);
Val     *gen_value(ProofCx *pcx, Rng *rng, CId ty, unsigned max_len);
bool     test_input(ProofCx *pcx, const Obl *obl, const Domain *dom,
                    Rng *rng, uint64_t index, Val **args);

#endif
