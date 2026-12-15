#include "sema/gen_hir.h"
#include "sema/hir_core.h"
#include "sema/infer.h"
#include "sema/tc.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"

/* M4b B17: the TcGenHooks M4 installs in M3's typer (typer.h, Requirement 12,
   Requirement 13, Requirement 17, decision R2-9: registration, not weak
   symbols).

   `gen_hooks_install` fills the four callbacks and hands the table to
   `tc_set_gen_hooks`.  The table lives in the GenCtx arena: `tc_set_gen_hooks`
   stores the pointer, not a copy, so it must outlive the session.

     check_item  collects and checks a generic item.  Today it answers "not
                 handled": M3 then skips the generic body exactly as with its
                 default hook, and B18's gen_driver (with B15's check_body.c)
                 is what checks generic items.  The hook stays here as the
                 seam that file fills.
     call        a call whose callee is a generic function, or a private
                 function the body did not fully determine (M3's call.c:
                 `generic_fn` or `has_scheme(ct)` or F2_NEEDS_GENERALISE).
                 A private inferred function is generalised by scheme.c (B16)
                 on its first call and instantiated here with fresh variables;
                 its inferred `where` predicates are checked with E505
                 (scheme_check_preds) and its omitted parameter/return types
                 are checked against the plain-value restriction with M3's
                 E305 (tc_require_plain, Q100).  A recursive inferred function
                 is monomorphic: the call unifies with the function's own
                 scheme variables.  A call of a declared generic function
                 needs B14's gcall_open/gcall_close: until check_call.c lands
                 the branch reports M3's internal E399.
     param_use   op_lookup.c (B09): the operation a requirement of the body's
                 Env provides for a TY_PARAM operand.  See the fallback
                 definition at the bottom of this file.
     ctor_dyn    dynobj_ctor.c (D08, M4c): NULL until that file lands, so a
                 dyn_* constructor keeps ty_ctor.c's internal E399.

   When the hooks go in.  M4's SatHost (sat_host.c) answers `satisfy` from the
   requirement tables, which are empty until the generics stage collects the
   unit.  Installing the host before that turns every `satisfy` of the existing
   suite into an E505 (the M3-era `sat_simple` host answers from the HIR
   directly).  `gen_install` (gen_stage.c) calls this at session init, before
   any collection: the tables are empty then, so this returns false and M3's
   sat_simple host stays.  B18's driver calls it again after it has collected
   the unit's requirements and satisfactions; req_count/sattab_count are then
   non-zero, the hooks and the host go in together, and every later call
   installs the same table (idempotent).  `gen_stage.c` installs the SatHost
   itself, right after this returns true. */

/* ---- small helpers ---- */

static const char *sym_of(const Tc *tc, Sym s) {
    return s && tc && tc->names ? intern_str(tc->names, s, NULL) : "?";
}

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

/* A type that still holds an unbound variable: a predicate on it, or an
   instantiation by it, cannot be decided yet.  TF_HAS_VAR is structural and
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
    (void)self;
    (void)tc;
    (void)it;
    /* Not handled: M3 skips the generic body (sema_check_unit), and B18's
       driver checks the item after collection.  B15's check_body.c replaces
       this function with the real one (Env, implied bounds, tc_set_genv,
       tc_check_fn_body, wf_drain) when it lands. */
    return false;
}

/* ---- the argument list of a scheme instantiation ---- */

/* Unify every argument with the instantiated parameter type.  Mirrors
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
   is inferred only to a plain value type.  The check is M3's E305
   (tc_require_plain); a hole inside a written constructor (`x: ref(_)`) is
   unrestricted. */
static void plain_slots(Tc *tc, HirExpr *e, const HirDef *def, const Type *inst) {
    uint32_t i, k = 0;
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
            (void)tc_require_plain(tc, inst->kids[k], e->pos, what);
        }
        k++;
    }
    if (!def->as.fn.ret || def->as.fn.ret->kind == HT_HOLE) {
        snprintf(what, sizeof what, "the result of '%s'", sym_of(tc, def->name));
        (void)tc_require_plain(tc, inst->elem, e->pos, what);
    }
}

/* M6 monomorphises each concrete instantiation of an inferred function, so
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

    ft = sig_of(tc, def);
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
    ft = sig_of(tc, def);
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
    plain_slots(tc, e, def, inst);
    snprintf(why, sizeof why, "inferred from the body of '%s'", sym_of(tc, def->name));
    (void)scheme_check_preds(g, tc, gen, &sb, e->pos, why);
    intern_inst(g, tc, def, gen, &sb, e->pos);
    return e->ty = inst->elem;
}

/* ---- call of a declared generic function ---- */

static const Type *generic_call(GenCtx *g, Tc *tc, HirExpr *e) {
    uint32_t i;

    (void)g;
    /* M4b B14's check_call.c opens and closes the GCall here (gcall_open,
       gcall_close -- declared in generics.h): explicit arguments all-or-none
       E309, kinds E308, omitted type arguments as fresh variables, then each
       `where` predicate substituted and resolved (E505) and the instantiation
       interned.  Until that file lands, a call of a declared generic keeps
       M3's default answer.  The arguments are typed here so the verifier never
       sees an untyped node. */
    for (i = 0; i < e->list.n; i++)
        if (e->list.v[i] && !e->list.v[i]->ty)
            (void)check_expr(tc, e->list.v[i], NULL);
    return tc_err(tc, e->pos, E_399, "call to generic code is not implemented yet");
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
    if (genh_is_generic(def))
        return generic_call(g, tc, e);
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
    /* Not collected yet: M4's SatHost would answer `satisfy` from empty
       tables (see the note at the top).  gen_install's session-init call stops
       here; B18's driver calls again once the tables exist. */
    if (req_count(g) == 0 && sattab_count(g) == 0 && inst_count(g) == 0)
        return false;
    h = arena_alloc(g->ar, sizeof *h);
    memset(h, 0, sizeof *h);
    h->self = g;
    h->check_item = hooks_check_item;
    h->call = hooks_call;
    h->ctor_dyn = NULL;               /* dynobj_ctor.c (D08, M4c) when it lands */
    h->param_use = gen_param_use;     /* op_lookup.c (B09); see the fallback below */
    tc_set_gen_hooks(tc, h);
    return true;
}

/* ---- temporary: B09's op_lookup.c defines gen_param_use ----

   m4b-solve (f4795cd) adds op_lookup.c with the real hook, reading the
   operation from the body's Env; the declaration is the one in generics.h and
   the table above already names it.  Until that branch merges, this fallback
   keeps the hook table complete and answers exactly what M3's default hook
   answers for a TY_PARAM operand: the internal E399.  DELETE this definition
   when op_lookup.c lands. */

const Type *gen_param_use(void *self, Tc *tc, HirExpr *e, ParamUse use, const Type *recv) {
    (void)self;
    (void)use;
    (void)recv;
    if (!tc)
        return NULL;
    return tc_err(tc, e ? e->pos : (Pos){ 0, 0 }, E_399,
                  "use of a type parameter is not implemented yet");
}
