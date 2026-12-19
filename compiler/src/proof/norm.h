#ifndef SC_PROOF_NORM_H
#define SC_PROOF_NORM_H

#include "base.h"
#include "core.h"
#include "obl.h"
#include "pcx.h"

/* Symbolic C.3 normaliser (spec/rules.md §C.3):
 * - closed terms evaluate via intops.c (§4.1/§7.1 wrap-around & traps)
 * - neutral terms stay neutral (x + 0 is NOT reduced)
 * - calls unfold only when their body reaches a return without a stuck match/if
 * - shared borrows are transparent; forall compares up to alpha-renaming (CId) */

typedef struct Fact {
    CId term;
    bool val;
    Pos formed;
} Fact;

typedef struct Facts {
    Fact *v;
    uint32_t n;
    uint32_t cap;
} Facts;

typedef struct NormCx {
    ProofCx *pcx;
    Facts facts;
    const CFn *const *fns;
    size_t nfns;
    AssumeSet *deps;
    bool trapped;
    uint32_t depth;
} NormCx;

void norm_cx_init(NormCx *ncx, ProofCx *pcx, const CFn *const *fns, size_t nfns, AssumeSet *deps);
void norm_cx_free(NormCx *ncx);

void facts_push(NormCx *ncx, CId term, bool val, Pos at);
void facts_pop(NormCx *ncx, uint32_t saved_n);
bool facts_lookup(const NormCx *ncx, CId term, bool *out_val);

CId  norm_term(NormCx *ncx, CId t);
CId  norm_prop(NormCx *ncx, CId p);
bool norm_equal_terms(NormCx *ncx, CId a, CId b);

#endif
