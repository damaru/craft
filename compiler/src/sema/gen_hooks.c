#include "sema/gen_hir.h"
#include "sema/hir_core.h"
#include "sema/infer.h"
#include "sema/collect.h"
#include "sema/tc.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "ct/ct.h"
#include "dyn_check.h"

static void record_call_targs(Tc *tc, HirExpr *e, const GenCtx *g,
                              const Generics *gen, const Subst *sb, Pos at);

/* the TcGenHooks generics installs in the type checker's typer (typer.h, Requirement 12,
   Requirement 13, Requirement 17, decision registration, not weak
   symbols).

   `gen_hooks_install` fills the four callbacks and hands the table to
   `tc_set_gen_hooks`. The table lives in the GenCtx arena: `tc_set_gen_hooks`
   stores the pointer, not a copy, so it must outlive the session.

     check_item collects and checks a generic item. Today it answers "not
                 handled": typeck then skips the generic body exactly as with its
                 default hook, and 's gen_driver (with 's check_body.c)
                 is what checks generic items. The hook stays here as the
                 seam that file fills.
     call a call whose callee is a generic function, or a private
                 function the body did not fully determine (the type checker's call.c:
                 `generic_fn` or `has_scheme(ct)` or F2_NEEDS_GENERALISE).
                 A private inferred function is generalised by scheme.c
                 on its first call and instantiated here with fresh variables;
                 its inferred `where` predicates are checked with E505
                 (scheme_check_preds) and its omitted parameter/return types
                 are checked against the plain-value restriction with the type checker's
                 E305 (tc_require_plain, Q100). A recursive inferred function
                 is monomorphic: the call unifies with the function's own
                 scheme variables. A call of a declared generic function
                 needs 's gcall_open/gcall_close: until check_call.c lands
                 the branch reports the type checker's internal E399.
     param_use op_lookup.c: the operation a requirement of the body's
                 Env provides for a TY_PARAM operand. See the fallback
                 definition at the bottom of this file.
     ctor_dyn dynobj_ctor.c (D08, generics): NULL until that file lands, so a
                 dyn_* constructor keeps ty_ctor.c's internal E399.

   When the hooks go in. the generics stage's SatHost (sat_host.c) answers `satisfy` from the
   requirement tables, which are empty until the generics stage collects the
   unit. Installing the host before that turns every `satisfy` of the existing
   suite into an E505 (the typeck-era `sat_simple` host answers from the HIR
   directly). `gen_install` (gen_stage.c) calls this at session init, before
   any collection: the tables are empty then, so this returns false and the type checker's
   sat_simple host stays. 's driver calls it again after it has collected
   the unit's requirements and satisfactions; req_count/sattab_count are then
   non-zero, the hooks and the host go in together, and every later call
   installs the same table (idempotent). `gen_stage.c` installs the SatHost
   itself, right after this returns true. */

/* generics C08: the strong dyn_* type-constructor hook (dynobj_ctor.c). It is
   declared here, not in dynobj.h (the interface of generics.md §5's data),
   because only this table needs its address. */
extern const Type *ty_ctor_dyn(void *self, Tc *tc, HirTy *t);

/* ---- small helpers ---- */

static const char *sym_of(const Tc *tc, Sym s) {
    return s && tc && tc->names ? intern_str(tc->names, s, NULL) : "?";
}

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

/* A type that still holds an unbound variable: a predicate on it, or an
   instantiation by it, cannot be decided yet. TF_HAS_VAR is structural and
   stays set after its variable is bound, so look inside. */
static bool open_type(const Type *t) {
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_VAR && t->var && !t->var->bound)
        return true;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        return open_type(t->elem);
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (open_type(t->kids[i]))
                return true;
        return open_type(t->elem);
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        for (i = 0; i < t->n; i++)
            if (open_type(t->kids[i]))
                return true;
        return false;
    default:
        return false;
    }
}

/* ---- check_item ---- */

static bool hooks_check_item(void *self, Tc *tc, HirDef *it) {
    GenCtx *g = self;

    /* typeck calls this from tc_item_type once a generic item's signature is
       elaborated. The item's body is checked here, once, in its Env ('s
       gen_check_body): the type checker's unit pass skips a generic body, and its verify
       pass needs every reachable expression typed before we return. */
    (void)tc;
    if (!g || !it)
        return false;
    /* The table-backed SatHost goes in at the first generic item's
       declaration during the type checker's item sweep (gen_hooks_install is true once
       gen_prepare_unit has collected the unit). This is the deliberate lazy
       switch documented in gen_driver.c (CB-4): a unit with a generic item
       types its non-generic bodies under the generics stage's host, a unit without one keeps
       the type checker's sat_simple host until gen_check_unit. */
    if (gen_hooks_install(g))
        (void)sat_host_install(g);
    (void)gen_check_body(g, genh_decl(it));
    return true;
}

/* ---- the argument list of a scheme instantiation ---- */

/* Unify every argument with the instantiated parameter type. Mirrors
   call.c's check_args (arity is E300; a type in argument position is E308);
   `bad` reports a failure so the call's own type stays TY_ERR. */
static bool coerce_args(Tc *tc, HirExpr *e, const Type *ft) {
    uint32_t i;
    bool bad = false;

    if (e->list.n != ft->n) {
        bad = true;
        (void)tc_err(tc, e->pos, E_300, "call expects %u argument%s, found %u",
                     (unsigned)ft->n, ft->n == 1 ? "" : "s", (unsigned)e->list.n);
    }
    for (i = 0; i < e->list.n; i++) {
        HirExpr *arg = e->list.v[i];

        if (!arg)
            continue;
        if (arg->kind == HX_TYPE) {
            arg->ty = ty_err(tc->tctx);
            (void)tc_err(tc, arg->pos, E_308,
                         "a type was given where a value is expected");
            bad = true;
            continue;
        }
        if (i < ft->n)
            (void)tc_coerce(tc, arg, ft->kids[i]);
        else
            (void)check_expr(tc, arg, NULL);
        if (has_err(arg->ty))
            bad = true;
    }
    for (i = e->list.n; i < ft->n; i++)
        bad = true;
    return bad;
}

/* Q100: an omitted parameter or return type -- and a standalone hole `_` --
   is inferred only to a plain value type. The check is the type checker's E305
   (tc_require_plain); a hole inside a written constructor (`x: ref(_)`) is
   unrestricted. */
static uint32_t plain_slots(Tc *tc, HirExpr *e, const HirDef *def, const Type *inst) {
    uint32_t i, k = 0, errs = 0;
    char what[128];

    for (i = 0; i < def->as.fn.params.n; i++) {
        HirDef *p = def->as.fn.params.v[i];
        const HirTy *ht;

        if (!p || p->kind != DK_PARAM)
            continue;
        ht = p->as.local.ty;
        if (k < inst->n && k < e->list.n && (!ht || ht->kind == HT_HOLE)) {
            snprintf(what, sizeof what, "argument %u of '%s'", (unsigned)(k + 1),
                     sym_of(tc, def->name));
            if (!tc_require_plain(tc, inst->kids[k], e->pos, what))
                errs++;
        }
        k++;
    }
    if (!def->as.fn.ret || def->as.fn.ret->kind == HT_HOLE) {
        snprintf(what, sizeof what, "the result of '%s'", sym_of(tc, def->name));
        if (!tc_require_plain(tc, inst->elem, e->pos, what))
            errs++;
    }
    return errs;
}

/* lower monomorphises each concrete instantiation of an inferred function, so
   record it once its type arguments are zonked and concrete. */
static void intern_inst(GenCtx *g, Tc *tc, const HirDef *def, const Generics *gen,
                        const Subst *sb, Pos at) {
    const Type **targs;
    uint32_t i;

    if (!g || !tc || !def || !gen || !gen->nparams)
        return;
    targs = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *targs);
    for (i = 0; i < gen->nparams; i++) {
        const Type *pt = ty_param(g->tc, genh_decl(def), i);

        targs[i] = ty_zonk(tc->tctx, ty_apply(g->tc, pt, sb));
        if (open_type(targs[i]))
            return;                   /* still a variable: the end of inference decides */
    }
    (void)inst_intern(g, genh_decl(def), (const Type *const *)targs, gen->nparams,
                      NULL, 0, at, def->unit);
}

/* ---- call of a private inferred function ---- */

static const Type *scheme_call(GenCtx *g, Tc *tc, HirExpr *e, HirDef *def) {
    const Generics *gen;
    const Type *ft, *inst;
    Subst sb;
    uint32_t i;
    char why[160];

    ft = sema_sig_of(tc, def);
    if (!ft || ft->kind != TY_FN)
        return NULL;
    /* A recursive call (the body being checked is the callee) or a recursive
       inferred function: monomorphic, every call site unifies with the
       function's own scheme variables (type-inference.md §5). */
    if (tc->fn == def || scheme_recursive(g, genh_decl(def))) {
        if (coerce_args(tc, e, ft))
            return e->ty = ty_err(tc->tctx);
        return e->ty = ft->elem;
    }
    gen = scheme_of_fn(g, tc, def);
    if (!gen) {
        /* Nothing to generalise (a summary or a fully determined body): type
           the call from the one signature. */
        if (coerce_args(tc, e, ft))
            return e->ty = ty_err(tc->tctx);
        return e->ty = ft->elem;
    }
    if (!tc->infer)
        return NULL;
    /* Generalisation rewrote the signature to TY_PARAM(owner = def): read it
       again and instantiate each parameter with a fresh variable. */
    ft = sema_sig_of(tc, def);
    if (!ft || ft->kind != TY_FN)
        return NULL;
    subst_init(&sb, g->ar);
    for (i = 0; i < gen->nparams; i++) {
        TyArg a;
        const Type *fv = infer_fresh(tc->infer, VK_GENERAL, e->pos, false);

        if (!fv)
            return NULL;
        memset(&a, 0, sizeof a);
        a.k = TA_TYPE;
        a.ty = fv;
        subst_bind(&sb, genh_decl(def), i, a);
    }
    inst = ty_apply(tc->tctx, ft, &sb);
    if (!inst || inst->kind != TY_FN)
        return NULL;
    if (coerce_args(tc, e, inst))
        return e->ty = ty_err(tc->tctx);
    /* Q100: every call of the scheme checks the plain-value rule, not only
       the call that happened to generalise it (CB-2). A non-plain slot is
       already the error; the predicates would only restate it. */
    if (plain_slots(tc, e, def, inst))
        return e->ty = ty_err(tc->tctx);
    snprintf(why, sizeof why, "inferred from the body of '%s'", sym_of(tc, def->name));
    (void)scheme_check_preds(g, tc, gen, &sb, e->pos, why);
    intern_inst(g, tc, def, gen, &sb, e->pos);
    record_call_targs(tc, e, g, gen, &sb, e->pos);
    return e->ty = inst->elem;
}

/* ---- call of a declared generic function ---- */

/* A declaration that names a type rather than a value (the type checker's check_call.c and
   builtin.c use the same test). */
static bool hk_type_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM: case DK_REQ:
        return true;
    default:
        return false;
    }
}

/* A type in expression form: a type name (`P`, `ref`), a type argument node
   (`HX_TYPE`), or an applied type `Vec(P)` that the parser read as a call of
   the type constructor. */
static bool hk_is_type_expr(const HirExpr *a) {
    uint32_t i;

    if (!a)
        return false;
    if (a->kind == HX_TYPE)
        return true;
    if (a->kind == HX_CALL) {
        if (!a->list.n || !a->a || (a->a->kind != HX_DEF && a->a->kind != HX_QUAL) ||
            !a->a->def || !hk_type_kind(a->a->def->kind))
            return false;
        for (i = 0; i < a->list.n; i++)
            if (!hk_is_type_expr(a->list.v[i]))
                return false;
        return true;
    }
    return (a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
           hk_type_kind(a->def->kind);
}

/* The HirTy of a type in expression form, for ty_elab. A call-shaped type
   application `Vec(P)` becomes `HT_NAME Vec [P]`. */
static HirTy *hk_hty_of_expr(Tc *tc, const HirExpr *a, int depth) {
    HirTy *ht;
    uint32_t i;

    if (!a || !tc || !tc->sema || depth > 32)
        return NULL;
    if (a->kind == HX_TYPE)
        return a->tyarg;
    if (a->kind != HX_CALL) {
        if ((a->kind != HX_DEF && a->kind != HX_QUAL) || !a->def ||
            !hk_type_kind(a->def->kind))
            return NULL;
        ht = hty_new(tc->sema, HT_NAME, a->pos);
        if (ht)
            ht->def = a->def;
        return ht;
    }
    if (!hk_is_type_expr(a->a) || !a->a->def || !a->list.n)
        return NULL;
    ht = hty_new(tc->sema, HT_NAME, a->pos);
    if (!ht)
        return NULL;
    ht->def = a->a->def;
    ht->args.v = arena_alloc(tc->sema->arena, (size_t)a->list.n * sizeof *ht->args.v);
    for (i = 0; i < a->list.n; i++) {
        HirTy *k = hk_hty_of_expr(tc, a->list.v[i], depth + 1);

        if (!k)
            return NULL;
        ht->args.v[ht->args.n++] = k;
    }
    return ht;
}

/* The verifier requires every reachable expression to carry a type; the
   operands of a type applied as an explicit type argument are type syntax,
   not values, so they get the same error type a bare `HX_TYPE` does. */
static void hk_type_child_tys(Tc *tc, HirExpr *a) {
    uint32_t i;

    if (!a)
        return;
    if (a->kind == HX_CALL) {
        hk_type_child_tys(tc, a->a);
        for (i = 0; i < a->list.n; i++)
            hk_type_child_tys(tc, a->list.v[i]);
    }
    if (!a->ty)
        a->ty = ty_err(tc->tctx);
}

static const Type *hk_elab_type_arg(Tc *tc, HirExpr *a) {
    HirTy *ht;

    if (!a)
        return NULL;
    if (a->kind == HX_TYPE)
        return a->tyarg ? ty_elab(tc, a->tyarg, TYOF_LOCAL) : NULL;
    if (a->kind == HX_CALL) {
        ht = hk_hty_of_expr(tc, a, 0);
        if (!ht)
            return NULL;
        hk_type_child_tys(tc, a->a);
        for (uint32_t i = 0; i < a->list.n; i++)
            hk_type_child_tys(tc, a->list.v[i]);
        return ty_elab(tc, ht, TYOF_LOCAL);
    }
    if (a->kind != HX_DEF && a->kind != HX_QUAL)
        return NULL;
    if (!a->def || !hk_type_kind(a->def->kind))
        return NULL;
    ht = hty_new(tc->sema, HT_NAME, a->pos);
    if (!ht)
        return NULL;
    ht->def = a->def;
    return ty_elab(tc, ht, TYOF_LOCAL);
}

/* An explicit lifetime argument written at a call: a name that resolves to a
   lifetime parameter (`a` of `fn f(a: lifetime,...)`), or a lifetime type
   argument. The call passes it as TA_REGION so gcall_open reports E308
   (borrow-checker.md §10.6: lifetimes are inferred, never passed). */
static bool is_lifetime_arg(const HirExpr *a) {
    if (!a)
        return false;
    if (a->kind == HX_TYPE)
        return a->tyarg && a->tyarg->kind == HT_LIFE;
    return (a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
           a->def->kind == DK_LPARAM;
}

/* Record the solved type arguments of a generic call on its HIR node. The
   SIR builder's own inference only sees value arguments, so a call whose
   parameter is supplied by a type-application receiver (`Vec(i32).new`)
   or whose type appears only in the result (`Bag(i32)` from `Bag.new`)
   would otherwise reach lowering with no type arguments and monomorphise
   against an error type. The HirTy nodes carry the substituted Type in
   `.ty`; hir_zonk rewrites them after inference solves any variables. */
static void record_call_targs(Tc *tc, HirExpr *e, const GenCtx *g,
                              const Generics *gen, const Subst *sb, Pos at) {
    HirTy **v;
    const ConstTerm **cv;
    uint32_t i, n = 0, k = 0, nc = 0, kc = 0;

    if (!tc || !tc->sema || !e || !g || !gen || !sb)
        return;
    for (i = 0; i < gen->nparams; i++) {
        if (gen->params[i].kind == GP_TYPE)
            n++;
        else if (gen->params[i].kind == GP_CONST)
            nc++;
    }
    if (!n && !nc)
        return;
    if (n) {
        v = arena_alloc(tc->sema->arena, (size_t)n * sizeof *v);
        if (!v)
            return;
    } else {
        v = NULL;
    }
    if (nc) {
        cv = arena_alloc(tc->sema->arena, (size_t)nc * sizeof *cv);
        if (!cv)
            return;
    } else {
        cv = NULL;
    }
    for (i = 0; i < gen->nparams; i++) {
        const TyArg *a;

        if (gen->params[i].kind == GP_TYPE) {
            HirTy *ht;

            a = subst_get(sb, gen->owner, i);
            ht = hty_new(tc->sema, HT_NAME, at);
            if (!ht)
                return;
            ht->ty = (a && a->k == TA_TYPE && a->ty) ? a->ty : ty_err(tc->tctx);
            v[k++] = ht;
        } else if (gen->params[i].kind == GP_CONST) {
            const ConstTerm *ct = NULL;

            a = subst_get(sb, gen->owner, i);
            if (a && a->k == TA_TERM && a->term)
                ct = cterm_prune(tc->tctx, a->term);
            if (!ct)
                ct = cterm_val(tc->tctx, 0);
            cv[kc++] = ct;
        }
    }
    e->tyargs.v = v;
    e->tyargs.n = n;
    e->ctargs = (const ConstTerm *const *)cv;
    e->nctargs = nc;
}
static const Type *generic_call_ex(GenCtx *g, Tc *tc, HirExpr *e, const Type *head_ty) {
    HirDef *def = e->a ? e->a->def : NULL;
    const Generics *gen;
    const Type *ft, *inst;
    GCall c;
    TyArg *ex = NULL;
    HirExpr **vals = NULL;
    uint32_t i, k, first_explicit, start, extra, nv = 0;
    bool method, ok = true;

    if (!g || !tc || !def)
        return NULL;
    def = (HirDef *)genh_canon_def(def);
    gen = gen_of(g, genh_decl(def));
    if (!gen || gen->nparams == 0)
        return NULL;
    ft = sema_sig_of(tc, def);
    if (!ft || ft->kind != TY_FN)
        return NULL;

    /* Q109: explicit type/const arguments are the leading arguments, and the
       compiler decides between all explicit and none by the argument count:
       a call with `ft->n` arguments infers every parameter, and any extra
       leading arguments are explicit. A method's rewritten argument list
       starts with its receiver, which is not one of those leading arguments. */
    method = (def->kind == DK_METHOD);
    first_explicit = method ? gen->nhead : 0;
    if (first_explicit > gen->nparams)
        first_explicit = gen->nparams;
    {
        bool has_self = false;

        if (method) {
            for (uint32_t pi = 0; pi < def->as.fn.params.n; pi++) {
                HirDef *pd = def->as.fn.params.v[pi];

                if (pd && pd->kind == DK_PARAM) {
                    const char *pn = pd->name ? intern_str(tc->names, pd->name, NULL) : NULL;

                    has_self = (pn && strcmp(pn, "self") == 0);
                    break;
                }
            }
        }
        start = has_self && e->list.n > 0 ? 1 : 0;
    }
    extra = e->list.n > ft->n ? e->list.n - ft->n : 0;

    if (extra) {
        ex = arena_alloc(g->ar, (size_t)extra * sizeof *ex);
        memset(ex, 0, (size_t)extra * sizeof *ex);
    }
    {
    uint32_t pj = first_explicit;

    for (k = 0; k < extra; k++) {
        HirExpr *a = start + k < e->list.n ? e->list.v[start + k] : NULL;
        GParamKind pk = GP_TYPE;
        const GParam *gp = NULL;

        /* A lifetime parameter is never passed at a call (borrow-checker.md
           §10.6): the k-th explicit argument goes to the k-th non-lifetime
           parameter. Indexing gen->params[first_explicit + k] directly put
           a lifetime parameter in the slot of a type parameter after it. */
        while (pj < gen->nparams && gen->params[pj].kind == GP_LIFETIME)
            pj++;
        if (pj < gen->nparams) {
            gp = &gen->params[pj++];
            pk = gp->kind;
        }


        if (!a) {
            ex[k].k = TA_TYPE;
            ex[k].ty = ty_err(tc->tctx);
            ok = false;
            continue;
        }
        if (pk == GP_CONST) {
            const ConstTerm *ct = tc_const_term(tc, a, gp ? gp->cty : NULL);

            ex[k].k = TA_TERM;
            if (ct) {
                ex[k].term = ct;
            } else {
                ex[k].term = cterm_val(tc->tctx, 0);
                a->ty = ty_err(tc->tctx);
                (void)tc_err(tc, a->pos, E_308,
                             "argument %u of `%s` must be a constant",
                             (unsigned)(k + 1), sym_of(tc, def->name));
                ok = false;
            }
        } else if (is_lifetime_arg(a)) {
            /* Writing a lifetime name as an explicit argument: gcall_open
               reports E308 (an explicit lifetime argument is not allowed at
               a call; borrow-checker.md §10.6). */
            ex[k].k = TA_REGION;
            a->ty = ty_err(tc->tctx);
        } else if (hk_is_type_expr(a)) {
            const Type *t = hk_elab_type_arg(tc, a);

            ex[k].k = TA_TYPE;
            ex[k].ty = t ? t : ty_err(tc->tctx);
            a->ty = ex[k].ty;
            if (!t)
                ok = false;
        } else {
            /* A value written where a type argument belongs (`id(true, 3)`):
               the kind mismatch is E308, not a silent TY_ERR (#4). */
            ex[k].k = TA_TYPE;
            ex[k].ty = ty_err(tc->tctx);
            a->ty = ex[k].ty;
            (void)tc_err(tc, a->pos, E_308,
                         "argument %u of `%s` must be a type",
                         (unsigned)(k + 1), sym_of(tc, def->name));
            ok = false;
        }
    }
    }
    if (!gcall_open(g, &c, genh_decl(def), gen, ex, extra, e->pos))
        ok = false;
    /* MD-1: a type-application receiver supplies the method's head
       parameters (`Vec(usize).new` binds T = usize). */
    if (ok && head_ty &&
        !gcall_apply_head(g, &c.sb, genh_decl(def), gen, head_ty, e->pos))
        ok = false;

    /* The value arguments in signature order: the receiver (for a method)
       first, then everything after the explicit leading arguments. */
    vals = arena_alloc(g->ar, (size_t)(e->list.n ? e->list.n : 1) * sizeof *vals);
    if (start && e->list.n > 0)
        vals[nv++] = e->list.v[0];
    for (i = start + extra; i < e->list.n; i++)
        vals[nv++] = e->list.v[i];

    inst = ty_apply(tc->tctx, ft, &c.sb);
    if (!inst || inst->kind != TY_FN) {
        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i] && !e->list.v[i]->ty)
                (void)check_expr(tc, e->list.v[i], NULL);
        return e->ty = ty_err(tc->tctx);
    }
    if (ok && nv != inst->n) {
        (void)tc_err(tc, e->pos, E_300, "call expects %u argument%s, found %u",
                     (unsigned)inst->n, inst->n == 1 ? "" : "s", (unsigned)nv);
        ok = false;
    }
    for (i = 0; i < nv; i++) {
        HirExpr *arg = vals[i];

        if (!arg)
            continue;
        if (arg->kind == HX_TYPE) {
            arg->ty = ty_err(tc->tctx);
            (void)tc_err(tc, arg->pos, E_308,
                         "a type was given where a value is expected");
            ok = false;
            continue;
        }
        if (i < inst->n)
            (void)tc_coerce(tc, arg, inst->kids[i]);
        else
            (void)check_expr(tc, arg, NULL);
        if (has_err(arg->ty))
            ok = false;
    }
    if (!ok) {
        /* Type anything still untyped so the verifier never sees a hole. */
        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i] && !e->list.v[i]->ty)
                (void)check_expr(tc, e->list.v[i], NULL);
        return e->ty = ty_err(tc->tctx);
    }
    /* Inference may have bound const parameters while coercing the value
       arguments (a receiver `TensorViewMut(f32, 2)` binds the head `const R`):
       rebuild the instance type before checking constraints and combining
       the result, now that `ty_apply`/`ty_zonk` see the bindings. */
    inst = ty_apply(tc->tctx, ft, &c.sb);
    if (inst && inst->kind == TY_FN)
        inst = ty_zonk(tc->tctx, inst);
    {
        const Env *env = tc ? (const Env *)tc_genv(tc) : NULL;

        if (!env)
            env = gen_env(g);
        if (!env && tc && tc->fn)
            env = gen_body_env(g, genh_decl(tc->fn));
        if (gcall_close(g, env, &c, e->pos))
            return e->ty = ty_err(tc->tctx);
    }
    /* gcall_close improves determining output parameters synchronously
       (`Iterator(I, out T)`), so the result type must be rebuilt before it
       escapes: a stale `Option(?T)` would make the next expression see the
       unresolved variable. */
    inst = ty_apply(tc->tctx, ft, &c.sb);
    if (inst && inst->kind == TY_FN)
        inst = ty_zonk(tc->tctx, inst);
    record_call_targs(tc, e, g, gen, &c.sb, e->pos);
    return e->ty = inst ? inst->elem : ty_err(tc->tctx);
}

static const Type *generic_call(GenCtx *g, Tc *tc, HirExpr *e) {
    return generic_call_ex(g, tc, e, NULL);
}

/* MD-1: a method call through a type-application receiver
   (`Vec(usize).new`, `Map(K, V).new`). method.c has rewritten the call to
   the qualified method; the applied head type binds the method's head
   parameters, while the method's own parameters are inferred by generic_call.
   NULL hands the call back to the type checker's ordinary path when the method is not
   generic (or the generics stage's hooks are not installed). */
static const Type *hooks_type_app_call(void *self, Tc *tc, HirExpr *e,
                                       const Type *head_ty, const Expect *ex) {
    GenCtx *g = self;
    HirDef *def;
    const Generics *gen;

    (void)ex;
    if (!g || !tc || !e || !e->a || !head_ty)
        return NULL;
    if (e->a->kind != HX_QUAL && e->a->kind != HX_DEF)
        return NULL;
    def = e->a->def;
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return NULL;
    if (!genh_is_generic(def))
        return NULL;
    gen = gen_of(g, genh_decl(def));
    if (!gen || !gen->nparams)
        return NULL;
    return generic_call_ex(g, tc, e, head_ty);
}

/* MD-1: a method referenced as a value through a type application
   (`const has = Map(K, V).has;` in a satisfaction). The head parameters are
   substituted from the applied type; a method with own parameters keeps them
   abstract in the signature (the bound-function check unifies them). */
static const Type *hooks_type_app_value(void *self, Tc *tc, HirExpr *e,
                                        const Type *head_ty, const Expect *ex) {
    GenCtx *g = self;
    const HirDef *def;
    const Generics *gen;
    const Type *sig, *inst;
    Subst sb;

    (void)ex;
    if (!g || !tc || !e)
        return NULL;
    if (e->kind == HX_QUAL || e->kind == HX_DEF)
        def = e->def;
    else
        def = (e->a && (e->a->kind == HX_QUAL || e->a->kind == HX_DEF)) ? e->a->def : NULL;
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return NULL;
    sig = sema_sig_of(tc, (HirDef *)def);
    if (!sig || (sig->flags & TF_HAS_ERR))
        return e->ty = ty_err(tc->tctx);
    gen = gen_of(g, genh_decl(def));
    subst_init(&sb, g->ar);
    if (gen && gen->nhead && head_ty &&
        !gcall_apply_head(g, &sb, genh_decl(def), gen, head_ty, e->pos))
        return e->ty = ty_err(tc->tctx);
    inst = ty_apply(tc->tctx, sig, &sb);
    return e->ty = inst ? inst : ty_err(tc->tctx);
}

/* ---- generics D05: qualified requirement operation call `R.op(args...)` ---- */

/* A fresh variable for an inferred type parameter of the operation (the type checker's
   check_call.c has the same helper for generic functions). */
static const Type *rop_fresh_var(GenCtx *g, Pos at) {
    Infer *in = g->tcx ? g->tcx->infer : NULL;

    if (in)
        return infer_fresh(in, VK_GENERAL, at, false);
    return g->tc ? ty_var(g->tc, VK_GENERAL, at, false) : NULL;
}

/* The requirement-operation call form of spec/examples/map.craft:
   `Hash.hash(SipHash13, &k, ^h)` and `Hash.hash(H, &x.id, h)`. the type checker's
   check_qual_op routes `R.op(...)` here only when the first argument is an
   abstract parameter (the body's constraints answer it); a call whose first
   value argument is concrete or a borrow of a parameter has no receiver
   route, so generics answers it from the tables:

     - the operation's own type/const parameters are the leading explicit
       arguments (all or none, Q109); with none they are fresh variables the
       value arguments bind through unification;
     - the requirement's parameters are matched from the operation's declared
       value parameter types against the actual argument types (the receiver
       expression gives `T`);
     - the requirement `R(args)` is resolved by dispatch: to a satisfaction the
       body imports, or to an environment assumption (generics.md §4, H.4).
       Its `where` clause is checked by req_resolve; a failure is E505 at the
       call naming the requirement and arguments;
     - the operation's own `where` (Q175), substituted, is checked the same
       way (`Hasher(H)`).
   The result is the substituted operation result type. Contracts
   (`requires`/`ensures`) are not checked. */
static const Type *req_op_call(void *self, Tc *tc, HirExpr *e) {
    GenCtx *g = self;
    HirExpr *callee;
    const HirDef *base;
    ReqId rid;
    const Req *r;
    const ReqOp *op;
    const Type *ft, *inst;
    Subst sb;
    uint32_t own_n = 0, i, nval, nex;
    HirExpr *vals[16];
    const Type *argty[16];
    bool ok = true;
    Pos at;

    if (!g || !tc || !e || !e->a)
        return NULL;
    callee = e->a;
    /* `Hash.hash(...)` reaches here as a member of the requirement declaration
       (HX_MEMBER with a DK_REQ base) or as a resolved requirement operation
       (HX_QUAL whose definition is the DK_REQ_OP). */
    if (callee->kind == HX_QUAL && callee->def && callee->def->kind == DK_REQ_OP) {
        base = callee->def->parent;
    } else if (callee->kind == HX_MEMBER) {
        base = callee->a ? callee->a->def : NULL;
    } else {
        return NULL;
    }
    if (!base || base->kind != DK_REQ)
        return NULL;
    /* The requirement may come from an included unit, in which case the
       declaration here is the.sci stub and gen_collect_req collects it from
       the interface's record on demand (the same path a `where` predicate
       takes). */
    rid = gen_collect_req(g, base);
    if (!rid)
        rid = req_by_decl(g, base);
    r = rid ? req_get(g, rid) : NULL;
    if (!r)
        return NULL;
    {
        Sym opname = callee->name ? callee->name : callee->def->name;
        int oi = opname ? req_op_index(r, opname) : -1;

        if (oi < 0)
            return NULL;
        op = &r->ops[oi];
    }
    ft = op->sig;
    if (!ft || ft->kind != TY_FN)
        return NULL;
    at = e->pos;
    nval = ft->n;
    if (e->list.n < nval) {
        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i] && !e->list.v[i]->ty)
                (void)check_expr(tc, e->list.v[i], NULL);
        callee->a->ty = ty_err(tc->tctx);
        callee->ty = ty_err(tc->tctx);
        return e->ty = tc_err(tc, at, E_300,
                              "`%s` expects %u argument%s, found %u",
                              sym_of(tc, callee->name), (unsigned)nval,
                              nval == 1 ? "" : "s", (unsigned)e->list.n);
    }
    for (i = 0; i < op->gen.nparams; i++)
        if (op->gen.params[i].kind == GP_TYPE || op->gen.params[i].kind == GP_CONST)
            own_n++;
    nex = e->list.n - nval;
    if (nex > 0 && nex != own_n) {
        for (i = 0; i < e->list.n; i++)
            if (e->list.v[i] && !e->list.v[i]->ty)
                (void)check_expr(tc, e->list.v[i], NULL);
        callee->a->ty = ty_err(tc->tctx);
        callee->ty = ty_err(tc->tctx);
        return e->ty = tc_err(tc, at, nex < own_n ? E_309 : E_300,
                              "`%s` takes %u type and constant argument%s; give all of "
                              "them or none (got %u)",
                              sym_of(tc, callee->name), (unsigned)own_n,
                              own_n == 1 ? "" : "s", (unsigned)nex);
    }
    subst_init(&sb, g->ar);
    {
        uint32_t pi = 0, ai = 0;

        for (i = 0; i < op->gen.nparams; i++) {
            const GParam *p = &op->gen.params[i];
            TyArg v;

            memset(&v, 0, sizeof v);
            if (p->kind == GP_LIFETIME)
                continue;
            if (p->kind == GP_TYPE) {
                HirExpr *a = pi < nex ? e->list.v[pi] : NULL;
                const Type *t = NULL;

                if (a) {
                    t = hk_elab_type_arg(tc, a);
                    if (!t) {
                        (void)tc_err(tc, a->pos, E_308,
                                     "argument %u of `%s` must be a type",
                                     (unsigned)(pi + 1), sym_of(tc, callee->name));
                        t = ty_err(tc->tctx);
                        ok = false;
                    }
                    a->ty = t;
                    if (a->kind == HX_CALL)
                        hk_type_child_tys(tc, a);
                } else {
                    t = rop_fresh_var(g, at);
                }
                v.k = TA_TYPE;
                v.ty = t;
            } else {
                HirExpr *a = pi < nex ? e->list.v[pi] : NULL;
                const ConstTerm *ct = NULL;

                if (a) {
                    ct = tc_const_term(tc, a, p->cty);
                    if (!ct) {
                        a->ty = ty_err(tc->tctx);
                        (void)tc_err(tc, a->pos, E_308,
                                     "argument %u of `%s` must be a constant",
                                     (unsigned)(pi + 1), sym_of(tc, callee->name));
                        ok = false;
                        ct = cterm_val(g->tc, 0);
                    }
                } else {
                    ct = NULL; (void)ai;
                }
                v.k = TA_TERM;
                v.term = ct;
            }
            subst_bind(&sb, op->gen.owner, i, v);
            pi++;
            ai++;
        }
    }
    for (i = 0; i < nval; i++)
        vals[i] = e->list.v[nex + i];
    inst = ty_apply(g->tc, ft, &sb);
    if (!inst || inst->kind != TY_FN)
        return NULL;
    /* The actual argument types, then the requirement's parameters from the
       operation's declared parameter types (one-way match, H.4's rule). */
    for (i = 0; i < nval; i++) {
        const Type *t = vals[i] ? check_expr(tc, vals[i], NULL) : NULL;

        argty[i] = t ? t : ty_err(tc->tctx);
        if (has_err(argty[i]))
            ok = false;
    }
    /* generics MD-2: `R.op(d,...)` whose receiver is a trait object of R is a
       virtual dispatch through the object's vtable (generics.md §5), not a
       resolution of `R(dyn_ref(...))` (which is not a satisfaction). */
    if (ok && nval >= 1 && argty[0] && ty_prune(argty[0])->kind == TY_DYN) {
        const Type *dt = tc_dyn_qual_call(tc, e, r, op, (uint32_t)(op - r->ops),
                                          vals, nval);

        if (dt)
            return e->ty = dt;
    }
    for (i = 0; i < nval && ok; i++)
        (void)ty_match(g->tc, inst->kids[i], argty[i], r->def, &sb);
    inst = ty_apply(g->tc, ft, &sb);
    if (!inst || inst->kind != TY_FN)
        return NULL;
    {
        const Type **rargs = r->gen.nparams
            ? arena_alloc(g->ar, (size_t)r->gen.nparams * sizeof *rargs) : NULL;
        uint32_t nr = 0;
        const Env *env = (const Env *)tc_genv(tc);

        if (!env)
            env = gen_body_env(g, genh_decl(tc->fn));
        for (i = 0; i < r->gen.nparams; i++) {
            const GParam *p = &r->gen.params[i];
            const TyArg *v;

            if (p->kind == GP_LIFETIME)
                continue;
            v = subst_get(&sb, r->def, i);
            if (p->kind == GP_TYPE)
                rargs[nr++] = v && v->k == TA_TYPE && v->ty ? v->ty : ty_err(g->tc);
            else if (p->kind == GP_CONST)
                rargs[nr++] = NULL;
        }
        if (nr && ok) {
            Resolution res = req_resolve(g, env, rid, rargs, nr, RM_STRICT);

            if (res.kind != RES_FOUND && res.kind != RES_ASSUMED &&
                res.kind != RES_BUILTIN) {
                if (g->dg) {
                    const char *rn = r->name && g->in ? intern_str(g->in, r->name, NULL) : "?";

                    (void)diag_unsat(g, at, &res, rid, rargs, nr, rn);
                }
                ok = false;
            }
        }
        /* The operation's own `where` (Q175), substituted. */
        for (i = 0; i < op->gen.nwhere && ok; i++) {
            const Pred *p = &op->gen.where[i];
            const Type **pa = p->nargs
                ? arena_alloc(g->ar, (size_t)p->nargs * sizeof *pa) : NULL;
            uint32_t j;
            Resolution res;

            for (j = 0; j < p->nargs; j++)
                pa[j] = p->args[j] ? ty_apply(g->tc, p->args[j], &sb) : NULL;
            res = req_resolve(g, env, p->req, pa, p->nargs, RM_STRICT);
            if (res.kind == RES_FOUND || res.kind == RES_ASSUMED ||
                res.kind == RES_BUILTIN)
                continue;
            if (g->dg)
                (void)diag_unsat(g, at, &res, p->req, pa, p->nargs,
                                 "requirement operation");
            ok = false;
        }
    }
    /* Coerce the value arguments against the substituted signature. */
    for (i = 0; i < nval; i++) {
        if (!vals[i] || has_err(argty[i]) || has_err(inst->kids[i]))
            continue;
        if (!tc_coerce(tc, vals[i], inst->kids[i]))
            ok = false;
    }
    callee->a->ty = ty_err(tc->tctx);
    callee->ty = ty_err(tc->tctx);
    if (!ok)
        return e->ty = ty_err(tc->tctx);
    return e->ty = inst->elem;
}

static const Type *hooks_call(void *self, Tc *tc, HirExpr *e, const Expect *ex) {
    GenCtx *g = self;
    HirDef *def;

    (void)ex;
    if (!g || !tc || !e || !e->a)
        return NULL;
    if (e->a->kind != HX_DEF && e->a->kind != HX_QUAL)
        return NULL;
    def = e->a->def;
    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return NULL;
    /* A declared generic function goes through gcall_open/gcall_close. A
       private function with omitted types is generalised into a scheme on
       its first call, and every later call must still take the scheme path:
       routing it through generic_call would drop the call-site plain-value
       check (Q100, CB-2). Decide by the declaration, not by whether
       generalisation has since filled the Generics. */
    {
        const HirDef *cdef = genh_canon_def(def);

        if ((cdef->flags2 & F2_INFERRED_SCHEME) != 0)
            return scheme_call(g, tc, e, def);
        if (genh_is_generic(def) && gen_of(g, genh_decl(cdef)) &&
            gen_of(g, genh_decl(cdef))->nparams)
            return generic_call(g, tc, e);
    }
    return scheme_call(g, tc, e, def);
}

/* ---- the table ---- */

bool gen_hooks_install(GenCtx *g) {
    TcGenHooks *h;
    Tc *tc;

    if (!g || !g->tc)
        return false;
    tc = g->tcx;
    if (!tc)
        return false;
    /* Not collected yet: the generics stage's SatHost would answer `satisfy` from empty
       tables (see the note at the top). gen_install's session-init call stops
       here; 's driver calls again once the tables exist. */
    if (req_count(g) == 0 && sattab_count(g) == 0 && inst_count(g) == 0)
        return false;
    h = arena_alloc(g->ar, sizeof *h);
    memset(h, 0, sizeof *h);
    h->self = g;
    h->check_item = hooks_check_item;
    h->call = hooks_call;
    h->ctor_dyn = ty_ctor_dyn;        /* dynobj_ctor.c (C08, generics) */
    h->param_use = gen_param_use;     /* op_lookup.c; see the fallback below */
    h->req_op = req_op_call;          /* generics D05: qualified requirement operation call */
    h->type_app_call = hooks_type_app_call;    /* MD-1: Type(args).method(...) */
    h->type_app_value = hooks_type_app_value;  /* MD-1: Type(args).method as a value */
    tc_set_gen_hooks(tc, h);
    return true;
}

