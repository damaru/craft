#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "ct/value.h"
#include "syntax/ast.h"

/* M3b B05: HirTy -> Type.  Every elaborated node is cached in HirTy.ty because
   adt_host reads field and payload types back from the declaration nodes. */

typedef struct ArgPack {
    const Type **t; uint32_t nt;
    const Region **r; uint32_t nr;
    const ConstTerm **c; uint32_t nc;
} ArgPack;

static const Type *elab(Tc *tc, HirTy *ht, TypeofCx cx);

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

/* A parameter definition carries no back-pointer to its owner in M2's HIR, so
   the owner is found by searching the current unit's generic lists. */
static uint32_t param_idx(Tc *tc, const HirDef *p, DefKind want) {
    const HirDef *owners[2];
    uint32_t out = 0;

    owners[0] = p ? p->parent : NULL;
    owners[1] = tc->fn;
    for (int i = 0; i < 2; i++)
        if (owners[i] && idx_in(gens_of(owners[i]), p, want, &out))
            return out;
    if (tc->unit) {
        const HirDefs *lists[2] = { &tc->unit->items, &tc->unit->hidden };

        for (int l = 0; l < 2; l++)
            for (uint32_t i = 0; i < lists[l]->n; i++)
                if (idx_in(gens_of(lists[l]->v[i]), p, want, &out))
                    return out;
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
    case HX_QUAL:
        if (e->def && e->def->kind == DK_CPARAM)
            return cterm_param(tc->tctx, e->def, param_idx(tc, e->def, DK_CPARAM));
        *err = E_300;
        return NULL;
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
    if (t)
        return t;
    if (tc->ct && tc->ct->eval_u64 && tc->ct->eval_u64(tc->ct->self, e, &v))
        return cterm_val(tc->tctx, v);
    return NULL;
}

static const HirExpr *value_expr(const HirTy *ht) {
    return ht->len ? ht->len : ht->expr;
}

static const ConstTerm *const_arg(Tc *tc, const HirTy *ht) {
    if (!ht)
        return NULL;
    if (ht->kind == HT_VALUE)
        return cterm_of(tc, value_expr(ht));
    if (ht->kind == HT_NAME && ht->def && ht->def->kind == DK_CPARAM)
        return cterm_param(tc->tctx, ht->def, param_idx(tc, ht->def, DK_CPARAM));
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

static const Type *arg_type(Tc *tc, HirTy *ht, uint32_t i, TypeofCx cx) {
    if (!ht || i >= ht->args.n || !ht->args.v[i])
        return NULL;
    return elab(tc, ht->args.v[i], cx);
}

static const Region *arg_region(Tc *tc, HirTy *ht, uint32_t i) {
    HirTy *a = ht && i < ht->args.n ? ht->args.v[i] : NULL;
    uint32_t idx;

    if (!a || a->kind != HT_LIFE)
        return region_elided(tc->tctx);
    if (!a->def)
        return region_static(tc->tctx);
    idx = param_idx(tc, a->def, DK_LPARAM);
    return region_named(tc->tctx, a->def->name, idx);
}

/* Builtin constructors (the table B06 refines; validity checks such as E315,
   E319 and E330 belong there, not here). */
static const Type *ctor_ty(Tc *tc, HirTy *ht, const char *n, TypeofCx cx) {
    uint32_t life = ht->args.n && ht->args.v[0]->kind == HT_LIFE;
    uint32_t base = life ? 1 : 0;
    const Type *t;

    if (strcmp(n, "own") == 0 || strcmp(n, "gc") == 0 || strcmp(n, "ptr") == 0 ||
        strcmp(n, "const") == 0) {
        t = arg_type(tc, ht, 0, cx);
        if (!t)
            return tc_err(tc, ht->pos, E_300, "'%s' needs a type argument", n);
        if (strcmp(n, "own") == 0) return ty_own(tc->tctx, t);
        if (strcmp(n, "gc") == 0)  return ty_gc(tc->tctx, t);
        if (strcmp(n, "ptr") == 0) return ty_ptr(tc->tctx, t);
        return ty_const(tc->tctx, t);
    }
    if (strcmp(n, "ref") == 0 || strcmp(n, "mut") == 0 ||
        strcmp(n, "slice") == 0 || strcmp(n, "slice_mut") == 0) {
        const Region *r = arg_region(tc, ht, 0);

        t = arg_type(tc, ht, base, cx);
        if (!t)
            return tc_err(tc, ht->pos, E_300, "'%s' needs an element type", n);
        if (strcmp(n, "ref") == 0) return ty_ref(tc->tctx, r, t);
        if (strcmp(n, "mut") == 0) return ty_mut(tc->tctx, r, t);
        return ty_slice(tc->tctx, r, t, strcmp(n, "slice_mut") == 0);
    }
    if (strcmp(n, "str") == 0)
        return ty_str(tc->tctx, arg_region(tc, ht, 0));
    if (strcmp(n, "vec") == 0) {
        const ConstTerm *len = ht->args.n > 1 ? const_arg(tc, ht->args.v[1]) : NULL;

        t = arg_type(tc, ht, 0, cx);
        if (!t || !len)
            return tc_err(tc, ht->pos, E_300, "'vec' needs a lane type and a length");
        return ty_vec(tc->tctx, t, len);
    }
    if (strcmp(n, "mask") == 0) {
        const ConstTerm *len = const_arg(tc, ht->args.n ? ht->args.v[0] : NULL);

        if (!len)
            return tc_err(tc, ht->pos, E_300, "'mask' needs a length");
        return ty_mask(tc->tctx, len);
    }
    if (strncmp(n, "dyn_", 4) == 0 && tc->gen && tc->gen->ctor_dyn)
        return tc->gen->ctor_dyn(tc->gen->self, tc, ht);
    return tc_err(tc, ht->pos, E_399, "type constructor '%s' is not implemented yet", n);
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
            if (!a || a->kind != HT_LIFE) {
                tc_err(tc, ht->pos, E_308, "argument %u must be a lifetime", i + 1);
                ap->r[ap->nr++] = region_elided(tc->tctx);
            } else {
                ap->r[ap->nr++] = arg_region(tc, ht, i);
            }
            break;
        case DK_CPARAM: {
            const ConstTerm *c = const_arg(tc, a);

            if (!c) {
                tc_err(tc, ht->pos, E_308, "argument %u must be a constant", i + 1);
                c = cterm_val(tc->tctx, 0);
            }
            ap->c[ap->nc++] = c;
            break;
        }
        default:
            if (!a || a->kind == HT_LIFE || a->kind == HT_VALUE) {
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
    return ty_adt(tc->tctx, d, ap.t, ap.nt, ap.r, ap.nr, ap.c, ap.nc);
}

/* ---- the dispatcher ---- */

static const Type *elab_name(Tc *tc, HirTy *ht, TypeofCx cx) {
    const HirDef *d = ht->def;
    const char *n;

    if (!d) {
        if (ht->inner)
            return tc_err(tc, ht->pos, E_399,
                          "borrow or owner prefix type is not lowered to a named type yet");
        return tc_err(tc, ht->pos, E_300, "unresolved type name");
    }
    n = tyctx_sym_str(tc->tctx, d->name);
    switch (d->kind) {
    case DK_PRIM: {
        const Type *t = prim_ty(tc, n);

        if (!t)
            return tc_err(tc, ht->pos, E_300, "unknown primitive type '%s'", n);
        return t;
    }
    case DK_CTOR: return ctor_ty(tc, ht, n, cx);
    case DK_STRUCT:
    case DK_UNION:
    case DK_ENUM:
    case DK_ALIAS:
    case DK_FOREIGN_TYPE: return adt_ty(tc, ht, d, cx);
    case DK_TPARAM: return ty_param(tc->tctx, d, param_idx(tc, d, DK_TPARAM));
    case DK_CPARAM:
        return tc_err(tc, ht->pos, E_308, "constant '%s' used as a type", n);
    case DK_LPARAM:
        return tc_err(tc, ht->pos, E_308, "lifetime '%s' used as a type", n);
    default:
        return tc_err(tc, ht->pos, E_308, "'%s' is not a type", n ? n : "name");
    }
}

static const Type *elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    const Type *r;

    if (!ht)
        return NULL;
    if (ht->ty)
        return ht->ty;
    switch (ht->kind) {
    case HT_ERR:
        r = ty_err(tc->tctx);
        break;
    case HT_NAME:
        r = elab_name(tc, ht, cx);
        break;
    case HT_ARRAY: {
        const Type *elem = elab(tc, ht->inner, cx);
        const ConstTerm *len = ht->len ? cterm_of(tc, ht->len) : NULL;

        if (!len) {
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
        r = ty_fn(tc->tctx, params, ht->args.n, elab(tc, ht->inner, cx), 0);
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
        r = ty_const(tc->tctx, elab(tc, ht->inner, cx));
        break;
    case HT_PARAM:
        r = ht->def ? ty_param(tc->tctx, ht->def, param_idx(tc, ht->def, DK_TPARAM))
                    : tc_err(tc, ht->pos, E_300, "unresolved type parameter");
        break;
    case HT_LIFE:
        r = tc_err(tc, ht->pos, E_308, "lifetime used as a type");
        break;
    case HT_HOLE:
        r = tc->infer ? infer_fresh(tc->infer, VK_GENERAL, ht->pos, true)
                      : ty_var(tc->tctx, VK_GENERAL, ht->pos, true);
        break;
    case HT_VALUE:
        r = tc_err(tc, ht->pos, E_300, "constant value used as a type");
        break;
    case HT_TYPEOF:
        r = tc_resolve_typeof(tc, ht, cx);
        break;
    default:
        r = tc_err(tc, ht->pos, E_399, "unknown HirTy kind %d", (int)ht->kind);
        break;
    }
    ht->ty = r;
    return r;
}

const Type *ty_elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    if (!tc || !ht)
        return NULL;
    return elab(tc, ht, cx);
}
