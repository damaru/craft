#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "syntax/ast.h"

/* M3b B06: builtin type constructors.  One path handles every written form:
   the named applications M2 resolves to DK_CTOR (`vec(T, N)`, `mask(N)`, and
   the `dyn_*` hook), the TYPFX_WORD prefixes (`own T`, `ptr const T`,
   `ref(a, T)`) and the borrow/const sugar `&T`, `^T`, `const T`.
   E308, E315, E319 and E330 belong here.  A bare `const(T)` can only be
   judged once its enclosing type is complete, so ty_ctor_check scans the
   finished type at the outermost ty_elab call. */

typedef enum CtorId {
    CT_OWN, CT_GC, CT_PTR, CT_CONST, CT_REF, CT_MUT,
    CT_SLICE, CT_SLICE_MUT, CT_STR, CT_VEC, CT_MASK
} CtorId;

static const struct { const char *name; CtorId id; } ctors[] = {
    { "own", CT_OWN }, { "gc", CT_GC }, { "ptr", CT_PTR }, { "const", CT_CONST },
    { "ref", CT_REF }, { "mut", CT_MUT }, { "slice", CT_SLICE },
    { "slice_mut", CT_SLICE_MUT }, { "str", CT_STR },
    { "vec", CT_VEC }, { "mask", CT_MASK },
};

static const char *ctor_name(CtorId id) {
    for (size_t i = 0; i < sizeof ctors / sizeof ctors[0]; i++)
        if (ctors[i].id == id)
            return ctors[i].name;
    return "constructor";
}

static bool ctor_lookup(const char *n, CtorId *out) {
    for (size_t i = 0; i < sizeof ctors / sizeof ctors[0]; i++)
        if (strcmp(ctors[i].name, n) == 0) {
            *out = ctors[i].id;
            return true;
        }
    return false;
}

/* ---- argument views ---- */

/* Prefix words keep the whole operand in `inner`; `own(T)` parses as a word
   whose operand is a one-element tuple, and `ref(a, T)` as one whose operand
   is the lifetime and the type.  The named DK_CTOR applications keep their
   arguments in `args`. */
static HirTy *const *word_args(HirTy *ht, uint32_t *n) {
    HirTy *a = ht->args.n ? ht->args.v[0] : ht->inner;

    if (ht->args.n <= 1 && a && a->kind == HT_TUPLE) {
        *n = a->args.n;
        return a->args.v;
    }
    if (ht->args.n) {
        *n = ht->args.n;
        return ht->args.v;
    }
    *n = ht->inner ? 1 : 0;
    return ht->inner ? &ht->inner : NULL;
}

static HirTy *const *one_arg(HirTy *ht, uint32_t *n) {
    *n = ht->inner ? 1 : 0;
    return ht->inner ? &ht->inner : NULL;
}

static bool is_lifetime(const HirTy *a) {
    if (!a)
        return false;
    if (a->kind == HT_LIFE || a->kind == HT_HOLE)
        return true;
    return a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM;
}

static const Region *life_region(Tc *tc, const HirTy *a) {
    if (a && a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM)
        return region_named(tc->tctx, a->def->name,
                            ty_param_index(tc, a->def, DK_LPARAM));
    if (a && a->kind == HT_LIFE && !a->def)
        return region_static(tc->tctx);
    return region_elided(tc->tctx);
}

/* ---- argument checks ---- */

/* A constructor argument is not a top-level type: suppress the whole-type
   scan while it elaborates, even when ty_ctor itself was called directly. */
static const Type *nested_elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    const Type *t;

    tc->ty_depth++;
    t = ty_elab(tc, ht, cx);
    tc->ty_depth--;
    return t;
}

static const Type *as_type(Tc *tc, HirTy *ht, HirTy *a, uint32_t i, CtorId id,
                           TypeofCx cx) {
    if (!a)
        return tc_err(tc, ht->pos, E_300, "'%s' needs argument %u", ctor_name(id), i + 1);
    if (a->kind == HT_VALUE)
        return tc_err(tc, ht->pos, E_308,
                      "argument %u of '%s' must be a type, not a value",
                      i + 1, ctor_name(id));
    if (a->kind == HT_LIFE ||
        (a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM))
        return tc_err(tc, ht->pos, E_308,
                      "argument %u of '%s' must be a type, not a lifetime",
                      i + 1, ctor_name(id));
    return nested_elab(tc, a, cx);
}

static const ConstTerm *as_const(Tc *tc, HirTy *ht, HirTy *a, uint32_t i, CtorId id) {
    const ConstTerm *c;

    if (!a) {
        (void)tc_err(tc, ht->pos, E_300, "'%s' needs argument %u", ctor_name(id), i + 1);
        return NULL;
    }
    c = ty_const_arg(tc, a);
    if (c)
        return c;
    if (a->kind == HT_VALUE) {
        (void)tc_err(tc, ht->pos, E_300,
                     "argument %u of '%s' is not a compile-time constant",
                     i + 1, ctor_name(id));
        return NULL;
    }
    (void)tc_err(tc, ht->pos, E_308,
                 "argument %u of '%s' must be a constant", i + 1, ctor_name(id));
    return NULL;
}

static bool elem_ok(Tc *tc, const Type *elem, CtorId id, Pos at) {
    if (!elem || (elem->flags & TF_HAS_ERR))
        return true;
    if (id != CT_PTR && elem->kind == TY_CONST) {
        (void)tc_err(tc, at, E_315,
                     "const(T) is only allowed as the pointee of a raw pointer");
        return false;
    }
    if ((id == CT_OWN || id == CT_GC || id == CT_REF || id == CT_MUT ||
         id == CT_SLICE || id == CT_SLICE_MUT) && ty_is_prim(elem, P_VOID)) {
        (void)tc_err(tc, at, E_319, "'%s' cannot have a 'void' element or pointee",
                     ctor_name(id));
        return false;
    }
    return true;
}

/* ---- vec(T, N) and mask(N) (Q202) ---- */

static bool lane_ok(const Type *t) {
    if (!t || (t->flags & (TF_HAS_ERR | TF_HAS_VAR | TF_HAS_PARAM)))
        return true;
    switch (t->kind) {
    case TY_VAR:
    case TY_PARAM:
        return true;
    case TY_PRIM:
        return ty_is_int(t) || ty_is_float(t);
    default:
        return false;
    }
}

/* Concrete lengths must be a power of two from 1 to 64.  A parameter or a
   neutral normal form is left to M4, which owns the generic environment. */
static bool len_ok(const ConstTerm *n) {
    uint64_t v;

    if (!n || n->k != CONST_VAL)
        return true;
    v = n->val;
    return v >= 1 && v <= 64 && (v & (v - 1)) == 0;
}

static const Type *build_vec(Tc *tc, HirTy *ht, HirTy *const *av, uint32_t n, TypeofCx cx) {
    const Type *lane;
    const ConstTerm *len;

    if (n != 2)
        return tc_err(tc, ht->pos, E_300, "'vec' needs a lane type and a length");
    lane = as_type(tc, ht, av[0], 0, CT_VEC, cx);
    if (!lane || (lane->flags & TF_HAS_ERR))
        return lane ? lane : ty_err(tc->tctx);
    if (!lane_ok(lane)) {
        /* The length argument still has to be elaborated: its HIR nodes are
           reachable, and an untyped node makes hir_verify_core abort instead
           of reporting E330. */
        (void)as_const(tc, ht, av[1], 1, CT_VEC);
        return tc_err(tc, ht->pos, E_330,
                      "'vec' lane type must be an integer or float primitive");
    }
    len = as_const(tc, ht, av[1], 1, CT_VEC);
    if (!len)
        return ty_err(tc->tctx);
    if (!len_ok(len))
        return tc_err(tc, ht->pos, E_330,
                      "'vec' length must be a power of two from 1 to 64");
    return ty_vec(tc->tctx, lane, len);
}

static const Type *build_mask(Tc *tc, HirTy *ht, HirTy *const *av, uint32_t n) {
    const ConstTerm *len;

    if (n != 1)
        return tc_err(tc, ht->pos, E_300, "'mask' needs one length");
    len = as_const(tc, ht, av[0], 0, CT_MASK);
    if (!len)
        return ty_err(tc->tctx);
    if (!len_ok(len))
        return tc_err(tc, ht->pos, E_330,
                      "'mask' length must be a power of two from 1 to 64");
    return ty_mask(tc->tctx, len);
}

/* ---- the one constructor path ---- */

static const Type *build_args(Tc *tc, HirTy *ht, CtorId id, HirTy *const *av, uint32_t n,
                              TypeofCx cx) {
    const Type *t;

    switch (id) {
    case CT_OWN:
    case CT_GC:
    case CT_PTR:
    case CT_CONST:
        if (n != 1)
            return tc_err(tc, ht->pos, E_300, "'%s' needs one type argument", ctor_name(id));
        t = as_type(tc, ht, av[0], 0, id, cx);
        if (!t || (t->flags & TF_HAS_ERR))
            return t ? t : ty_err(tc->tctx);
        if (!elem_ok(tc, t, id, ht->pos))
            return ty_err(tc->tctx);
        switch (id) {
        case CT_OWN: return ty_own(tc->tctx, t);
        case CT_GC: return ty_gc(tc->tctx, t);
        case CT_PTR: return ty_ptr(tc->tctx, t);
        default: return ty_const(tc->tctx, t);
        }
    case CT_REF:
    case CT_MUT:
    case CT_SLICE:
    case CT_SLICE_MUT: {
        const Region *r = region_elided(tc->tctx);
        HirTy *elem;

        if (n == 2 && is_lifetime(av[0])) {
            r = life_region(tc, av[0]);
            elem = av[1];
        } else if (n == 2) {
            return tc_err(tc, ht->pos, E_308,
                          "argument 1 of '%s' must be a lifetime", ctor_name(id));
        } else if (n == 1) {
            elem = av[0];
        } else {
            return tc_err(tc, ht->pos, E_300, "'%s' needs an element type", ctor_name(id));
        }
        t = as_type(tc, ht, elem, 1, id, cx);
        if (!t || (t->flags & TF_HAS_ERR))
            return t ? t : ty_err(tc->tctx);
        if (!elem_ok(tc, t, id, ht->pos))
            return ty_err(tc->tctx);
        /* A view is already a borrow: `&view` stays a shared view and `^view`
           an exclusive view, rather than a borrow of a view. */
        if (t->kind == TY_SLICE) {
            if (id == CT_REF)
                return ty_slice(tc->tctx, r, t->elem, false);
            if (id == CT_MUT)
                return ty_slice(tc->tctx, r, t->elem, true);
        }
        if (id == CT_REF)
            return ty_ref(tc->tctx, r, t);
        if (id == CT_MUT)
            return ty_mut(tc->tctx, r, t);
        return ty_slice(tc->tctx, r, t, id == CT_SLICE_MUT);
    }
    case CT_STR:
        if (n == 0)
            return ty_str(tc->tctx, region_elided(tc->tctx));
        if (n == 1 && is_lifetime(av[0]))
            return ty_str(tc->tctx, life_region(tc, av[0]));
        return tc_err(tc, ht->pos, E_308, "'str' takes at most one lifetime");
    case CT_VEC: return build_vec(tc, ht, av, n, cx);
    case CT_MASK: return build_mask(tc, ht, av, n);
    }
    return tc_err(tc, ht->pos, E_300, "unknown type constructor");
}

static const Type *build_prefix(Tc *tc, HirTy *ht, const Node *ast, TypeofCx cx) {
    uint32_t n;
    HirTy *const *av;
    CtorId id;

    switch (ast->aux) {
    case TYPFX_CONST:
        id = CT_CONST;
        av = one_arg(ht, &n);
        break;
    case TYPFX_AMP:
        id = CT_REF;
        av = one_arg(ht, &n);
        break;
    case TYPFX_CARET:
        id = CT_MUT;
        av = one_arg(ht, &n);
        break;
    case TYPFX_WORD: {
        const char *name = tyctx_sym_str(tc->tctx, ast->name);

        if (!ctor_lookup(name, &id))
            return tc_err(tc, ht->pos, E_300, "unknown type constructor '%s'", name);
        av = word_args(ht, &n);
        break;
    }
    default:
        return tc_err(tc, ht->pos, E_300, "unknown type prefix");
    }
    return build_args(tc, ht, id, av, n, cx);
}

const Type *ty_ctor(Tc *tc, HirTy *ht, TypeofCx cx) {
    const HirDef *d = NULL;
    const char *name;
    CtorId id;
    uint32_t n;
    HirTy *const *av;

    if (!tc || !ht)
        return NULL;
    if (ht->kind == HT_CONST) {
        av = one_arg(ht, &n);
        return build_args(tc, ht, CT_CONST, av, n, cx);
    }
    d = ht->def;
    if (d && d->kind == DK_CTOR) {
        name = tyctx_sym_str(tc->tctx, d->name);
        if (strncmp(name, "dyn_", 4) == 0) {
            if (tc->gen && tc->gen->ctor_dyn)
                return tc->gen->ctor_dyn(tc->gen->self, tc, ht);
            return tc_err(tc, ht->pos, E_399,
                          "dynamic type constructor is not installed");
        }
        if (!ctor_lookup(name, &id))
            return tc_err(tc, ht->pos, E_300, "unknown type constructor '%s'", name);
        av = ht->args.v;
        n = ht->args.n;
        return build_args(tc, ht, id, av, n, cx);
    }
    if (!d && ht->ast && ht->ast->kind == NK_TY_PREFIX)
        return build_prefix(tc, ht, ht->ast, cx);
    return NULL;
}

/* ---- whole-type E315/E319 scan ---- */

static bool scan(Tc *tc, const Type *t, bool ptr_pointee, Pos at) {
    if (!t || (t->flags & TF_HAS_ERR))
        return true;
    switch (t->kind) {
    case TY_CONST:
        if (!ptr_pointee) {
            (void)tc_err(tc, at, E_315,
                         "const(T) is only allowed as the pointee of a raw pointer");
            return false;
        }
        return scan(tc, t->elem, false, at);
    case TY_PTR:
        return scan(tc, t->elem, true, at);
    case TY_OWN:
    case TY_GC:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
        if (t->elem && ty_is_prim(t->elem, P_VOID)) {
            (void)tc_err(tc, at, E_319,
                         "'%s' cannot have a 'void' element or pointee",
                         ty_kind_name(t->kind));
            return false;
        }
        return scan(tc, t->elem, false, at);
    case TY_TUPLE:
    case TY_ADT:
    case TY_DYN:
        for (uint32_t i = 0; t->kids && i < t->n; i++)
            if (!scan(tc, t->kids[i], false, at))
                return false;
        return true;
    case TY_FN:
        if (!scan(tc, t->elem, false, at))
            return false;
        for (uint32_t i = 0; t->kids && i < t->n; i++)
            if (!scan(tc, t->kids[i], false, at))
                return false;
        return true;
    case TY_VEC:
        return scan(tc, t->elem, false, at);
    default:
        return true;
    }
}

const Type *ty_ctor_check(Tc *tc, const Type *t, Pos at) {
    if (!tc || !t)
        return t;
    if (scan(tc, t, false, at))
        return t;
    return ty_err(tc->tctx);
}
