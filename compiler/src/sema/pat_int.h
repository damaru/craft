#ifndef SC_SEMA_PAT_INT_H
#define SC_SEMA_PAT_INT_H

#include "base/vec.h"
#include "sema/pat.h"
#include "sema/tc.h"
#include "sema/types.h"

/* Internal interface of the pattern engine (pat_ctor.c, pat_matrix.c). The
   public entry point is pat_analyze in pat.h; pat_ctor.c owns constructor
   splitting, pat_matrix.c owns usefulness, exhaustiveness and witnesses. */

typedef enum PatCtorKind {
    PC_SINGLE,      /* struct, tuple or borrow: one constructor */
    PC_VARIANT,     /* enum variant */
    PC_BOOL,        /* false or true */
    PC_INT          /* inclusive biased interval [lo, hi] */
} PatCtorKind;

typedef struct PatCtor {
    PatCtorKind k;
    uint32_t variant;             /* PC_VARIANT */
    bool value;                   /* PC_BOOL */
    uint64_t lo, hi;              /* PC_INT, biased */
    uint32_t nsub;                /* specialization arity */
    const Type *const *subty;     /* sub-pattern types for PC_SINGLE/PC_VARIANT */
} PatCtor;

typedef struct PatCtorSet {
    uint32_t n;
    PatCtor *v;
    bool covers;                  /* the constructors exhaust the type */
} PatCtorSet;

/* Constructor splitting (pat_ctor.c). `heads` are the first-column patterns
   of the matrix; or-patterns must already be expanded by the caller. */
PatCtorSet pat_ctor_split(TyCtx *tc, const Type *scrut,
                          const DPat *const *heads, uint32_t nheads);
bool pat_ctor_match(const DPat *p, const PatCtor *c);
bool pat_ctor_specialize(Arena *a, const DPat *row, const PatCtor *c,
                         DPat ***sub, uint32_t *nsub);
bool pat_ctor_is_default(const DPat *p);

/* A missing pattern (a witness). Ranges keep the biased interval used by
   DPat; `ty` is the scrutinee type of the constructor or range. */
typedef struct PatWitness PatWitness;
struct PatWitness {
    DKind k;
    const Type *ty;
    uint32_t variant;             /* DP_VARIANT */
    bool value;                   /* DP_BOOL */
    uint64_t lo, hi;              /* DP_RANGE */
    uint32_t nsub;
    PatWitness **sub;
};

/* Usefulness of `cand` against the unguarded arms in `arms` (Maranget).
   `scrut` is the scrutinee type of the first column. */
bool pat_matrix_useful(TyCtx *tc, const DArm *arms, uint32_t narms,
                       const Type *scrut, const DPat *cand);
/* All unguarded arms together cover every value of `scrut`. */
bool pat_matrix_exhaustive(TyCtx *tc, const DArm *arms, uint32_t narms,
                           const Type *scrut);
/* Whether arm `idx` can match a value left by the unguarded arms before it
   (used for unreachable-arm reports). */
bool pat_matrix_arm_useful(TyCtx *tc, const DArm *arms, uint32_t narms,
                           const Type *scrut, uint32_t idx);
/* Witnesses for missing values; bounded to PAT_WITNESS_MAX entries. The list
   and the trees are arena allocated. */
enum { PAT_WITNESS_MAX = 16 };
uint32_t pat_matrix_witness(TyCtx *tc, const DArm *arms, uint32_t narms,
                            const Type *scrut, PatWitness ***out);
/* The same witnesses rendered as arena strings ("Shape.Rect", "u8 0..=9",
   "default"). */
uint32_t pat_matrix_missing(TyCtx *tc, const DArm *arms, uint32_t narms,
                            const Type *scrut, const char ***out);
const char *pat_witness_str(TyCtx *tc, const PatWitness *w);

/* ---- typeck pattern checking (C02-C08) ----
   pat_check peels the binding mode from the scrutinee type (Q124) and calls
   the per-kind checker; every checker sets p->ty and appends its binders to
   cx->binds in source order. The binder list is caller owned. */

/* How a binder takes its value: directly, or through the ref/mut scrutinee
   the pattern is matched against (control-flow.md §2, Q124). */
typedef enum BindMode { BM_VALUE, BM_REF, BM_MUT } BindMode;

typedef struct PatBind {
    HirDef *var;                  /* DK_LOCAL or DK_PARAM bound by the pattern */
    const Type *ty;               /* type the body sees, mode applied */
    BindMode mode;
} PatBind;

/* The binders of one pattern position, or of one or-alternative. */
typedef struct PatBinds { VEC(PatBind) v; } PatBinds;

typedef struct PatCx {
    Tc *tc;
    const Type *scrut;            /* type expected at this pattern position */
    BindMode mode;                /* binding mode peeled from scrut */
    bool refutable;               /* a literal, variant or range can fail */
    bool payload_bind;            /* directly under a variant/struct payload */
    PatBinds *binds;              /* collected binders, owned by the caller */
} PatCx;

/* C02 pat_check.c */
const Type *pat_check(PatCx *cx, HirPat *p);
BindMode pat_bind_mode(const Type *scrut);
void pat_bind_add(PatCx *cx, HirDef *var, const Type *ty);

/* C03 pat_variant.c */
const Type *pat_check_variant(PatCx *cx, HirPat *p);

/* C04 pat_struct.c */
const Type *pat_check_struct(PatCx *cx, HirPat *p);

/* C05 pat_or.c */
const Type *pat_check_or(PatCx *cx, HirPat *p);

/* C06 pat_dpat.c */
DPat *pat_to_dpat(Tc *tc, Arena *a, const HirPat *p);
void pat_report(Tc *tc, Pos at, const PatResult *r);

/* C07 match.c */
const Type *check_match(Tc *tc, HirExpr *e, const Expect *ex);

/* C08 let_pat.c (the TC_SLOT_LET_PAT row) */
const Type *check_let_pat(Tc *tc, HirStmt *st, const Expect *ex);

#endif
