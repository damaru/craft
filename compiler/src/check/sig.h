#ifndef SC_CHECK_SIG_H
#define SC_CHECK_SIG_H

/* M5 signatures for lifetime elision and comparison (M5a a03;
 * spec/borrow-checker.md §10.6).  One `SirSig` describes the lifetimes of a
 * callable: the declared and freshly elided lifetime parameters
 * (`life_name`), the declared bounds (an assumption in the body, an
 * obligation at a call), the bounds implied by the well-formedness of the
 * parameter types (assumption only), the parameter types with their region
 * slots, the return type with its slots, the receiver kind and the two
 * function flags.
 *
 * A `SigSlot` names one region occurrence of a type in canonical slot order
 * (`ty_slots`, c11): `SG_STATIC` is `static`, `SG_LIFE` is lifetime index
 * `idx`, and `SG_TPARAM` is type-argument `idx`, which expands to every slot
 * of that argument.  `SigBound` is `longer: shorter` over lifetime indices.
 *
 * `sig_elide` (c13) is the only elision pass in M5 and reports E010 itself;
 * requirement operations elide through the same function (Q154).  `sig_of`
 * (c14) caches `sig_elide` per declaration in `CheckCx.sigs`.
 * `sig_alpha_equal` (c15) compares a satisfaction bound against a
 * requirement operation for E300 in `unit_checks` (e22). */

#include "base.h"
#include "diag.h"
#include "intern.h"
#include "sir/sir.h"
#include "check.h"

struct HirDef;                                          /* sema/hir.h, M2 */

typedef enum { SG_STATIC, SG_LIFE, SG_TPARAM } SigSlotKind;
typedef struct { uint8_t kind, var; uint32_t idx; } SigSlot;    /* SG_LIFE: lifetime idx; SG_TPARAM: type-arg idx, expands to all slots of that argument */
typedef struct { uint32_t n; const SigSlot *s; } SigSlots;
typedef struct { uint32_t longer, shorter; } SigBound;
typedef struct SirSig {
    uint32_t nlife; const Sym *life_name;                       /* declared + fresh elided */
    uint32_t nbound; const SigBound *bound;                     /* declared: assumption in body, obligation at call */
    uint32_t nimplied; const SigBound *implied;                 /* from well-formedness of parameter types: assumption only */
    uint32_t nparam; const SirTy *param; const SigSlots *pslots;
    SirTy ret; SigSlots rslots;
    uint8_t recv; bool diverges, is_unsafe;                    /* recv: 0 none, 1 value, 2 ref, 3 mut, 4 own */
} SirSig;
SirSig *sig_elide(CheckCx*, const struct HirDef *fn_or_op, Diags*);   /* c13: E010 here; requirement ops use the same function (Q154); M5 is the only elision */
const SirSig *sig_of(CheckCx*, HirId decl);                    /* c14: cached */
bool sig_alpha_equal(const SirSig*, const SirSig*);            /* c15: satisfaction bound vs requirement op, E300 caller (e22 over M4 sat_pairs) */

#endif
