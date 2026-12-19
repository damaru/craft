#ifndef SC_PROOF_EVAL_H
#define SC_PROOF_EVAL_H

#include "base.h"
#include "core.h"
#include "intops.h"
#include "pcx.h"

/* Concrete Core evaluator for `by test(D)` (spec/rules.md §B.2, §C.3).
 * Uses intops.c for exact §4.1/§7.1 integer semantics. */

typedef enum VKind {
    V_UNIT = 0,
    V_INT,
    V_BOOL,
    V_CHAR,
    V_STR,
    V_AGG,     /* tuple, struct, array */
    V_VARIANT, /* enum variant: tag = disc, el[0..n-1] = payload */
    V_SLICE    /* slice view: el[0..n-1] */
} VKind;

typedef struct Val {
    VKind k;
    uint64_t i;      /* V_INT / V_BOOL / V_CHAR */
    unsigned bits;   /* V_INT bit width */
    bool sgn;        /* V_INT signedness */
    uint64_t tag;    /* V_VARIANT discriminant */
    const uint8_t *bytes; /* V_STR */
    uint32_t n;      /* V_STR len, V_AGG / V_VARIANT / V_SLICE element count */
    struct Val **el; /* elements */
} Val;

typedef struct EvalOut {
    bool ok;
    Val *v;
    IoTrap trap;
    const char *msg;
    Pos at;
    Sym fn;
} EvalOut;

Val *val_unit(Arena *a);
Val *val_int(Arena *a, uint64_t v, unsigned bits, bool sgn);
Val *val_bool(Arena *a, bool b);
Val *val_char(Arena *a, uint32_t ch);
Val *val_str(Arena *a, const uint8_t *bytes, uint32_t len);
Val *val_agg(Arena *a, VKind k, Val **el, uint32_t n);
Val *val_variant(Arena *a, uint64_t disc, Val **el, uint32_t n);
Val *val_clone(Arena *a, const Val *v);

bool val_equal(const Val *a, const Val *b);
size_t val_text(char *buf, size_t cap, const Val *v);

EvalOut eval_call(ProofCx *pcx, const CFn *f, Val **args,
                  const CFn *const *fns, size_t nfns);
EvalOut eval_prop(ProofCx *pcx, CId prop, const VarId *params, Val **args, uint32_t np,
                  const CFn *const *fns, size_t nfns);

#endif
