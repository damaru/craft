#include "sema/tc.h"
#include <stdarg.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "ct/ct.h"
#include "sema/adt_host.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/traits.h"

/* item types. One TyCtx/Tc per Sema; the item_type hook and the
   unit checker created by share it through tc_for_sema. Cycles are the resolver's
   demand mechanism: this file never tracks recursion itself. */

typedef struct ItemSema {
    Sema *s;
    Tc *tc;
    WellKnown wk;
    CtHost ct;
    bool wk_filled;
} ItemSema;

/* One row per Sema, held by pointer: the TyCtx/Tc pair caches addresses into
   its own row (`tc->ct` is &row->ct, `tc->wk` is &row->wk), so growing the
   index or compacting it after a release must not move a row. */
static ItemSema **table;
static size_t ntable, captable;

static bool ct_eval(void *self, const void *e, uint64_t *out) {
    Sema *s = self;

    if (!s || !s->hooks.eval_len || !out)
        return false;
    return s->hooks.eval_len(s, e, out) == 0;
}

static ItemSema *state_find(Sema *s) {
    for (size_t i = 0; i < ntable; i++)
        if (table[i]->s == s)
            return table[i];
    return NULL;
}

static ItemSema *state_of(Tc *tc) {
    if (!tc)
        return NULL;
    return state_find(tc->sema);
}

Tc *tc_for_sema(Sema *s) {
    ItemSema *st;
    TyCtx *tctx;

    if (!s)
        return NULL;
    st = state_find(s);
    if (st)
        return st->tc;
    if (ntable == captable) {
        size_t cap = captable ? captable * 2 : 4;

        table = xrealloc(table, cap * sizeof *table);
        captable = cap;
    }
    st = xcalloc(1, sizeof *st);
    table[ntable++] = st;
    st->s = s;
    tctx = tyctx_new(s->arena, s->in);
    tyctx_set_host(tctx, adt_host(tctx));
    st->tc = tc_new(s, tctx, s->in, s->diags);
    st->ct.self = s;
    st->ct.eval_u64 = ct_eval;
    st->tc->ct = &st->ct;
    return st->tc;
}

static void ensure_wk(Tc *tc) {
    ItemSema *st;

    if (!tc || tc->wk)
        return;
    st = state_of(tc);
    if (!st || st->wk_filled)
        return;
    if (!tc->sema || !tc->sema->prelude || tc->sema->prelude->n == 0)
        return;
    prelude_wk_fill(tc->sema, &st->wk);
    st->wk_filled = true;
    tc->wk = &st->wk;
}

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

/* The declaration's own type: its parameters as arguments, in kind order. */
static const Type *decl_ty(Tc *tc, HirDef *it) {
    const HirDefs *ps = gens_of(it);
    uint32_t nt = 0, nr = 0, nc = 0;
    const Type **ts = NULL;
    const Region **rs = NULL;
    const ConstTerm **cs = NULL;
    Arena *a = tyctx_arena(tc->tctx);

    if (ps && ps->n) {
        ts = arena_alloc(a, ps->n * sizeof *ts);
        rs = arena_alloc(a, ps->n * sizeof *rs);
        cs = arena_alloc(a, ps->n * sizeof *cs);
        for (uint32_t i = 0; i < ps->n; i++) {
            HirDef *p = ps->v[i];

            switch (p->kind) {
            case DK_TPARAM:
                ts[nt++] = ty_param(tc->tctx, p, ty_param_index(tc, p, DK_TPARAM));
                break;
            case DK_LPARAM:
                rs[nr++] = region_named(tc->tctx, p->name,
                                        ty_param_index(tc, p, DK_LPARAM));
                break;
            case DK_CPARAM:
                cs[nc++] = cterm_param(tc->tctx, p,
                                       ty_param_index(tc, p, DK_CPARAM));
                break;
            default:
                break;
            }
        }
    }
    return ty_adt(tc->tctx, it, ts, nt, rs, nr, cs, nc);
}

static const Type *err_item(Tc *tc, HirDef *it, unsigned code, const char *fmt, ...) {
    char buf[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    it->ty = tc_err(tc, it->pos, code, "%s", buf);
    return it->ty;
}

static void field_ty(Tc *tc, HirDef *f) {
    const Type *t;

    if (!f || f->kind != DK_FIELD || !f->as.field.ty)
        return;
    t = ty_elab(tc, f->as.field.ty, TYOF_FIELD);
    if (!f->ty)
        f->ty = t;
    if (t && t->kind == TY_PRIM && t->prim == P_VOID)
        (void)tc_err(tc, f->pos, E_319, "field '%s' has type 'void'",
                     tyctx_sym_str(tc->tctx, f->name));
}

static const Type *agg_ty(Tc *tc, HirDef *it) {
    const Type *t = decl_ty(tc, it);

    it->ty = t;
    for (uint32_t i = 0; i < it->as.agg.fields.n; i++)
        field_ty(tc, it->as.agg.fields.v[i]);
    /* Generic defaults are checked at each instantiation, where the type
       parameters are concrete; the declaration-time checker still holds
       unresolved TY_PARAM arguments in a type and would reject `Vec.new()`
       against `Vec(T)` (defaults may instantiate differently per T). */
    if (!it->as.agg.gen.params.n) {
        for (uint32_t i = 0; i < it->as.agg.fields.n; i++) {
            HirDef *f = it->as.agg.fields.v[i];

            if (!f || !f->as.field.default_expr)
                continue;
            Expect fex;
            HirExpr *d = hir_expr_clone(tc->sema, f->as.field.default_expr);

            fex.ty = f->ty;
            fex.cx = CX_VALUE;
            (void)check_expr(tc, d, &fex);
            if (f->ty && d->ty && !(d->ty->flags & TF_HAS_ERR))
                (void)tc_coerce(tc, d, f->ty);
        }
    }
    return t;
}

static bool method_of(const HirDef *m, const HirDef *it) {
    if (!m || m->kind != DK_METHOD)
        return false;
    if (m->as.fn.self_ty)
        return m->as.fn.self_ty == it;
    return m->ast && m->ast->kind == NK_FN && m->ast->a &&
           m->ast->a->kind == NK_TYPE_HEAD && m->ast->a->name == it->name;
}

static void check_method_clash(Tc *tc, HirDef *it) {
    HirUnit *u = it->unit;
    const char *tn = tyctx_sym_str(tc->tctx, it->name);

    if (!u || !it->as.agg.fields.n)
        return;
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *m = u->items.v[i];

        if (!method_of(m, it))
            continue;
        for (uint32_t k = 0; k < it->as.agg.fields.n; k++) {
            HirDef *f = it->as.agg.fields.v[k];

            if (f && f->name == m->name)
                (void)tc_err(tc, m->pos, E_300,
                             "method '%s' has the same name as field '%s' of '%s'",
                             tyctx_sym_str(tc->tctx, m->name),
                             tyctx_sym_str(tc->tctx, f->name), tn);
        }
    }
}

const Type *tc_item_struct(Tc *tc, HirDef *it) {
    HirUnit *u0;
    const Type *t;

    if (!tc || !it)
        return NULL;
    it = (HirDef *)genh_canon_def(it);
    if (it->ty)
        return it->ty;
    u0 = tc->unit;
    tc->unit = it->unit;
    t = agg_ty(tc, it);
    check_method_clash(tc, it);
    lifetime_use_check(tc, it);
    tc->unit = u0;
    return t;
}

const Type *tc_item_union(Tc *tc, HirDef *it) {
    HirUnit *u0;

    if (!tc || !it)
        return NULL;
    it = (HirDef *)genh_canon_def(it);
    if (it->ty)
        return it->ty;
    u0 = tc->unit;
    tc->unit = it->unit;
    (void)agg_ty(tc, it);
    check_method_clash(tc, it);
    tc->unit = u0;
    return it->ty;
}

/* sema/ty_elab.c: is this type expression being elaborated right now? See
   the cycle guard there. */
bool ty_elab_in_progress(const HirTy *ht);

/* Every variant payload carries its own HirTy; its type is elaborated lazily
   and cached, so this is cheap to repeat. It must also run when the enum's
   Type already exists, because a type use may have built that Type before the
   declaration's own pass visited the payloads. A payload already on the
   elaboration path is skipped (ST-H3): an enum that names itself here has
   re-entered its own payload pass, and the payload it named is being computed
   by the frame that asked. */
static void enum_payloads_elab(Tc *tc, HirDef *it) {
    for (uint32_t i = 0; i < it->as.en.variants.n; i++) {
        HirDef *v = it->as.en.variants.v[i];

        for (uint32_t k = 0; v && k < v->as.variant.payload.n; k++) {
            HirTy *p = v->as.variant.payload.v[k];

            if (p && !p->ty && !ty_elab_in_progress(p))
                (void)ty_elab(tc, p, TYOF_LOCAL);
        }
    }
}

const Type *tc_item_enum(Tc *tc, HirDef *it) {
    HirUnit *u0;
    const Type *t;

    if (!tc || !it)
        return NULL;
    it = (HirDef *)genh_canon_def(it);
    u0 = tc->unit;
    tc->unit = it->unit;
    if (it->ty) {
        enum_payloads_elab(tc, it);
        tc->unit = u0;
        return it->ty;
    }
    t = decl_ty(tc, it);
    it->ty = t;
    if (it->as.en.underlying)
        (void)ty_elab(tc, it->as.en.underlying, TYOF_LOCAL);
    enum_payloads_elab(tc, it);
    enum_check_decl(tc, it);
    lifetime_use_check(tc, it);
    tc->unit = u0;
    return t;
}

const Type *tc_item_alias(Tc *tc, HirDef *it) {
    HirUnit *u0;
    const Type *t;

    if (!tc || !it)
        return NULL;
    it = (HirDef *)genh_canon_def(it);
    if (it->ty)
        return it->ty;
    if (!it->as.alias.target)
        return err_item(tc, it, E_300, "alias '%s' has no target type",
                        tyctx_sym_str(tc->tctx, it->name));
    u0 = tc->unit;
    tc->unit = it->unit;
    t = ty_elab(tc, it->as.alias.target,
                (it->flags & DF_PUB) ? TYOF_PUB : TYOF_LOCAL);
    it->ty = t;
    tc->unit = u0;
    return t;
}

/* Whether typeck can type this initialiser on its own. The CT stage handles the
   rest (`T.max_value`, `eval(x)`, calls into `comptime fn`, sizeof in CT positions),
   and re-checking those here would report E308/E300 against constructs the
   typer has no rule for. */
static bool m3_typeable(const HirExpr *e) {
    uint32_t i;

    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT: case HX_FLOAT: case HX_STR: case HX_CHAR:
    case HX_BOOL: case HX_DURATION: case HX_NULL:
        return true;
    case HX_UNARY:
        return m3_typeable(e->a);
    case HX_BINARY:
        return m3_typeable(e->a) && m3_typeable(e->b);
    case HX_CAST:
        return m3_typeable(e->a);
    case HX_LOCAL: case HX_DEF: case HX_QUAL:
        return true;
    /* an aggregate literal is typeable when every element is.
       Leaving HX_ARRAY/HX_TUPLE/HX_STRUCTLIT out made const_ty skip
       init_check after the CT stage had stored a folded aggregate value (the
       condition is `!cval || m3_typeable(init)`), so the initialiser kept no
       types on its nodes and lowering refused it with E600-slice HX_ARRAY, while an untyped struct literal reached lowering with no
       declaration. The type head of a struct literal is a type
       name, not a value, so only its field values are checked. */
    case HX_ARRAY:
    case HX_TUPLE:
        for (i = 0; i < e->list.n; i++)
            if (!m3_typeable(e->list.v[i]))
                return false;
        return true;
    case HX_STRUCTLIT:
        for (i = 0; i < e->list.n; i++)
            if (!m3_typeable(e->list.v[i]))
                return false;
        return true;
    /* sizeof/alignof are typed by check_sizeof/check_alignof, which
       also elaborates the type operand; a const initialised from one must be
       typed here so its tyarg carries the resolved Type at lowering. */
    case HX_SIZEOF:
    case HX_ALIGNOF:
        return true;
    default:
        return false;
    }
}

static void init_check(Tc *tc, HirDef *it, const Type *want) {
    HirExpr *e = it->as.cnst.init;

    if (!e)
        return;
    if (want) {
        Expect ex;

        ex.ty = want;
        ex.cx = CX_VALUE;
        (void)check_expr(tc, e, &ex);
        /* The expectation is a hint to the checker; the initialiser must
           actually have that type. */
        if (e->ty && e->ty->kind != TY_ERR && !(e->ty->flags & TF_HAS_ERR) &&
            want->kind != TY_ERR && !(want->flags & TF_HAS_ERR))
            (void)tc_coerce(tc, e, want);
    } else {
        (void)check_expr(tc, e, NULL);
        it->ty = e->ty;
    }
}

static const Type *const_ty(Tc *tc, HirDef *it) {
    const char *kind = it->kind == DK_VAR ? "global" : "constant";
    const Type *t = NULL;
    bool ty_bad = false;

    if (it->ty)
        return it->ty;
    if (it->as.cnst.ty) {
        size_t before = tc->diags ? diags_count(tc->diags, SEV_ERROR) : 0;

        t = ty_elab(tc, it->as.cnst.ty,
                    (it->flags & DF_PUB) ? TYOF_PUB : TYOF_LOCAL);
        /* a declared type that just failed (an array bound that
           was not a compile-time constant, say) can leave `t` holding the
           bound's own type; typing the initialiser against that would add a
           second, misleading "array literal cannot initialize" error. */
        if (tc->diags && diags_count(tc->diags, SEV_ERROR) > before)
            ty_bad = true;
    }
    if (!it->as.cnst.init && !t)
        return err_item(tc, it, E_300, "%s '%s' has no type", kind,
                        tyctx_sym_str(tc->tctx, it->name));
    if (t) {
        it->ty = t;
        /* The initialiser is typed against the declared type whenever typeck can
           type it: the CT stage's value alone does not prove the written
           expression has that type, so `const N: i32 = true;` must be E300 and
           `const N: u8 = 300;` must be E313. CT-only forms (calls, member
           access on a type, sizeof) stay the CT stage's business. */
        if ((it->flags & DF_CINCLUDE) && it->as.cnst.cval) {
            /* cinclude macro constants are already range-checked against the
               target C ABI widths in cmacro.c; do not re-check against C99
               minimum ranges for c_int/c_uint/c_long. */
            if (it->as.cnst.init)
                it->as.cnst.init->ty = t;
        } else if ((!it->as.cnst.cval ||
                    (!ty_bad && m3_typeable(it->as.cnst.init))) &&
                   !ct_is_conc_const_ctor_init(it->as.cnst.init))
            init_check(tc, it, t);
        /* A CT-only initialiser is left entirely to the CT stage: typing it
           here reports E308 on `u8.max_value` and E300 on `eval(x)`, which
           are legal compile-time forms the typer has no rule for. */
        if (!it->as.cnst.init) {
            bool provided = it->unit && it->unit->provided;

            if (!(provided && it->kind == DK_CONST) && !(it->flags & DF_FOREIGN)) {
                char what[256];

                snprintf(what, sizeof what, "%s '%s'", kind,
                         tyctx_sym_str(tc->tctx, it->name));
                (void)tc_require_zeroable(tc, t, it->pos, what);
            }
        }
        return t;
    }
    init_check(tc, it, NULL);
    if (!it->ty)
        return err_item(tc, it, E_300, "%s '%s' has no type", kind,
                        tyctx_sym_str(tc->tctx, it->name));
    return it->ty;
}

const Type *tc_item_const(Tc *tc, HirDef *it) {
    HirUnit *u0;
    const Type *t;

    if (!tc || !it)
        return NULL;
    if (it->kind != DK_CONST)
        return it->ty;
    if (it->ty)
        return it->ty;
    u0 = tc->unit;
    tc->unit = it->unit;
    t = const_ty(tc, it);
    tc->unit = u0;
    return t;
}

const Type *tc_item_var(Tc *tc, HirDef *it) {
    HirUnit *u0;
    const Type *t;

    if (!tc || !it)
        return NULL;
    if (it->kind != DK_VAR)
        return it->ty;
    if (it->ty)
        return it->ty;
    u0 = tc->unit;
    tc->unit = it->unit;
    t = const_ty(tc, it);
    tc->unit = u0;
    return t;
}

void tc_item_test(Tc *tc, HirDef *it) {
    if (!tc || !it)
        return;
    if (!it->ty)
        it->ty = ty_fn(tc->tctx, NULL, 0, ty_prim(tc->tctx, P_VOID), 0);
}

static bool fn_kind(DefKind k) {
    return k == DK_FN || k == DK_CTFN || k == DK_METHOD || k == DK_FOREIGN_FN;
}

static const Type *item_run(Tc *tc, HirDef *it) {
    switch (it->kind) {
    case DK_STRUCT: return tc_item_struct(tc, it);
    case DK_UNION:  return tc_item_union(tc, it);
    case DK_ENUM:   return tc_item_enum(tc, it);
    case DK_ALIAS:  return tc_item_alias(tc, it);
    case DK_CONST:  return tc_item_const(tc, it);
    case DK_VAR:    return tc_item_var(tc, it);
    case DK_FOREIGN_TYPE:
        it = (HirDef *)genh_canon_def(it);
        if (!it->ty)
            it->ty = decl_ty(tc, it);
        return it->ty;
    default:
        if (fn_kind(it->kind))
            return sema_sig_of(tc, it);
        return it->ty;
    }
}

int tc_item_type(Sema *s, HirDef *it) {
    Tc *tc = tc_for_sema(s);
    int before;
    bool fresh;

    if (!tc || !it)
        return 0;
    it = (HirDef *)genh_canon_def(it);
    if (it->kind == DK_TEST) {
        if (it->unit && it->unit->test_mode)
            tc_item_test(tc, it);
        return 0;
    }
    fresh = it->ty == NULL;
    ensure_wk(tc);
    before = tc->errors;
    if (fresh)
        (void)item_run(tc, it);
    /* MD-1: a generic item referenced from an earlier body already has its
       signature (`it->ty`) filled by sema_sig_of, so the item-type pass is not
       fresh when it reaches it; the generics hook still owns checking its
       body once. A demand retry re-enters item_type for the same item, so
       skip the hook when this item already went through it here. */
    if (hir_def_is_generic(it) && tc->gen && tc->gen->check_item &&
        !it->item_body_checked) {
        it->item_body_checked = true;
        (void)tc->gen->check_item(tc->gen->self, tc, it);
    }
    return tc->errors > before ? 1 : 0;
}

/* Release the one TyCtx/Tc pair of a Sema when the Sema is freed. */
void tc_release_sema(Sema *s) {
    for (size_t i = 0; i < ntable; i++)
        if (table[i]->s == s) {
            ItemSema *st = table[i];
            TyCtx *tctx = st->tc ? st->tc->tctx : NULL;

            tc_free(st->tc);
            tyctx_free(tctx);
            free(st);
            table[i] = table[--ntable];
            table[ntable] = NULL;
            if (ntable == 0) {
                free(table);
                table = NULL;
                captable = 0;
            }
            return;
        }
}
