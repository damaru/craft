#include "sema/unit_int.h"

#include <stdlib.h>

#include "base/codes.h"
#include "base/diag.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/generics.h"
#include "sema/tc.h"
#include "sema/typeck.h"

/* the unit check driver and the typeck plugin.
 *
 * The plugin creates the one TyCtx/Tc pair of a Sema through tc_for_sema and
 * installs the re-entrant item_type and expr_width hooks plus the typed-HIR
 * dump printer; item_type may run while sema is still in pass 1.
 *
 * sema_check_unit walks the items in declaration order. Item types are
 * demanded through the resolver's demand (NEED_TYPE), so aliases, fields, signatures,
 * globals and constants are typed on demand and cycles stay the resolver's E606. A
 * generic item is handed to TcGenHooks.check_item by tc_item_type and its
 * body is not checked here. Every non-generic fn/method body then goes
 * through tc_check_fn_body, and the unit is zonked and verified. */



/* sema/ty_cycle.c: the by-value recursive-type check (ST-H3). It has no home
   in a header yet, so the one cross-file entry point is declared here. */
int ty_cycle_check_unit(Tc *tc, HirUnit *u);

/* ---- expression width oracle (SemaHooks.expr_width) ---- */

static int hook_expr_width(Sema *s, const HirExpr *e, int *bits, bool *sgn) {
    Tc *tc = tc_for_sema(s);
    Infer *in0;
    TcScope *sc0;
    HirDef *f0;
    HirUnit *u0;
    const Expect *ex0;
    bool ne0;
    const Type *t;
    int rc = 1;

    if (!tc || !e || !bits || !sgn || !tc->tctx)
        return 1;

    in0 = tc->infer;
    sc0 = tc->scope;
    f0 = tc->fn;
    u0 = tc->unit;
    ex0 = tc->expect;
    ne0 = tc->no_effect;
    tc->infer = infer_new(tc->tctx, tc->diags);
    tc->no_effect = false;
    tc_scope_push(tc);

    t = check_expr(tc, (HirExpr *)(void *)e, NULL);
    infer_solve(tc->infer);
    infer_finish(tc->infer);
    t = ty_prune(t);
    if (t && t->kind == TY_PRIM && t->prim != P_VOID) {
        *bits = (int)prim_bits_min((PrimKind)t->prim);
        *sgn = prim_is_signed((PrimKind)t->prim);
        rc = 0;
    }

    infer_free(tc->infer);
    while (tc->scope != sc0)
        tc_scope_pop(tc);
    tc->infer = in0;
    tc->scope = sc0;
    tc->fn = f0;
    tc->unit = u0;
    tc->expect = ex0;
    tc->no_effect = ne0;
    return rc;
}

/* ---- item order ---- */

static bool item_generic(const HirDef *d) {
    return hir_def_is_generic(d);
}

static bool body_item(const HirDef *d) {
    return d->kind == DK_FN || d->kind == DK_METHOD;
}

static void item_direct(Tc *tc, HirDef *d) {
    switch (d->kind) {
    case DK_STRUCT: (void)tc_item_struct(tc, d); break;
    case DK_UNION:  (void)tc_item_union(tc, d); break;
    case DK_ENUM:   (void)tc_item_enum(tc, d); break;
    case DK_ALIAS:  (void)tc_item_alias(tc, d); break;
    case DK_CONST:  (void)tc_item_const(tc, d); break;
    case DK_VAR:    (void)tc_item_var(tc, d); break;
    case DK_FN:
    case DK_METHOD:
    case DK_FOREIGN_FN: (void)sema_sig_of(tc, d); break;
    case DK_FOREIGN_TYPE:
        if (!d->ty)
            d->ty = ty_prim(tc->tctx, P_VOID);
        break;
    default:
        break;
    }
}

static void check_one(Tc *tc, HirDef *d) {
    if (!d)
        return;

    if (d->kind == DK_TEST) {
        if (d->unit && d->unit->test_mode) {
            tc_item_test(tc, d);
            if (d->as.fn.body)
                tc_check_fn_body(tc, d);
        }
        return;
    }

    if (tc->sema) {
        if (demand(tc->sema, d, NEED_TYPE, d->pos) != 0) {
            /* The item type failed. Its body still has to be typed: every
               reachable expression must carry a type, and leaving the body
               untyped makes hir_verify_core abort instead of reporting the
               real diagnostic. */
            if (body_item(d) && d->as.fn.body &&
                !(item_generic(d) && !tc_genv(tc))) {
                if (d->state == DS_ERROR)
                    d->state = DS_DECLARED;
                tc_check_fn_body(tc, d);
            }
            return;
        }
    } else {
        item_direct(tc, d);
    }

    if (!body_item(d) || !d->as.fn.body)
        return;
    if (item_generic(d) && !tc_genv(tc))
        return;                       /* the generics stage's check_item owns the body */
    /* A failed item type leaves DS_ERROR, which tc_check_fn_body treats as
       "already done". The body still has to be typed so the verifier does not
       abort on untyped expressions; reset the state for that pass only. */
    if (d->state == DS_ERROR)
        d->state = DS_DECLARED;
    tc_check_fn_body(tc, d);
}

int sema_check_unit(Sema *s, HirUnit *u) {
    Tc *tc;
    HirUnit *u0;
    size_t before;
    int errors;

    if (!s || !u)
        return 0;
    tc = tc_for_sema(s);
    if (!tc)
        return 0;

    u0 = tc->unit;
    tc->unit = u;

    before = s->diags ? diags_count(s->diags, SEV_ERROR) : (size_t)tc->errors;

    /* ST-H3: elaborate the declarations of the unit before any body. The
       by-value cycle check needs the field types, and it must run before a
       body, because the first copy of a value of a cyclic type reaches
       is_held/adt_flags, which have no visited set and would overflow the
       stack before the declaration could be reported. The item loop below
       repeats the demand; it is cached, so this costs nothing. */
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];

        if (d && d->kind != DK_TEST)
            (void)demand(s, d, NEED_TYPE, d->pos);
    }
    (void)ty_cycle_check_unit(tc, u);

    for (uint32_t i = 0; i < u->items.n; i++)
        check_one(tc, u->items.v[i]);

    /* generalise every private inferred fn now, even if it was never
       called, so Step 4 runs on it (type-inference.md §5). Called inferred
       fns are generalised at their call site; uncalled ones reach here with
       their scheme variables still free and would otherwise be reported as
       E311 by hir_verify_core. scheme_check_fn is a no-op for non-inferred
       items. */
    {
        GenCtx *g = gen_ctx(s);

        if (g) {
            for (uint32_t i = 0; i < u->items.n; i++) {
                HirDef *d = u->items.v[i];

                if (d && (d->kind == DK_FN || d->kind == DK_METHOD))
                    (void)scheme_check_fn(g, tc, d);
            }
        }
    }

    hir_zonk(tc->tctx, u);
    hir_verify_core(u, s->diags);

    errors = s->diags ? (int)(diags_count(s->diags, SEV_ERROR) - before) : tc->errors;

    tc->unit = u0;
    return errors;
}

/* ---- plugin ---- */

static void typeck_install(Sema *s) {
    Tc *tc;
    SemaHooks h;

    if (!s)
        return;
    tc = tc_for_sema(s);
    if (!tc)
        return;

    h = (SemaHooks){ 0 };
    h.item_type = tc_item_type;
    h.expr_width = hook_expr_width;
    h.dump_hir = hir_dump_typed;
    sema_set_hooks(s, &h);
}

const SemaPlugin typeck_plugin = { "typeck", typeck_install };
