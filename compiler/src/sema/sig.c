#include "sema/tc.h"

#include <stdlib.h>

#include "base/codes.h"
#include "sema/prelude.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/scope.h"

/* Signatures of run-time functions, methods and foreign declarations (D6,
   requirements 12 and 13). Omitted parameter and return types, and holes in
   a private signature, become scheme variables; the body solves them and
   sig_finish reports E305 or leaves them for the generics stage's generalisation. */

static bool fn_kind(DefKind k) {
    return k == DK_FN || k == DK_METHOD || k == DK_FOREIGN_FN;
}

static const Type *mk_scheme(Tc *tc, Pos at) {
    return ty_var(tc->tctx, VK_GENERAL, at, true);
}

/* The explicit-signature boundary of type-inference.md §2. */
static bool explicit_sig(const HirDef *fn) {
    return (fn->flags & (DF_PUB | DF_FOREIGN)) != 0 || fn->kind == DK_FOREIGN_FN ||
           (fn->unit && fn->unit->provided);
}

static bool generic_fn(const HirDef *fn) {
    if (fn->as.fn.gen.params.n)
        return true;
    for (uint32_t i = 0; i < fn->as.fn.params.n; i++) {
        DefKind k = fn->as.fn.params.v[i]->kind;

        if (k == DK_TPARAM || k == DK_CPARAM || k == DK_LPARAM)
            return true;
    }
    return false;
}

static const char *sym_str(const Tc *tc, Sym s) {
    return s ? intern_str(tc->names, s, NULL) : "?";
}

/* Give every HT_HOLE a scheme variable before elaboration; ty_elab returns a
   cached ht->ty unchanged, so nested holes stay distinct and stable. */
static void prep_holes(Tc *tc, HirTy *ht) {
    if (!ht)
        return;
    if (ht->kind == HT_HOLE) {
        if (!ht->ty)
            ht->ty = mk_scheme(tc, ht->pos);
        return;
    }
    for (uint32_t i = 0; i < ht->args.n; i++)
        prep_holes(tc, ht->args.v[i]);
    if (!(ht->args.n == 1 && ht->args.v[0] == ht->inner))
        prep_holes(tc, ht->inner);
    prep_holes(tc, ht->inner2);
}

static bool ty_hole(const HirTy *ht) {
    if (!ht)
        return false;
    if (ht->kind == HT_HOLE)
        return true;
    for (uint32_t i = 0; i < ht->args.n; i++)
        if (ty_hole(ht->args.v[i]))
            return true;
    return (!(ht->args.n == 1 && ht->args.v[0] == ht->inner) && ty_hole(ht->inner)) ||
           ty_hole(ht->inner2);
}

static const Type *elab(Tc *tc, HirTy *ht, TypeofCx cx) {
    if (!ht)
        return NULL;
    prep_holes(tc, ht);
    return ty_elab(tc, ht, cx);
}

static const char *plain_hint(const Type *t) {
    switch (t->kind) {
    case TY_OWN: return "own(_)";
    case TY_REF: return "ref(_)";
    case TY_MUT: return "mut(_)";
    case TY_SLICE: return "[]_";
    case TY_SLICE_MUT: return "^[]_";
    case TY_STR: return "str";
    case TY_PTR: return "ptr(_)";
    case TY_GC: return "gc(_)";
    case TY_DYN: return "dyn_ref(_)";
    case TY_FN: return "(...) -> _";
    default: return "the intended type";
    }
}

const Type *sema_sig_of(Tc *tc, HirDef *fn) {
    const Type **pt;
    const Type *ret;
    TypeofCx cx;
    bool expl;
    uint32_t n = 0, i;
    HirDef *f0;

    if (!fn || !fn_kind(fn->kind))
        return fn ? fn->ty : NULL;
    if (fn->ty)
        return fn->ty;

    /* A signature reached on demand (an imported stub or a call through a
       scheme) elaborates its parameter types outside the unit pass: make
       the function being signed the current `tc->fn` so ty_param_index
       finds its inline type/const/lifetime parameters. */
    f0 = tc->fn;
    tc->fn = fn;
    expl = explicit_sig(fn);
    cx = expl ? TYOF_PUB : TYOF_LOCAL;
    pt = xcalloc(fn->as.fn.params.n ? fn->as.fn.params.n : 1, sizeof *pt);

    for (i = 0; i < fn->as.fn.params.n; i++) {
        HirDef *p = fn->as.fn.params.v[i];
        const Type *t;
        const Type *u;

        if (!p || p->kind != DK_PARAM)
            continue;
        if (!p->ty) {
            const char *nm = sym_str(tc, p->name);

            if (p->as.local.ty) {
                if (expl && ty_hole(p->as.local.ty)) {
                    tc_err(tc, p->pos, E_305,
                           "a public or foreign signature must write every type; "
                           "parameter '%s' contains a hole", nm);
                    t = ty_err(tc->tctx);
                } else {
                    t = elab(tc, p->as.local.ty, cx);
                }
            } else if (expl) {
                tc_err(tc, p->pos, E_305,
                       "a public or foreign signature must write the type of '%s'", nm);
                t = ty_err(tc->tctx);
            } else {
                t = mk_scheme(tc, p->pos);
            }
            u = t ? ty_prune(t) : NULL;
            if (u && u->kind == TY_PRIM && u->prim == P_VOID) {
                tc_err(tc, p->pos, E_319, "parameter '%s' has type 'void'", nm);
                t = ty_err(tc->tctx);
            }
            p->ty = t;
        }
        pt[n++] = p->ty;
    }

    if (fn->as.fn.ret) {
        if (expl && ty_hole(fn->as.fn.ret)) {
            tc_err(tc, fn->as.fn.ret->pos, E_305,
                   "a public or foreign signature must write its return type; "
                   "the written type contains a hole");
            ret = ty_err(tc->tctx);
        } else {
            ret = elab(tc, fn->as.fn.ret, cx);
        }
    } else if (!(fn->flags & DF_DIVERGES) && !expl) {
        ret = mk_scheme(tc, fn->pos);
    } else {
        ret = ty_prim(tc->tctx, P_VOID);
    }

    {
        uint8_t fl = 0;

        if (fn->ast && (fn->ast->flags & NF_VARIADIC))
            fl |= FN_VARIADIC;
        fn->ty = ty_fn(tc->tctx, pt, n, ret, fl);
    }
    free(pt);

    if (fn->kind == DK_METHOD && !fn->as.fn.self_ty && fn->ast &&
        fn->ast->kind == NK_FN && fn->ast->a && fn->ast->a->kind == NK_TYPE_HEAD) {
        Sym tn = fn->ast->a->name;
        HirDef *td = (fn->unit && fn->unit->scope) ? scope_member(fn->unit->scope, tn) : NULL;

        if (!td)
            td = prelude_prim(tc->sema, tn);
        if (td)
            fn->as.fn.self_ty = td;
        }
    tc->fn = f0;
    return fn->ty;
}

const Type *sig_demand(Tc *tc, HirDef *fn, Pos at) {
    if (!fn)
        return NULL;
    if (fn->ty)
        return fn->ty;
    if (!fn_kind(fn->kind))
        return NULL;
    if (demand(tc->sema, fn, NEED_SIG, at) != 0)
        return ty_err(tc->tctx);
    return sema_sig_of(tc, fn);
}

static bool ty_has_scheme(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_VAR)
        return t->var && t->var->scheme;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        return ty_has_scheme(t->elem);
    case TY_TUPLE:
        for (uint32_t i = 0; i < t->n; i++)
            if (ty_has_scheme(t->kids[i]))
                return true;
        return false;
    case TY_FN:
        for (uint32_t i = 0; i < t->n; i++)
            if (ty_has_scheme(t->kids[i]))
                return true;
        return ty_has_scheme(t->elem);
    case TY_ADT: case TY_DYN:
        for (uint32_t i = 0; i < t->n; i++)
            if (ty_has_scheme(t->kids[i]))
                return true;
        return false;
    default:
        return false;
    }
}

static void check_plain(Tc *tc, const Type *t, Pos at, const char *what) {
    const Type *u = ty_prune(t);
    char ts[192];

    if (!u || u->kind == TY_ERR || u->kind == TY_VAR)
        return;
    if (ty_is_plain_value(u))
        return;
    ty_str_buf(tc->tctx, u, ts, sizeof ts);
    tc_err(tc, at, E_305, "%s resolves to '%s', which is not a plain value; write '%s'",
           what, ts, plain_hint(u));
}

void sig_finish(Tc *tc, HirDef *fn) {
    if (!fn || !fn_kind(fn->kind))
        return;
    if (fn->flags2 & F2_SIG_FINISHED)
        return;
    fn->flags2 |= F2_SIG_FINISHED;
    if (explicit_sig(fn) || generic_fn(fn))
        return;

    for (uint32_t i = 0; i < fn->as.fn.params.n; i++) {
        HirDef *p = fn->as.fn.params.v[i];

        if (!p || p->kind != DK_PARAM || !p->ty)
            continue;
        if (p->as.local.ty && p->as.local.ty->kind != HT_HOLE)
            continue;
        check_plain(tc, p->ty, p->pos,
                    p->as.local.ty ? "hole in the parameter type" : "omitted parameter type");
    }
    if (fn->ty && (!fn->as.fn.ret || fn->as.fn.ret->kind == HT_HOLE))
        check_plain(tc, fn->ty->elem,
                    fn->as.fn.ret ? fn->as.fn.ret->pos : fn->pos,
                    fn->as.fn.ret ? "hole in the return type" : "omitted return type");
    if (fn->ty && ty_has_scheme(fn->ty))
        fn->flags2 |= F2_NEEDS_GENERALISE;
}

const Type *sig_callee(Tc *tc, HirDef *fn, Pos at) {
    const Type *t = sig_demand(tc, fn, at);

    if (!t || !fn || !fn_kind(fn->kind))
        return t;
    if (!fn->as.fn.body || (fn->flags & DF_FOREIGN))
        return t;
    if (generic_fn(fn) || (fn->flags2 & F2_SIG_FINISHED))
        return t;
    if (!ty_has_scheme(t))
        return t;
    if (fn->state == DS_BODY_RESOLVING || fn->state == DS_BODY_DONE ||
        fn->state == DS_VALUE_DONE)
        return t;
    tc_check_fn_body(tc, fn);
    sig_finish(tc, fn);
    return fn->ty;
}
