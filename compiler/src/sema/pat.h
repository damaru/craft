#ifndef SC_SEMA_PAT_H
#define SC_SEMA_PAT_H

#include "intern.h"
#include "sema/types.h"

typedef enum DKind { DP_WILD, DP_VARIANT, DP_BOOL, DP_RANGE, DP_SINGLE, DP_OPAQUE, DP_OR } DKind;
typedef struct DPat DPat;
struct DPat {
    DKind k; const Type *ty; Pos pos;
    uint32_t variant;                 /* DP_VARIANT; DP_BOOL: 0 false, 1 true */
    uint64_t lo, hi;                  /* DP_RANGE, inclusive, order-preserving bias (signed: v ^ 1<<63) */
    uint32_t nsub; DPat **sub;        /* variant fields, struct/tuple fields, DP_SINGLE through a borrow: 1; DP_OR: alternatives */
};
typedef struct DArm { DPat *pat; bool guarded; bool is_default; Pos pos; } DArm;
typedef struct PatResult {
    bool exhaustive;                  /* arms exhaust the scrutinee type (default arm counted) */
    bool default_redundant;           /* E303 */
    bool nonexh_needs_default;        /* E322: foreign non_exhaustive enum without default */
    uint32_t nmissing; const char *const *missing;   /* arena strings: "Shape.Rect", "default", "u8 128..=255" */
    uint32_t nunreachable; const uint32_t *unreachable;   /* arm indexes */
} PatResult;
PatResult pat_analyze(TyCtx *tc, const Interner *names, const void *cur_unit,
                      const DArm *arms, uint32_t narms, const Type *scrut);
uint64_t pat_bias(const Type *intty, bool neg, uint64_t mag);   /* literal to biased key */

#endif
