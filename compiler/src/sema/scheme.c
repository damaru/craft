#include "sema/gen_hir.h"
#include "sema/hir_core.h"
#include "sema/tc.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"

/* scheme generalisation of private functions with omitted types
   (Requirement 17, type-inference.md §5, Q99, Q100).

   typeck already types such a function monomorphically: an omitted parameter or
   return type, and a hole `_` in a written signature, is a TY_VAR marked
   `scheme` (sig.c: mk_scheme), the body solves what it can, `sig_finish`
   reports E305 for an omitted type the body solved to a non-plain-value
   constructor and sets F2_NEEDS_GENERALISE while a scheme variable is still
   free. typeck does not generalise: it leaves the free scheme variables alone and
   routes every call of the function to TcGenHooks.call (call.c: has_scheme(ct)
   or F2_NEEDS_GENERALISE).

   This file is the generalisation half:

     - `scheme_generalise` turns the free scheme variables of one function into
       a `Generics` -- one leading `T: type` parameter each -- together with the
       predicates the body implied as its `where`; each variable is bound to
       its new TY_PARAM so a following ty_zonk rewrites the signature and the
       body. The body of a generalised private function is then the body of an
       ordinary generic function: checked once, under its `where`.
     - `scheme_of_fn` collects the free scheme variables from the signature of
       one private function, reads the `Req` obligations of its typed body into
       inferred predicates, generalises the function once and records the
       result with gen_def. It never reports a diagnostic.
     - `scheme_check_fn` is the definition-time entry for 's driver: it
       generalises, and reports E311 for the two conditions type-inference.md
       §5 makes definition errors:
         * a `HasField`/`HasMethod` left stuck on an unconstrained scheme
           variable (`x.f`, `x.m`), which no `where` predicate can express --
           the error asks for the parameter's type;
         * a recursive function that still has an unconstrained type once its
           recursive call sites were unified with its own signature (a
           recursive inferred function is monomorphic, no polymorphic
           recursion: "write an explicit return type").
     - `scheme_check_preds` is the call half: the inferred `where` predicates
       substituted with the call's instantiation are resolved once their
       arguments are concrete, and are E505 through `diag_unsat` when no
       satisfaction exists (Q99: the body is checked once at its definition; a
       call checks only those predicates).

   What becomes an inferred `where`. The requirement calls of the typed body
   (`HK_REQCALL`, which typeck builds for `==`/`<`, indexing, `?`, `Deref` and the
   method calls a requirement provides) whose type arguments still mention a
   scheme variable: after the body check these are exactly the `Req`
   obligations on unconstrained variables that Q99 speaks of. The `OB_REQ`
   obligations typeck may defer instead are 's solver (solve_req.c), whose
   `solve_req_defer` records the same `Pred`s; its `scheme_generalise` is the
   same entry as this file's (the unmerged m4b-solve branch carries a second
   definition -- only one survives the merge).

   The plain-value-type restriction of Q100 stays the type checker's: `sig_finish` reports
   E305 for an omitted type the body solved to a non-plain-value constructor,
   and the call hook (gen_hooks.c) asks `tc_require_plain` for the instantiated
   type of an omitted parameter or return type. Nothing here emits E305, and
   no diagnostic code outside E311/E505 is used. */

/* ---- small type predicates ---- */

/* A scheme variable that the body did not solve: the variable generalisation
   turns into a parameter. */
static bool free_scheme(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_VAR && t->var && !t->var->bound && t->var->scheme;
}

/* Does `t` mention such a variable anywhere? */
static bool mentions_scheme(const Type *t) {
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return false;
    if (free_scheme(t))
        return true;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        return mentions_scheme(t->elem);
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (mentions_scheme(t->kids[i]))
                return true;
        return mentions_scheme(t->elem);
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        for (i = 0; i < t->n; i++)
            if (mentions_scheme(t->kids[i]))
                return true;
        return false;
    default:
        return false;
    }
}

/* True when `t` still holds an unbound variable (so a predicate on it cannot
   be answered yet). */
static bool has_open_var(const Type *t) {
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_VAR && t->var && !t->var->bound)
        return true;
    /* TF_HAS_VAR is structural and stays set after a variable is bound
       (sat_simple.c), so the walk must look inside, not trust the flag. */
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        return has_open_var(t->elem);
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (has_open_var(t->kids[i]))
                return true;
        return has_open_var(t->elem);
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        for (i = 0; i < t->n; i++)
            if (has_open_var(t->kids[i]))
                return true;
        return false;
    default:
        return false;
    }
}

/* ---- scheme variables of a signature ---- */

typedef struct SVars {
    SchemeVar *v;
    uint32_t n, cap;
} SVars;

static void sv_add(GenCtx *g, SVars *sv, const Type *var) {
    SchemeVar *nv;
    uint32_t i, cap;

    if (!free_scheme(var))
        return;
    var = ty_prune(var);
    for (i = 0; i < sv->n; i++)
        if (ty_prune(sv->v[i].var) == var)
            return;
    if (sv->n == sv->cap) {
        cap = sv->cap ? sv->cap * 2 : 4;
        nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);
        if (sv->n)
            memcpy(nv, sv->v, (size_t)sv->n * sizeof *nv);
        sv->v = nv;
        sv->cap = cap;
    }
    sv->v[sv->n].var = var;
    sv->v[sv->n].name = 0;
    sv->n++;
}

/* Free scheme variables of an elaborated type, in source order. */
static void ty_vars_add(GenCtx *g, SVars *sv, const Type *t) {
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return;
    if (free_scheme(t)) {
        sv_add(g, sv, t);
        return;
    }
    if (t->elem)
        ty_vars_add(g, sv, t->elem);
    for (i = 0; t->kids && i < t->n; i++)
        ty_vars_add(g, sv, t->kids[i]);
}

/* The free scheme variables of a private function's elaborated signature,
   in parameter declaration order then the return type. Reading the
   elaborated Type (not every syntactic `_`) leaves lifetime elision holes
   out: `slice(_, T)` elides a region, not a scheme type variable. */
static void sig_vars(GenCtx *g, const HirDef *fn, SVars *sv) {
    uint32_t i;

    if (!fn)
        return;
    if (fn->ty && fn->ty->kind == TY_FN) {
        for (i = 0; i < fn->ty->n; i++)
            ty_vars_add(g, sv, fn->ty->kids[i]);
        ty_vars_add(g, sv, fn->ty->elem);
        return;
    }
    for (i = 0; i < fn->as.fn.params.n; i++) {
        HirDef *p = fn->as.fn.params.v[i];

        if (p && p->kind == DK_PARAM && p->ty)
            ty_vars_add(g, sv, p->ty);
    }
}

/* ---- the body walk: recursion, stuck accesses, induced predicates ---- */

typedef struct SScan {
    GenCtx *g;
    const HirDef *fn;
    bool recursive;                /* the body names `fn` itself */
    bool stuck_access;             /* a member access on a free scheme variable */
    Pos stuck_at;
    Pred *preds;
    uint32_t npreds, cappred;
} SScan;

static void scan_expr(SScan *s, HirExpr *e);
static void scan_block(SScan *s, HirBlock *b);
static void scan_stmt(SScan *s, HirStmt *st);

static bool same_arg(const Type *a, const Type *b) {
    a = ty_prune(a);
    b = ty_prune(b);
    return a == b || (a && b && a->shape == b->shape);
}

static void pred_add(SScan *s, ReqId req, const Type *const *args, uint32_t nargs, Pos at) {
    GenCtx *g = s->g;
    Pred *np;
    uint32_t i, cap;
    bool dup = false;

    for (i = 0; i < s->npreds; i++) {
        const Pred *q = &s->preds[i];
        uint32_t k;

        if (q->req != req || q->nargs != nargs)
            continue;
        dup = true;
        for (k = 0; k < nargs; k++)
            if (!same_arg(q->args[k], args[k])) {
                dup = false;
                break;
            }
        if (dup)
            return;
    }
    if (s->npreds == s->cappred) {
        cap = s->cappred ? s->cappred * 2 : 4;
        np = arena_alloc(g->ar, (size_t)cap * sizeof *np);
        if (s->npreds)
            memcpy(np, s->preds, (size_t)s->npreds * sizeof *np);
        s->preds = np;
        s->cappred = cap;
    }
    s->preds[s->npreds].req = req;
    s->preds[s->npreds].nargs = nargs;
    s->preds[s->npreds].at = at;
    s->preds[s->npreds].args = NULL;
    if (nargs) {
        const Type **cp = arena_alloc(g->ar, (size_t)nargs * sizeof *cp);

        for (i = 0; i < nargs; i++)
            cp[i] = args[i];
        s->preds[s->npreds].args = cp;
    }
    s->npreds++;
}

/* A requirement call of the typed body whose requirement arguments still
   mention a scheme variable: `R(T)` becomes an inferred predicate. The tuple
   is the call's type arguments (`tyargs`), which is the requirement's
   parameter list, not the operation's own value arguments. */
static void scan_reqcall(SScan *s, HirExpr *e, const HirCore *c) {
    GenCtx *g = s->g;
    const Type **args;
    uint32_t i, n = c->u.reqcall.tyargs.n;
    bool open = false;
    ReqId r;

    if (!g || !c->u.reqcall.req || n == 0)
        return;
    args = arena_alloc(g->ar, (size_t)n * sizeof *args);
    for (i = 0; i < n; i++) {
        HirTy *ht = c->u.reqcall.tyargs.v[i];

        args[i] = ht ? ty_prune(ht->ty) : NULL;
        if (mentions_scheme(args[i]))
            open = true;
    }
    if (!open)
        return;
    r = req_by_decl(g, genh_canon_def(c->u.reqcall.req));
    if (!r)
        r = gen_collect_req(g, c->u.reqcall.req);
    if (!r)
        return;
    pred_add(s, r, (const Type *const *)args, n, e->pos);
}

/* A field or method access whose receiver is a still-unconstrained scheme
   variable and whose own type is still a fresh variable: typeck deferred a
   `HasField`/`HasMethod` obligation (`strukt.c`, `method.c`) that no `where`
   can express (type-inference.md §5, §6.2). */
static void scan_member(SScan *s, HirExpr *e) {
    const Type *bt, *et;

    if (s->stuck_access || !e || !e->a)
        return;
    bt = ty_prune(e->a->ty);
    if (bt && (bt->flags & TF_HAS_ERR))
        return;
    if (bt && bt->kind == TY_PARAM)
        return;                       /* an abstract parameter: op_lookup's E512 */
    if (!bt || bt->kind != TY_VAR)
        return;
    /* Only an unconstrained variable (not a literal's `?I`/`?F`). */
    et = ty_prune(e->ty);
    if (et && (et->flags & TF_HAS_ERR))
        return;
    if (et && !(et->kind == TY_VAR && et->var && !et->var->bound && !et->var->scheme))
        return;                       /* the access resolved after all */
    s->stuck_access = true;
    s->stuck_at = e->pos;
}

static void scan_expr(SScan *s, HirExpr *e) {
    const HirCore *c;
    uint32_t i;

    if (!e)
        return;
    if ((e->kind == HX_DEF || e->kind == HX_QUAL) && e->def && e->def == s->fn)
        s->recursive = true;
    if (e->kind == HX_MEMBER)
        scan_member(s, e);
    c = hir_core(e);
    if (c && e->kind == HK_REQCALL) {
        scan_reqcall(s, e, c);
        for (i = 0; i < c->u.reqcall.args.n; i++)
            scan_expr(s, c->u.reqcall.args.v[i]);
        for (i = 0; i < c->u.reqcall.tyargs.n; i++) {
            HirTy *ht = c->u.reqcall.tyargs.v[i];

            scan_expr(s, ht ? ht->len : NULL);
            scan_expr(s, ht ? ht->expr : NULL);
        }
        return;
    }
    if (c) {
        switch (e->kind) {
        case HK_COERCE: scan_expr(s, c->u.coerce.operand); break;
        case HK_INDEX_BI: scan_expr(s, c->u.index.key); break;
        case HK_VIEW:
            scan_expr(s, c->u.view.lo);
            scan_expr(s, c->u.view.hi);
            break;
        default: break;
        }
    }
    scan_expr(s, e->a);
    scan_expr(s, e->b);
    scan_expr(s, e->c);
    for (i = 0; i < e->list.n; i++)
        scan_expr(s, e->list.v[i]);
    scan_block(s, e->block);
    for (i = 0; i < e->narms; i++) {
        scan_expr(s, e->arms[i].guard);
        scan_expr(s, e->arms[i].body);
    }
}

static void scan_block(SScan *s, HirBlock *b) {
    uint32_t i;

    if (!b)
        return;
    for (i = 0; i < b->stmts.n; i++)
        scan_stmt(s, b->stmts.v[i]);
    scan_expr(s, b->tail);
}

static void scan_stmt(SScan *s, HirStmt *st) {
    uint32_t i;

    if (!st)
        return;
    switch (st->kind) {
    case HS_ITEM:
        return;
    case HS_LET:
        scan_expr(s, st->init);
        return;
    case HS_ASSIGN:
        scan_expr(s, st->e);
        scan_expr(s, st->init);
        return;
    case HS_FOR:
        if (st->init)
            scan_stmt(s, (HirStmt *)(void *)st->init);
        scan_expr(s, st->e);
        scan_block(s, st->then);
        return;
    case HS_IF:
        scan_expr(s, st->e);
        scan_block(s, st->then);
        scan_block(s, st->els);
        return;
    default:
        scan_expr(s, st->e);
        scan_expr(s, st->init);
        scan_block(s, st->then);
        scan_block(s, st->els);
        if (st->kids)
            for (i = 0; i < st->kids->n; i++)
                scan_stmt(s, st->kids->v[i]);
        return;
    }
}

static void scan_fn(GenCtx *g, const HirDef *fn, SScan *s) {
    memset(s, 0, sizeof *s);
    s->g = g;
    s->fn = fn;
    if (fn && (fn->kind == DK_FN || fn->kind == DK_METHOD) && fn->as.fn.body)
        scan_block(s, fn->as.fn.body);
}

/* ---- the generalisation constructor (Requirement 17, 's entry) ---- */

static Sym default_param_name(GenCtx *g, uint32_t i) {
    char buf[24];

    if (!g || !g->in)
        return 0;
    snprintf(buf, sizeof buf, "T%u", (unsigned)i);
    return intern(g->in, buf, strlen(buf));
}

Generics *scheme_generalise(GenCtx *g, Decl fn, SchemeVar *vars, uint32_t nvars,
                            const Pred *reqs, uint32_t nreqs) {
    Generics *gen;
    uint32_t i, j;

    if (!g || !fn || !g->tc)
        return NULL;
    if (nvars == 0 && nreqs == 0)
        return NULL;
    gen = arena_alloc(g->ar, sizeof *gen);
    memset(gen, 0, sizeof *gen);
    gen->owner = fn;
    gen->nhead = 0;
    gen->nparams = nvars;
    if (nvars) {
        GParam *ps = arena_alloc(g->ar, (size_t)nvars * sizeof *ps);

        memset(ps, 0, (size_t)nvars * sizeof *ps);
        for (i = 0; i < nvars; i++) {
            ps[i].kind = GP_TYPE;
            ps[i].name = (vars[i].name ? vars[i].name : default_param_name(g, i));
        }
        gen->params = ps;
    }
    /* Bind each scheme variable to its parameter. ty_zonk then rewrites every
       type that mentions the variable (the signature, the body and the
       predicates). */
    for (i = 0; i < nvars; i++) {
        const Type *v = ty_prune(vars[i].var);
        const Type *pt = ty_param(g->tc, fn, i);

        if (v && v->kind == TY_VAR && v->var && !v->var->bound)
            v->var->bound = pt;
    }
    gen->nwhere = nreqs;
    if (nreqs) {
        Pred *ws = arena_alloc(g->ar, (size_t)nreqs * sizeof *ws);

        memset(ws, 0, (size_t)nreqs * sizeof *ws);
        for (i = 0; i < nreqs; i++) {
            ws[i].req = reqs[i].req;
            ws[i].at = reqs[i].at;
            ws[i].nargs = reqs[i].nargs;
            if (reqs[i].nargs) {
                const Type **a = arena_alloc(g->ar, (size_t)reqs[i].nargs * sizeof *a);

                for (j = 0; j < reqs[i].nargs; j++)
                    a[j] = reqs[i].args && reqs[i].args[j]
                               ? ty_zonk(g->tc, reqs[i].args[j]) : NULL;
                ws[i].args = a;
            }
        }
        gen->where = ws;
    }
    /* Make the synthesized generic parameters visible to the HIR/lowering
       side as well as to the sema Generics table. Lowering decides
       `lv_fn_needs_mono` from `as.fn.gen.params`; without this an inferred
       private function was emitted as one C template with TY_PARAM types
       mapped to void/pointer placeholders instead of per instantiation. */
    {
        HirDef *hd = genh_def_mut(fn);
        Sema *s = g->tcx && g->tcx->sema ? g->tcx->sema : NULL;

        if (hd) {
            hd->flags2 |= F2_INFERRED_SCHEME;
            if (s && nvars && hd->as.fn.gen.params.n == 0) {
                HirDef **pv = arena_alloc(s->arena, (size_t)nvars * sizeof *pv);

                for (i = 0; i < nvars; i++) {
                    pv[i] = hdef_new(s, DK_TPARAM, gen->params[i].name,
                                     hd->pos, hd->unit);
                    if (pv[i])
                        pv[i]->parent = hd;
                }
                hd->as.fn.gen.params.v = pv;
                hd->as.fn.gen.params.n = nvars;
            }
        }
    }
    return gen;
}

bool scheme_recursive(GenCtx *g, Decl fn) {
    SScan s;
    const HirDef *hd = genh_def(fn);

    if (!g || !hd)
        return false;
    scan_fn(g, hd, &s);
    return s.recursive;
}

/* ---- the definition-time entry ---- */

/* An inferred private function: `fn`/method, no declared generics, an explicit
   signature (pub, extern, prelude) excluded -- the same boundary sig.c draws
   for the E305 check. */
static bool inferred_private(const HirDef *fn) {
    if (!fn || (fn->kind != DK_FN && fn->kind != DK_METHOD))
        return false;
    if (fn->flags & (DF_PUB | DF_FOREIGN))
        return false;
    if (fn->unit && fn->unit->provided)
        return false;
    if (genh_is_generic(fn) && !(fn->flags2 & F2_INFERRED_SCHEME))
        return false;
    return fn->as.fn.body != NULL;
}

Generics *scheme_of_fn(GenCtx *g, Tc *tc, HirDef *fn) {
    const Generics *old;
    Generics *gen;
    SVars sv;
    SScan s;

    if (!g || !fn)
        return NULL;
    if (!tc)
        tc = g->tcx;
    if (!tc || !g->tc)
        return NULL;
    if (!inferred_private(fn))
        return NULL;
    /* gen_collect_unit registers a `Generics` for every declaration, so a
       private inferred function already has one -- with no parameters. Only
       a generalised function (or one with a written `where` clause) has
       anything in it; taking the empty collected entry as "already done"
       returned a scheme with nparams == 0, and every call then unified with
       the function's own scheme variables monomorphically, so a second call
       at another type was E300 (#5). */
    old = gen_of(g, genh_decl(fn));
    if (old && (old->nparams || old->nwhere))
        return (Generics *)(void *)old;
    if (scheme_recursive(g, genh_decl(fn)))
        return NULL;                  /* recursive: monomorphic (type-inference.md §5) */
    memset(&sv, 0, sizeof sv);
    sig_vars(g, fn, &sv);
    if (sv.n == 0)
        return NULL;
    scan_fn(g, fn, &s);
    gen = scheme_generalise(g, genh_decl(fn), sv.v, sv.n, s.preds, s.npreds);
    if (!gen)
        return NULL;
    gen_def(g, genh_decl(fn), gen);
    /* The signature, the body and the holes now mention TY_PARAM(owner = fn):
       the function is an ordinary generic one from here on. */
    if (fn->unit)
        hir_zonk(tc->tctx, fn->unit);
    return gen;
}

uint32_t scheme_check_fn(GenCtx *g, Tc *tc, HirDef *fn) {
    SScan s;
    SVars sv;
    uint32_t errs = 0;

    if (!g || !fn)
        return 0;
    if (!tc)
        tc = g->tcx;
    if (!tc || !g->tc || !inferred_private(fn))
        return 0;

    /* A field or method access typeck left stuck on an unconstrained scheme
       variable is E311 at the definition (type-inference.md §5). the type checker's own
       stuck-obligation report (infer.c: report_stuck) has already said so for
       the common path (`signature.ty` failed the body); this catches an access
       no obligation was raised for, and only when the body did not fail. */
    scan_fn(g, fn, &s);
    if (s.stuck_access && fn->state != DS_ERROR) {
        (void)tc_err(tc, s.stuck_at, E_311,
                     "cannot infer a field or method on an unconstrained type; "
                     "annotate the parameter's type");
        errs++;
    }

    if (s.recursive) {
        /* Recursive inferred functions are monomorphic: every recursive call
           unified with the function's own signature, so a variable still free
           now has no type at all ("if ambiguous, the compiler asks for an
           explicit return type"). */
        memset(&sv, 0, sizeof sv);
        sig_vars(g, fn, &sv);
        if (sv.n && fn->state != DS_ERROR) {
            const Type *v = ty_prune(sv.v[0].var);

            (void)tc_err(tc, v && v->var ? v->var->origin : fn->pos, E_311,
                         "cannot infer the type of recursive function; write "
                         "an explicit return type");
            errs++;
        }
        return errs;                  /* never generalised */
    }

    (void)scheme_of_fn(g, tc, fn);
    return errs;
}

/* ---- the call half: inferred `where` predicates (E505) ---- */

uint32_t scheme_check_preds(GenCtx *g, Tc *tc, const Generics *gen, const Subst *sb,
                            Pos at, const char *why) {
    const Env *env;
    uint32_t i, errs = 0;

    if (!g || !gen)
        return 0;
    if (!tc)
        tc = g->tcx;
    if (!tc || !g->tc)
        return 0;
    env = tc_genv(tc) ? (const Env *)tc_genv(tc) : g->curenv;
    for (i = 0; i < gen->nwhere; i++) {
        const Pred *p = &gen->where[i];
        const Type **args;
        uint32_t k;
        bool open = false;
        Resolution res;

        if (!p->req || p->nargs == 0)
            continue;
        args = arena_alloc(g->ar, (size_t)p->nargs * sizeof *args);
        for (k = 0; k < p->nargs; k++) {
            const Type *t = p->args ? p->args[k] : NULL;

            if (t && sb)
                t = ty_apply(g->tc, t, sb);
            args[k] = t ? ty_zonk(g->tc, t) : NULL;
            if (has_open_var(args[k]))
                open = true;
        }
        /* Still a variable: the predicate cannot be answered yet. Queue it
           as an OB_REQ obligation (solve_req.c) so the fixed point
           re-solves it once inference has bound the variable. */
        if (open) {
            if (tc->infer) {
                Pred dp = *p;

                dp.args = args;
                solve_req_install(tc->infer, g, env);
                solve_req_defer(tc->infer, g, at, &dp, why);
            }
            continue;
        }
        res = req_resolve(g, env, p->req, (const Type *const *)args, p->nargs, RM_STRICT);
        switch (res.kind) {
        case RES_FOUND:
        case RES_ASSUMED:
        case RES_BUILTIN:
            break;
        default:
            errs += diag_unsat(g, at, &res, p->req, (const Type *const *)args,
                               p->nargs, why);
            break;
        }
    }
    return errs;
}
