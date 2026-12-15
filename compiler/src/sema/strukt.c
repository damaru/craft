#include "sema/tc.h"
#include "sema/tc_chain.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "ct/hyg_stamp.h"

/* M3b B20: struct literals and field access.  A struct literal's head names a
   struct, union or alias of one; each written field is checked against the
   declared field type and an omitted field must be Zeroable (E301).  Outside
   the declaring unit every field of a literal or accessed field must be `pub`
   (E204).  Field access looks through borrows and owners, needs `unsafe` for a
   raw pointer, and defers to a HasField obligation while the base type is an
   inference variable.  M10's DynHooks.field and M4's parameter routing win
   over the static lookup. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *ty_err_of(Tc *tc) {
    return tc->tctx ? ty_err(tc->tctx) : NULL;
}

static const Type *set_err(Tc *tc, HirExpr *e, const Type *t) {
    e->ty = t ? t : ty_err_of(tc);
    return e->ty;
}

static bool is_agg(const Type *t) {
    return t && t->kind == TY_ADT && t->decl;
}

static HirDef *field_at(const Type *adt, uint32_t i) {
    const HirDef *d = adt ? adt->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION) ||
        i >= d->as.agg.fields.n)
        return NULL;
    return d->as.agg.fields.v[i];
}

static uint32_t field_count(const Type *adt) {
    const HirDef *d = adt ? adt->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return 0;
    return d->as.agg.fields.n;
}

static bool field_lookup(const Type *adt, Sym name, uint32_t *out) {
    uint32_t n = field_count(adt);

    for (uint32_t i = 0; i < n; i++)
        if (field_at(adt, i)->name == name) {
            if (out)
                *out = i;
            return true;
        }
    return false;
}

static const Type *field_ty(Tc *tc, const Type *adt, uint32_t i) {
    const TyHost *h = tyctx_host(tc->tctx);
    const Type *t = h && h->field ? h->field(h->self, adt, i) : NULL;
    HirDef *f;

    if (t)
        return t;
    f = field_at(adt, i);
    return f ? f->ty : NULL;
}

/* Fields are private to the defining unit by default (§4.3a).  A field
 * access written inside a `quote` is the defining unit's own code (Q152): the
 * expansion carries the quote's hygiene stamp, and the stamp names the unit
 * the quote was written in, so a macro of `std/str` may build its own private
 * fields wherever it is expanded.  AT is the AST node of the access, NULL for
 * a check with no written position (then the caller's unit decides). */
static bool field_visible(Tc *tc, const HirDef *f, const Node *at) {
    HirUnit *site;

    if (!f)
        return false;
    if ((f->flags & DF_PUB) || f->unit == tc->unit)
        return true;
    site = hyg_defsite_unit(tc->sema, at);
    return site != NULL && site == f->unit;
}

static bool any_private_field(Tc *tc, const Type *adt, const Node *at) {
    uint32_t n = field_count(adt);

    for (uint32_t i = 0; i < n; i++)
        if (!field_visible(tc, field_at(adt, i), at))
            return true;
    return false;
}

static void report_private(Tc *tc, Pos at, Sym name) {
    tc_err(tc, at, E_204, "'%s' is private to its unit",
           tyctx_sym_str(tc->tctx, name));
}

static void report_no_field(Tc *tc, Pos at, Sym name, const Type *base) {
    char ts[192];

    ty_str_buf(tc->tctx, ty_prune(base), ts, sizeof ts);
    tc_err(tc, at, E_200, "type '%s' has no field '%s'", ts,
           tyctx_sym_str(tc->tctx, name));
}

/* ISS-216 (language.md §7.2, AC-11.z): a raw pointer does not auto-dereference
   for field access.  The diagnostic names the explicit form rather than
   reporting a missing field on the pointer type. */
static void report_ptr_field(Tc *tc, Pos at, Sym name, const Type *ptr) {
    char ts[192];

    ty_str_buf(tc->tctx, ty_prune(ptr), ts, sizeof ts);
    tc_err(tc, at, E_200,
           "cannot access field `%s` through raw pointer `%s`; "
           "dereference explicitly with `(*p).%s`",
           tyctx_sym_str(tc->tctx, name), ts, tyctx_sym_str(tc->tctx, name));
}

/* Peel the borrow and owner wrappers that field access looks through.  A raw
   pointer is not peeled (ISS-216): `p.f` on `p: ptr(T)` is E200 naming
   `(*p).f`. */
static const Type *peel(const Type *t) {
    for (;;) {
        t = ty_prune(t);
        if (!t)
            return NULL;
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
            t = t->elem;
            continue;
        default:
            return t;
        }
    }
}

/* The declared type of a struct literal's head expression. */
static const Type *lit_head(Tc *tc, HirExpr *head) {
    HirDef *d = head ? head->def : NULL;

    if (!d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT: return tc_item_struct(tc, d);
    case DK_UNION:  return tc_item_union(tc, d);
    case DK_ALIAS:  return tc_item_alias(tc, d);
    default:        return NULL;
    }
}

/* A rejected struct literal must still leave its field values typed: the
   verifier walks every reachable expression and aborts on an untyped one, so
   leaving them would turn a reportable error into a compiler abort. */
static void check_values(Tc *tc, HirExpr *e) {
    for (uint32_t i = 0; i < e->list.n; i++)
        if (e->list.v[i])
            (void)check_expr(tc, e->list.v[i], NULL);
}

/* ---- deferred HasField obligation ---- */

static ObResult field_ob(Infer *in, Oblig *o, void *user) {
    Tc *tc = user;
    (void)in;   /* tc->infer is this same Infer; tc_unify needs the Tc for the chain */
    HirExpr *e = o->node;
    const Type *base;
    uint32_t idx;


    base = ty_prune(o->a);
    if (!base || base->kind == TY_VAR)
        return OBR_STUCK;
    if (base->kind == TY_ERR || has_err(base)) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_SOLVED;
    }

    base = peel(base);
    if (!base || base->kind == TY_VAR)
        return OBR_STUCK;
    if (base->kind == TY_ERR || has_err(base)) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_SOLVED;
    }
    if (base->kind == TY_PARAM)
        return OBR_STUCK;   /* an inferred parameter cannot name a field (E311) */
    if (base->kind == TY_PTR) {
        /* ISS-216: a raw pointer does not auto-dereference for a field. */
        if (e) {
            report_ptr_field(tc, o->at, o->name, base);
            e->ty = ty_err_of(tc);
        }
        return OBR_FAILED;
    }
    if (!is_agg(base) || !field_lookup(base, o->name, &idx)) {
        if (e)
            report_no_field(tc, o->at, o->name, base);
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!field_visible(tc, field_at(base, idx), e ? e->ast : NULL)) {
        if (e)
            report_private(tc, o->at, o->name);
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!tc_unify(tc, o->b, field_ty(tc, base, idx),
                  (InferOrigin){ o->at, "field access" })) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!tc_unify(tc, o->b, field_ty(tc, base, idx),
                  (InferOrigin){ o->at, "field access" })) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (e)
        e->ty = ty_prune(o->b);
    return OBR_SOLVED;
}

static const Type *defer_field(Tc *tc, HirExpr *e, const Type *base) {
    const Type *want;
    Oblig o;

    if (!tc->infer) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_311,
                      "cannot resolve field access; add a type annotation");
    }
    want = infer_fresh(tc->infer, VK_GENERAL, e->pos, false);
    memset(&o, 0, sizeof o);
    o.k = OB_HAS_FIELD;
    o.at = e->pos;
    o.a = base;
    o.b = want;
    o.name = e->name;
    o.node = e;
    o.in_unsafe = tc->in_unsafe;   /* Q58: the context of the tokens, not of the solver */
    infer_set_handler(tc->infer, OB_HAS_FIELD, field_ob, tc);
    infer_defer(tc->infer, &o);
    return e->ty = want;
}

/* A tuple field `t.N`; B19 owns tuple values, this is the shared access rule. */
static const Type *tuple_field(Tc *tc, HirExpr *e, const Type *base) {
    const Type *t = ty_prune(base);
    HirCore *c;

    if (e->op >= t->n) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_307,
                      "tuple field %u is out of range for a tuple of %u elements",
                      e->op, t->n);
    }
    /* Core elimination: the tuple-field sugar becomes HK_FIELD_TUPLE, so later
       stages never see NK order or a .0/.1 spelling.  hir_core.h has no builder
       for this kind yet (ISS-132), so the node is built here directly. */
    c = arena_alloc(tyctx_arena(tc->tctx), sizeof *c);
    memset(c, 0, sizeof *c);
    c->kind = HK_FIELD_TUPLE;
    c->u.field.field = e->op;
    e->kind = HK_FIELD_TUPLE;
    e->ext = c;
    return e->ty = t->kids[e->op];
}

/* `.len` on an array, slice or str yields usize (Q164 family). */
static bool is_len_sym(Tc *tc, Sym s) {
    const char *p = tc->names ? intern_str(tc->names, s, NULL) : NULL;

    return p && strcmp(p, "len") == 0;
}

const Type *check_field(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *base, *t, *d;
    uint32_t idx;


    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_399, "field access without a base");
    }

    base = check_expr(tc, e->a, ex);
    if (!base)
        return set_err(tc, e, ty_err_of(tc));
    if (has_err(base))
        return set_err(tc, e, ty_prune(base));

    if (tc->dyn && tc->dyn->field) {
        d = tc->dyn->field(tc->dyn->self, tc, e, base, e->name);
        if (d)
            return e->ty = d;
    }
    if (e->name && is_len_sym(tc, e->name)) {
        const Type *lt = ty_prune(base);

        if (lt && (lt->kind == TY_ARRAY || lt->kind == TY_SLICE ||
                   lt->kind == TY_SLICE_MUT || lt->kind == TY_STR))
            return e->ty = ty_prim(tc->tctx, P_USIZE);
    }


    d = tc_param_route(tc, e, PU_FIELD, base);
    if (d)
        return e->ty = d;

    t = ty_prune(base);
    if (t && t->kind == TY_TUPLE)
        return tuple_field(tc, e, t);
    if (t && t->kind == TY_VAR)
        return defer_field(tc, e, base);

    t = peel(t);
    if (!t)
        return set_err(tc, e, ty_err_of(tc));
    if (t->kind == TY_VAR)
        return defer_field(tc, e, t);
    if (t->kind == TY_PARAM) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_311,
                      "cannot resolve a field of an abstract type; add a type annotation");
    }
    if (t->kind == TY_ERR || has_err(t))
        return set_err(tc, e, ty_err_of(tc));
    if (t->kind == TY_PTR) {
        /* ISS-216 (language.md §7.2, AC-11.z): a raw pointer does not
           auto-dereference for field access; the message names `(*p).f`. */
        report_ptr_field(tc, e->pos, e->name, t);
        return set_err(tc, e, ty_err_of(tc));
    }

    if (!is_agg(t) || !field_lookup(t, e->name, &idx)) {
        report_no_field(tc, e->pos, e->name, t);
        return set_err(tc, e, ty_err_of(tc));
    }
    if (!field_visible(tc, field_at(t, idx), e->ast)) {
        report_private(tc, e->pos, e->name);
        return set_err(tc, e, ty_err_of(tc));
    }
    {
        const Type *ft = field_ty(tc, t, idx);

        /* Returning NULL here left the node untyped, and `check_expr` then
           reported the construct itself as unimplemented ("expression kind
           10"): that is how ISS-146 stayed hidden.  A field whose type was
           never elaborated must say so. */
        if (!ft) {
            char ts[192];

            ty_str_buf(tc->tctx, ty_prune(t), ts, sizeof ts);
            e->ty = ty_err_of(tc);
            return tc_err(tc, e->pos, E_399, "field '%s' of '%s' has no type",
                          tyctx_sym_str(tc->tctx, e->name), ts);
        }
        return e->ty = ft;
    }
}

/* ---- struct literals ---- */

const Type *check_structlit(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *adt, *ft;
    const HirDef *decl;
    uint32_t n;
    char ts[192];


    (void)ex;
    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_399, "struct literal without a type");
    }

    adt = lit_head(tc, e->a);
    if (!adt) {
        check_values(tc, e);
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_308,
                      "struct literal head '%s' is not a struct type",
                      e->a->def ? tyctx_sym_str(tc->tctx, e->a->def->name) : "?");
    }
    if (has_err(adt)) {
        check_values(tc, e);
        return set_err(tc, e, ty_prune(adt));
    }
    if (e->a && !e->a->ty)
        e->a->ty = adt;
    decl = adt->decl;
    if (!is_agg(adt) ||
        (decl->kind != DK_STRUCT && decl->kind != DK_UNION)) {
        check_values(tc, e);
        e->ty = ty_err_of(tc);
        ty_str_buf(tc->tctx, ty_prune(adt), ts, sizeof ts);
        return tc_err(tc, e->pos, E_300,
                      "'%s' is not a struct or union type", ts);
    }

    if (any_private_field(tc, adt, e->ast)) {
        uint32_t i;

        for (i = 0; i < field_count(adt); i++)
            if (!field_visible(tc, field_at(adt, i), e->ast))
                break;
        report_private(tc, e->pos, field_at(adt, i)->name);
        check_values(tc, e);
        return set_err(tc, e, ty_err_of(tc));
    }

    if (e->list.n && !e->fnames) {
        check_values(tc, e);
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_399,
                      "positional struct literal fields are not implemented");
    }
    n = field_count(adt);
    for (uint32_t i = 0; i < e->list.n; i++) {
        Sym name = e->fnames[i];
        uint32_t idx;

        if (!field_lookup(adt, name, &idx)) {
            report_no_field(tc, e->pos, name, adt);
            continue;
        }
        for (uint32_t j = 0; j < i; j++)
            if (e->fnames[j] == name) {
                tc_err(tc, e->pos, E_300,
                       "field '%s' is given twice in the struct literal",
                       tyctx_sym_str(tc->tctx, name));
                break;
            }
        ft = field_ty(tc, adt, idx);
        if (ft) {
            Expect fex;

            fex.ty = ft;
            fex.cx = CX_VALUE;
            (void)check_expr(tc, e->list.v[i], &fex);
            (void)tc_coerce(tc, e->list.v[i], ft);
        } else {
            (void)check_expr(tc, e->list.v[i], NULL);
        }
    }

    for (uint32_t i = 0; i < n; i++) {
        HirDef *f = field_at(adt, i);
        bool given = false;

        for (uint32_t j = 0; j < e->list.n; j++)
            if (e->fnames[j] == f->name) {
                given = true;
                break;
            }
        if (given)
            continue;
        {
            char what[256];

            snprintf(what, sizeof what, "field '%s' of '%s'",
                     tyctx_sym_str(tc->tctx, f->name),
                     tyctx_sym_str(tc->tctx, decl->name));
            (void)tc_require_zeroable(tc, field_ty(tc, adt, i), e->pos, what);
        }
    }

    return e->ty = adt;
}
