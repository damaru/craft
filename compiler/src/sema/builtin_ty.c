#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "lower/layout.h"
#include "sema/closure.h"
#include "sema/hir_core.h"
#include "sema/sema.h"

/* typeck C14: the type-level builtins. `sizeof` and `alignof` are language
   forms (§7.1), reached through the HX_SIZEOF/HX_ALIGNOF rows in stub_c.c;
   the plain-enum associated function E.from_int (§4.3b, Q127) is recognised
   by check_call and typed here because every plain enum carries it
   implicitly, without a declaration to resolve.

   Both forms have type usize. There is no constant value to record: the typeck
   type layer only types the expression, and the compile-time evaluator (sema/generics
   for a top-level const, lower for an array length) owns the value. The layout
   model is nevertheless consulted so a type whose size cannot be decided is
   not silently accepted as a compile-time-only type.

   gc.* is not handled here: `gc` is a builtin type constructor, and Q166
   associated-function resolution (a type name in value position, then the
   member of the constructor) does not exist in typeck. A call `gc.new(x)` stops
   at the resolver with E200 before any builtin rule is reached; see the typeck
   C14 report. */

#define CT_DEPTH_MAX 32

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

/* A compile-time-only type (§3.2): `type`, `token`, `prop`, or an aggregate
   holding one at any depth. Only `token` is a declaration in the current
   prelude; DF_COMPTIME_ONLY lets a later producer mark other names. */
/* True for the compiler-provided std/meta declaration of a name, never for a
 * user declaration that happens to have the same spelling. */
static bool std_meta_def(const HirDef *d) {
    const Module *m;
    const char *real, *rel;
    const char *tail = "/std/meta.craft";
    size_t tl = strlen(tail);

    if (!d || d->kind != DK_STRUCT || !d->unit || !(m = d->unit->mod))
        return false;
    real = m->real ? m->real : "";
    rel = m->rel ? m->rel : "";
    if (strlen(real) >= tl && strcmp(real + strlen(real) - tl, tail) == 0)
        return true;
    if (strcmp(rel, "std/meta.craft") == 0)
        return true;
    return strlen(rel) >= tl && strcmp(rel + strlen(rel) - tl, tail) == 0;
}
static bool ct_only(Tc *tc, const Type *t, uint32_t depth) {
    const TyHost *h;
    const HirDef *d;

    t = ty_prune(t);
    if (!t || depth > CT_DEPTH_MAX || has_err(t))
        return false;
    switch (t->kind) {
    case TY_ARRAY:
        return ct_only(tc, t->elem, depth + 1);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (ct_only(tc, t->kids[i], depth + 1))
                return true;
        return false;
    case TY_ADT:
        d = t->decl;
        if (!d)
            return false;
        if (d->flags & DF_COMPTIME_ONLY)
            return true;
        if (d->kind == DK_STRUCT) {
            const char *n = tyctx_sym_str(tc->tctx, d->name);

            if (n && (strcmp(n, "token") == 0 || strcmp(n, "prop") == 0 ||
                      strcmp(n, "type") == 0)) return true;
            if (n && strcmp(n, "Tokens") == 0 && std_meta_def(d))
                return true;
        }
        h = tyctx_host(tc->tctx);
        if (!h)
            return false;
        if (h->nfields && h->field) {
            uint32_t k = h->nfields(h->self, t);

            for (uint32_t i = 0; i < k; i++) {
                const Type *f = h->field(h->self, t, i);

                if (f && ct_only(tc, f, depth + 1))
                    return true;
            }
        }
        if (d->kind == DK_ENUM && h->nvariants && h->variant_nfields &&
            h->variant_field) {
            uint32_t k = h->nvariants(h->self, d);

            for (uint32_t v = 0; v < k; v++) {
                uint32_t n = h->variant_nfields(h->self, t, v);

                for (uint32_t i = 0; i < n; i++)
                    if (ct_only(tc, h->variant_field(h->self, t, v, i),
                                depth + 1))
                        return true;
            }
        }
        return false;
    default:
        return false;
    }
}

/* Size and alignment through LayoutTypeOps and the target's layout
   model. The value is not stored on the HIR; this only tells the caller
   whether typeck can decide the type's layout at all. */
static bool layout_of(Tc *tc, const Type *t, uint64_t *size, uint64_t *align) {
    const LayoutTypeOps *ops;
    LayoutModel m;
    Layout out;

    if (!tc->sema || !tc->sema->opts.tcfg)
        return false;
    layout_model_from(tc->sema->opts.tcfg, &m);
    ops = tc_layout_ops(tc->tctx);
    if (!layout_type(&m, ops, t, tyctx_arena(tc->tctx), &out))
        return false;
    if (size)
        *size = out.size;
    if (align)
        *align = out.align;
    return true;
}

static const Type *check_szof(Tc *tc, HirExpr *e, bool align) {
    const char *form = align ? "alignof" : "sizeof";
    const Type *t;
    uint64_t size = 0, alignv = 0;

    if (!e->tyarg) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300, "%s needs a type argument", form);
    }
    t = ty_elab(tc, e->tyarg, TYOF_LOCAL);
    if (!t || has_err(t)) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    if (ct_only(tc, t, 0)) {
        char ts[192];

        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_608,
                      "%s of the compile-time-only type '%s'", form, ts);
    }
    (void)layout_of(tc, t, &size, &alignv);
    (void)size;
    (void)alignv;
    e->ty = ty_prim(tc->tctx, P_USIZE);
    return e->ty;
}

const Type *check_sizeof(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    return check_szof(tc, e, false);
}

const Type *check_alignof(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    return check_szof(tc, e, true);
}

/* ---- plain-enum from_int (Q127) ---- */

static bool plain_enum(const HirDef *en) {
    if (!en || en->kind != DK_ENUM)
        return false;
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        const HirDef *v = en->as.en.variants.v[i];

        if (v && v->as.variant.payload.n)
            return false;
    }
    return true;
}

static const Type *mk_option(Tc *tc, const Type *t) {
    const Type *args[1];

    if (!tc->wk || !tc->wk->option)
        return NULL;
    args[0] = t;
    return ty_adt(tc->tctx, tc->wk->option, args, 1, NULL, 0, NULL, 0);
}

/* Type every argument on an error path: the verifier aborts on a reachable
   expression that carries no type. */
static void type_args(Tc *tc, HirExpr *call) {
    for (uint32_t i = 0; call && i < call->list.n; i++) {
        HirExpr *a = call->list.v[i];

        if (!a || a->ty)
            continue;
        if (a->kind == HX_TYPE && a->tyarg)
            a->ty = ty_elab(tc, a->tyarg, TYOF_LOCAL);
        else
            (void)check_expr(tc, a, NULL);
        if (!a->ty)
            a->ty = ty_err(tc->tctx);
    }
}

static bool int_value_type(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_PRIM)
        return ty_is_int(t);
    return t->kind == TY_VAR && t->var && t->var->vk == VK_INT;
}

/* `E.from_int(n)`: the enum type is the base of the callee; the argument is
   any integer. The result is Option(E), so no TY_ENUM constructor is
   needed. The discriminant match itself (enum_disc_of) is lowering's job. */
const Type *check_from_int(Tc *tc, HirExpr *call, const Expect *ex) {
    HirExpr *mem = call ? call->a : NULL;
    HirExpr *base = mem ? mem->a : NULL;
    HirExpr *arg;
    HirDef *en = NULL;
    const Type *et, *at, *rt;
    char ts[192];

    (void)ex;
    if (base && (base->kind == HX_DEF || base->kind == HX_QUAL))
        en = base->def;
    if (!tc || !call || !mem || !base || !en) {
        if (tc && call)
            type_args(tc, call);
        if (call)
            call->ty = ty_err(tc ? tc->tctx : NULL);
        return call->ty;
    }

    if (base->kind == HX_DEF) {
        HirTy *ht = hty_new(tc->sema, HT_NAME, base->pos);

        if (!ht) {
            type_args(tc, call);
            call->ty = ty_err(tc->tctx);
            return call->ty;
        }
        ht->def = en;
        et = ty_elab(tc, ht, TYOF_LOCAL);
    } else {
        et = base->ty;
    }
    base->ty = et;
    if (!et || has_err(et)) {
        type_args(tc, call);
        call->ty = ty_err(tc->tctx);
        return call->ty;
    }

    ty_str_buf(tc->tctx, et, ts, sizeof ts);
    if (!plain_enum(en)) {
        type_args(tc, call);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return tc_err(tc, call->pos, E_200,
                      "enum '%s' has no 'from_int': it is not a plain enum",
                      ts);
    }

    if (call->list.n != 1) {
        type_args(tc, call);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return tc_err(tc, call->pos, E_300,
                      "'%s.from_int' expects 1 argument, found %u", ts,
                      (unsigned)call->list.n);
    }
    arg = call->list.v[0];
    if (!arg || arg->kind == HX_TYPE) {
        type_args(tc, call);
        if (arg && !arg->ty)
            arg->ty = ty_err(tc->tctx);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return tc_err(tc, arg ? arg->pos : call->pos, E_308,
                      "'%s.from_int' expects a value, not a type", ts);
    }
    at = check_expr(tc, arg, NULL);
    if (!at || has_err(at)) {
        type_args(tc, call);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return call->ty;
    }
    if (!int_value_type(at)) {
        type_args(tc, call);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return tc_err(tc, arg->pos, E_300,
                      "'%s.from_int' expects an integer, found a different "
                      "type", ts);
    }

    rt = mk_option(tc, et);
    if (!rt) {
        type_args(tc, call);
        mem->ty = ty_err(tc->tctx);
        call->ty = ty_err(tc->tctx);
        return tc_err(tc, call->pos, E_399,
                      "Option is not available for '%s.from_int'", ts);
    }
    mem->ty = ty_fn(tc->tctx, &at, 1, rt, 0);
    call->ty = rt;
    return rt;
}

/* ---- the C11-C14 group entry ---- */

/* No BuiltinRule currently routes here: the type-level forms are language
   constructs, not prelude calls, and Q166's gc.* associated functions cannot
   be written until the constructor-member resolution exists. The entry is
   kept so the group contract in closure.h is complete; anything routed here
   reports E399 rather than inventing a type. */
const Type *builtin_ty(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                       const Expect *ex) {
    const char *n = rule ? tyctx_sym_str(tc->tctx, rule->name) : "?";

    (void)ex;
    if (!tc || !call)
        return NULL;
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_399, "builtin '%s' is not implemented yet",
                  n ? n : "?");
}
