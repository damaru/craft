#include "sema/unit_int.h"

#include <stdlib.h>

#include "base/codes.h"
#include "base/diag.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/typeck.h"

/* M3b B28: the unit check driver and the typeck plugin.
 *
 * The plugin creates the one TyCtx/Tc pair of a Sema through tc_for_sema and
 * records the TyCtx -> Sema link that sema_check_unit needs (its signature
 * takes the TyCtx, not the Sema).  It also installs the re-entrant item_type
 * and expr_width hooks; both may run while M2 is still in pass 1.
 *
 * sema_check_unit walks the items in declaration order.  Item types are
 * demanded through M2's demand (NEED_TYPE), so aliases, fields, signatures,
 * globals and constants are typed on demand and cycles stay M2's E606.  A
 * generic item is handed to TcGenHooks.check_item by tc_item_type and its
 * body is not checked here.  Every non-generic fn/method body then goes
 * through tc_check_fn_body, and the unit is zonked and verified. */

typedef struct TcxSema {
    TyCtx *tctx;
    Sema *sema;
} TcxSema;

static TcxSema *reg;
static size_t nreg, capreg;

static void reg_put(TyCtx *tctx, Sema *sema) {
    for (size_t i = 0; i < nreg; i++)
        if (reg[i].tctx == tctx) {
            reg[i].sema = sema;
            return;
        }
    if (nreg == capreg) {
        size_t cap = capreg ? capreg * 2 : 4;
        TcxSema *v = xrealloc(reg, cap * sizeof *v);

        reg = v;
        capreg = cap;
    }
    reg[nreg].tctx = tctx;
    reg[nreg].sema = sema;
    nreg++;
}

static Sema *reg_get(TyCtx *tctx) {
    for (size_t i = 0; i < nreg; i++)
        if (reg[i].tctx == tctx)
            return reg[i].sema;
    return NULL;
}

struct Tc *tc_for_tyctx(TyCtx *tctx) {
    Sema *s = reg_get(tctx);

    return s ? tc_for_sema(s) : NULL;
}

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
    const HirDefs *ps = NULL;

    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:  ps = &d->as.agg.gen.params; break;
    case DK_ENUM:   ps = &d->as.en.gen.params; break;
    case DK_ALIAS:  ps = &d->as.alias.gen.params; break;
    case DK_FN:
    case DK_CTFN:
    case DK_METHOD:
    case DK_FOREIGN_FN: ps = &d->as.fn.gen.params; break;
    default: return false;
    }
    return ps && ps->n > 0;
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
    case DK_FOREIGN_FN: (void)sig_of(tc, d); break;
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
        if (d->unit && d->unit->test_mode)
            tc_item_test(tc, d);
        return;
    }

    if (tc->sema) {
        if (demand(tc->sema, d, NEED_TYPE, d->pos) != 0)
            return;
    } else {
        item_direct(tc, d);
    }

    if (!body_item(d) || !d->as.fn.body)
        return;
    if (item_generic(d) && !tc_genv(tc))
        return;                       /* M4's check_item owns the body */
    tc_check_fn_body(tc, d);
}

int sema_check_unit(HirUnit *u, TyCtx *tctx, Diags *d, Interner *names,
                    const WellKnown *wk, const CtHost *ct) {
    Tc *tc;
    bool own = false;
    Diags *d0;
    Interner *n0;
    HirUnit *u0;
    const WellKnown *wk0;
    const CtHost *ct0;
    size_t before;
    int errors;

    if (!u || !tctx)
        return 0;

    tc = tc_for_tyctx(tctx);
    if (!tc) {
        tc = tc_new(NULL, tctx, names, d);
        own = true;
    }
    if (!tc)
        return 0;

    d0 = tc->diags;
    n0 = tc->names;
    u0 = tc->unit;
    wk0 = tc->wk;
    ct0 = tc->ct;
    tc->diags = d;
    tc->names = names;
    tc->unit = u;
    if (wk)
        tc->wk = wk;
    if (ct)
        tc->ct = ct;

    before = d ? diags_count(d, SEV_ERROR) : (size_t)tc->errors;

    for (uint32_t i = 0; i < u->items.n; i++)
        check_one(tc, u->items.v[i]);

    hir_zonk(tctx, u);
    hir_verify_core(u, d);

    errors = d ? (int)(diags_count(d, SEV_ERROR) - before) : tc->errors;

    tc->diags = d0;
    tc->names = n0;
    tc->unit = u0;
    tc->wk = wk0;
    tc->ct = ct0;
    if (own)
        tc_free(tc);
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
    reg_put(tc->tctx, s);

    h = (SemaHooks){ 0 };
    h.item_type = tc_item_type;
    h.expr_width = hook_expr_width;
    sema_set_hooks(s, &h);
}

const SemaPlugin typeck_plugin = { "typeck", typeck_install };
