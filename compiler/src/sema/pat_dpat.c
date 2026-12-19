/* Typed pattern lowering and report (M3c C06).
 *
 * pat_to_dpat lowers a checked HirPat into the DPat the exhaustiveness engine
 * speaks (pat_ctor.c/pat_matrix.c), and pat_report turns a PatResult into the
 * diagnostics the plan assigns to this milestone: E302 for a missing pattern,
 * E303 for a redundant default or an unreachable arm, E322 when a foreign
 * non_exhaustive enum is matched without a default.
 */
#include "sema/pat_int.h"

#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "sema/scope.h"
#include "sema/sema.h"

static DPat *dpat_new(Arena *a, DKind k, const Type *ty, Pos pos) {
    DPat *d = arena_alloc(a, sizeof *d);

    d->k = k;
    d->ty = ty;
    d->pos = pos;
    return d;
}

static DPat **dpat_array(Arena *a, uint32_t n) {
    return n ? arena_alloc(a, (size_t)n * sizeof(DPat *)) : NULL;
}

/* A numeric pattern literal: HX_INT, possibly negated by a unary minus. */
static bool pat_number(const HirExpr *e, bool *neg, uint64_t *mag) {
    if (!e)
        return false;
    if (e->kind == HX_UNARY && (e->op == UN_NEG) && e->a &&
        e->a->kind == HX_INT) {
        *neg = true;
        *mag = e->a->lit.u.i.mag;
        return true;
    }
    if (e->kind == HX_INT) {
        *neg = false;
        *mag = e->lit.u.i.mag;
        return true;
    }
    return false;
}

static bool pat_char(const HirExpr *e, uint32_t *ch) {
    if (e && e->kind == HX_CHAR) {
        *ch = e->lit.u.ch;
        return true;
    }
    return false;
}

static bool pat_bool(const HirExpr *e, bool *v) {
    if (e && e->kind == HX_BOOL) {
        *v = e->lit.u.b;
        return true;
    }
    return false;
}

/* Variant index in the scrutinee's declaration order: the DPat engine and
   TyHost agree on that order, the HIR def alone does not carry an index. */
static bool variant_index(Tc *tc, const Type *scrut, const HirPat *p,
                          uint32_t *out) {
    const Type *t = scrut ? ty_prune(scrut) : NULL;
    uint32_t n, i;

    if (!p->def || !t)
        return false;
    t = t->kind == TY_ADT ? t : (t->shape ? t->shape : t);
    if (t->kind != TY_ADT)
        return false;
    {
        const TyHost *h = tyctx_host(tc->tctx);

        n = h->nvariants(h->self, t->decl);
        for (i = 0; i < n; i++) {
            Sym s = h->variant_name(h->self, t->decl, i);

            if (s && s == p->def->name) {
                *out = i;
                return true;
            }
        }
    }
    return false;
}

/* An HP_STRUCT row as the matrix sees it: one sub-pattern per *declared*
   field, in declaration order.  The written order is the pattern's, not the
   type's -- `S { b, a }` is legal and `..` omits fields entirely -- so copying
   p->kids in written order built a row whose columns did not line up with the
   constructor's field types.  The matrix then matched no constructor for such
   an arm and reported a valid exhaustive match as non-exhaustive with every
   arm unreachable (and, with two different field types, named the wrong
   field's domain in the witness).

   A field the pattern omits (with `..`, or a field the checker already
   rejected as missing or unknown) is a wildcard of that field's type; a name
   given twice has already been reported as E300 and contributes only its
   first sub-pattern, so the row stays well formed. */
static DPat *struct_dpat(Tc *tc, Arena *a, const HirPat *p) {
    DPat *d = dpat_new(a, DP_SINGLE, p->ty, p->pos);
    const TyHost *h = tyctx_host(tc->tctx);
    const Type *st = p->ty ? ty_prune(p->ty) : NULL;
    uint32_t n = 0, i;

    if (h && h->nfields && h->field_name && st && st->kind == TY_ADT)
        n = h->nfields(h->self, st);
    if (!n) {
        /* No field list to order against (an errored pattern): keep the
           written order so every written sub-pattern still gets a type. */
        d->nsub = p->n;
        d->sub = dpat_array(a, p->n);
        for (i = 0; i < p->n; i++)
            d->sub[i] = pat_to_dpat(tc, a, p->kids[i]);
        return d;
    }

    d->nsub = n;
    d->sub = dpat_array(a, n);
    for (i = 0; i < n; i++)
        d->sub[i] = NULL;
    for (i = 0; i < p->n; i++) {
        Sym name = p->fnames ? p->fnames[i] : 0;
        uint32_t k;

        if (!name)
            continue;
        for (k = 0; k < n; k++)
            if (h->field_name(h->self, st->decl, k) == name)
                break;
        if (k == n || d->sub[k])
            continue;             /* unknown field, or a repeated name */
        d->sub[k] = pat_to_dpat(tc, a, p->kids[i]);
    }
    for (i = 0; i < n; i++)
        if (!d->sub[i])
            d->sub[i] = dpat_new(a, DP_WILD,
                                 h->field ? h->field(h->self, st, i) : NULL, p->pos);
    return d;
}

DPat *pat_to_dpat(Tc *tc, Arena *a, const HirPat *p) {
    if (!p)
        return NULL;
    switch (p->kind) {
    case HP_WILD:
    case HP_BIND:
        return dpat_new(a, DP_WILD, p->ty, p->pos);
    case HP_LIT: {
        DPat *d;
        bool neg = false, b = false;
        uint64_t mag = 0;
        uint32_t ch = 0;

        if (pat_bool(p->lit, &b)) {
            d = dpat_new(a, DP_BOOL, p->ty, p->pos);
            d->variant = b ? 1u : 0u;
            return d;
        }
        if (pat_number(p->lit, &neg, &mag)) {
            const Type *t = p->ty ? ty_prune(p->ty) : NULL;

            /* An integer or char scrutinee: P_I8..P_CSIZE are the integer
               kinds and P_CHAR is the character kind.  The old test was
               `prim > P_VOID && prim < P_BOOL`, which can never hold
               (P_VOID is the last kind before P_COUNT and every integer is
               below P_F32), so every integer literal lowered to DP_OPAQUE
               and exhaustiveness could not reason about literals at all —
               which is also why a whole-range match claimed the range was
               missing and why duplicate literal arms were never reported
               unreachable. */
            if (t && t->kind == TY_PRIM &&
                (t->prim <= P_C_SSIZE || t->prim == P_CHAR)) {
                d = dpat_new(a, DP_RANGE, p->ty, p->pos);
                d->lo = d->hi = pat_bias(t, neg, mag);
                return d;
            }
            return dpat_new(a, DP_OPAQUE, p->ty, p->pos);
        }
        if (pat_char(p->lit, &ch)) {
            const Type *t = p->ty ? ty_prune(p->ty) : NULL;

            if (t && t->kind == TY_PRIM &&
                (t->prim <= P_C_SSIZE || t->prim == P_CHAR)) {
                d = dpat_new(a, DP_RANGE, p->ty, p->pos);
                d->lo = d->hi = pat_bias(t, false, ch);
                return d;
            }
            return dpat_new(a, DP_OPAQUE, p->ty, p->pos);
        }
        return dpat_new(a, DP_OPAQUE, p->ty, p->pos);
    }
    case HP_RANGE: {
        DPat *d = dpat_new(a, DP_RANGE, p->ty, p->pos);
        const Type *t = p->ty ? ty_prune(p->ty) : NULL;
        bool n1 = false, n2 = false;
        uint64_t m1 = 0, m2 = 0;
        uint32_t c1 = 0, c2 = 0;

        if (pat_number(p->lit, &n1, &m1) && pat_number(p->lit2, &n2, &m2)) {
            d->lo = pat_bias(t, n1, m1);
            d->hi = pat_bias(t, n2, m2);
        } else if (pat_char(p->lit, &c1) && pat_char(p->lit2, &c2) &&
                   t && t->kind == TY_PRIM &&
                   (t->prim <= P_C_SSIZE || t->prim == P_CHAR)) {
            d->lo = pat_bias(t, false, c1);
            d->hi = pat_bias(t, false, c2);
        } else {
            d->k = DP_OPAQUE;
        }
        return d;
    }
    case HP_VARIANT: {
        DPat *d = dpat_new(a, DP_VARIANT, p->ty, p->pos);
        uint32_t i;

        (void)variant_index(tc, p->ty, p, &d->variant);
        d->nsub = p->n;
        d->sub = dpat_array(a, p->n);
        for (i = 0; i < p->n; i++)
            d->sub[i] = pat_to_dpat(tc, a, p->kids[i]);
        return d;
    }
    case HP_TUPLE: {
        DPat *d = dpat_new(a, DP_SINGLE, p->ty, p->pos);
        uint32_t i;

        d->nsub = p->n;
        d->sub = dpat_array(a, p->n);
        for (i = 0; i < p->n; i++)
            d->sub[i] = pat_to_dpat(tc, a, p->kids[i]);
        return d;
    }
    case HP_STRUCT:
        return struct_dpat(tc, a, p);
    case HP_OR: {
        DPat *d = dpat_new(a, DP_OR, p->ty, p->pos);
        uint32_t i;

        d->nsub = p->n;
        d->sub = dpat_array(a, p->n);
        for (i = 0; i < p->n; i++)
            d->sub[i] = pat_to_dpat(tc, a, p->kids[i]);
        return d;
    }
    default:
        return dpat_new(a, DP_OPAQUE, p->ty, p->pos);
    }
}

void pat_report(Tc *tc, Pos at, const PatResult *r) {
    char buf[512];
    size_t off = 0;
    uint32_t i;

    if (!tc || !r)
        return;

    if (!r->exhaustive && r->nmissing) {
        off = 0;
        buf[0] = '\0';
        for (i = 0; i < r->nmissing && off + 2 < sizeof buf; i++) {
            const char *s = r->missing[i];
            size_t n = strlen(s);

            if (i) {
                buf[off++] = ',';
                buf[off++] = ' ';
            }
            if (n > sizeof buf - off - 1)
                n = sizeof buf - off - 1;
            memcpy(buf + off, s, n);
            off += n;
            buf[off] = '\0';
        }
        (void)tc_err(tc, at, E_302,
                     "match is not exhaustive; missing %s", buf);
    }
    if (r->default_redundant)
        tc_warn(tc, at, E_303, "default arm is redundant");
    for (i = 0; i < r->nunreachable; i++)
        if (r->unreachable)
            tc_warn(tc, at, E_303, "arm %u is unreachable",
                         (unsigned)r->unreachable[i] + 1u);
    if (r->nonexh_needs_default)
        (void)tc_err(tc, at, E_322,
                     "match on a non-exhaustive enum needs a default arm");
}
