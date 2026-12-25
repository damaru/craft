#include "sema/tc.h"


#include <string.h>

#include "base/codes.h"
#include "base/diag.h"
#include "ct/value.h"
#include "ct/ct.h"
#include "syntax/ast.h"

/* HirTy -> Type. Every elaborated node is cached in HirTy.ty because
   adt_host reads field and payload types back from the declaration nodes. */

typedef struct ArgPack {
    const Type **t; uint32_t nt;
    const Region **r; uint32_t nr;
    const ConstTerm **c; uint32_t nc;
} ArgPack;

static const Type *elab(Tc *tc, HirTy *ht, TypeofCx cx);
bool ty_elab_in_progress(const HirTy *ht);     /* defined with the cycle guard below */
/* ct/interp_expr.c: true when a named function-local `const` was registered
   and its initialiser already failed to fold. Declared here rather
   than in a header because the local-const registry lives in the interpreter
   and no other caller needs it. */
bool ct_local_const_failed(const HirDef *d);

static const HirDefs *gens_of(const HirDef *d) {
    if (!d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:  return &d->as.agg.gen.params;
    case DK_ENUM:   return &d->as.en.gen.params;
    case DK_ALIAS:  return &d->as.alias.gen.params;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: return &d->as.fn.gen.params;
    case DK_SATISFY: return &d->as.sat.gen.params;
    case DK_REQ:    return &d->as.req.gen.params;
    default:        return NULL;
    }
}

/* Index of `p` among the parameters of `owner` whose kind matches `want`. */
static bool idx_in(const HirDefs *ps, const HirDef *p, DefKind want, uint32_t *out) {
    uint32_t k = 0;

    if (!ps)
        return false;
    for (uint32_t i = 0; i < ps->n; i++) {
        if (ps->v[i] == p) {
            *out = k;
            return true;
        }
        if (ps->v[i]->kind == want)
            k++;
    }
    return false;
}

/* Parameters written in a function's own parameter list
   (`fn f(T: type, W: type,...)` / `const n: usize` / `a: lifetime`) live in
   `as.fn.params` rather than in `as.fn.gen.params`. Their indices continue
   after the function's head parameters in `as.fn.gen.params`, counting only
   parameters of the same kind, matching collect_gen's one generic index
   space (and check/elide.c's lifetime ordering). */
static bool idx_in_fn_params(const HirDef *d, const HirDef *p, DefKind want,
                             uint32_t *out) {
    uint32_t k = 0, i;

    if (!d || !p)
        return false;
    switch (d->kind) {
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
        break;
    default:
        return false;
    }
    for (i = 0; i < d->as.fn.gen.params.n; i++) {
        const HirDef *v = d->as.fn.gen.params.v[i];

        if (!v || v->kind != want)
            continue;
        if (v == p) {
            *out = k;
            return true;
        }
        k++;
    }
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *v = d->as.fn.params.v[i];

        if (!v || v->kind != want)
            continue;
        if (v == p) {
            *out = k;
            return true;
        }
        k++;
    }
    return false;
}

/* Index of a function/method generic parameter in the generics `Generics` layout:
   the head parameters sema keeps in `as.fn.gen.params` first, then the
   function's own `T: type` / `const` / lifetime parameters from
   `as.fn.params`, counting only parameters of the same kind (type and const
   arguments occupy separate arrays in an instantiation). */
static bool idx_in_fn_generics(const HirDef *d, const HirDef *p,
                               DefKind want, uint32_t *out) {
    uint32_t i, k = 0;

    if (!d || !p)
        return false;
    if (d->kind != DK_FN && d->kind != DK_CTFN && d->kind != DK_METHOD &&
        d->kind != DK_FOREIGN_FN)
        return false;
    for (i = 0; i < d->as.fn.gen.params.n; i++) {
        const HirDef *v = d->as.fn.gen.params.v[i];

        if (!v)
            continue;
        if (v == p) {
            *out = k;
            return true;
        }
        if (v->kind == want)
            k++;
    }
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *v = d->as.fn.params.v[i];
        uint32_t j;
        bool dup = false;

        if (!v)
            continue;
        for (j = 0; j < d->as.fn.gen.params.n; j++)
            if (d->as.fn.gen.params.v[j] == v) {
                dup = true;
                break;
            }
        if (dup)
            continue;
        if (v == p) {
            *out = k;
            return true;
        }
        if (v->kind == want)
            k++;
    }
    return false;
}

/* A parameter definition carries no back-pointer to its owner in the resolver's HIR, so
   the owner is found by searching the current unit's generic lists. */
uint32_t ty_param_index(Tc *tc, const HirDef *p, DefKind want) {
    const HirDef *owners[2];
    uint32_t out = 0;

    owners[0] = p ? p->parent : NULL;
    owners[1] = tc->fn;
    for (int i = 0; i < 2; i++) {
        if (owners[i] && idx_in_fn_params(owners[i], p, want, &out))
            return out;
        if (owners[i] && idx_in(gens_of(owners[i]), p, want, &out))
            return out;
    }
    if (tc->unit) {
        const HirDefs *lists[2] = { &tc->unit->items, &tc->unit->hidden };

        for (int l = 0; l < 2; l++)
            for (uint32_t i = 0; i < lists[l]->n; i++) {
                if (idx_in_fn_params(lists[l]->v[i], p, want, &out))
                    return out;
                if ((want == DK_TPARAM || want == DK_CPARAM) &&
                    idx_in_fn_generics(lists[l]->v[i], p, want, &out))
                    return out;
                if (idx_in(gens_of(lists[l]->v[i]), p, want, &out))
                    return out;
            }
    }
    return 0;
}

/* ---- constant terms (Q205) ---- */

static const ConstTerm *cterm_expr(Tc *tc, const HirExpr *e, unsigned *err) {
    if (!tc->tctx || !e) {
        *err = E_300;
        return NULL;
    }
    switch (e->kind) {
    case HX_INT:
        if (e->lit.u.i.overflow) {
            *err = E_300;
            return NULL;
        }
        return cterm_val(tc->tctx, e->lit.u.i.mag);
    case HX_CTVAL:
        if (e->cval && e->cval->k == CV_INT)
            return cterm_val(tc->tctx, (uint64_t)e->cval->as.i);
        *err = E_300;
        return NULL;
    case HX_DEF:
    case HX_LOCAL:
    case HX_QUAL: {
        if (e->def && e->def->kind == DK_CPARAM)
            return cterm_param(tc->tctx, e->def, ty_param_index(tc, e->def, DK_CPARAM));
        if (e->def && e->def->kind == DK_CONST && tc->sema) {
            const CtVal *cv = NULL;

            if (ct_eval_const(tc->sema, e->def, &cv) == 0 && cv && cv->k == CV_INT)
                return cterm_val(tc->tctx, (uint64_t)cv->as.i);
        }
        *err = E_300;
        return NULL;
    }
    case HX_UNARY:
        if (e->op == UN_NEG) {
            const ConstTerm *x = cterm_expr(tc, e->a, err);

            if (!x)
                return NULL;
            return cterm_arith(tc->tctx, CTO_SUB, cterm_val(tc->tctx, 0), x, err);
        }
        *err = E_300;
        return NULL;
    case HX_BINARY: {
        CtOp op;
        const ConstTerm *a, *b;

        switch (e->op) {
        case BIN_ADD: op = CTO_ADD; break;
        case BIN_SUB: op = CTO_SUB; break;
        case BIN_MUL: op = CTO_MUL; break;
        case BIN_DIV: op = CTO_DIV; break;
        case BIN_REM: op = CTO_REM; break;
        default:
            *err = E_300;
            return NULL;
        }
        a = cterm_expr(tc, e->a, err);
        if (!a)
            return NULL;
        b = cterm_expr(tc, e->b, err);
        if (!b)
            return NULL;
        return cterm_arith(tc->tctx, op, a, b, err);
    }
    default:
        *err = E_300;
        return NULL;
    }
}

/* A length or const argument: pure arithmetic first, then the CT hook. */
static const ConstTerm *cterm_of(Tc *tc, const HirExpr *e) {
    unsigned err = 0;
    const ConstTerm *t;
    uint64_t v;

    t = cterm_expr(tc, e, &err);
    if (!t && tc->ct && tc->ct->eval_u64 && tc->ct->eval_u64(tc->ct->self, e, &v))
        t = cterm_val(tc->tctx, v);
    if (t && e) {
        HirExpr *me = (HirExpr *)(void *)e;

        me->cterm = t;
        if (!me->ty)
            (void)check_expr(tc, me, NULL);
    }
    return t;
}

/* Q205: evaluate a const-argument expression from value syntax. The
   expression is typed first (expected const type when the callee has one) so
   every reachable node carries a type and typed arithmetic over const
   parameters is accepted; then cterm_of folds values, parameters and
   polynomial arithmetic to one ConstTerm. */
const ConstTerm *tc_const_term(Tc *tc, HirExpr *e, const Type *want) {
    const ConstTerm *t;

    if (!tc || !e)
        return NULL;
    if (!e->ty) {
        if (want) {
            Expect ex;

            memset(&ex, 0, sizeof ex);
            ex.ty = want;
            ex.cx = CX_VALUE;
            (void)check_expr(tc, e, &ex);
        } else {
            (void)check_expr(tc, e, NULL);
        }
    } else if (want) {
        (void)tc_coerce(tc, e, want);
    }
    if (!e->ty || (e->ty->flags & TF_HAS_ERR))
        return NULL;
    t = cterm_of(tc, e);
    if (t)
        e->cterm = t;
    return t;
}

static const HirExpr *value_expr(const HirTy *ht) {
    return ht->len ? ht->len : ht->expr;
}

const ConstTerm *ty_const_arg(Tc *tc, const HirTy *ht) {
    if (!ht)
        return NULL;
    if (ht->kind == HT_VALUE)
        return cterm_of(tc, value_expr(ht));
    if (ht->kind == HT_NAME && ht->def && ht->def->kind == DK_CPARAM)
        return cterm_param(tc->tctx, ht->def, ty_param_index(tc, ht->def, DK_CPARAM));
    return NULL;
}

/* ---- primitives and named constructors ---- */

static const Type *prim_ty(Tc *tc, const char *n) {
    PrimKind pk;

    if (strcmp(n, "str") == 0)
        return ty_str(tc->tctx, region_elided(tc->tctx));
    if (strcmp(n, "c_size_t") == 0)
        pk = P_USIZE;
    else if (strcmp(n, "c_ssize_t") == 0)
        pk = P_C_SSIZE;
    else if (strcmp(n, "c_float") == 0)
        pk = P_F32;
    else if (strcmp(n, "c_double") == 0)
        pk = P_F64;
    else if (!prim_by_name(n, strlen(n), &pk))
        return NULL;
    return ty_prim(tc->tctx, pk);
}

/* A lifetime argument written as a name (`a` of `S(a, T)`, `ref(a, T)`,
   `str(a)`) arrives as an HT_NAME whose def is the DK_LPARAM, and `static`
   as an HT_LIFE with no def. Both are lifetimes: ty_ctor's is_lifetime /
   life_region accept the same two shapes for the borrow constructors, so the
   named-application path (`fill_args`) must accept them too (Q205: a struct
   field `Held(a, T)`). */
static bool is_life_arg(const HirTy *a) {
    return a && (a->kind == HT_LIFE ||
                 (a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM));
}

static const Region *arg_region(Tc *tc, HirTy *ht, uint32_t i) {
    HirTy *a = ht && i < ht->args.n ? ht->args.v[i] : NULL;
    uint32_t idx;

    if (!is_life_arg(a))
        return region_elided(tc->tctx);
    if (a->kind == HT_LIFE && !a->def)
        return region_static(tc->tctx);
    idx = ty_param_index(tc, a->def, DK_LPARAM);
    return region_named(tc->tctx, a->def->name, idx);
}

/* ---- applied named types ---- */

static bool fill_args(Tc *tc, HirTy *ht, const HirDefs *ps, TypeofCx cx, ArgPack *ap) {
    uint32_t cap = ps ? ps->n : 0;

    if (!ps || ps->n == 0) {
        if (ht->args.n)
            tc_err(tc, ht->pos, E_300, "type does not take arguments");
        return ht->args.n == 0;
    }
    if (ht->args.n != ps->n) {
        tc_err(tc, ht->pos, E_300, "type expects %u arguments, got %u",
               (unsigned)ps->n, (unsigned)ht->args.n);
        return false;
    }
    ap->t = cap ? arena_alloc(tyctx_arena(tc->tctx), cap * sizeof *ap->t) : NULL;
    ap->r = cap ? arena_alloc(tyctx_arena(tc->tctx), cap * sizeof *ap->r) : NULL;
    ap->c = cap ? arena_alloc(tyctx_arena(tc->tctx), cap * sizeof *ap->c) : NULL;
    for (uint32_t i = 0; i < ps->n; i++) {
        HirTy *a = ht->args.v[i];

        switch (ps->v[i]->kind) {
        case DK_LPARAM:
            /* `_` elides the lifetime, as in `SliceIter(_, T)` and as
               ty_ctor's borrow constructors already accept (borrow-checker
               §10.6, Elision). */
            if (!is_life_arg(a) && !(a && a->kind == HT_HOLE)) {
                tc_err(tc, ht->pos, E_308, "argument %u must be a lifetime", i + 1);
                ap->r[ap->nr++] = region_elided(tc->tctx);
            } else {
                ap->r[ap->nr++] = arg_region(tc, ht, i);
            }
            break;
        case DK_CPARAM: {
            if (ps->v[i]->flags & DF_GHOST) {
                /* Erased ghost value index: accepts runtime or ghost expressions,
                   erased to 0 for monomorphisation so layout/ABI never depend on it. */
                if (a && a->expr && !a->expr->ty) {
                    bool prev_g = tc->in_ghost;
                    tc->in_ghost = true;
                    (void)check_expr(tc, a->expr, NULL);
                    tc->in_ghost = prev_g;
                }
                ap->c[ap->nc++] = cterm_val(tc->tctx, 0);
                break;
            }
            const ConstTerm *c = ty_const_arg(tc, a);

            if (!c) {
                tc_err(tc, ht->pos, E_308, "argument %u must be a constant", i + 1);
                c = cterm_val(tc->tctx, 0);
            }
            ap->c[ap->nc++] = c;
            break;
        }
        default:
            if (!a || is_life_arg(a) || a->kind == HT_VALUE) {
                tc_err(tc, ht->pos, E_308, "argument %u must be a type", i + 1);
                ap->t[ap->nt++] = ty_err(tc->tctx);
            } else {
                ap->t[ap->nt++] = elab(tc, a, cx);
            }
            break;
        }
    }
    return true;
}

static const Type *adt_ty(Tc *tc, HirTy *ht, const HirDef *d, TypeofCx cx) {
    ArgPack ap = { 0 };

    if (!fill_args(tc, ht, gens_of(d), cx, &ap))
        return ty_err(tc->tctx);
    if (d->kind == DK_ALIAS) {
        TySubst sub;
        const Type *tgt;

        if (!d->as.alias.target)
            return tc_err(tc, ht->pos, E_300, "alias '%s' has no target type",
                          tyctx_sym_str(tc->tctx, d->name));
        tgt = elab(tc, d->as.alias.target, cx);
        sub.types = ap.t; sub.ntypes = ap.nt;
        sub.rgs = ap.r; sub.nrgs = ap.nr;
        sub.consts = ap.c; sub.nconsts = ap.nc;
        return ty_subst(tc->tctx, tgt, &sub);
    }
    /* A struct or union used anywhere must leave its field types elaborated,
       for the same reason the enum payloads below are: the ADT host reads
       them back from the declaration's `HirTy.ty`. A type that reaches the
       checker only as an annotation - an imported `struct R` written as a
       parameter type, with no literal in this unit - never goes through
       `tc_item_struct`, the one place that elaborates fields, so `x.n` saw a
       NULL field type and `check_field` returned nothing.
       `tc_item_struct` stores `it->ty` before elaborating, so a
       self-referential field (`next: ptr Node`) terminates and re-entering
       here is free. */
    if (d->kind == DK_STRUCT || d->kind == DK_UNION) {
        if (!d->ty) {
            if (tc->ty_depth > 1 || tc->defer_agg_draining) {
                if (tc->defer_agg_n == tc->defer_agg_cap) {
                    size_t ncap = base_cap_grow(tc->defer_agg_cap, tc->defer_agg_n + 1,
                                                sizeof *tc->defer_agg, "defer_agg");

                    tc->defer_agg = base_realloc_n(tc->defer_agg, ncap,
                                                   sizeof *tc->defer_agg, "defer_agg");
                    tc->defer_agg_cap = (uint32_t)ncap;
                }
                tc->defer_agg[tc->defer_agg_n++] = (HirDef *)d;
            } else {
                if (d->kind == DK_UNION)
                    (void)tc_item_union(tc, (HirDef *)d);
                else
                    (void)tc_item_struct(tc, (HirDef *)d);
            }
        }
    }

    /* A use of an enum type must leave its variant payloads elaborated: the
       ADT host reads `HirTy.ty`, and `or`/`?` build their arms from it. A
       parameter annotated `Option(i32)` reaches this path without going
       through `tc_item_enum`, which is the only other place that elaborates
       them, so `o or 0` on such a parameter used to see a void payload.

       ST-H3: an enum that names itself in a payload re-enters here, and
       without the guard below the payload pass repeated until the stack ran
       out - for the legal `enum Expr { Lit(i32), Add(own(Expr)) }` as much as
       for the illegal `enum E { Nil, C(E) }`. A payload behind an indirection
       is legal and must elaborate, so the recursion is cut here: the enum
       being elaborated skips its own payload pass, the payload that named it
       is already on its way to a type, and the by-value case is then judged on
       the finished declaration by sema/ty_cycle.c. */
    if (d->kind == DK_ENUM) {
        HirDef *en = (HirDef *)d;
        HirUnit *u0 = tc->unit;

        /* The payloads mention the enum's own parameters, so they must be
           elaborated in the DECLARING unit or `ty_param_index` picks the
           wrong index (Err's bool payload became the type parameter `T`). */
        tc->unit = en->unit;
        for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
            HirDef *v = en->as.en.variants.v[i];

            for (uint32_t k = 0; v && k < v->as.variant.payload.n; k++) {
                HirTy *p = v->as.variant.payload.v[k];

                if (p && !p->ty && !ty_elab_in_progress(p))
                    (void)elab(tc, p, TYOF_LOCAL);
            }
        }
        tc->unit = u0;
    }
    return ty_adt(tc->tctx, d, ap.t, ap.nt, ap.r, ap.nr, ap.c, ap.nc);
}

/* ---- the dispatcher ---- */

static const Type *elab_name(Tc *tc, HirTy *ht, TypeofCx cx) {
    const HirDef *d = genh_canon_def(ht->def);
    const char *n;

    if (!d) {
        const Type *t = ty_ctor(tc, ht, cx);

        if (t)
            return t;
        return tc_err(tc, ht->pos, E_300, "unresolved type name");
    }
    n = tyctx_sym_str(tc->tctx, d->name);
    switch (d->kind) {
    case DK_PRIM: {
        const Type *t;

        if (strcmp(n, "str") == 0 && ht->args.n) {
            if (ht->args.n == 1 && is_life_arg(ht->args.v[0]))
                return ty_str(tc->tctx, arg_region(tc, ht, 0));
            return tc_err(tc, ht->pos, E_308, "'str' takes at most one lifetime");
        }
        if (ht->args.n)
            return tc_err(tc, ht->pos, E_300, "type does not take arguments");
        t = prim_ty(tc, n);
        if (!t)
            return tc_err(tc, ht->pos, E_300, "unknown primitive type '%s'", n);
        return t;
    }
    case DK_CTOR: {
        const Type *t = ty_ctor(tc, ht, cx);

        return t ? t : tc_err(tc, ht->pos, E_300,
                              "type constructor '%s' is not implemented", n);
    }
    case DK_STRUCT:
    case DK_UNION:
    case DK_ENUM:
    case DK_ALIAS:
    case DK_FOREIGN_TYPE: return adt_ty(tc, ht, d, cx);
    case DK_TPARAM:
        if (tc->subst_gen && tc->subst_args) {
            uint32_t ti = 0;

            for (uint32_t k = 0; k < tc->subst_gen->params.n; k++) {
                const HirDef *p = tc->subst_gen->params.v[k];

                if (!p || p->kind != DK_TPARAM)
                    continue;
                if (p == d && ti < tc->subst_nargs && tc->subst_args[ti])
                    return tc->subst_args[ti];
                ti++;
            }
        }
        return ty_param(tc->tctx, d, ty_param_index(tc, d, DK_TPARAM));
    case DK_CPARAM:
        return tc_err(tc, ht->pos, E_308, "constant '%s' used as a type", n);
    case DK_LPARAM:
        return tc_err(tc, ht->pos, E_308, "lifetime '%s' used as a type", n);
    default:
        return tc_err(tc, ht->pos, E_308, "'%s' is not a type", n ? n : "name");
    }
}

/* ST-H3 / SH-H3: a type expression that reaches itself again while it is being
   elaborated has no finite expansion. Two shapes get here:
     type A = B; type B = A; (the alias pair)
     enum E { Nil, C(E) } (an enum payload naming the enum)
   The declaration paths of a struct do not, because tc_item_struct stores the
   declaration's type before elaborating a field, so a field naming its own
   struct is a *value* cycle and is reported by sema/ty_cycle.c instead. Both
   loops used to run the elaborator until the stack was exhausted.

   The guard is the path of HirTy nodes currently being elaborated: the same
   node again means the expansion made no progress, which is exactly a cyclic
   type definition. It is a path, not a visited set, so a diamond - two fields
   naming the same type - is fine, and it is popped on every return, so it
   cannot leak into a later declaration.

   Rejecting the cycle here also keeps `hty_head`, which follows DK_ALIAS
   targets in a `while` with no visited set (SH-H3), from ever seeing a cyclic
   alias chain: no such chain can be built. */
#define ELAB_PATH_INLINE 128
static const HirTy *elab_buf[ELAB_PATH_INLINE];
static const HirTy **elab_heap;
static uint32_t elab_cap;
static uint32_t elab_depth;

static const HirTy *const *elab_arr(void) {
    return elab_heap ? elab_heap : elab_buf;
}

static void elab_push(const HirTy *ht) {
    if (elab_depth >= ELAB_PATH_INLINE && elab_depth >= elab_cap) {
        size_t ncap = base_cap_grow(elab_cap ? elab_cap : ELAB_PATH_INLINE,
                                    elab_depth + 1, sizeof *elab_heap, "elab_path");

        if (!elab_heap) {
            elab_heap = base_realloc_n(NULL, ncap, sizeof *elab_heap, "elab_path");
            memcpy(elab_heap, elab_buf, elab_depth * sizeof *elab_heap);
        } else {
            elab_heap = base_realloc_n(elab_heap, ncap, sizeof *elab_heap, "elab_path");
        }
        elab_cap = (uint32_t)ncap;
    }
    if (elab_heap)
        elab_heap[elab_depth++] = ht;
    else
        elab_buf[elab_depth++] = ht;
}

static void elab_pop_to(uint32_t depth0) {
    elab_depth = depth0;
    if (elab_depth == 0 && elab_heap) {
        free(elab_heap);
        elab_heap = NULL;
        elab_cap = 0;
    }
}

/* Whether `ht` is on the elaboration path right now. The enum payload pass
   (here and in item_ty.c) asks this before it starts on a payload: an enum
   that names itself in a payload reaches its own payload pass again, and
   re-entering a node that is already being elaborated is what the guard below
   would (correctly) call a cycle - but for a payload behind an indirection
   (`enum Expr { Lit(i32), Add(own(Expr)) }`) the recursion is legal and must
   simply stop, not be reported. */
bool ty_elab_in_progress(const HirTy *ht) {
    const HirTy *const *arr = elab_arr();

    for (uint32_t i = 0; i < elab_depth; i++)
        if (arr[i] == ht)
            return true;
    return false;
}

static const Type *elab_cycle(Tc *tc, const HirTy *ht) {
    const HirDef *d = ht ? ht->def : NULL;
    const char *n = d ? tyctx_sym_str(tc->tctx, d->name) : "";

    /* Record the failure on the node itself: the frame that pushed it would
       otherwise overwrite the result with the (still cyclic) type it built,
       and the same cycle would then be reported a second time by
       sema/ty_cycle.c. */
    ((HirTy *)(void *)ht)->ty = ty_err(tc->tctx);
    if (d && d->kind == DK_ALIAS && n && *n)
        return tc_err(tc, ht->pos, E_300, "cyclic type alias '%s'", n);
    if (n && *n)
        return tc_err(tc, ht->pos, E_300,
                      "type '%s' is defined in terms of itself and has no finite size", n);
    return tc_err(tc, ht->pos, E_300,
                  "type is defined in terms of itself and has no finite size");
}

static const Type *elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    const Type *r;
    uint32_t depth0 = elab_depth;

    if (!ht)
        return NULL;
    if (ht->ty)
        return ht->ty;
    if (ty_elab_in_progress(ht))
        return elab_cycle(tc, ht);
    elab_push(ht);
    switch (ht->kind) {
    case HT_ERR:
        r = ty_err(tc->tctx);
        break;
    case HT_NAME:
        r = elab_name(tc, ht, cx);
        break;
    case HT_ARRAY: {
        const Type *elem = elab(tc, ht->inner, cx);
        size_t before = tc->diags ? diags_count(tc->diags, SEV_ERROR) : 0;
        const ConstTerm *len = ht->len ? cterm_of(tc, ht->len) : NULL;
        bool diagnosed = tc->diags && diags_count(tc->diags, SEV_ERROR) > before;

        if (!len) {
            /* The length expression is part of the reachable graph; if it is
               left untyped, hir_verify_core aborts on it and the real
               diagnostic (E606 for a demand cycle, or E300 here) is lost. */
            if (ht->len && !ht->len->ty)
                (void)check_expr(tc, (HirExpr *)(void *)ht->len, NULL);
            if (diagnosed) {
                /* The length already failed to evaluate and the real
                   diagnostic (E606 for a demand cycle, say) is reported:
                   do not add a second, misleading "not a constant" here. */
                r = ht->len && ht->len->ty ? ht->len->ty : ty_err(tc->tctx);
                break;
            }
            {
                bool lcf = ht->len && ht->len->def &&
                           ht->len->def->kind == DK_LOCAL &&
                           ct_local_const_failed(ht->len->def);

                if (ht->len && ht->len->ty &&
                    (ht->len->ty->kind == TY_ERR ||
                     (ht->len->ty->flags & TF_HAS_ERR) ||
                     /* a const whose own initialiser failed has no value: the
                        real diagnostic is on the initialiser, not here */
                     (ht->len->def && ht->len->def->kind == DK_CONST &&
                      ht->len->def->state == DS_ERROR) ||
                     /* likewise a function-local const whose fold
                        already failed; its culprit's diagnostic was reported
                        the first time. The type is error-typed so the binding
                        and its initialiser stay quiet, not `usize`. */
                     lcf)) {
                    /* The length already failed to type: do not add a second,
                       misleading "not a compile-time constant" diagnostic. */
                    r = lcf ? ty_err(tc->tctx) : ht->len->ty;
                    break;
                }
            }
            r = tc_err(tc, ht->pos, E_300,
                       "array length is not a compile-time constant; write '[]T' for a slice");
            break;
        }
        r = ty_array(tc->tctx, elem, len);
        break;
    }
    case HT_SLICE:
        r = ty_slice(tc->tctx, region_elided(tc->tctx), elab(tc, ht->inner, cx), false);
        break;
    case HT_TUPLE: {
        const Type **elems;

        if (ht->args.n == 0) {
            r = ty_prim(tc->tctx, P_VOID);
            break;
        }
        if (ht->args.n == 1) {
            r = elab(tc, ht->args.v[0], cx);
            break;
        }
        elems = arena_alloc(tyctx_arena(tc->tctx), ht->args.n * sizeof *elems);
        for (uint32_t i = 0; i < ht->args.n; i++)
            elems[i] = elab(tc, ht->args.v[i], cx);
        r = ty_tuple(tc->tctx, elems, ht->args.n);
        break;
    }
    case HT_FN: {
        const Type **params = ht->args.n
            ? arena_alloc(tyctx_arena(tc->tctx), ht->args.n * sizeof *params) : NULL;

        for (uint32_t i = 0; i < ht->args.n; i++)
            params[i] = elab(tc, ht->args.v[i], cx);
        r = ty_fn(tc->tctx, params, ht->args.n, elab(tc, ht->inner, cx),
                  ht->variadic ? FN_VARIADIC : 0);
        break;
    }
    case HT_RESULT: {
        const Type *args[2];
        const void *res = tc->wk ? tc->wk->result : NULL;

        if (!res) {
            r = tc_err(tc, ht->pos, E_399, "'T or E' needs the prelude Result type");
            break;
        }
        args[0] = elab(tc, ht->inner, cx);
        args[1] = elab(tc, ht->inner2, cx);
        r = ty_adt(tc->tctx, res, args, 2, NULL, 0, NULL, 0);
        break;
    }
    case HT_CONST:
        r = ty_ctor(tc, ht, cx);
        if (!r)
            r = ty_const(tc->tctx, elab(tc, ht->inner, cx));
        break;
    case HT_PARAM:
        if (ht->def && tc->subst_gen && tc->subst_args) {
            uint32_t ti = 0;

            r = NULL;
            for (uint32_t k = 0; k < tc->subst_gen->params.n; k++) {
                const HirDef *p = tc->subst_gen->params.v[k];

                if (!p || p->kind != DK_TPARAM)
                    continue;
                if (p == ht->def && ti < tc->subst_nargs && tc->subst_args[ti]) {
                    r = tc->subst_args[ti];
                    break;
                }
                ti++;
            }
            if (r)
                break;
        }
        r = ht->def ? ty_param(tc->tctx, ht->def, ty_param_index(tc, ht->def, DK_TPARAM))
                    : tc_err(tc, ht->pos, E_300, "unresolved type parameter");
        break;
    case HT_LIFE:
        r = tc_err(tc, ht->pos, E_308, "lifetime used as a type");
        break;
    case HT_HOLE:
        if (!tc->infer) {
            r = tc_err(tc, ht->pos, E_311,
                       "type cannot be inferred; add a type annotation");
            break;
        }
        r = infer_fresh(tc->infer, VK_GENERAL, ht->pos, false);
        break;
    case HT_VALUE:
        r = tc_err(tc, ht->pos, E_300, "constant value used as a type");
        break;
    case HT_TYPEOF:
        r = tc_resolve_typeof(tc, ht, cx);
        break;
    case HT_REFINE:
        /* Refinement type `{ x: T | P(x) }` erases to its base type `T` for
           layout, ABI, and monomorphisation; predicate obligations are checked
           in the proof stage. */
        r = ht->inner ? elab(tc, ht->inner, cx) : ty_err(tc->tctx);
        break;
    case HT_PROP:
        /* Erased proof witness type `prop(P)`: bool during typeck, erased in SIR/C. */
        r = ty_prim(tc->tctx, P_BOOL);
        break;
    default:
        r = tc_err(tc, ht->pos, E_399, "unknown HirTy kind %d", (int)ht->kind);
        break;
    }
    elab_pop_to(depth0);
    if (!ht->ty)
        ht->ty = r;
    return ht->ty;
}

const Type *ty_elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    const Type *t;

    if (!tc || !ht)
        return NULL;
    tc->ty_depth++;
    t = elab(tc, ht, cx);
    if (--tc->ty_depth == 0) {
        const Type *chk = ty_ctor_check(tc, t, ht->pos);

        if (chk != t) {
            ht->ty = chk;
            t = chk;
        }
        /* Ensure ht->ty is cached before draining deferred aggregates so a
           pointer- or fn-mediated alias cycle hits the cache instead of
           re-entering elab on this same node. */
        if (!ht->ty)
            ht->ty = t;
        if (!tc->defer_agg_draining && tc->defer_agg_n > 0) {
            tc->defer_agg_draining = true;
            for (uint32_t i = 0; i < tc->defer_agg_n; i++) {
                HirDef *d = tc->defer_agg[i];

                if (!d || d->ty)
                    continue;
                if (d->kind == DK_UNION)
                    (void)tc_item_union(tc, d);
                else
                    (void)tc_item_struct(tc, d);
            }
            tc->defer_agg_n = 0;
            tc->defer_agg_draining = false;
        }
    }
    return t;
}
