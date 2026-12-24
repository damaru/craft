#include "sema/pat_int.h"

#include "base/codes.h"
#include "syntax/ast.h"

/* Struct and union patterns (typeck C04).
 *
 * The base name is resolved by sema into p->def; it must name a struct or a
 * union. Every written field must exist (E200), may not be repeated (E300)
 * and must be visible from the current unit (E204 when private). A trailing
 * `..` (NF_REST on the AST node) leaves the remaining fields unspecified;
 * without it every declared field has to be mentioned. A struct has a single
 * constructor, so the pattern can only be refuted by one of its field
 * subpatterns.
 *
 * Field lookup goes through the TyHost (the same interface strukt.c uses), so
 * generic arguments are substituted before the subpatterns are checked. */

static HirDef *decl_field(const Type *base, uint32_t i) {
    const HirDef *d = base ? base->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION) ||
        i >= d->as.agg.fields.n)
        return NULL;
    return d->as.agg.fields.v[i];
}

static uint32_t decl_nfields(const Type *base) {
    const HirDef *d = base ? base->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return 0;
    return d->as.agg.fields.n;
}

static Sym decl_field_name(Tc *tc, const Type *base, uint32_t i) {
    const TyHost *h = tyctx_host(tc->tctx);
    HirDef *f;

    if (h && h->field_name)
        return h->field_name(h->self, base->decl, i);
    f = decl_field(base, i);
    return f ? f->name : 0;
}

static bool field_lookup(Tc *tc, const Type *base, Sym name, uint32_t *out) {
    const TyHost *h = tyctx_host(tc->tctx);
    uint32_t n = h && h->nfields ? h->nfields(h->self, base)
                                 : decl_nfields(base);

    for (uint32_t i = 0; i < n; i++)
        if (decl_field_name(tc, base, i) == name) {
            if (out)
                *out = i;
            return true;
        }
    return false;
}

static const Type *field_ty(Tc *tc, const Type *base, uint32_t i) {
    const TyHost *h = tyctx_host(tc->tctx);
    const Type *t = h && h->field ? h->field(h->self, base, i) : NULL;
    HirDef *f;

    if (t)
        return t;
    f = decl_field(base, i);
    return f ? f->ty : NULL;
}

/* A struct pattern's base: the scrutinee when it is the same instantiated ADT.
   Borrows are peeled because the binding mode was already split off by
   pat_check.

   When the scrutinee is a *different* ADT (or not an ADT at all) the
   scrutinee is returned so the caller reports the mismatch. The old code
   fell back to the pattern's own declaration type here and never compared the
   two, so `match b { A { x } =>... }` with `b: B` type-checked by name — and
   so did `match 42 { A { x } =>... }`. The fallback survives only for a
   scrutinee that carries no shape at all: an unresolved type variable (the
   pattern pins it) or a missing/errored scrutinee (whose sub-patterns still
   need types). */
static const Type *pattern_base(Tc *tc, const HirPat *p, const Type *scrut) {
    const Type *s = scrut ? ty_prune(scrut) : NULL;
    const HirDef *pd = genh_canon_def(p ? p->def : NULL);

    while (s && (s->kind == TY_REF || s->kind == TY_MUT))
        s = ty_prune(s->elem);
    if (s && s->kind == TY_ADT && pd && s->decl == pd)
        return s;
    if (s && s->kind != TY_VAR && s->kind != TY_PARAM)
        return s;                 /* a mismatch the caller names */
    if (!pd)
        return NULL;
    if (pd->kind == DK_STRUCT)
        return tc_item_struct(tc, (HirDef *)pd);
    if (pd->kind == DK_UNION)
        return tc_item_union(tc, (HirDef *)pd);
    return NULL;
}

static bool p_rest(const HirPat *p) {
    return p->ast && (p->ast->flags & NF_REST);
}

static void check_field_pat(PatCx *cx, HirPat *kid, const Type *ft) {
    PatCx sub = *cx;

    sub.scrut = ft ? ft : ty_err(cx->tc->tctx);
    sub.refutable = false;
    sub.payload_bind = true;
    (void)pat_check(&sub, kid);
    if (sub.refutable)
        cx->refutable = true;
}

static void type_kids(PatCx *cx, HirPat *p) {
    const Type *err = ty_err(cx->tc->tctx);

    for (uint32_t i = 0; i < p->n; i++)
        check_field_pat(cx, p->kids[i], err);
}

const Type *pat_check_struct(PatCx *cx, HirPat *p) {
    Tc *tc = cx ? cx->tc : NULL;
    const Type *base;
    const HirDef *pdef;
    bool rest;
    char ts[192];

    if (!cx || !p)
        return NULL;
    pdef = genh_canon_def(p->def);
    if (pdef != p->def)
        p->def = (HirDef *)pdef;
    base = pattern_base(tc, p, cx->scrut);
    if (!base || base->kind == TY_ERR || (base->flags & TF_HAS_ERR)) {
        p->ty = base ? base : ty_err(tc->tctx);
        type_kids(cx, p);
        return p->ty;
    }
    p->ty = base;

    if (base->kind != TY_ADT || !pdef ||
        (pdef->kind != DK_STRUCT && pdef->kind != DK_UNION)) {
        type_kids(cx, p);
        ty_str_buf(tc->tctx, ty_prune(base), ts, sizeof ts);
        return tc_err(tc, p->pos, E_300,
                      "struct pattern base '%s' is not a struct or union type",
                      ts);
    }
    /* A struct pattern names the struct it destructures; the scrutinee has to
       be that same instantiation. Without this the field check below ran
       against the pattern's own declaration type and a pattern for another
       struct with the same field names had nothing left to contradict it. */
    if (base->decl != pdef) {
        char ps[192];

        type_kids(cx, p);
        ty_str_buf(tc->tctx, ty_prune(base), ts, sizeof ts);
        ty_str_buf(tc->tctx, ty_prune(tc_item_struct(tc, (HirDef *)pdef)), ps, sizeof ps);
        return tc_err(tc, p->pos, E_300,
                      "struct pattern for '%s' does not match a scrutinee of type '%s'",
                      ps, ts);
    }

    rest = p_rest(p);
    for (uint32_t i = 0; i < p->n; i++) {
        Sym name = p->fnames ? p->fnames[i] : 0;
        uint32_t idx;
        bool dup = false;

        for (uint32_t j = 0; j < i; j++)
            if (name && p->fnames[j] == name) {
                dup = true;
                break;
            }
        if (!name || !field_lookup(tc, base, name, &idx)) {
            if (name) {
                ty_str_buf(tc->tctx, ty_prune(base), ts, sizeof ts);
                tc_err(tc, p->pos, E_200, "type '%s' has no field '%s'", ts,
                       tyctx_sym_str(tc->tctx, name));
            }
            check_field_pat(cx, p->kids[i], NULL);
            continue;
        }
        if (dup)
            tc_err(tc, p->pos, E_300,
                   "field '%s' is given twice in the struct pattern",
                   tyctx_sym_str(tc->tctx, name));
        {
            const HirDef *f = decl_field(base, idx);

            if (f && !((f->flags & DF_PUB) || hir_unit_same(f->unit, tc->unit)))
                tc_err(tc, p->pos, E_204, "'%s' is private to its unit",
                       tyctx_sym_str(tc->tctx, name));
        }
        check_field_pat(cx, p->kids[i], field_ty(tc, base, idx));
    }

    if (!rest) {
        uint32_t n = decl_nfields(base);

        for (uint32_t i = 0; i < n; i++) {
            Sym fname = decl_field_name(tc, base, i);
            bool listed = false;

            for (uint32_t j = 0; j < p->n; j++)
                if (p->fnames && p->fnames[j] == fname) {
                    listed = true;
                    break;
                }
            if (!listed)
                tc_err(tc, p->pos, E_300,
                       "struct pattern does not mention field '%s'",
                       tyctx_sym_str(tc->tctx, fname));
        }
    }
    return p->ty;
}
