#include "sema/tc.h"
#include "sema/tc_chain.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"

/* M3b B21: variant construction (language.md §4.3b, Q126, Q200).
   `Shape.Circle(1.0)`, `Shape.Empty`, `Option.Some(x)`, `None` and the other
   unqualified prelude variants all reach the typer as a call (HX_CALL) or a
   path (HX_DEF/HX_QUAL) whose resolved def is a DK_VARIANT.  The construction
   becomes an HK_VARIANT node carrying the enum declaration and the variant
   index (plan §"Typed HIR").  A payload whose type is `void` after
   substitution has no value and no storage, so it consumes no argument. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool void_ty(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

/* The enum type the construction produces: the expected type when it already
   names this enum, otherwise a fresh application (variables for the type
   parameters) unified with the expected type. */
static const Type *enum_ty(Tc *tc, const HirDef *en, Pos at, const Expect *ex) {
    const Type *want = (ex && ex->ty) ? ty_prune(ex->ty) : NULL;
    const HirDefs *ps = &en->as.en.gen.params;
    const Type **ts = NULL;
    const Region **rs = NULL;
    const ConstTerm **cs = NULL;
    const Type *inst;
    uint32_t nt = 0, nr = 0, nc = 0;
    Arena *ar;

    if (want && has_err(want))
        return NULL;
    if (want && want->kind == TY_ADT) {
        const HirDef *wd = want->decl;

        if (wd == en || (wd && en && wd->ast == en->ast && wd->name == en->name))
            return want;
    }

    ar = tyctx_arena(tc->tctx);
    for (uint32_t i = 0; i < ps->n; i++) {
        if (ps->v[i]->kind == DK_LPARAM)
            nr++;
        else if (ps->v[i]->kind == DK_CPARAM)
            nc++;
        else
            nt++;
    }
    if (nt)
        ts = arena_alloc(ar, nt * sizeof *ts);
    if (nr)
        rs = arena_alloc(ar, nr * sizeof *rs);
    if (nc)
        cs = arena_alloc(ar, nc * sizeof *cs);
    nt = nr = nc = 0;
    for (uint32_t i = 0; i < ps->n; i++) {
        switch (ps->v[i]->kind) {
        case DK_LPARAM:
            rs[nr++] = region_elided(tc->tctx);
            break;
        case DK_CPARAM:
            cs[nc++] = cterm_val(tc->tctx, 0);
            break;
        default:
            ts[nt++] = tc->infer
                ? infer_fresh(tc->infer, VK_GENERAL, at, false)
                : ty_var(tc->tctx, VK_GENERAL, at, false);
            break;
        }
    }
    inst = ty_adt(tc->tctx, en, ts, nt, rs, nr, cs, nc);
    if (want && !tc->infer) {
        char have[192], need[192];

        if (want->shape == inst->shape)
            return inst;
        ty_str_buf(tc->tctx, inst, have, sizeof have);
        ty_str_buf(tc->tctx, want, need, sizeof need);
        return tc_err(tc, at, E_300,
                      "variant construction yields '%s', expected '%s'",
                      have, need);
    }
    if (want) {
        if (!tc_unify(tc, inst, want,
                      (InferOrigin){ at, "variant construction" }))
            return NULL;
        inst = ty_prune(want);
    }
    return inst;
}

static const Type *payload_ty(Tc *tc, const Type *inst, const HirTy *ht) {
    const Type *raw = ht ? ht->ty : NULL;
    TySubst sub;

    if (!raw)
        return NULL;
    if (!inst || inst->kind != TY_ADT)
        return raw;
    memset(&sub, 0, sizeof sub);
    sub.types = inst->kids;
    sub.ntypes = inst->n;
    sub.rgs = inst->rgs;
    sub.nrgs = inst->nrg;
    sub.consts = inst->cargs;
    sub.nconsts = inst->nct;
    return ty_subst(tc->tctx, raw, &sub);
}

static uint32_t variant_index(const HirDef *en, const HirDef *v) {
    uint32_t i;

    for (i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] == v)
            return i;
    for (i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] && v && en->as.en.variants.v[i]->name == v->name)
            return i;
    return 0;
}

/* No hir_mk_variant builder exists in hir_core.h; the HK_VARIANT node is
   built here directly, as B21 allows. */
static void emit_variant(Tc *tc, HirExpr *e, const HirDef *en, const HirDef *v,
                         uint32_t idx, HirExprs args, const Type *ty) {
    HirCore *c = arena_alloc(tyctx_arena(tc->tctx), sizeof *c);

    memset(c, 0, sizeof *c);
    e->kind = HK_VARIANT;
    e->a = NULL;
    e->b = NULL;
    e->c = NULL;
    e->def = NULL;
    e->name = v->name;
    e->list = args;
    e->ty = ty;
    c->kind = HK_VARIANT;
    c->u.variant.decl = en;
    c->u.variant.variant = idx;
    e->ext = c;
}

static void type_args(Tc *tc, HirExprs args) {
    for (uint32_t i = 0; i < args.n; i++)
        if (args.v[i])
            (void)check_expr(tc, args.v[i], NULL);
}

const Type *check_variant(Tc *tc, HirExpr *e, const Expect *ex) {
    const HirDef *v = NULL, *en;
    const Type *inst;
    const Type **slots = NULL;
    HirExprs args;
    const char *vn;
    uint32_t ntotal, nfields = 0;

    if (!tc || !e)
        return NULL;
    if (e->kind == HK_VARIANT)
        return e->ty ? e->ty : (e->ty = ty_err(tc->tctx));

    if (e->kind == HX_CALL) {
        if (!e->a) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_399, "variant call has no callee");
        }
        v = e->a->def;
        args = e->list;
    } else if (e->kind == HX_DEF || e->kind == HX_QUAL) {
        v = e->def;
        memset(&args, 0, sizeof args);
    } else {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_308,
                      "this expression is not a variant construction");
    }

    if (!v || v->kind != DK_VARIANT) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_308,
                      "this expression is not a variant construction");
    }
    en = genh_canon_def(v->parent);
    if (!en || en->kind != DK_ENUM) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399,
                      "variant '%s' has no enclosing enum declaration",
                      tyctx_sym_str(tc->tctx, v->name));
    }
    vn = tyctx_sym_str(tc->tctx, v->name);
    if (v->parent != en) {
        uint32_t vi;

        for (vi = 0; vi < en->as.en.variants.n; vi++)
            if (en->as.en.variants.v[vi] &&
                en->as.en.variants.v[vi]->name == v->name) {
                v = en->as.en.variants.v[vi];
                break;
            }
    }

    if (!en->ty)
        (void)tc_item_enum(tc, (HirDef *)en);
    if (!en->ty || has_err(en->ty)) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    inst = enum_ty(tc, en, e->pos, ex);
    if (!inst || has_err(inst)) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    ntotal = v->as.variant.payload.n;
    if (ntotal)
        slots = arena_alloc(tyctx_arena(tc->tctx), ntotal * sizeof *slots);
    for (uint32_t k = 0; k < ntotal; k++) {
        const Type *t = payload_ty(tc, inst, v->as.variant.payload.v[k]);

        if (!t) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, v->pos, E_399,
                          "payload type %u of variant '%s' is not resolved",
                          k, vn);
        }
        if (!void_ty(t))
            slots[nfields++] = t;
    }

    /* Q205 unit handling: `Ok(())` writes the empty unit value for a `void`
       payload, equivalent to the canonical `Ok()`.  When all raw payload
       positions are supplied, a void slot may carry `()` and is dropped from
       the compact argument list. */
    if (args.n == ntotal && nfields < ntotal) {
        HirExpr **out = arena_alloc(tyctx_arena(tc->tctx),
                                    (args.n ? args.n : 1) * sizeof *out);
        uint32_t m = 0, k;

        for (k = 0; k < ntotal; k++) {
            const Type *pt = payload_ty(tc, inst, v->as.variant.payload.v[k]);
            HirExpr *el = args.v[k];

            if (pt && void_ty(pt)) {
                if (el && el->kind == HX_TUPLE && el->list.n == 0) {
                    (void)check_expr(tc, el, NULL);
                    continue;
                }
                type_args(tc, args);
                e->ty = ty_err(tc->tctx);
                return tc_err(tc, el ? el->pos : e->pos, E_319,
                              "variant '%s' has a 'void' payload; it takes no value for it",
                              vn);
            }
            if (m < args.n)
                out[m++] = el;
        }
        args.v = out;
        args.n = m;
    }

    emit_variant(tc, e, en, v, variant_index(en, v), args, inst);

    if (args.n != nfields) {
        if (args.n > nfields && nfields < ntotal && args.n <= ntotal) {
            HirExpr *extra = args.v[nfields];

            type_args(tc, args);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, extra ? extra->pos : e->pos, E_319,
                          "variant '%s' has a 'void' payload; it takes no value for it",
                          vn);
        }
        type_args(tc, args);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300,
                      "variant '%s' expects %u payload value%s, found %u",
                      vn, (unsigned)nfields, nfields == 1 ? "" : "s",
                      (unsigned)args.n);
    }

    for (uint32_t i = 0; i < args.n; i++) {
        if (!args.v[i])
            continue;
        (void)tc_coerce(tc, args.v[i], slots[i]);
        if (has_err(args.v[i]->ty)) {
            e->ty = ty_err(tc->tctx);
            return e->ty;
        }
    }

    e->ty = inst;
    return inst;
}
