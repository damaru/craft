#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "ct/ct_int.h"
#include "sema/sema.h"
#include "syntax/ast.h"

/* M3b B44: enum underlying types and discriminants (Q200, Requirement 51). */

static bool under_ok(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return false;
    switch ((PrimKind)t->prim) {
    case P_I8: case P_I16: case P_I32: case P_I64:
    case P_U8: case P_U16: case P_U32: case P_U64:
    case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
    case P_C_SHORT: case P_C_USHORT: case P_C_INT: case P_C_UINT:
    case P_C_LONG: case P_C_ULONG: case P_C_LLONG: case P_C_ULLONG:
    case P_C_SSIZE:
        return true;
    default:
        return false;
    }
}

typedef struct DiscVal {
    bool neg;
    uint64_t mag;
} DiscVal;

static bool eval_value(CtCtx *cx, const HirExpr *e, uint64_t *bits,
                       bool *neg, uint64_t *mag) {
    const CtVal *v = NULL;

    if (e->kind == HX_INT && !e->lit.u.i.overflow) {
        *bits = e->lit.u.i.mag;
        *neg = false;
        *mag = *bits;
        return true;
    }
    if (e->kind == HX_UNARY && e->op == UN_NEG && e->a &&
        e->a->kind == HX_INT && !e->a->lit.u.i.overflow) {
        *mag = e->a->lit.u.i.mag;
        *neg = *mag != 0;
        *bits = (uint64_t)0 - *mag;
        return true;
    }
    if (!cx || ct_eval_expr_ct(cx, e, &v) != 0 || !v || v->k != CV_INT)
        return false;
    *bits = (uint64_t)v->as.i;
    *neg = v->sgn && v->as.i < 0;
    *mag = *neg ? (uint64_t)0 - *bits : *bits;
    return true;
}

/* Fills tag/disc/has_disc for every variant.  Compile-time evaluation runs
   against a throwaway diagnostic list so the caller alone reports E327.
   `vals`, when given, receives each discriminant's written sign and
   magnitude: the bit pattern in `disc` cannot tell a negative value from a
   large unsigned one, so the E328 fit test needs the sign carried
   separately.  For an implicit variant (previous + 1) the sign follows the
   previous value, changing only when the increment reaches zero. */
static void fill_discs(Tc *tc, HirDef *en, DiscVal *vals) {
    Sema *s = tc->sema;
    Diags *saved = NULL;
    CtCtx *cx = NULL;
    const Type *under = NULL;
    uint64_t prev = 0;
    bool prev_neg = false;
    bool have_prev = false;

    if (en->as.en.underlying) {
        under = en->as.en.underlying->ty;
        if (under && (under->flags & TF_HAS_ERR))
            under = NULL;
    }
    if (s) {
        saved = s->diags;
        s->diags = diags_new(s->map);
        cx = ct_ctx_new(s, en->unit, en->unit ? en->unit->scope : NULL,
                        UINT32_MAX);
    }
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        HirDef *v = en->as.en.variants.v[i];
        uint64_t disc;

        if (!v)
            continue;
        uint64_t bits, mag;
        bool neg;

        v->as.variant.tag = i;
        v->as.variant.has_disc = false;
        if (v->as.variant.value) {
            Expect ex;

            /* The typed-HIR verifier walks discriminant expressions, so they
               must carry types even though the value is evaluated below; the
               written value is a constant of the underlying type, so the
               literal is checked against it (E327/E313 otherwise). */
            ex.ty = under;
            ex.cx = CX_VALUE;
            (void)check_expr(tc, v->as.variant.value, under ? &ex : NULL);
            if (!eval_value(cx, v->as.variant.value, &bits, &neg, &mag))
                continue;
            disc = bits;
        } else {
            disc = have_prev ? prev + 1 : 0;
            neg = have_prev && prev_neg && disc != 0;
            mag = neg ? (uint64_t)0 - disc : disc;
        }
        v->as.variant.disc = disc;
        v->as.variant.has_disc = true;
        if (vals) {
            vals[i].neg = neg;
            vals[i].mag = mag;
        }
        prev = disc;
        prev_neg = neg;
        have_prev = true;
    }
    if (cx)
        ct_ctx_free(cx);
    if (s) {
        diags_free(s->diags);
        s->diags = saved;
    }
}

void enum_check_decl(Tc *tc, HirItem *it) {
    const Type *u;
    PrimKind pk = P_VOID;
    uint64_t *seen;
    DiscVal *vals;
    uint32_t n, nseen = 0;
    bool has_under, valid_under = false;

    if (!tc || !it || it->kind != DK_ENUM)
        return;
    has_under = it->as.en.underlying != NULL;
    u = has_under ? it->as.en.underlying->ty : NULL;
    if (has_under && u && !(u->flags & TF_HAS_ERR)) {
        if (under_ok(u)) {
            pk = (PrimKind)u->prim;
            valid_under = true;
        } else {
            char buf[128];

            ty_str_buf(tc->tctx, u, buf, sizeof buf);
            (void)tc_err(tc, it->as.en.underlying->pos, E_326,
                         "enum underlying type '%s' is not a fixed-width "
                         "integer, a C ABI integer, or an alias of one", buf);
        }
    }
    n = it->as.en.variants.n;
    seen = n ? arena_alloc(tyctx_arena(tc->tctx), n * sizeof *seen) : NULL;
    vals = n ? arena_alloc(tyctx_arena(tc->tctx), n * sizeof *vals) : NULL;
    fill_discs(tc, it, vals);
    for (uint32_t i = 0; i < n; i++) {
        HirDef *v = it->as.en.variants.v[i];
        bool dup = false;

        if (!v)
            continue;
        if (v->as.variant.value) {
            if (!has_under && v->as.variant.payload.n) {
                (void)tc_err(tc, v->pos, E_327,
                             "'%s' has a payload, so '= e' needs an enum "
                             "underlying type (`: T`)",
                             tyctx_sym_str(tc->tctx, v->name));
                continue;
            }
            if (!v->as.variant.has_disc) {
                (void)tc_err(tc, v->pos, E_327,
                             "enum discriminant for '%s' is not a "
                             "compile-time integer constant",
                             tyctx_sym_str(tc->tctx, v->name));
                continue;
            }
        }
        if (!v->as.variant.has_disc)
            continue;
        if (valid_under) {
            if (!prim_fits_tcfg(pk, vals[i].neg, vals[i].mag,
                                tc->sema ? tc->sema->opts.tcfg : NULL))
                (void)tc_err(tc, v->pos, E_328,
                             "enum discriminant for '%s' does not fit the "
                             "underlying type", tyctx_sym_str(tc->tctx, v->name));
        }
        for (uint32_t k = 0; k < nseen; k++)
            if (seen[k] == v->as.variant.disc)
                dup = true;
        if (dup) {
            const char *other = "?";

            for (uint32_t k = 0; k < i; k++) {
                HirDef *w = it->as.en.variants.v[k];

                if (w && w->as.variant.has_disc &&
                    w->as.variant.disc == v->as.variant.disc) {
                    other = tyctx_sym_str(tc->tctx, w->name);
                    break;
                }
            }
            (void)tc_err(tc, v->pos, E_329,
                         "duplicate enum discriminant %llu for '%s' and '%s'",
                         (unsigned long long)v->as.variant.disc, other,
                         tyctx_sym_str(tc->tctx, v->name));
        }
        seen[nseen++] = v->as.variant.disc;
    }
}

bool enum_disc_of(Tc *tc, const Type *enum_ty, uint32_t variant, uint64_t *out) {
    const HirDef *en;
    const HirDef *v;

    if (!tc || !enum_ty || enum_ty->kind != TY_ADT)
        return false;
    en = enum_ty->decl;
    if (!en || en->kind != DK_ENUM || variant >= en->as.en.variants.n)
        return false;
    v = en->as.en.variants.v[variant];
    if (!v)
        return false;
    if (!v->as.variant.has_disc)
        fill_discs(tc, (HirDef *)en, NULL);
    if (!v->as.variant.has_disc)
        return false;
    if (out)
        *out = v->as.variant.disc;
    return true;
}
