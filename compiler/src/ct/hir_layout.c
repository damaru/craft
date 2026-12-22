#include "ct.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "lower/cwriter.h"
#include "lower/layout.h"
#include "sema/enum_under.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "sema/tc.h"
#include "syntax/ast.h"

/* sema e09: the lowering stage's layout_type needs a structural view of the HIR. This file is
   that view. It answers only what that layer asks; every size and alignment
   stays in the lowering stage's layout_model/layout_type. A type it cannot classify is
   LK_OPAQUE, never a guess. */

static const char *symstr(Sema *s, Sym x) {
    return x ? intern_str(s->in, x, NULL) : "";
}

static const char *defname(Sema *s, const HirDef *d) {
    return d ? symstr(s, d->name) : "";
}

static bool named(const char *a, const char *b) {
    return a != NULL && b != NULL && strcmp(a, b) == 0;
}

static bool is_life(const HirTy *t) {
    if (!t)
        return false;
    if (t->kind == HT_LIFE)
        return true;
    return t->kind == HT_NAME && t->def && t->def->kind == DK_LPARAM;
}

static HirTy *dupt(Sema *s, const HirTy *t) {
    HirTy *n = arena_alloc(s->arena, sizeof *n);

    *n = *t;
    return n;
}

/* Replace type parameters by their arguments. The declaration keeps a field
   or payload type in terms of its parameters; layout needs the instance. */
static const HirTy *subst(Sema *s, const HirTy *t, const HirDefs *ps,
                          const HirTys *as, int d) {
    HirTy *n;

    if (!t || !ps || !as || d > 64)
        return t;
    if (t->kind == HT_PARAM ||
        (t->kind == HT_NAME && t->def && t->def->kind == DK_TPARAM)) {
        for (uint32_t i = 0; i < ps->n; i++)
            if (ps->v[i] == t->def)
                return i < as->n ? as->v[i] : t;
        return t;
    }
    switch (t->kind) {
    case HT_NAME:
        if (t->def && t->def->kind == DK_ALIAS)
            return t;
        if (!t->args.n && !t->inner)
            return t;
        n = dupt(s, t);
        if (n->args.n) {
            n->args.v = arena_alloc(s->arena, n->args.n * sizeof *n->args.v);
            for (uint32_t i = 0; i < n->args.n; i++)
                n->args.v[i] = (HirTy *)subst(s, n->args.v[i], ps, as, d + 1);
        }
        n->inner = (HirTy *)subst(s, n->inner, ps, as, d + 1);
        return n;
    case HT_ARRAY:
        n = dupt(s, t);
        n->inner = (HirTy *)subst(s, t->inner, ps, as, d + 1);
        return n;
    case HT_SLICE:
    case HT_CONST:
        n = dupt(s, t);
        n->inner = (HirTy *)subst(s, t->inner, ps, as, d + 1);
        return n;
    case HT_TUPLE:
    case HT_FN:
        n = dupt(s, t);
        if (n->args.n) {
            n->args.v = arena_alloc(s->arena, n->args.n * sizeof *n->args.v);
            for (uint32_t i = 0; i < n->args.n; i++)
                n->args.v[i] = (HirTy *)subst(s, n->args.v[i], ps, as, d + 1);
        }
        n->inner = (HirTy *)subst(s, t->inner, ps, as, d + 1);
        return n;
    case HT_RESULT:
        n = dupt(s, t);
        n->inner = (HirTy *)subst(s, t->inner, ps, as, d + 1);
        n->inner2 = (HirTy *)subst(s, t->inner2, ps, as, d + 1);
        return n;
    default:
        return t;
    }
}

/* An alias is transparent: follow its target, substituting the alias's own
   parameters from the use's arguments. */
static const HirTy *deref(Sema *s, const HirTy *t) {
    int d = 0;

    while (t && t->kind == HT_NAME && t->def && t->def->kind == DK_ALIAS &&
           d++ < 32) {
        const HirDef *a = t->def;
        const HirTy *tg = a->as.alias.target;

        if (!tg)
            break;
        tg = subst(s, tg, &a->as.alias.gen.params, &t->args, 0);
        if (tg == t)
            break;
        t = tg;
    }
    return t;
}

static bool is_prefix(const HirTy *t) {
    return t && t->kind == HT_NAME && !t->def && t->ast &&
           t->ast->kind == NK_TY_PREFIX;
}

static const HirTy *word_arg(const HirTy *t) {
    const HirTy *a = t->args.n ? t->args.v[0] : t->inner;

    if (a && a->kind == HT_TUPLE && a->args.n == 1)
        return a->args.v[0];
    return a;
}

/* The element/pointee of a constructor or a slice/array. `ref(a, T)` and
   `mut(a, T)` carry the lifetime first. */
static const HirTy *arg_type(const HirTy *t) {
    if (t->args.n == 2 && is_life(t->args.v[0]))
        return t->args.v[1];
    if (t->args.n)
        return word_arg(t);
    return t->inner;
}

static LayoutKind lop_kind(void *cx, const void *ty);

static LayoutKind ctor_kind(void *cx, const HirTy *t, const char *n) {
    const HirTy *e;
    LayoutKind k;

    if (named(n, "own") || named(n, "gc")) {
        e = arg_type(t);
        k = e ? lop_kind(cx, e) : LK_OPAQUE;
        return k == LK_FNPTR ? LK_CLOSURE : LK_PTR;
    }
    if (named(n, "ptr") || named(n, "const"))
        return LK_PTR;
    if (named(n, "ref") || named(n, "mut")) {
        /* A constructor applied to a function type is a closure type, never a
           pointer to a function pointer (language.md §7.6 Q123): a borrow of
           one is the non-escaping stack closure, the two-word
           `{ fn_ptr, env_ptr }` C struct of §9.5. This is the answer sema's
           layout_ops.c gives for the elaborated Type; the two views must not
           drift, because one folds `sizeof` at compile time and the other
           decides what the emitted C actually lays out. A borrow of a slice
           keeps the slice representation (the typer collapses `ref([]T)` to
           the slice). */
        e = arg_type(t);
        k = e ? lop_kind(cx, e) : LK_OPAQUE;
        if (k == LK_FNPTR)
            return LK_CLOSURE;
        return k == LK_SLICE ? LK_SLICE : LK_PTR;
    }
    if (named(n, "slice") || named(n, "slice_mut"))
        return LK_SLICE;
    if (named(n, "str"))
        return LK_STR;
    if (named(n, "vec"))
        return LK_VEC;
    if (named(n, "mask"))
        return LK_MASK;
    if (strncmp(n, "dyn_", 4) == 0)
        return LK_DYN;
    return LK_OPAQUE;
}

static LayoutKind lop_kind(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (!t)
        return LK_OPAQUE;
    switch (t->kind) {
    case HT_ARRAY: return LK_ARRAY;
    case HT_SLICE: return LK_SLICE;
    case HT_TUPLE: return LK_TUPLE;
    case HT_FN: return LK_FNPTR;
    case HT_RESULT: return LK_ENUM;
    case HT_CONST: return LK_PTR;
    case HT_NAME: break;
    default: return LK_OPAQUE;
    }
    if (t->def) {
        switch (t->def->kind) {
        case DK_PRIM:
            return named(defname(s, t->def), "void") ? LK_VOID : LK_PRIM;
        case DK_STRUCT: return LK_STRUCT;
        case DK_UNION: return LK_UNION;
        case DK_ENUM: return LK_ENUM;
        case DK_CTOR: return ctor_kind(cx, t, defname(s, t->def));
        default: return LK_OPAQUE;
        }
    }
    if (is_prefix(t)) {
        switch (t->ast->aux) {
        case TYPFX_CONST:
        case TYPFX_AMP:
        case TYPFX_CARET:
            return LK_PTR;
        case TYPFX_WORD:
            return ctor_kind(cx, t, symstr(s, t->ast->name));
        default:
            return LK_OPAQUE;
        }
    }
    return LK_OPAQUE;
}

static PrimKind lop_prim(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);
    const char *n;
    PrimKind p;

    if (!t || t->kind != HT_NAME || !t->def)
        return P_VOID;
    /* Q200: layout_type asks `prim` for an enum's declared underlying type
       (`enum E: T`); P_VOID is "no: T", so the by-count tag rule applies. */
    if (t->def->kind == DK_ENUM) {
        const HirTy *u = t->def->as.en.underlying
            ? deref(s, t->def->as.en.underlying) : NULL;

        if (u != NULL) {
            if (u->kind != HT_NAME || !u->def || u->def->kind != DK_PRIM)
                return P_VOID;
            t = u;
        } else {
            bool any = false, neg = false;
            uint64_t maxneg = 0, maxpos = 0;
            const HirDefs *vs = &t->def->as.en.variants;

            for (uint32_t i = 0; i < vs->n; i++) {
                const HirDef *v = vs->v[i];
                uint64_t bits, mag;
                bool n;

                if (!v || !v->as.variant.has_disc)
                    continue;
                any = true;
                bits = v->as.variant.disc;
                n = (int64_t)bits < 0;
                mag = n ? (uint64_t)0 - bits : bits;
                if (n) {
                    neg = true;
                    if (mag > maxneg)
                        maxneg = mag;
                } else if (mag > maxpos) {
                    maxpos = mag;
                }
            }
            return enum_under_from_discs(any, neg, maxneg, maxpos);
        }
    } else if (t->def->kind != DK_PRIM) {
        return P_VOID;
    }
    n = defname(s, t->def);
    return prim_by_name(n, strlen(n), &p) ? p : P_VOID;
}

static const void *lop_elem(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);
    const char *n;

    if (!t)
        return NULL;
    if (t->kind == HT_ARRAY || t->kind == HT_SLICE || t->kind == HT_CONST)
        return t->inner;
    if (t->kind != HT_NAME)
        return NULL;
    if (t->def && t->def->kind == DK_CTOR) {
        n = defname(s, t->def);
        if (named(n, "own") || named(n, "gc") || named(n, "ptr") ||
            named(n, "const") || named(n, "ref") || named(n, "mut") ||
            named(n, "slice") || named(n, "slice_mut") || named(n, "vec"))
            return arg_type(t);
    } else if (is_prefix(t)) {
        return t->inner;
    }
    return NULL;
}

static bool eval_u(Sema *s, const HirExpr *e, uint64_t *out) {
    if (!e)
        return false;
    if (e->kind == HX_INT) {
        *out = e->lit.u.i.mag;
        return true;
    }
    /* Only a resolved const is asked for; anything else is not a CONST_VAL
       length and layout_type must see false. */
    if (e->kind == HX_DEF && e->def && e->def->kind == DK_CONST)
        return ct_eval_u64(s, e, out) == 0;
    return false;
}

static bool lop_array_len(void *cx, const void *ty, uint64_t *out) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (!t || !out)
        return false;
    if (t->kind == HT_ARRAY)
        return eval_u(s, t->len, out);
    if (t->kind == HT_NAME && t->def && t->def->kind == DK_CTOR &&
        named(defname(s, t->def), "vec") && t->args.n >= 2) {
        const HirTy *a = t->args.v[1];

        return a && a->kind == HT_VALUE && eval_u(s, a->expr, out);
    }
    if (t->kind == HT_NAME && t->def && t->def->kind == DK_CTOR &&
        named(defname(s, t->def), "mask") && t->args.n >= 1) {
        const HirTy *a = t->args.v[0];

        return a && a->kind == HT_VALUE && eval_u(s, a->expr, out);
    }
    return false;
}

static uint32_t lop_nfields(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (!t)
        return 0;
    if (t->kind == HT_TUPLE)
        return t->args.n;
    if (t->kind == HT_NAME && t->def &&
        (t->def->kind == DK_STRUCT || t->def->kind == DK_UNION))
        return t->def->as.agg.fields.n;
    return 0;
}

static const void *lop_field(void *cx, const void *ty, uint32_t i) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);
    const HirDefs *f;

    if (!t)
        return NULL;
    if (t->kind == HT_TUPLE)
        return i < t->args.n ? t->args.v[i] : NULL;
    if (t->kind != HT_NAME || !t->def ||
        (t->def->kind != DK_STRUCT && t->def->kind != DK_UNION))
        return NULL;
    f = &t->def->as.agg.fields;
    if (i >= f->n)
        return NULL;
    if (t->def->as.agg.gen.params.n)
        return subst(s, f->v[i]->as.field.ty, &t->def->as.agg.gen.params,
                     &t->args, 0);
    return f->v[i]->as.field.ty;
}

static uint32_t lop_nvariants(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (!t)
        return 0;
    if (t->kind == HT_RESULT)
        return 2;
    if (t->kind == HT_NAME && t->def && t->def->kind == DK_ENUM)
        return t->def->as.en.variants.n;
    return 0;
}

static const void *lop_payload(void *cx, const void *ty, uint32_t v) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);
    const HirDef *vd;
    const HirTys *pl;
    const HirDefs *ps;
    const HirTys *as;
    HirTy *tup;

    if (!t)
        return NULL;
    if (t->kind == HT_RESULT) {
        if (v == 0)
            return t->inner;
        if (v == 1)
            return t->inner2;
        return NULL;
    }
    if (t->kind != HT_NAME || !t->def || t->def->kind != DK_ENUM ||
        v >= t->def->as.en.variants.n)
        return NULL;
    vd = t->def->as.en.variants.v[v];
    pl = &vd->as.variant.payload;
    if (pl->n == 0)
        return NULL;
    ps = &t->def->as.en.gen.params;
    as = &t->args;
    if (pl->n == 1)
        return ps->n ? subst(s, pl->v[0], ps, as, 0) : pl->v[0];
    tup = hty_new(s, HT_TUPLE, vd->pos);
    tup->args.v = arena_alloc(s->arena, pl->n * sizeof *tup->args.v);
    for (uint32_t i = 0; i < pl->n; i++)
        tup->args.v[i] = (HirTy *)(ps->n ? subst(s, pl->v[i], ps, as, 0)
                                        : pl->v[i]);
    tup->args.n = pl->n;
    return tup;
}

static uint32_t lop_pragmas(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (t && t->kind == HT_NAME && t->def &&
        (t->def->kind == DK_STRUCT || t->def->kind == DK_UNION))
        return t->def->as.agg.pragmas & (LP_PACKED | LP_ALIGN);
    return 0;
}

static uint64_t lop_align_req(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);

    if (t && t->kind == HT_NAME && t->def &&
        (t->def->kind == DK_STRUCT || t->def->kind == DK_UNION))
        return t->def->as.agg.align;
    return 0;
}

static bool lop_closure_owned(void *cx, const void *ty) {
    Sema *s = cx;
    const HirTy *t = deref(s, ty);
    const char *n;
    const HirTy *e;

    if (!t || t->kind != HT_NAME || !t->def || t->def->kind != DK_CTOR)
        return false;
    n = defname(s, t->def);
    if (!named(n, "own") && !named(n, "gc"))
        return false;
    e = arg_type(t);
    return e && lop_kind(cx, e) == LK_FNPTR;
}

static LayoutTypeOps g_ops;

const LayoutTypeOps *hir_layout_ops(Sema *s) {
    if (!s)
        return NULL;
    g_ops.cx = s;
    g_ops.kind = lop_kind;
    g_ops.prim = lop_prim;
    g_ops.elem = lop_elem;
    g_ops.array_len = lop_array_len;
    g_ops.nfields = lop_nfields;
    g_ops.field = lop_field;
    g_ops.nvariants = lop_nvariants;
    g_ops.variant_payload = lop_payload;
    g_ops.pragmas = lop_pragmas;
    g_ops.align_req = lop_align_req;
    g_ops.closure_owned = lop_closure_owned;
    return &g_ops;
}

/* An abstract type is a type parameter at a place the layout must know. A
   pointer, slice, str or fnptr is concrete regardless of its pointee; an
   aggregate is abstract when a laid-out member is. */
static bool abstract_ty(Sema *s, const HirTy *ty, int d) {
    const HirTy *t = deref(s, ty);
    LayoutKind k;

    if (!t || d > 64)
        return false;
    if (t->kind == HT_PARAM ||
        (t->kind == HT_NAME && t->def && t->def->kind == DK_TPARAM))
        return true;
    k = lop_kind(s, t);
    switch (k) {
    case LK_ARRAY:
        return abstract_ty(s, t->inner, d + 1);
    case LK_VEC:
        return abstract_ty(s, lop_elem(s, t), d + 1);
    case LK_MASK:
        return false;
    case LK_TUPLE:
        for (uint32_t i = 0; i < t->args.n; i++)
            if (abstract_ty(s, t->args.v[i], d + 1))
                return true;
        return false;
    case LK_STRUCT:
    case LK_UNION: {
        const HirDefs *f = &t->def->as.agg.fields;
        const HirDefs *ps = &t->def->as.agg.gen.params;

        for (uint32_t i = 0; i < f->n; i++) {
            const HirTy *ft = f->v[i]->as.field.ty;

            if (ps->n)
                ft = subst(s, ft, ps, &t->args, 0);
            if (abstract_ty(s, ft, d + 1))
                return true;
        }
        return false;
    }
    case LK_ENUM:
        if (t->kind == HT_RESULT)
            return abstract_ty(s, t->inner, d + 1) ||
                   abstract_ty(s, t->inner2, d + 1);
        for (uint32_t v = 0; v < t->def->as.en.variants.n; v++) {
            const HirDef *vd = t->def->as.en.variants.v[v];
            const HirTys *pl = &vd->as.variant.payload;
            const HirDefs *ps = &t->def->as.en.gen.params;

            for (uint32_t i = 0; i < pl->n; i++) {
                const HirTy *pt = pl->v[i];

                if (ps->n)
                    pt = subst(s, pt, ps, &t->args, 0);
                if (abstract_ty(s, pt, d + 1))
                    return true;
            }
        }
        return false;
    default:
        return false;
    }
}

static void model_of(Sema *s, LayoutModel *m) {
    TargetCfg host;

    if (s->opts.tcfg) {
        layout_model_from(s->opts.tcfg, m);
        return;
    }
    tcfg_host(&host);
    layout_model_from(&host, m);
}

static bool layout_of(Sema *s, const HirTy *ty, Layout *out) {
    LayoutModel m;

    model_of(s, &m);
    return layout_type(&m, hir_layout_ops(s), ty, s->arena, out);
}

static void add_chk(Sema *, HirUnit *, LchkKind, uint64_t, const char *);

/* A type value reduced by `sizeof`/`alignof` -- `sizeof(type_of(x))` -- is a
 * resolved Type with no HIR shape (meta_typeof.c, meta_types.c hty_ty), so the
 * HirTy view above has nothing to classify. Lay it out through the type
 * layer's own ops, exactly as check_sizeof does, and keep its E609/E601
 * wording identical. */
static int szof_resolved(Sema *s, HirUnit *u, Pos at, const Type *t,
                         uint64_t *out, bool align) {
    const char *form = align ? "alignof" : "sizeof";
    Tc *tc = tc_for_sema(s);
    LayoutModel m;
    Layout l;
    char tn[192], what[240];

    if (!tc || !tc->tctx)
        return 1;
    if (t->flags & TF_HAS_PARAM) {
        ty_str_buf(tc->tctx, t, tn, sizeof tn);
        sema_diag(s, SEV_ERROR, E_609, at, 0,
                  "%s of the abstract type '%s' cannot be computed at compile time",
                  form, tn);
        return 1;
    }
    model_of(s, &m);
    if (!layout_type(&m, tc_layout_ops(tc->tctx), t, s->arena, &l)) {
        ty_str_buf(tc->tctx, t, tn, sizeof tn);
        sema_diag(s, SEV_ERROR, E_601, at, 0,
                  "cannot compute %s of type '%s' at compile time", form, tn);
        return 1;
    }
    *out = align ? l.align : l.size;
    ty_str_buf(tc->tctx, t, tn, sizeof tn);
    snprintf(what, sizeof what, "%s %s", tn, align ? "align" : "size");
    add_chk(s, u, align ? LC_ALIGN : LC_SIZE, *out, what);
    return 0;
}

static void add_chk(Sema *s, HirUnit *u, LchkKind k, uint64_t expect,
                    const char *what) {
    LayoutChk *nv;
    size_t n;

    if (!u)
        return;
    n = u->nlayouts;
    nv = arena_alloc(s->arena, (n + 1) * sizeof *nv);
    if (n)
        memcpy(nv, u->layouts, n * sizeof *nv);
    nv[n].id = (unsigned)n;
    nv[n].kind = k;
    nv[n].expect = expect;
    /* The C spelling belongs to the emitter's Type view; HIR has none. */
    nv[n].c_expr = NULL;
    nv[n].what = what ? arena_strndup(s->arena, what, strlen(what)) : NULL;
    u->layouts = nv;
    u->nlayouts = (uint32_t)(n + 1);
}

static int fail_abstract(Sema *s, Pos at, const HirTy *ty, const char *form) {
    char b[192];

    hty_str(s, ty, b, sizeof b);
    sema_diag(s, SEV_ERROR, E_609, at, 0,
              "%s of the abstract type '%s' cannot be computed at compile time",
              form, b);
    return 1;
}

static int fail_layout(Sema *s, Pos at, const HirTy *ty, const char *form) {
    char b[192];

    hty_str(s, ty, b, sizeof b);
    sema_diag(s, SEV_ERROR, E_601, at, 0,
              "cannot compute %s of type '%s' at compile time", form, b);
    return 1;
}

static int szof(Sema *s, HirUnit *u, Pos at, const HirTy *ty, uint64_t *out,
                bool align) {
    const char *form = align ? "alignof" : "sizeof";
    Layout l;
    char tn[192], what[240];

    if (!s || !ty || !out)
        return 1;
    /* A meta query (`type_of`, `underlying_of`) hands back a resolved Type
       with no HirTy shape; lay that out through the type layer. So does a
       `typeof` the type elaborator has already resolved (: the spec's
       `const N: usize = sizeof(typeof(x));` spelling, which otherwise failed
       here with E601 even at item level). */
    if ((ty->kind == HT_TYPEOF || ty->kind == HT_NAME) && !ty->def && ty->ty)
        return szof_resolved(s, u, at, ty->ty, out, align);
    if (abstract_ty(s, ty, 0))
        return fail_abstract(s, at, ty, form);
    if (!layout_of(s, ty, &l))
        return fail_layout(s, at, ty, form);
    *out = align ? l.align : l.size;
    hty_str(s, ty, tn, sizeof tn);
    snprintf(what, sizeof what, "%s %s", tn, align ? "align" : "size");
    add_chk(s, u, align ? LC_ALIGN : LC_SIZE, *out, what);
    return 0;
}

int hir_sizeof(Sema *s, HirUnit *u, Pos at, const HirTy *ty, uint64_t *out) {
    return szof(s, u, at, ty, out, false);
}

int hir_alignof(Sema *s, HirUnit *u, Pos at, const HirTy *ty, uint64_t *out) {
    return szof(s, u, at, ty, out, true);
}

int hir_offset_of(Sema *s, HirUnit *u, Pos at, const HirTy *ty, Sym field,
                  uint64_t *out) {
    const HirTy *t;
    const HirDefs *f;
    const char *fname;
    Layout l;
    char tn[192], what[240];
    uint32_t i;

    if (!s || !ty || !out)
        return 1;
    if (abstract_ty(s, ty, 0))
        return fail_abstract(s, at, ty, "offset_of");
    t = deref(s, ty);
    if (!t || t->kind != HT_NAME || !t->def ||
        (t->def->kind != DK_STRUCT && t->def->kind != DK_UNION)) {
        hty_str(s, ty, tn, sizeof tn);
        sema_diag(s, SEV_ERROR, E_607, at, 0,
                  "offset_of needs a struct type, found '%s'", tn);
        return 1;
    }
    f = &t->def->as.agg.fields;
    for (i = 0; i < f->n; i++)
        if (f->v[i]->name == field)
            break;
    if (i == f->n) {
        hty_str(s, ty, tn, sizeof tn);
        sema_diag(s, SEV_ERROR, E_607, at, 0,
                  "type '%s' has no field '%s'", tn, symstr(s, field));
        return 1;
    }
    if (!layout_of(s, ty, &l) || !l.off || i >= l.n)
        return fail_layout(s, at, ty, "offset_of");
    *out = l.off[i];
    hty_str(s, ty, tn, sizeof tn);
    fname = symstr(s, field);
    snprintf(what, sizeof what, "%s.%s offset", tn, fname);
    add_chk(s, u, LC_OFFSET, *out, what);
    return 0;
}
