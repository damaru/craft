#ifndef SC_SEMA_CLOSURE_H
#define SC_SEMA_CLOSURE_H

#include "base.h"
#include "base/vec.h"
#include "sema/tc.h"
#include "sema/types.h"

/* Internal typeck interface: closure capture analysis and kind selection
   (C09-C10), and the builtin call table shared by the builtin checkers
   (C11-C14). The plan pins no separate builtin header, so its table lives
   with the other typeck callable interfaces. A capture set is the fact borrowck
   reads off HK_CLOSURE_CORE (§7.6, Requirement 28). */

/* How a closure body uses an outer place (§7.6). The values equal the
   HirCapture.mode constants of hir.h, so an analysed capture is recorded
   on the node without a translation. */
typedef enum CaptureMode {
    CM_SHARED = HCAP_REF,      /* read through a shared borrow: ref(a, fn) */
    CM_EXCLUSIVE = HCAP_MUT,   /* write or ^-borrow: mut(a, fn) */
    CM_COPY = HCAP_COPY,       /* by-value read of a Copy type */
    CM_MOVE = HCAP_MOVE        /* by-value read of a non-Copy type */
} CaptureMode;

typedef struct Capture {
    HirDef *var;
    CaptureMode mode;
    Pos pos;
} Capture;

typedef struct CaptureSet { VEC(Capture) v; } CaptureSet;

/* The closure kind of §4.6/Q123; CLK_PLAIN is a capture-free literal, which
   is a plain function value. */
typedef enum ClosureKind { CLK_PLAIN, CLK_REF, CLK_MUT, CLK_OWN, CLK_GC } ClosureKind;

/* C09 capture.c: free-variable analysis of a typed closure body. */
CaptureSet capture_analyze(Tc *tc, HirExpr *lit);
void capture_free(CaptureSet *cs);

/* C10 closure.c: kind from the context or the capture set, parameter
   and result types from the expected function type or the body, capture-list
   validation (E014, E018) and E016. */
ClosureKind capture_kind(const CaptureSet *cs);
const Type *check_closure(Tc *tc, HirExpr *e, const Expect *ex);

/* ---- Builtin call table (C11-C14) ---- */

typedef enum BuiltinArg { BA_VALUE, BA_TYPE, BA_ANY } BuiltinArg;
typedef struct BuiltinRule BuiltinRule;
typedef const Type *(*BuiltinFn)(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                                 const Expect *ex);

struct BuiltinRule {
    Sym name;
    uint32_t nargs;
    const BuiltinArg *argk;       /* the kind of each argument; NULL for BA_ANY */
    uint32_t rule;                /* rule id of the §13.1 row (diagnostics, dumps) */
    BuiltinFn fn;
};

/* C11 builtin_tab.c */
const BuiltinRule *builtin_lookup(Sym name);
const Type *check_builtin_call(Tc *tc, HirExpr *e, const Expect *ex);

/* C12-C14 rule entries, one per group; each dispatches on rule->rule. */
const Type *builtin_alloc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                          const Expect *ex);
const Type *builtin_misc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                         const Expect *ex);
const Type *builtin_ty(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                       const Expect *ex);

#endif
