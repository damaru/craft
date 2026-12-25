#ifndef SC_SEMA_TC_H
#define SC_SEMA_TC_H

#include "base.h"
#include "base/vec.h"
#include "diag.h"
#include "intern.h"
#include "sema/types.h"
#include "sema/infer.h"
#include "sema/hir.h"
#include "sema/typer.h"

/* sema.h and tc.h may now be included together: the tokenizer's PUNCTS(X)
   sentinel is TK_PUNCT_COUNT, so it no longer clashes with sema/types.h's
   P_COUNT, which remains the primitive-kind count. */

typedef struct Tc Tc;

/* Place context of §7.1: a value, a shared place or an exclusive place. */
typedef enum PlaceCx { CX_VALUE, CX_SHARED, CX_EXCL } PlaceCx;

/* Expected type at a bidirectional check site; ty == NULL means none. */
typedef struct Expect { const Type *ty; PlaceCx cx; } Expect;

typedef const Type *(*CheckExprFn)(struct Tc *tc, HirExpr *e, const Expect *ex);
typedef const Type *(*CheckStmtFn)(struct Tc *tc, HirStmt *st, const Expect *ex);
typedef const Type *(*LetPatFn)(struct Tc *tc, HirStmt *st, const Expect *ex);

/* Row kinds of the cross-stage dispatch tables: the expression and statement
   kinds, plus the named slots below them. Slots are ordinary rows so typeck and
   typeck fill them from tc_rows_c[]/tc_rows_d[] without a weak symbol. */
enum {
    TC_SLOT_LET_PAT = 0x10000,       /* C08: destructuring const/var */
    TC_SLOT_DEREF_ADJUST = 0x10001   /* D03: deref through Deref/DerefMut */
};

typedef enum TcRowDomain { TC_EXPR, TC_STMT, TC_SLOT } TcRowDomain;

typedef struct TcRow {
    uint32_t kind;
    uint8_t domain;                  /* TcRowDomain */
    union {
        CheckExprFn expr;
        CheckStmtFn stmt;
        LetPatFn let_pat;
    } fn;
} TcRow;

/* Terminated by a row with fn.expr == NULL. stub_c.c / stub_d.c define these
   empty; the type checker's reg_c.c and the type checker's reg_d.c replace them. */
extern const TcRow tc_rows_c[];
extern const TcRow tc_rows_d[];

/* A local scope of a body. Definitions are DK_LOCAL/DK_PARAM HirDefs whose
   `ty` field holds the type; the vector is arena-independent. */
typedef struct TcScope {
    struct TcScope *parent;
    VEC(HirDef *) locals;
} TcScope;

/* The typer context of one unit. TyCtx is the type arena; Infer is current
   for one body and NULL between bodies. */
struct Tc {
    Sema *sema;
    /* Q152: the expansion stamp of the expression currently being checked, so
       a diagnostic raised anywhere under it can name the splice chain. */
    uint32_t cur_hyg;
    TyCtx *tctx;
    Interner *names;
    Diags *diags;
    Infer *infer;
    const WellKnown *wk;
    const CtHost *ct;
    const SatHost *sat;
    const TcGenHooks *gen;
    const DynHooks *dyn;
    TcScope *scope;
    HirUnit *unit;
    HirDef *fn;
    const Expect *expect;
    void *genv;                       /* the generics stage's generic environment, see typer.h */
    int errors;
    bool no_effect;                   /* typeof operand: record no use, loan or temporary */
    bool in_unsafe;
    bool in_ghost;                    /* inside ghost local init, ghost arg, or refinement predicate */
    uint32_t defer_depth;
    uint32_t loop_depth;
    uint32_t ty_depth;                /* ty_elab recursion: 0 at a top-level type */
    HirDef **defer_agg;               /* structs/unions deferred during ty_elab */
    uint32_t defer_agg_n;
    const HirGenerics *subst_gen;     /* active generic-param substitution (field defaults) */
    const Type *const *subst_args;
    uint32_t subst_nargs;
    uint32_t defer_agg_cap;
    bool defer_agg_draining;
};

/* Lifecycle. Names and Diags live in Sema; they are passed in so this header
   does not depend on the Sema definition. */
Tc *tc_new(Sema *sema, TyCtx *tctx, Interner *names, Diags *diags);
void tc_free(Tc *tc);

/* The Tc that belongs to one Sema context, created on first use and cached in
   the Sema. Both the SemaHooks.item_type hook (item_ty.c, which defines
   this) and the body checker must go through it, so a declaration's type and
   its body's types are solved by the same Infer. */
struct Tc *tc_for_sema(Sema *sema);
void tc_release_sema(Sema *sema);

/* Process-wide registries (typer.h owns the setters). Each lookup returns
   NULL when no checker is registered for that kind. */
ExtCheck tc_ext_find(uint32_t kind);
ExtCheck tc_other_find(uint32_t ast_kind);
bool tc_is_const_ctor(const HirDef *callee);

const TcRow *tc_row_expr(Tc *tc, uint32_t kind);
const TcRow *tc_row_stmt(Tc *tc, uint32_t kind);
const TcRow *tc_slot(Tc *tc, uint32_t slot);

void tc_scope_push(Tc *tc);
void tc_scope_pop(Tc *tc);
void tc_scope_bind(Tc *tc, HirDef *local);
HirDef *tc_scope_find(const Tc *tc, Sym name);
HirDef *tc_scope_find_cap(const Tc *tc, const Type *want);

/* Report an error and return TY_ERR; after the first error the caller keeps
   propagating TY_ERR, which unifies with everything and suppresses notes. */
const Type *tc_err(Tc *tc, Pos at, unsigned code, const char *fmt, ...);
/* Reports a warning: no error count, the program stays accepted. */
void tc_warn(Tc *tc, Pos at, unsigned code, const char *fmt, ...);

bool tc_require_zeroable(Tc *tc, const Type *t, Pos at, const char *what);
bool tc_require_plain(Tc *tc, const Type *t, Pos at, const char *what);

/* Route an operand whose type is TY_PARAM, or a borrow of one, to the generics stage's
   TcGenHooks.param_use. Returns NULL when no routing applies. */
const Type *tc_param_route(Tc *tc, HirExpr *e, ParamUse use, const Type *recv);

/* Q149: an expression that never returns (a diverging call). A value context
   accepts it instead of unifying with `want`, because it has no result. */
bool tc_expr_diverges(const Tc *tc, const HirExpr *e);

/* Coercion site: unify with `want` and wrap in HK_COERCE when the closed
   CO_* list allows a conversion. Returns the resulting type. */
const Type *tc_coerce(Tc *tc, HirExpr *e, const Type *want);

/* Index of a type/const/lifetime parameter among the parameters of its owner; shared by ty_elab.c and ty_ctor.c. */
uint32_t ty_param_index(Tc *tc, const HirDef *p, DefKind want);

/* A length or const argument as a ConstTerm; NULL when it is not one. */
const ConstTerm *ty_const_arg(Tc *tc, const HirTy *ht);
/* Q205: type a const-argument expression (in the expected const type when
   given, else with no expectation) and return its const term, recording it
   on the expression for lowering. NULL when it is not a constant. */
const ConstTerm *tc_const_term(Tc *tc, HirExpr *e, const Type *want);
/* typeof(e) (Q199). Resolves ht in place and returns the elaborated type. */
typedef enum TypeofCx { TYOF_LOCAL, TYOF_PUB, TYOF_FIELD } TypeofCx;
const Type *tc_resolve_typeof(Tc *tc, HirTy *ht, TypeofCx cx);

/* Builtin type constructors (ty_ctor.c): the named DK_CTOR forms
   (vec/mask/dyn_*) and the prefix and borrow sugar forms (&T, ^T, const T,
   own T, ptr T, gc T, ref T, mut T). Returns NULL when ht is not a
   constructor. */
const Type *ty_ctor(Tc *tc, HirTy *ht, TypeofCx cx);
/* Whole-type E315/E319 scan run by ty_elab at the outermost level: a bare
   const(T) is only visible once its enclosing type is complete. */
const Type *ty_ctor_check(Tc *tc, const Type *t, Pos at);

/* One written HirTy to a Type (ty_elab.c). Caches the result in ht->ty;
   an HT_HOLE gets a scheme variable (D6), marked scheme so infer_finish leaves
   it for generics. cx selects the typeof context (TYOF_PUB for a signature that
   must not carry a lifetime-bearing type). */
const Type *ty_elab(Tc *tc, HirTy *ht, TypeofCx cx);

/* Function, method and foreign signatures (sig.c). sema_sig_of caches the
   TY_FN in fn->ty and types every parameter; sig_demand routes through the resolver's
   demand(fn, NEED_SIG) first. sig_callee additionally types an inferred
   callee body before its first caller uses the signature (D6 order rule).
   sig_finish runs after infer_finish: E305 on an omitted or standalone-hole
   type solved to a non-plain type, and F2_NEEDS_GENERALISE when a scheme
   variable is still free. All are idempotent. */
const Type *sema_sig_of(Tc *tc, HirDef *fn);
const Type *sig_demand(Tc *tc, HirDef *fn, Pos at);
const Type *sig_callee(Tc *tc, HirDef *fn, Pos at);
void sig_finish(Tc *tc, HirDef *fn);

/* Enum representation (Q200), lifetime use (Q205). */
void enum_check_decl(Tc *tc, HirItem *it);
bool enum_disc_of(Tc *tc, const Type *enum_ty, uint32_t variant, uint64_t *out);
void lifetime_use_check(Tc *tc, HirItem *it);

/* Vector and mask operations (Q202). */
const Type *tc_vec_binop(Tc *tc, HirExpr *e, const Type *l, const Type *r);
const Type *tc_vec_unop(Tc *tc, HirExpr *e, const Type *x);
typedef struct VecMethod {
    Sym name;
    const Type *(*check)(struct Tc *tc, HirExpr *call, const Type *recv);
} VecMethod;
const VecMethod *vec_method_lookup(Sym name);

/* Bodies and statements (typeck -). */
const Type *check_block(Tc *tc, HirBlock *b, const Expect *ex);
const Type *check_stmt(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_let(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_assign(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_return(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_defer(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_while(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_for(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_break(Tc *tc, HirStmt *st, const Expect *ex);
const Type *check_continue(Tc *tc, HirStmt *st, const Expect *ex);

/* Expressions (typeck -). */
const Type *check_expr(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_lit(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_path(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_unary(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_binary(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_cast(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_borrow(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_deref(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_tuple(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_array(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_structlit(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_field(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_variant(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_call(Tc *tc, HirExpr *e, const Expect *ex);
const Type *check_if(Tc *tc, HirExpr *e, const Expect *ex);

/* Type expressions written in value position (`Vec(usize)`, `Map(K, V).has`):
   recognition and elaboration of the parser's call-shaped type application
   (spec/language.md §6.7, spec/generics.md §1). */
bool tc_is_type_expr(const HirExpr *e);
const Type *tc_elab_type_expr(Tc *tc, HirExpr *e);

/* ---- typeck code entry points (-) ---- */

/* item_ty.c: item types, reached through the resolver's demand(def, NEED_TYPE); a
   DK_TEST item is skipped unless HirUnit.test_mode. tc_item_type has the
   SemaHooks.item_type signature and returns 0 on success; the per-kind
   entries cache it->ty. Signatures chosen here: the plan pins none. */
int tc_item_type(Sema *s, HirDef *it);
const Type *tc_item_struct(Tc *tc, HirDef *it);
const Type *tc_item_enum(Tc *tc, HirDef *it);
const Type *tc_item_union(Tc *tc, HirDef *it);
const Type *tc_item_alias(Tc *tc, HirDef *it);
const Type *tc_item_const(Tc *tc, HirDef *it);
const Type *tc_item_var(Tc *tc, HirDef *it);
void tc_item_test(Tc *tc, HirDef *it);

/* hir_core.c: the hir_mk_* builders, hir_zonk and hir_verify_core are
   declared in sema/hir_core.h; nothing new crosses this header. */

/* A declaration with generic parameters: an aggregate/alias/enum gen list, or
   for a function/method any DK_TPARAM/DK_CPARAM/DK_LPARAM in as.fn.params
   (sema stores a function's own generic parameters there; only a method's head
   parameters live in as.fn.gen.params). Shared by item_ty.c and unit.c. */
static inline bool hir_def_is_generic(const HirDef *d) {
    uint32_t i;

    if (!d)
        return false;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION: return d->as.agg.gen.params.n > 0;
    case DK_ENUM: return d->as.en.gen.params.n > 0;
    case DK_ALIAS: return d->as.alias.gen.params.n > 0;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
        if (d->as.fn.gen.params.n > 0)
            return true;
        for (i = 0; i < d->as.fn.params.n; i++) {
            DefKind k = d->as.fn.params.v[i] ? d->as.fn.params.v[i]->kind : DK_NONE;

            if (k == DK_TPARAM || k == DK_CPARAM || k == DK_LPARAM)
                return true;
        }
        return false;
    default:
        return false;
    }
}

/* check_expr.c: check_expr is declared with the expression checkers above;
   tc_register_ext, tc_register_other and tc_set_const_ctor stay in
   sema/typer.h. */

/* coerce.c: tc_coerce is declared above. */

/* lit.c: check_lit is declared above. */

/* prelude_wk.c: fills *wk from the resolver's wk_get; a missing prelude name is an
   internal error naming it. Signature chosen here: the plan pins none. */
void prelude_wk_fill(Sema *s, WellKnown *wk);

/* ops_un.c: check_unary is declared above. */
#endif
