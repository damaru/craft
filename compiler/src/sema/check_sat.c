#include <stdio.h>
#include <string.h>

#include "sema/gen_hir.h"
#include "sema/collect.h"

#include "base/codes.h"
#include "strbuf.h"
#include "syntax/ast.h"

/* the satisfaction checks of Requirement 11 (rules.md B.3, B.5,
   Q154, Q156, Q175).

   `sat_collect_unit` has already built every `Sat` of the unit and
   handed it to `coh_add`. This pass reads the collected record back through
   the satisfaction table and checks each satisfaction where it is written:

     1. arity: the argument tuple must have one entry per requirement
        parameter (E300, the same code ty_elab uses for a type's argument
        count);
     2. prerequisites: each `R`'s `where` predicate, with the requirement's
        parameters substituted by the satisfaction's arguments, resolved in
        the satisfaction's environment (`req_resolve`, E505 at the
        satisfaction). The environment is the satisfaction's own `where`
        (with its prerequisite closure) plus - Q156 - the implied bounds of
        the type whose application is the first argument, exactly what
        `env_add_implied` gives a type's own methods;
     3. bindings: every operation of the requirement is bound by exactly one
        `const` line, and no `const` line names an operation the requirement
        does not declare (E508);
     4. each bound function against the operation signature, substituted
        with the satisfaction's arguments. A bound function with parameters
        of its own (or a method of a generic type: its head parameters) is
        first unified against the operation signature by `sig_bind_generic`
        (its parameters flexible, the operation's own and the satisfaction's
        arguments rigid, rules.md B.5); the resulting signature is compared
        with the operation's region-erased (`Type.shape`): the non-lifetime
        structure must match exactly (E300 at the `const` line), and - - the region-kind direction rules of Q154 are checked on the
        elaborated regions where they are decidable without borrowck (`static`
        outlives every region, nothing else outlives `static`, Q154's
        lifetime subsumption, borrow-checker.md §10.6). A named/elided
        region pair needs the borrow checker's variance solver: it is accepted here and
        recorded on the pair with `life_deferred`. The (substituted
        operation signature, instantiated bound-function signature) pair is
        recorded for the borrow checker's lifetime half of Q154 (`sat_pairs`). A bound
        expression that is not a named declaration (an anonymous closure, or
        a name sema could not resolve) has no HIR signature in the resolver's HIR and is
        skipped - recorded as a carry rather than given a diagnostic the
        spec does not name;
     5. the bound function's own `where` predicates, substituted with the
        substitution (4) found, must be implied by the satisfaction's
        environment plus the operation's own `where` (Q175), E505 at the
        `const` line;
     6. every law of the requirement needs exactly one law line; a missing
        line, a second line for one law, or a line for a law the requirement
        does not declare is E508 (decision for the missing line);
     7. a `requires by/ensures by` contract line is legal only for a clause
        the requirement's operation has; `SatClause.op == UINT32_MAX` (from
        collect_sat: no operation or more than one carries that clause) is
        E508;
     8. `unsafe satisfy` is allowed only for `Send`/`Sync` (E508 elsewhere);
     9. the bound function's body is checked once in its own `Env` (its
        `where` and, for a method of a generic type, the type's implied
        bounds). A non-generic body was already checked by the type checker's unit pass;
        `tc_check_fn_body` is idempotent, so this pass only adds the generic
        bound functions typeck skipped.

   `unsafe satisfy` on a non-`Send`/`Sync` requirement and every other check
   use only existing diagnostic codes (E300, E505, E508). */

struct SatPairTable {
    struct SatPairRec { SatId id; SatPair *v; uint32_t n; } *v;
    uint32_t n, cap;
};

/* ---- small spelling helpers ---- */

static const char *decl_name_str(GenCtx *g, Decl d) {
    Sym s;

    if (!g || !g->tc || !d || !g->host.decl_name)
        return "?";
    s = g->host.decl_name(g->host.ud, d);
    return s ? tyctx_sym_str(g->tc, s) : "?";
}

static void ty_spell(GenCtx *g, const Type *t, char *buf, size_t n) {
    if (!g || !g->tc || !t) {
        if (n) {
            buf[0] = '?';
            buf[n > 1 ? 1 : 0] = '\0';
        }
        return;
    }
    ty_str_buf(g->tc, t, buf, n);
}

/* "R(A1, A2)" for the requirement of `s` applied to the given arguments. */
static const char *fmt_call(GenCtx *g, ReqId r, const Type *const *args, uint32_t n) {
    const Req *rq = req_get(g, r);
    Sb b;
    char buf[256];
    uint32_t i;
    const char *out;

    sb_init(&b);
    sb_puts(&b, rq ? tyctx_sym_str(g->tc, rq->name) : "?");
    sb_putc(&b, '(');
    for (i = 0; i < n; i++) {
        if (i)
            sb_puts(&b, ", ");
        ty_spell(g, args ? args[i] : NULL, buf, sizeof buf);
        sb_puts(&b, buf);
    }
    sb_putc(&b, ')');
    out = arena_strndup(g->ar, sb_str(&b), sb_len(&b));
    sb_free(&b);
    return out;
}

static const char *fmt_sat(GenCtx *g, const Sat *s) {
    return fmt_call(g, s ? s->req : 0, s ? s->args : NULL, s ? s->nargs : 0);
}

static bool ty_bad(const Type *t) {
    return !t || t->kind == TY_ERR || (t->flags & TF_HAS_ERR);
}

static bool ty_has_var(const Type *t) {
    const Type *u = ty_prune(t);

    return !u || u->kind == TY_VAR || (u->flags & TF_HAS_VAR);
}

/* The name the resolver's AST gives the i-th `kind` member of the satisfaction, found
   by source position (collect_sat records `node_pos` of the member), with the
   i-th member as the fallback when positions are absent. `SatBind` and
   `SatLaw` carry no name of their own (reqs.h); this is how an unknown name
   is spelled in its E508. */
static Sym member_name(const GenCtx *g, const Sat *s, NodeKind kind, Pos at, uint32_t nth) {
    const HirDef *sd = genh_def(s ? s->def : NULL);
    const Node *ast = sd ? sd->ast : NULL;
    uint32_t i, k = 0;
    Sym fallback = 0;

    (void)g;
    if (!ast || ast->kind != NK_SATISFY)
        return 0;
    for (i = 0; i < ast->list2.n; i++) {
        const Node *m = ast->list2.v[i];
        Pos p;

        if (!m || (NodeKind)m->kind != kind)
            continue;
        p = node_pos(m);
        if (k == nth)
            fallback = m->name;
        if (p.file == at.file && p.off == at.off)
            return m->name;
        k++;
    }
    return fallback;
}

static const char *sym_text(GenCtx *g, Sym s) {
    return s ? tyctx_sym_str(g->tc, s) : "?";
}

/* ---- the satisfaction's environment (Q156) ---- */

static Env *sat_env(GenCtx *g, const Sat *s) {
    Env *e = env_new(g, &s->gen);

    if (s->nargs && s->args && s->args[0])
        env_add_implied_type(g, e, s->args[0]);
    return e;
}

/* Requirement parameters (owner = the requirement declaration, index = its
   position in `Req.gen.params`) to the satisfaction's arguments. A
   value/const argument is not representable in `Sat.args`: collect_sat
   elaborates every argument as a type (`collect_ast_type`), so a constant or
   lifetime argument is reported there (E308) and never reaches this pass. */
static void sat_subst(GenCtx *g, const Sat *s, const Req *req, Subst *sb) {
    uint32_t i, n;

    subst_init(sb, g->ar);
    if (!s || !req || !s->args)
        return;
    n = s->nargs < req->gen.nparams ? s->nargs : req->gen.nparams;
    for (i = 0; i < n; i++) {
        TyArg v;

        if (req->gen.params[i].kind != GP_TYPE)
            continue;
        memset(&v, 0, sizeof v);
        v.k = TA_TYPE;
        v.ty = s->args[i];
        subst_bind(sb, req->def, i, v);
    }
}

/* ---- 1. arity ---- */

static uint32_t check_arity(GenCtx *g, const Sat *s, const Req *req) {
    uint32_t want = req->gen.nparams;

    if (s->nargs == want)
        return 0;
    if (g->dg) {
        DiagId id = diag_add(g->dg, SEV_ERROR, E_300, s->at,
            "`satisfy %s` gives %u argument%s, but requirement `%s` takes %u",
            req->name ? tyctx_sym_str(g->tc, req->name) : "?",
            s->nargs, s->nargs == 1 ? "" : "s",
            req->name ? tyctx_sym_str(g->tc, req->name) : "?", want);

        diag_note(g->dg, id, req->at,
                  "a satisfaction supplies one argument for each parameter of its requirement");
    }
    return 1;
}

/* ---- 2. prerequisites (E505) ---- */

static uint32_t check_prereqs(GenCtx *g, const Sat *s, const Req *req, const Subst *sb,
                              const Env *env) {
    uint32_t errs = 0;
    uint32_t i, j;

    for (i = 0; i < req->gen.nwhere; i++) {
        const Pred *p = &req->gen.where[i];
        const Type *tmp[8];
        const Type **ap = tmp;
        Resolution res;
        bool bad = false;
        char why[512];

        if (!p->req)
            continue;
        if (p->nargs > 8)
            ap = arena_alloc(g->ar, (size_t)p->nargs * sizeof *ap);
        for (j = 0; j < p->nargs; j++) {
            const Type *a = p->args[j] ? ty_apply(g->tc, p->args[j], sb) : NULL;

            ap[j] = a;
            if (ty_bad(a) || ty_has_var(a))
                bad = true;
        }
        if (bad)
            continue;
        res = req_resolve(g, env, p->req, ap, p->nargs, RM_STRICT);
        if (res.kind == RES_FOUND || res.kind == RES_ASSUMED || res.kind == RES_BUILTIN)
            continue;
        snprintf(why, sizeof why,
                 "required as a prerequisite of `%s` by this satisfaction", fmt_sat(g, s));
        errs += diag_unsat(g, s->at, &res, p->req, ap, p->nargs, why);
        if (!g->dg)
            errs++;
    }
    return errs;
}

/* ---- 3/4/5. bindings, signatures, bound function `where` ---- */

/* The CollectPK that maps the bound function's parameter declarations (the
   key the type checker's ty_elab used) to (the bound function declaration, index in its
   generics `Generics`). Built the same way collect_gen.c builds the `Generics` of
   a function: the `HirGenerics` parameters first, then the type/const/
   lifetime parameters written in the function's own parameter list. */
static uint32_t fn_pk(GenCtx *g, const HirDef *fd, CollectPK **out) {
    const HirGenerics *hg = genh_gen(fd);
    uint32_t n, no = 0, i, k = 0;
    CollectPK *pk;

    *out = NULL;
    if (!fd)
        return 0;
    n = hg ? hg->params.n : 0;
    if (fd->kind == DK_FN || fd->kind == DK_CTFN || fd->kind == DK_METHOD ||
        fd->kind == DK_FOREIGN_FN) {
        for (i = 0; i < fd->as.fn.params.n; i++) {
            DefKind dk = fd->as.fn.params.v[i] ? fd->as.fn.params.v[i]->kind : DK_NONE;

            if (dk == DK_TPARAM || dk == DK_CPARAM || dk == DK_LPARAM)
                no++;
        }
    }
    if (!n && !no)
        return 0;
    pk = arena_alloc(g->ar, (size_t)(n + no) * sizeof *pk);
    for (i = 0; i < n; i++) {
        pk[k].def = hg->params.v[i];
        pk[k].owner = genh_decl(fd);
        pk[k].idx = k;
        k++;
    }
    if (fd->kind == DK_FN || fd->kind == DK_CTFN || fd->kind == DK_METHOD ||
        fd->kind == DK_FOREIGN_FN) {
        for (i = 0; i < fd->as.fn.params.n; i++) {
            const HirDef *p = fd->as.fn.params.v[i];
            DefKind dk = p ? p->kind : DK_NONE;

            if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
                continue;
            pk[k].def = p;
            pk[k].owner = genh_decl(fd);
            pk[k].idx = k;
            k++;
        }
    }
    *out = pk;
    return k;
}

static bool pk_has_generic(const CollectPK *pk, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++)
        if (pk[i].def && (pk[i].def->kind == DK_TPARAM || pk[i].def->kind == DK_CPARAM))
            return true;
    return false;
}

/* Count the operations of `req` that carry a `requires` (or `ensures`)
   contract clause. collect_sat's `SatClause.op` is UINT32_MAX both for none
   and for several; this distinguishes them for the E508 note. */
static uint32_t count_contract_ops(const Req *req, bool ensures) {
    uint32_t i, k, n = 0;

    for (i = 0; i < req->nops; i++) {
        const Node *fn = req->ops[i].contracts;
        bool has = false;

        if (!fn || fn->kind != NK_FN)
            continue;
        for (k = 0; k < fn->list2.n; k++) {
            const Node *c = fn->list2.v[k];

            if (c && c->kind == NK_CONTRACT &&
                c->aux == (uint16_t)(ensures ? CT_ENSURES : CT_REQUIRES)) {
                has = true;
                break;
            }
        }
        if (has)
            n++;
    }
    return n;
}

/* Check one bound function's `where` predicates against the satisfaction's
   environment (the satisfaction's `where`, Q156 implied bounds of the first
   argument, and the operation's own `where`, Q175). `out` substitutes the
   bound function's parameters with what `sig_bind_generic` bound them to. */
static uint32_t check_fn_where(GenCtx *g, const Sat *s, const ReqOp *op,
                               const SatBind *b, const HirDef *fd, const Generics *fgen,
                               const Subst *out) {
    Env *be;
    uint32_t errs = 0;
    uint32_t i, j;
    const char *fname = decl_name_str(g, b->fn);

    if (!fgen || !fgen->nwhere)
        return 0;
    be = env_new(g, &s->gen);
    if (s->nargs && s->args && s->args[0])
        env_add_implied_type(g, be, s->args[0]);
    for (i = 0; i < op->gen.nwhere; i++)
        env_add(g, be, &op->gen.where[i]);
    for (i = 0; i < fgen->nwhere; i++) {
        const Pred *p = &fgen->where[i];
        const Type *tmp[8];
        const Type **ap = tmp;
        Resolution res;
        bool bad = false;
        char why[512];

        if (!p->req)
            continue;
        if (p->nargs > 8)
            ap = arena_alloc(g->ar, (size_t)p->nargs * sizeof *ap);
        for (j = 0; j < p->nargs; j++) {
            const Type *a = p->args[j] ? ty_apply(g->tc, p->args[j], out) : NULL;

            ap[j] = a;
            if (ty_bad(a) || ty_has_var(a))
                bad = true;
        }
        if (bad)
            continue;
        res = req_resolve(g, be, p->req, ap, p->nargs, RM_STRICT);
        if (res.kind == RES_FOUND || res.kind == RES_ASSUMED || res.kind == RES_BUILTIN)
            continue;
        snprintf(why, sizeof why,
                 "required by the `where` clause of bound function `%s` for `%s`",
                 fname, fmt_sat(g, s));
        errs += diag_unsat(g, b->at, &res, p->req, ap, p->nargs, why);
        if (!g->dg)
            errs++;
    }
    (void)fd;
    return errs;
}

/* The bound function's body, checked once in its own Env (its `where`, and -
   - the implied bounds of every type constructor in its signature
   plus, for a method of a generic type, that type's head application; the
   same environment `gen_body_env` builds for any function). A non-generic
   bound function's body was already checked by the type checker's unit pass
   (sema_check_unit); a generic one was skipped by the type checker's check_item and is
   typed here. tc_check_fn_body is idempotent through `fn->state`, so a body
   is never checked twice. 's driver installs the generics stage's TcGenHooks
   before the satisfactions are checked, so abstract operations in the body
   are routed to op_lookup's param_use. */
static uint32_t check_bound_body(GenCtx *g, const HirDef *fd, const Generics *fgen, HirUnit *hu) {
    Tc *tc = collect_tc(g);
    Env *e;
    void *genv0;
    const Env *curenv0;
    size_t before;

    if (!tc || !fd || !hu || !fgen)
        return 0;
    if (fd->unit != hu)
        return 0;                      /* imported: compiled in its own unit */
    if (fd->kind != DK_FN && fd->kind != DK_METHOD)
        return 0;
    if (!fd->as.fn.body)
        return 0;
    if (!fgen->nparams)
        return 0;                      /* non-generic: typeck already checked it */
    e = gen_body_env(g, genh_decl(fd));
    if (!e)
        return 0;
    genv0 = tc_genv(tc);
    curenv0 = gen_env(g);
    before = g->dg ? diags_count(g->dg, SEV_ERROR) : 0;
    tc_set_genv(tc, (void *)e);
    gen_set_env(g, e);
    tc_check_fn_body(tc, (HirDef *)fd);
    tc_set_genv(tc, genv0);
    gen_set_env(g, curenv0);
    if (!g->dg)
        return 0;
    return (uint32_t)(diags_count(g->dg, SEV_ERROR) - before);
}

/* ----: Q154 lifetime subsumption on the region kinds generics has ---- */

enum { V_COV, V_CONTRA, V_INV };
typedef struct LifeCtx { bool deferred; } LifeCtx;

/* `long_rg` must outlive `short_rg` (borrow-checker.md §10.6): equality of
   the interned region (both elided, or the same named parameter) or `static`
   on the long side decides now; nothing else outlives `static`. Any other
   named/elided pair needs the borrow checker's solver and is deferred, not rejected. */
static bool life_region(LifeCtx *c, const Region *long_rg, const Region *short_rg) {
    if (long_rg == short_rg)
        return true;
    if (long_rg && long_rg->k == RG_STATIC)
        return true;
    if (short_rg && short_rg->k == RG_STATIC)
        return false;
    c->deferred = true;
    return true;
}

/* The two types' regions at one node: COV requires f's region to outlive
   op's, CONTRA requires op's to outlive f's, INV both. */
static bool life_at(LifeCtx *c, const Type *f, const Type *op, int v) {
    const Region *fr = f ? f->rg : NULL;
    const Region *or = op ? op->rg : NULL;

    if (v == V_COV)
        return life_region(c, fr, or);
    if (v == V_CONTRA)
        return life_region(c, or, fr);
    return life_region(c, fr, or) && life_region(c, or, fr);
}

/* f <: op when `v` is V_COV, op <: f when it is V_CONTRA, following the
   variance rules of borrow-checker.md §10.6 (ref, slice, str, dyn_ref
   covariant in the region and the element; mut, slice_mut covariant in the
   region and invariant in the element; own, gc, array, tuple covariant;
   ptr invariant; function types contravariant in parameters and covariant in
   the result). The payloads of an ADT, a `dyn` object or a `vec` have a
   variance computed by borrowck from the type's fields, so a region inside one is
   deferred. */
static bool life_pairs(LifeCtx *c, const Type *f, const Type *op, int v, int depth) {
    uint32_t i;
    int flip = v == V_COV ? V_CONTRA : V_COV;

    f = ty_prune(f);
    op = ty_prune(op);
    if (!f || !op || depth > 32 || f->kind != op->kind)
        return true;
    switch (f->kind) {
    case TY_STR:
        return life_at(c, f, op, v);
    case TY_REF:
    case TY_SLICE:
        return life_at(c, f, op, v) && life_pairs(c, f->elem, op->elem, v, depth + 1);
    case TY_MUT:
    case TY_SLICE_MUT:
    case TY_PTR:
        return life_at(c, f, op, v) && life_pairs(c, f->elem, op->elem, v, depth + 1) &&
               life_pairs(c, f->elem, op->elem, flip, depth + 1);
    case TY_OWN:
    case TY_GC:
    case TY_ARRAY:
        return life_pairs(c, f->elem, op->elem, v, depth + 1);
    case TY_TUPLE:
        for (i = 0; i < f->n && i < op->n; i++)
            if (!life_pairs(c, f->kids[i], op->kids[i], v, depth + 1))
                return false;
        return true;
    case TY_FN:
        for (i = 0; i < f->n && i < op->n; i++)
            if (!life_pairs(c, f->kids[i], op->kids[i], flip, depth + 1))
                return false;
        return life_pairs(c, f->elem, op->elem, v, depth + 1);
    case TY_ADT:
    case TY_DYN:
    case TY_VEC:
        if (f->kind == TY_DYN && !life_at(c, f, op, v))
            return false;
        if ((f->flags | op->flags) & TF_HAS_REGION)
            c->deferred = true;
        return true;
    default:
        return true;
    }
}

/* The Q154 lifetime check of one bound signature against the operation's
   substituted signature: `fn_sig` must be a lifetime subtype of `op_sig`.
   Returns false for a direction the region kinds alone disprove; sets
   `*deferred` when any named/elided region pair is left to borrowck. */
static bool sig_lifetime_ok(const Type *fn_sig, const Type *op_sig, bool *deferred) {
    LifeCtx c;

    c.deferred = false;
    if (!life_pairs(&c, fn_sig, op_sig, V_COV, 0))
        return false;
    if (deferred)
        *deferred = c.deferred;
    return true;
}

/* ---- one binding's signature (E300) and pair record ---- */

static uint32_t check_bound_sig(GenCtx *g, const Sat *s, const Req *req, const ReqOp *op,
                                const SatBind *b, const Type *op_sig,
                                SatPair **out_pairs, uint32_t *npairs) {
    Tc *tc = collect_tc(g);
    const HirDef *fd = genh_def(b->fn);
    const char *fname = decl_name_str(g, b->fn);
    const char *oname = op->name ? tyctx_sym_str(g->tc, op->name) : "?";
    const Type *fsig, *fsig_m4, *fn_app;
    CollectPK *pk = NULL;
    uint32_t npk, errs = 0;
    bool generic;
    Subst out;
    char a[256], c[256];

    (void)req;
    if (!tc || !fd)
        return 0;                      /* anonymous/computed right-hand side (see header) */
    if (fd->kind != DK_FN && fd->kind != DK_METHOD && fd->kind != DK_FOREIGN_FN) {
        if (g->dg) {
            DiagId id = diag_add(g->dg, SEV_ERROR, E_300, b->at,
                "`%s` is bound to operation `%s` of `%s`, but `%s` is not a function",
                fname, oname, fmt_sat(g, s), fname);

            diag_note(g->dg, id, fd->pos,
                      "a `const` line of a satisfaction must name a function or method (rules.md B.5)");
        }
        return 1;
    }
    fsig = fd->ty ? fd->ty : sema_sig_of(tc, (HirDef *)fd);
    if (ty_bad(fsig) || ty_bad(op_sig))
        return 0;                      /* an earlier error already reported the type */
    npk = fn_pk(g, fd, &pk);
    fsig_m4 = npk ? collect_rekey(g, fsig, pk, npk) : fsig;
    generic = pk_has_generic(pk, npk);
    subst_init(&out, g->ar);
    if (generic && !sig_bind_generic(g->tc, op_sig, fsig_m4, genh_decl(fd), &out)) {
        ty_spell(g, op_sig, a, sizeof a);
        ty_spell(g, fsig_m4, c, sizeof c);
        if (g->dg) {
            DiagId id = diag_add(g->dg, SEV_ERROR, E_300, b->at,
                "bound function `%s` does not match operation `%s` of `%s`",
                fname, oname, fmt_sat(g, s));

            diag_note(g->dg, id, op->at, "the operation's signature is `%s`", a);
            diag_note(g->dg, id, b->at, "the bound function's signature is `%s`", c);
            diag_note(g->dg, id, b->at,
                "a generic bound function is unified against the operation signature with its "
                "own parameters flexible and the satisfaction's arguments rigid (rules.md B.5)");
        }
        return 1;
    }
    fn_app = generic ? ty_apply(g->tc, fsig_m4, &out) : fsig_m4;
    if (ty_bad(fn_app))
        return 0;
    if (fn_app->shape != op_sig->shape) {
        ty_spell(g, op_sig, a, sizeof a);
        ty_spell(g, fn_app, c, sizeof c);
        if (g->dg) {
            DiagId id = diag_add(g->dg, SEV_ERROR, E_300, b->at,
                "bound function `%s` does not match operation `%s` of `%s`",
                fname, oname, fmt_sat(g, s));

            diag_note(g->dg, id, op->at, "the operation's signature is `%s`", a);
            diag_note(g->dg, id, b->at, "the bound function's signature is `%s`", c);
            diag_note(g->dg, id, b->at,
                "the non-lifetime types of a bound function must match the operation's "
                "signature exactly (rules.md B.3, B.5); lifetimes are compared by "
                "subsumption (borrow-checker.md §10.6)");
        }
        errs++;
    } else {
        bool deferred = false;

        if (!sig_lifetime_ok(fn_app, op_sig, &deferred)) {
            ty_spell(g, op_sig, a, sizeof a);
            ty_spell(g, fn_app, c, sizeof c);
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_300, b->at,
                    "bound function `%s` is not a lifetime subtype of operation `%s` of `%s`",
                    fname, oname, fmt_sat(g, s));

                diag_note(g->dg, id, op->at, "the operation's signature is `%s`", a);
                diag_note(g->dg, id, b->at, "the bound function's signature is `%s`", c);
                diag_note(g->dg, id, b->at,
                    "a bound function must be at least as general in its lifetimes as the "
                    "operation: `static` outlives every region and nothing else outlives "
                    "`static` (borrow-checker.md §10.6, Q154)");
            }
            errs++;
        } else if (out_pairs) {
            SatPair *np = arena_alloc(g->ar, (size_t)(*npairs + 1) * sizeof *np);
            uint32_t k;

            for (k = 0; k < *npairs; k++)
                np[k] = (*out_pairs)[k];
            np[*npairs].op = b->op;
            np[*npairs].op_sig = op_sig;
            np[*npairs].fn = b->fn;
            np[*npairs].fn_sig = fn_app;
            np[*npairs].life_deferred = deferred;
            np[*npairs].at = b->at;
            *out_pairs = np;
            (*npairs)++;
        }
    }
    if (!errs) {
        const Generics *fgen = gen_of(g, b->fn);

        errs += check_fn_where(g, s, op, b, fd, fgen, &out);
    }
    return errs;
}

/* Record the (operation signature, bound function) pairs of one satisfaction
   for the borrow checker's Q154 check (`sat_pairs`). Replaces an earlier record for the same
   id, so a second check does not duplicate it. */
static void pairs_put(GenCtx *g, SatId id, const SatPair *pairs, uint32_t n) {
    SatPairTable *t = g->satpairs;
    uint32_t i;
    SatPair *copy;

    if (!n || !pairs)
        return;
    if (!t) {
        t = arena_alloc(g->ar, sizeof *t);
        g->satpairs = t;
    }
    copy = arena_alloc(g->ar, (size_t)n * sizeof *copy);
    memcpy(copy, pairs, (size_t)n * sizeof *copy);
    for (i = 0; i < t->n; i++)
        if (t->v[i].id == id) {
            t->v[i].v = copy;
            t->v[i].n = n;
            return;
        }
    if (t->n == t->cap) {
        uint32_t cap = t->cap ? t->cap * 2u : 8u;
        struct SatPairRec *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (t->n)
            memcpy(nv, t->v, (size_t)t->n * sizeof *nv);
        t->v = nv;
        t->cap = cap;
    }
    t->v[t->n].id = id;
    t->v[t->n].v = copy;
    t->v[t->n].n = n;
    t->n++;
}

/* ---- per-satisfaction driver ---- */

static uint32_t sat_check_one(GenCtx *g, const Sat *s) {
    Tc *tc = collect_tc(g);
    const Req *req;
    Env *env;
    Subst sb;
    uint32_t errs = 0;
    uint32_t i, j;
    bool arity_bad;
    bool *bound;
    SatPair *pairs = NULL;
    uint32_t npairs = 0;
    uint32_t prelude_of;

    if (!g || !tc || !s)
        return 0;
    req = req_get(g, s->req);
    if (!req)
        return 0;
    env = sat_env(g, s);
    arity_bad = check_arity(g, s, req) != 0;
    errs += arity_bad ? 1 : 0;
    sat_subst(g, s, req, &sb);
    if (!arity_bad)
        errs += check_prereqs(g, s, req, &sb, env);

    /* 3. bindings: one per operation, no unknown name (E508) */
    bound = req->nops ? arena_alloc(g->ar, (size_t)req->nops * sizeof *bound) : NULL;
    for (i = 0; i < s->nbinds; i++) {
        const SatBind *b = &s->binds[i];

        if (b->op == UINT32_MAX || b->op >= req->nops) {
            Sym nm = member_name(g, s, NK_CONST, b->at, i);

            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_508, b->at,
                    "`%s` is not an operation of requirement `%s`",
                    sym_text(g, nm), req->name ? tyctx_sym_str(g->tc, req->name) : "?");

                diag_note(g->dg, id, b->at,
                          "a satisfaction binds only the operations its requirement declares");
            }
            errs++;
            continue;
        }
        if (bound && bound[b->op]) {
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_508, b->at,
                    "operation `%s` of `%s` is bound more than once",
                    req->ops[b->op].name ? tyctx_sym_str(g->tc, req->ops[b->op].name) : "?",
                    fmt_sat(g, s));

                diag_note(g->dg, id, b->at,
                          "each operation of the requirement is bound by exactly one `const` line (rules.md B.5)");
            }
            errs++;
            continue;
        }
        if (bound)
            bound[b->op] = true;
    }
    for (i = 0; i < req->nops; i++) {
        if (bound && bound[i])
            continue;
        if (g->dg) {
            DiagId id = diag_add(g->dg, SEV_ERROR, E_508, s->at,
                "satisfaction of `%s` does not bind operation `%s`", fmt_sat(g, s),
                req->ops[i].name ? tyctx_sym_str(g->tc, req->ops[i].name) : "?");

            diag_note(g->dg, id, req->ops[i].at,
                      "operation `%s` of the requirement must be bound by a `const` line (rules.md B.5)",
                      req->ops[i].name ? tyctx_sym_str(g->tc, req->ops[i].name) : "?");
        }
        errs++;
    }

    /* 4/5. bound function signatures, pairs, bound function `where` */
    if (!arity_bad) {
        for (i = 0; i < s->nbinds; i++) {
            const SatBind *b = &s->binds[i];
            const ReqOp *op;
            const Type *op_sig;

            if (b->op == UINT32_MAX || b->op >= req->nops)
                continue;
            op = &req->ops[b->op];
            if (!op->sig)
                continue;              /* an imported requirement operation has no signature */
            op_sig = ty_apply(g->tc, op->sig, &sb);
            if (ty_bad(op_sig))
                continue;
            errs += check_bound_sig(g, s, req, op, b, op_sig, &pairs, &npairs);
        }
    }
    if (npairs)
        pairs_put(g, s->id, pairs, npairs);

    /* 6. law lines: exactly one per requirement law, none for an unknown law */
    for (i = 0; i < req->nlaws; i++) {
        uint32_t hits = 0;
        Pos second = s->at;

        for (j = 0; j < s->nlaws; j++)
            if (s->laws[j].law == i) {
                hits++;
                if (hits > 1)
                    second = s->laws[j].at;
            }
        if (hits == 0) {
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_508, s->at,
                    "satisfaction of `%s` has no line for law `%s`", fmt_sat(g, s),
                    req->laws[i].name ? tyctx_sym_str(g->tc, req->laws[i].name) : "?");

                diag_note(g->dg, id, req->laws[i].at,
                          "every law of the requirement needs a `theorem name by mode;` line "
                          "(rules.md B.5; provisional code, decision R3-2)");
            }
            errs++;
        } else if (hits > 1) {
            if (g->dg) {
                DiagId id = diag_add(g->dg, SEV_ERROR, E_508, second,
                    "satisfaction of `%s` states law `%s` more than once", fmt_sat(g, s),
                    req->laws[i].name ? tyctx_sym_str(g->tc, req->laws[i].name) : "?");

                diag_note(g->dg, id, s->at,
                          "a law of the requirement is given exactly one law line (rules.md B.5)");
            }
            errs++;
        }
    }
    for (j = 0; j < s->nlaws; j++) {
        if (s->laws[j].law != UINT32_MAX)
            continue;
        if (g->dg) {
            Sym nm = member_name(g, s, NK_SAT_LAW, s->laws[j].at, j);
            DiagId id = diag_add(g->dg, SEV_ERROR, E_508, s->laws[j].at,
                "`%s` is not a law of requirement `%s`", sym_text(g, nm),
                req->name ? tyctx_sym_str(g->tc, req->name) : "?");

            diag_note(g->dg, id, s->laws[j].at,
                      "a satisfaction lines only the laws its requirement declares (rules.md B.5)");
        }
        errs++;
    }

    /* 7. contract lines: only for a clause an operation of the requirement has */
    for (j = 0; j < s->nclauses; j++) {
        const SatClause *c = &s->clauses[j];
        const char *word = c->ensures ? "ensures" : "requires";

        if (c->op != UINT32_MAX && c->op < req->nops)
            continue;
        if (g->dg) {
            uint32_t nops = count_contract_ops(req, c->ensures);
            DiagId id = diag_add(g->dg, SEV_ERROR, E_508, c->at,
                "`%s by` has no clause to bind: no unique operation of `%s` has a `%s` clause",
                word, req->name ? tyctx_sym_str(g->tc, req->name) : "?", word);

            diag_note(g->dg, id, c->at,
                nops == 0
                    ? "the requirement's operations have no contract clause of that kind (rules.md B.5, G.4.1)"
                    : "more than one operation of the requirement carries that clause, so the line names none of them");
        }
        errs++;
    }

    /* 8. `unsafe satisfy` only for Send/Sync, and for Drop with may_dangle
       (Q207: `pragma(may_dangle(P)) unsafe satisfy (...) Drop(...)`). */
    prelude_of = (uint32_t)req_prelude_of(g, s->req);
    if (s->is_unsafe && !(req->flags & RQ_UNSAFE_OK) &&
        prelude_of != (uint32_t)PR_SEND && prelude_of != (uint32_t)PR_SYNC &&
        prelude_of != (uint32_t)PR_DROP) {
        if (g->dg) {
            DiagId id = diag_add(g->dg, SEV_ERROR, E_508, s->at,
                "`unsafe satisfy` is only allowed for `Send`, `Sync` and `Drop`, not for `%s`",
                req->name ? tyctx_sym_str(g->tc, req->name) : "?");

            diag_note(g->dg, id, s->at,
                      "a satisfaction is trusted unless `unsafe`; `Send`/`Sync` assert thread safety "
                      "and `Drop` supports `pragma(may_dangle)` (concurrency.md §3, borrow-checker.md §10.4)");
        }
        errs++;
    }

    /* 9. the bound functions' bodies, once each, in their Env */
    for (i = 0; i < s->nbinds; i++) {
        const SatBind *b = &s->binds[i];
        const HirDef *fd = genh_def(b->fn);

        if (!fd || (fd->kind != DK_FN && fd->kind != DK_METHOD))
            continue;
        errs += check_bound_body(g, fd, gen_of(g, b->fn), (HirUnit *)s->unit);
    }
    return errs;
}

/* ---- the entry points ---- */

uint32_t sat_check(GenCtx *g, SatId id) {
    const Sat *s = sat_get(g, id);
    Tc *tc = collect_tc(g);
    HirUnit *u0;
    HirDef *f0;
    uint32_t errs;

    if (!g || !g->tc || !s || s->imported)
        return 0;
    if (!tc)
        return 0;
    u0 = tc->unit;
    f0 = tc->fn;
    tc->unit = (HirUnit *)s->unit;
    tc->fn = NULL;
    errs = sat_check_one(g, s);
    tc->unit = u0;
    tc->fn = f0;
    return errs;
}

uint32_t sat_check_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    Tc *tc = collect_tc(g);
    uint32_t n, i, errs = 0;
    HirUnit *u0;
    HirDef *f0;

    if (!g || !g->tc || !hu || !tc)
        return 0;
    n = sattab_count(g);
    if (!n)
        return 0;
    u0 = tc->unit;
    f0 = tc->fn;
    tc->unit = (HirUnit *)hu;
    tc->fn = NULL;
    for (i = 1; i <= n; i++) {
        const Sat *s = sat_get(g, i);

        if (!s || s->imported || s->unit != u)
            continue;
        errs += sat_check_one(g, s);
    }
    tc->unit = u0;
    tc->fn = f0;
    return errs;
}

uint32_t sat_pairs(const GenCtx *g, SatId id, const SatPair **out) {
    const SatPairTable *t = g ? g->satpairs : NULL;
    uint32_t i;

    if (out)
        *out = NULL;
    if (!t)
        return 0;
    for (i = 0; i < t->n; i++)
        if (t->v[i].id == id) {
            if (out)
                *out = t->v[i].v;
            return t->v[i].n;
        }
    return 0;
}
