#include "sema/closure.h"

#include "sema/tc.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/sugar.h"

/* typeck C14 builtin_ty.c: the plain-enum associated function E.from_int is
   provided implicitly, so it has no declaration to resolve and is recognised
   from the call's shape. */
const Type *check_from_int(Tc *tc, HirExpr *e, const Expect *ex);

/* calls. The callee is a function item (HX_DEF/HX_QUAL), a value of
   function type, or a closure value (ref/mut/own/gc of a function type). An
   item is typed through sig_callee before its first caller (D6); a generic
   callee and a callee that still has free scheme variables go to
   TcGenHooks.call, and DynHooks.call is consulted first when installed.
   Arguments and receivers route through tc_coerce (the convention of);
   the call's own result is not coerced, assignment and initialisation do that.
   A diverging callee yields void and creates no equality obligation (Q149). */

static bool fn_kind(DefKind k) {
    return k == DK_FN || k == DK_METHOD || k == DK_FOREIGN_FN;
}

/* A declaration that lives in the prelude library itself, not merely in
   another compiler-provided unit such as std. Builtins are keyed by name, so a
   method or function of a std unit that happens to share a builtin name
   (std/os's Signals.take with prelude take) must not be routed through the
   builtin table. */
static bool prelude_decl(const HirDef *def) {
    const Module *m;

    if (!def || !def->unit)
        return false;
    m = def->unit->mod;
    if (!m || !m->provided)
        return false;
    return m->root && strcmp(m->root, "prelude") == 0;
}

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

/* A declaration that names a type rather than a value: calling it is E308. */
static bool type_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM: case DK_REQ:
        return true;
    default:
        return false;
    }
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

/* D6: a scheme variable that the callee's body did not solve is left for generics,
   which means the call has to go through the generic call hook. */
static bool has_scheme(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_VAR)
        return t->var && t->var->scheme;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        return has_scheme(t->elem);
    case TY_TUPLE: case TY_FN: case TY_ADT: case TY_DYN:
        for (uint32_t i = 0; i < t->n; i++)
            if (has_scheme(t->kids[i]))
                return true;
        return t->kind == TY_FN && has_scheme(t->elem);
    default:
        return false;
    }
}

/* The function type behind a callable value: a function type, or one of the
   four closure constructors applied to one (Q123). */
static const Type *fn_part(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return NULL;
    if (t->kind == TY_FN)
        return t;
    if (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN ||
        t->kind == TY_GC) {
        const Type *u = ty_prune(t->elem);

        if (u && u->kind == TY_FN)
            return u;
    }
    return NULL;
}

static bool prelude_diverges(Tc *tc, const HirDef *d) {
    const char *n;

    if (!d || !d->name)
        return false;
    n = intern_str(tc->names, d->name, NULL);
    return strcmp(n, "trap") == 0 || strcmp(n, "unreachable") == 0 ||
           strcmp(n, "longjmp") == 0;
}

static const Type *not_callable(Tc *tc, HirExpr *e, const Type *t) {
    char ts[192];

    if (has_err(t)) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    e->ty = ty_err(tc->tctx);
    if (t) {
        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        return tc_err(tc, e->pos, E_308,
                      "a value of type '%s' cannot be called", ts);
    }
    return tc_err(tc, e->pos, E_308, "this expression cannot be called");
}

/* A foreign declaration: an `extern "C"` member (DK_FOREIGN_FN), or a bodiless
   `unsafe fn` such as the C99 table's, which parses as DK_FN + DF_UNSAFE. */
static bool foreign_fn(const HirDef *d) {
    if (!d)
        return false;
    if (d->kind == DK_FOREIGN_FN || (d->flags & DF_FOREIGN) != 0)
        return true;
    return d->kind == DK_FN && d->as.fn.body == NULL &&
           (d->flags & DF_UNSAFE) != 0;
}

/* the C `char *` side of an FFI parameter, with or without `const`. */
static bool is_c_char_ptr(const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind != TY_PTR)
        return false;
    t = ty_prune(t->elem);
    if (t && t->kind == TY_CONST)
        t = ty_prune(t->elem);
    return t && t->kind == TY_PRIM && t->prim == P_C_CHAR;
}

/* A type in argument position is E308: a value is expected (Requirement 29). */
static void check_arg(Tc *tc, HirExpr *arg, const Type *want, bool foreign) {
    if (!arg)
        return;
    if (arg->kind == HX_TYPE) {
        arg->ty = ty_err(tc->tctx);
        (void)tc_err(tc, arg->pos, E_308,
                     "a type was given where a value is expected");
        return;
    }
    /* A `str` passed to a foreign `ptr (const) c_char` parameter is the
       argument half of n24's boundary: the lowering emits sc_cstr there, so
       the checker only has to admit the pair. It is deliberately restricted
       to a foreign declaration (no ordinary the language parameter takes it). */
    if (foreign && is_c_char_ptr(want)) {
        if (!arg->ty)
            (void)check_expr(tc, arg, NULL);
        if (arg->ty && ty_prune(arg->ty)->kind == TY_STR)
            return;
    }
    (void)tc_coerce(tc, arg, want);
}

/* Check the argument list against a function type. `bad` reports an arity or
   argument-kind failure so the call's own type stays TY_ERR. */
static bool param_is_ghost(const HirDef *callee, uint32_t val_idx) {
    uint32_t k = 0;

    if (!callee || (callee->kind != DK_FN && callee->kind != DK_METHOD))
        return false;
    for (uint32_t i = 0; i < callee->as.fn.params.n; i++) {
        const HirDef *p = callee->as.fn.params.v[i];
        if (!p || p->kind != DK_PARAM)
            continue;
        if (k == val_idx)
            return (p->flags & DF_GHOST) != 0;
        k++;
    }
    return false;
}

static void check_args(Tc *tc, HirExpr *e, const Type *ft, const HirDef *callee,
                       bool foreign, bool *bad) {
    uint32_t want = ft->n;
    uint32_t have = e->list.n;
    bool variadic = (ft->aux & FN_VARIADIC) != 0;

    if (have != want && !(variadic && have > want)) {
        char msg[128];

        if (variadic)
            snprintf(msg, sizeof msg, "call expects at least %u argument%s, found %u",
                     (unsigned)want, want == 1 ? "" : "s", (unsigned)have);
        else
            snprintf(msg, sizeof msg, "call expects %u argument%s, found %u",
                     (unsigned)want, want == 1 ? "" : "s", (unsigned)have);
        *bad = true;
        (void)tc_err(tc, e->pos, E_300, "%s", msg);
    }

    for (uint32_t i = 0; i < have; i++) {
        HirExpr *arg = e->list.v[i];
        bool prev_g = tc->in_ghost;

        if (i < want && param_is_ghost(callee, i))
            tc->in_ghost = true;
        if (i < want)
            check_arg(tc, arg, ft->kids[i], foreign);
        else
            (void)check_expr(tc, arg, NULL);
        tc->in_ghost = prev_g;
        if (arg && has_err(arg->ty))
            *bad = true;
    }
    for (uint32_t i = have; i < want; i++)
        *bad = true;
}

/* The callee shape of an implicit E.from_int: a member named from_int on a
   path that resolves to an enum. A payload enum also matches; check_from_int
   rejects it, which is the "no such associated function" diagnostic. */
static bool from_int_call(Tc *tc, const HirExpr *callee) {
    const HirExpr *b;
    const char *n;

    if (!callee || callee->kind != HX_MEMBER || !callee->name)
        return false;
    b = callee->a;
    if (!b || (b->kind != HX_DEF && b->kind != HX_QUAL) || !b->def ||
        b->def->kind != DK_ENUM)
        return false;
    n = intern_str(tc->names, callee->name, NULL);
    return n && strcmp(n, "from_int") == 0;
}

/* a qualified protocol operation `R.op(...)` (generics.md §4,
   Q93). sema leaves `PartialEq.equals(&a, &b)` as HX_MEMBER whose base is the
   protocol declaration path, and `T.equals(&a, &b)` as the same shape on a
   type parameter path; neither base is a value, so the ordinary member-call
   path typed it as a path expression and reported E308 ('PartialEq' is a type
   and cannot be used as a value). Route the call through the generic
   param_use hook with the abstract parameter it operates on -- the type
   parameter of a `T.op` base, or the parameter of the first argument for
   `R.op` -- so op_lookup's qualified_op resolves it through the requirements
   in the body's Env (and reports E512 when the protocol is not in scope).
   A concrete receiver falls through to the ordinary path unchanged. */
static const Type *check_qual_op(Tc *tc, HirExpr *e, const Expect *ex) {
    HirExpr *callee = e ? e->a : NULL;
    HirExpr *base = callee ? callee->a : NULL;
    const Type *rt, *res;
    uint32_t i;

    (void)ex;
    if (!tc || !callee || callee->kind != HX_MEMBER || !callee->name ||
        !base || (base->kind != HX_DEF && base->kind != HX_QUAL) || !base->def)
        return NULL;
    if (base->def->kind == DK_TPARAM) {
        rt = ty_param(tc->tctx, base->def,
                      ty_param_index(tc, base->def, DK_TPARAM));
    } else if (base->def->kind == DK_REQ) {
        const Type *at;

        if (e->list.n == 0)
            return NULL;
        /* MD-1: an operation with its own type/const parameters writes them
           as leading explicit arguments (`Hash.hash(SipHash13, &k, ^h)`,
           `Hash.hash(H,...)`). A type argument is not a receiver: leave
           the call to the generic protocol-operation hook. */
        if (tc_is_type_expr(e->list.v[0]))
            return NULL;
        at = check_expr(tc, e->list.v[0], NULL);
        if (!at || has_err(at))
            return NULL;
        rt = ty_prune(at);
        while (rt && (rt->kind == TY_REF || rt->kind == TY_MUT))
            rt = ty_prune(rt->elem);
        if (!rt || rt->kind != TY_PARAM)
            return NULL;              /* a concrete receiver: ordinary rules */
    } else {
        return NULL;
    }
    res = tc_param_route(tc, e, PU_METHOD, rt);
    if (!res)
        return NULL;
    base->ty = ty_err(tc->tctx);
    callee->ty = ty_err(tc->tctx);
    for (i = 0; i < e->list.n; i++)
        if (e->list.v[i] && !e->list.v[i]->ty)
            (void)check_expr(tc, e->list.v[i], NULL);
    return e->ty = res;
}

/* Q205: a curried explicit-argument call `f(C1, C2)(args)` of a generic
   function is the flat call `f(C1, C2, args)` written in two argument lists.
   The inner list must supply exactly the callee's type/const parameters;
   otherwise the expression stays an ordinary call of a returned function
   value. */
static void flatten_curried_call(Tc *tc, HirExpr *e) {
    HirExpr *inner = e->a, *cal;
    const HirDef *def;
    uint32_t n = 0, i;
    const HirDef *lists[2];

    if (!inner || inner->kind != HX_CALL || !inner->a)
        return;
    cal = inner->a;
    if (cal->kind != HX_DEF && cal->kind != HX_QUAL)
        return;
    def = cal->def;
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return;
    for (i = 0; i < def->as.fn.gen.params.n; i++) {
        DefKind k = def->as.fn.gen.params.v[i]->kind;

        if (k == DK_TPARAM || k == DK_CPARAM)
            n++;
    }
    for (i = 0; i < def->as.fn.params.n; i++) {
        DefKind k = def->as.fn.params.v[i]->kind;

        if (k == DK_TPARAM || k == DK_CPARAM)
            n++;
    }
    (void)lists;
    if (!n || inner->list.n != n)
        return;
    {
        HirExprs all;
        uint32_t j = 0;

        all.n = inner->list.n + e->list.n;
        all.v = arena_alloc(tc->sema->arena, (all.n ? all.n : 1) * sizeof *all.v);
        for (i = 0; i < inner->list.n; i++)
            all.v[j++] = inner->list.v[i];
        for (i = 0; i < e->list.n; i++)
            all.v[j++] = e->list.v[i];
        e->a = cal;
        e->list = all;
    }
}

const Type *check_call(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *ct;
    const Type *ft;
    const Type *rt;
    HirDef *def = NULL;
    bool item = false;
    bool gen = false;
    bool diverges = false;
    bool bad = false;

    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "call without a callee");
    }
    flatten_curried_call(tc, e);

    if (from_int_call(tc, e->a))
        return check_from_int(tc, e, ex);
    {
        const Type *qt = check_qual_op(tc, e, ex);

        if (qt)
            return qt;
    }

    /* generics D05: a qualified protocol operation call `R.op(args)` whose
       receiver is not an abstract parameter (`Hash.hash(SipHash13, &k, ^h)`,
       spec/examples/map.craft). generics resolves the protocol through the
       implementation table; NULL falls through to the type checker's ordinary rules. */
    if (e->a->kind == HX_MEMBER && e->a->a && e->a->a->def &&
        e->a->a->def->kind == DK_REQ && tc->gen && tc->gen->req_op) {
        const Type *qt = tc->gen->req_op(tc->gen->self, tc, e);

        if (qt)
            return qt;
    }

    /* typeck D05: member-call sugar. `x.m(a)` and a qualified `T.m(x)` are
       resolved by method.c; a plain field of function type falls back to the
       ordinary callee path below (check_method_call returns NULL). */
    if (e->a->kind == HX_MEMBER) {
        const Type *mt = check_method_call(tc, e, ex);

        if (mt)
            return mt;
    } else if (e->a->kind == HX_QUAL && e->a->def &&
               e->a->def->kind == DK_METHOD && e->a->a) {
        const Type *mt = check_method_call(tc, e, ex);

        if (mt)
            return mt;
    }

    if (e->a->kind == HX_DEF || e->a->kind == HX_QUAL) {
        def = e->a->def;
        if (def && def->kind == DK_VARIANT)
            return check_variant(tc, e, ex);
        if (def && def->kind == DK_CTFN) {
            /* A `comptime fn` call that survived expansion is compile-time syntax:
               its arguments are read as syntax, not typed as values, and its
               result is the declared return type. The verifier still needs
               every reachable node typed, so the arguments get a placeholder
               (they are resolved by the compile-time evaluator). */
            for (uint32_t i = 0; i < e->list.n; i++)
                if (e->list.v[i] && !e->list.v[i]->ty)
                    e->list.v[i]->ty = ty_err(tc->tctx);
            e->a->ty = ty_err(tc->tctx);
            e->ty = def->as.fn.ret ? ty_elab(tc, def->as.fn.ret, TYOF_LOCAL)
                                   : ty_err(tc->tctx);
            return e->ty;
        }
        item = def && fn_kind(def->kind);
    }
    if (e->a->kind == HX_TYPE || (def && type_kind(def->kind))) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->a->pos, E_308,
                      "a type is not a value and cannot be called");
    }

    /* prelude `error(...)` is compile-time-only; calling it in
       run-time code is E608. */
    if (item && def && prelude_decl(def) &&
        (!tc->fn || tc->fn->kind != DK_CTFN) &&
        strcmp(intern_str(tc->names, def->name, NULL), "error") == 0) {
        for (uint32_t i = 0; i < e->list.n; i++)
            (void)check_expr(tc, e->list.v[i], NULL);
        e->a->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_608,
                      "'error' is compile-time-only and cannot be called in run-time code");
    }

    /* typeck C11: a prelude builtin has its own argument table and typing rule,
       keyed by the declaration name; builtin.c owns the check. */
    if (item && def && prelude_decl(def) &&
        builtin_lookup(def->name)) {
        e->a->ty = sema_sig_of(tc, def);
        return check_builtin_call(tc, e, ex);
    }

    if (item) {
        gen = generic_fn(def);
        ct = gen ? sema_sig_of(tc, def) : sig_callee(tc, def, e->a->pos);
        diverges = (def->flags & DF_DIVERGES) != 0 || prelude_diverges(tc, def);
    } else {
        ct = check_expr(tc, e->a, NULL);
    }
    if (!ct || has_err(ct)) {
        for (uint32_t i = 0; i < e->list.n; i++)
            (void)check_expr(tc, e->list.v[i], NULL);
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    /* A named callee is a value too; the verifier requires every reachable
       expression to carry a type. */
    e->a->ty = ct;

    if (tc->dyn && tc->dyn->call) {
        rt = tc->dyn->call(tc->dyn->self, tc, e, ct);
        if (rt) {
            e->ty = rt;
            return rt;
        }
    }

    /* Scoped capabilities (spec/proposals/scoped-capabilities.md): if the callee
       has trailing `using (...)` parameters omitted at the call site, forward
       matching capabilities from the innermost active `provide` or `using` scope.
       Run before generic call dispatch so lifetime-parameterized `using` functions
       (e.g. `fn f(a: lifetime) using (c: dyn_ref(a, R))`) also receive forwarding. */
    if (item && def && def->as.fn.params.n > 0) {
        const Type *sig_ft = fn_part(ct);
        uint32_t n_explicit = 0;
        uint32_t n_val_params = 0;

        for (uint32_t pi = 0; pi < def->as.fn.params.n; pi++) {
            HirDef *pd = def->as.fn.params.v[pi];
            if (!pd || pd->kind != DK_PARAM)
                continue;
            if (!(pd->flags & DF_USING))
                n_explicit = n_val_params + 1;
            n_val_params++;
        }
        if (sig_ft && n_explicit < n_val_params && n_val_params == sig_ft->n &&
            e->list.n == n_explicit) {
            HirExpr **nv = arena_alloc(tc->sema->arena, sig_ft->n * sizeof *nv);
            bool all_found = true;

            if (n_explicit > 0)
                memcpy(nv, e->list.v, n_explicit * sizeof *nv);
            for (uint32_t pi = n_explicit; pi < sig_ft->n; pi++) {
                HirDef *cap = tc_scope_find_cap(tc, sig_ft->kids[pi]);
                if (!cap) {
                    char ts[192];
                    ty_str_buf(tc->tctx, sig_ft->kids[pi], ts, sizeof ts);
                    (void)tc_err(tc, e->pos, E_300,
                                 "missing capability of type '%s' required by '%s'",
                                 ts, intern_str(tc->names, def->name, NULL));
                    all_found = false;
                    bad = true;
                    break;
                }
                {
                    HirExpr *syn = arena_alloc(tc->sema->arena, sizeof *syn);
                    memset(syn, 0, sizeof *syn);
                    syn->kind = HX_LOCAL;
                    syn->pos = e->pos;
                    syn->def = cap;
                    syn->name = cap->name;
                    nv[pi] = syn;
                }
            }
            if (all_found) {
                e->list.v = nv;
                e->list.n = sig_ft->n;
            }
        }
    }

    if (bad) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    if (item && (gen || has_scheme(ct) || (def->flags2 & F2_NEEDS_GENERALISE))) {
        if (tc->gen && tc->gen->call) {
            rt = tc->gen->call(tc->gen->self, tc, e, ex);
            if (rt) {
                e->ty = rt;
                return rt;
            }
        }
    }

    ft = fn_part(ct);
    if (!ft)
        return not_callable(tc, e, ct);

    /* The C99 table's bodiless `unsafe fn` declarations arrive as DK_FN with
       DF_UNSAFE, while an `extern "C"` block makes a DK_FOREIGN_FN; both are
       foreign declarations for the boundary below. */
    check_args(tc, e, ft, item ? def : NULL, item && foreign_fn(def), &bad);
    if (bad) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    rt = diverges ? ty_prim(tc->tctx, P_VOID) : ft->elem;
    e->ty = rt;
    return rt;
}

/* Q149: a call that never returns has no result type to unify with, so a
   context expecting a value must accept it instead of reporting a mismatch.
   Shared with tc_coerce and check_return. */
bool tc_expr_diverges(const Tc *tc, const HirExpr *e) {
    if (!tc || !e)
        return false;
    if (e->kind == HX_CALL) {
        const HirDef *d = e->def ? e->def : (e->a ? e->a->def : NULL);
        if (d && (d->flags & DF_DIVERGES))
            return true;
        if (d && prelude_diverges((Tc *)tc, d))
            return true;
    }
    if (e->kind == HX_DEF || e->kind == HX_QUAL) {
        const HirDef *d = e->def;
        if (d && (d->flags & DF_DIVERGES))
            return true;
        if (d && prelude_diverges((Tc *)tc, d))
            return true;
    }
    return false;
}
