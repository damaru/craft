#include "sema/reqs.h"
#include "sema/gen_hir.h"
const Type *req_binop_rewrite(Tc *tc, HirExpr *e, const void *req,
                              const char *opname, const Type *t,
                              const Type *result, uint32_t flags, bool negate);

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"

extern bool tc_is_place(const HirExpr *e);

/* the `param_use` hook the type checker's TcGenHooks exposes for an operand of
   abstract type (Requirement 21, language §9.8, rules.md H.5, generics.md §4).

   the type checker's sugar routes `==`/`<`/`+ - * / %`, indexing, `for` and `Deref` on a
   TY_PARAM operand (or a borrow/slice of one) here with `tc_param_route`; the
   hook answers with the result type of the operation the constraints in scope
   provide, or reports E512 through `gen_e512` and returns TY_ERR.

   The environment is the body's `Env` (`where` + prerequisite closure + the
   implied bounds of the type whose method or satisfaction is being checked).
   `tc_genv(tc)` is the checker's own pointer and is preferred; `g->curenv`
   is the fallback for a caller that set the GenCtx side only (EB-2:
   the two can diverge, so one of them is chosen, not both mixed).

   The lookup is the static dispatch rule of rules.md H.4 reduced to
   requirements: a fact `R(args...)` in the environment constrains the
   operand's parameter when `args[0]` is that parameter (region-erased);
   among those facts an operation of `R` whose name matches is the answer.
   Unqualified names must be unambiguous; two constraints that both declare
   the spelling is E512 that asks for the qualified form `R.op`. A qualified call `R.op(...)` names its requirement. The operators
   bind only to the requirements of generics.md §4: `+ - * / %` to
   Add..Rem, `== !=` to PartialEq, `< <= > >=` to PartialOrd; unary and
   bitwise operators have no requirement (decision 11) and are E512.

   The result type is the operation's signature substituted with the fact's
   arguments (the requirement's parameters are keyed by (req->def, index), as
   the generics stage's ty_apply expects). Without a collected signature (has not run in
   a unit-test fixture) the known families fall back to their declared shape:
   Add..Rem -> the parameter; PartialEq/PartialOrd -> bool; Index* -> the
   third argument; Deref/DerefMut -> the second argument (peeled of its
   borrow, because `*p` is a place of the target type); Iterator -> the item
   argument, IntoIter followed by Iterator(I, T) -> T. */

/* ---- small helpers ---- */

static bool same_type(const Type *a, const Type *b) {
    a = ty_prune(a);
    b = ty_prune(b);
    if (a == b)
        return true;
    if (!a || !b)
        return false;
    return a->shape == b->shape;
}

/* The abstract parameter behind an operand, peeling borrows and slices the
   way the type checker's tc_param_route routes them. */
static const Type *recv_param(const Type *t) {
    t = ty_prune(t);
    while (t) {
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_SLICE:
        case TY_SLICE_MUT:
            t = ty_prune(t->elem);
            continue;
        default:
            return t->kind == TY_PARAM ? t : NULL;
        }
    }
    return NULL;
}

static const Env *body_env(GenCtx *g, Tc *tc) {
    const Env *e = tc ? (const Env *)tc_genv(tc) : NULL;

    if (!e)
        e = g ? g->curenv : NULL;
    /* the type checker's unit check types a free generic function's body itself (its
       item-generic test looks only at head generics), without the
       check_body wrapper that sets tc_genv. Derive the body's Env from the
       function being typed so the hooks see its where clauses there too. */
    if (!e && g && tc && tc->fn)
        e = gen_body_env(g, genh_decl(tc->fn));
    return e;
}

static bool has_err(const Type *t) {
    t = ty_prune(t);
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static PreludeReq kind_of_req(const GenCtx *g, ReqId id) {
    PreludeReq k = req_prelude_of(g, id);
    const Req *r;
    const char *name;

    if (k != PR__COUNT)
        return k;
    r = req_get(g, id);
    if (!r || !g || !g->in)
        return PR__COUNT;
    name = intern_str(g->in, r->name, NULL);
    if (!name)
        return PR__COUNT;
    for (k = (PreludeReq)0; (unsigned)k < (unsigned)PR__COUNT; k = (PreludeReq)((unsigned)k + 1u))
        if (strcmp(name, req_known_name(k)) == 0)
            return k;
    return PR__COUNT;
}

static ReqId known_req(const GenCtx *g, PreludeReq k) {
    ReqId r = req_known(g, k);
    const char *want = req_known_name(k);

    if (r || !g || !g->in || !want)
        return r;
    for (uint32_t i = 1; i <= req_count(g); i++) {
        const Req *q = req_get(g, i);

        if (q && intern_str(g->in, q->name, NULL) &&
            strcmp(intern_str(g->in, q->name, NULL), want) == 0)
            return i;
    }
    return 0;
}

/* The environment's facts key a parameter in the generics stage's (owner, position) form,
   while an operand's elaborated type carries the type checker's (parameter declaration,
   per-kind index) key. Normalise the operand the way check_wf.c's
   normalize_arg does: replace each TY_PARAM by index with the owner-keyed
   parameter of the body's Generics. */
static const Type *normalize_param(GenCtx *g, const Env *e, const Type *t) {
    const Generics *gen;
    const Type **ty;
    const ConstTerm **ct;
    uint32_t nty = 0, nct = 0, i;
    TySubst sub;

    if (!g || !g->tc || !e || !e->gen || !e->gen->nparams || !t)
        return t;
    gen = e->gen;
    if (t->kind == TY_PARAM && t->decl && t->decl != gen->owner) {
        const HirDef *pd = (const HirDef *)t->decl;
        if (pd->kind == DK_TPARAM && pd->name) {
            for (i = 0; i < gen->nparams; i++)
                if (gen->params[i].kind == GP_TYPE && gen->params[i].name == pd->name)
                    return ty_param(g->tc, gen->owner, i);
        }
    }
    ty = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *ty);
    ct = arena_alloc(g->ar, (size_t)gen->nparams * sizeof *ct);
    for (i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];

        if (p->kind == GP_TYPE)
            ty[nty++] = ty_param(g->tc, gen->owner, i);
        else if (p->kind == GP_CONST)
            ct[nct++] = cterm_param(g->tc, gen->owner, i);
    }
    memset(&sub, 0, sizeof sub);
    sub.types = ty;
    sub.ntypes = nty;
    sub.consts = ct;
    sub.nconsts = nct;
    return ty_subst(g->tc, t, &sub);
}

/* The action of a fact on `param`: its first argument is that parameter. */
static bool fact_on(GenCtx *g, const Env *e, const Pred *f, const Type *param) {
    if (!f || !f->nargs || !f->args || !f->args[0])
        return false;
    return same_type(f->args[0], normalize_param(g, e, param));
}

/* An operation's value-parameter type matching `param` when the fact's first
   argument does not: a requirement such as TryFrom(T, U, out E) has the
   operation take U, the second input, so `TryFrom.try_from(v)` on an
   abstract U must find its constraint by that parameter. */
static bool fact_op_on(GenCtx *g, const Env *e, const Pred *f, const Req *r,
                       int oi, const Type *param) {
    const Type *np;
    const ReqOp *op;
    Subst sb;
    const Type *sig;
    uint32_t i;

    if (fact_on(g, e, f, param))
        return true;
    if (!g || !r || oi < 0 || !f || !f->args)
        return false;
    op = &r->ops[oi];
    if (!op || !op->sig)
        return false;
    np = normalize_param(g, e, param);
    subst_init(&sb, g->ar);
    for (i = 0; i < r->gen.nparams && i < f->nargs; i++) {
        TyArg v;

        memset(&v, 0, sizeof v);
        if (!f->args[i])
            continue;
        v.k = TA_TYPE;
        v.ty = f->args[i];
        subst_bind(&sb, r->gen.owner ? r->gen.owner : r->def, i, v);
        if (r->def && r->def != (r->gen.owner ? r->gen.owner : r->def))
            subst_bind(&sb, r->def, i, v);
    }
    sig = ty_prune(ty_apply(g->tc, op->sig, &sb));
    if (!sig || sig->kind != TY_FN)
        return false;
    for (i = 0; i < sig->n && sig->kids; i++) {
        const Type *pt = ty_prune(sig->kids[i]);

        while (pt && (pt->kind == TY_REF || pt->kind == TY_MUT))
            pt = ty_prune(pt->elem);
        if (pt && same_type(pt, np))
            return true;
    }
    return false;
}

/* ---- E512 ---- */

void gen_e512(GenCtx *g, Pos at, const Env *e, const Type *recv, const char *what) {
    char tb[192];
    DiagId id;
    uint32_t i;

    if (!g || !g->dg)
        return;
    ty_str_buf(g->tc, recv, tb, sizeof tb);
    id = diag_add(g->dg, SEV_ERROR, E_512, at,
                  "%s is not allowed on the abstract type `%s`: no constraint in "
                  "scope provides it",
                  what && *what ? what : "operation", tb);
    if (e && e->nfacts) {
        for (i = 0; i < e->nfacts; i++)
            diag_note(g->dg, id, at, "constraint in scope: `%s`",
                      gen_fmt_pred(g, &e->facts[i]));
    } else {
        diag_note(g->dg, id, at, "no `where` constraint is in scope for `%s`", tb);
    }
    diag_note(g->dg, id, at,
              "add a `where` constraint that provides the operation, or write a "
              "qualified requirement operation (language §9.8)");
}

/* Ambiguity between two requirements that declare the same operation name:
   E512 asking for the qualified form. */
static void e512_ambiguous(GenCtx *g, Pos at, const Env *e, const Type *recv,
                           Sym opname) {
    char tb[192], names[256];
    const char *op = g && g->in ? intern_str(g->in, opname, NULL) : "?";
    size_t off = 0;
    DiagId id;

    if (!g || !g->dg)
        return;
    ty_str_buf(g->tc, recv, tb, sizeof tb);
    names[0] = '\0';
    for (uint32_t i = 0; e && i < e->nfacts; i++) {
        const Req *r = req_get(g, e->facts[i].req);
        const char *rn;
        int n;

        if (!r || req_op_index(r, opname) < 0)
            continue;
        rn = r->name && g->in ? intern_str(g->in, r->name, NULL) : "?";
        n = snprintf(names + off, sizeof names - off, "%s`%s.%s`", off ? ", " : "",
                     rn ? rn : "?", op ? op : "?");
        if (n < 0 || (size_t)n >= sizeof names - off)
            break;
        off += (size_t)n;
    }
    id = diag_add(g->dg, SEV_ERROR, E_512, at,
                  "the operation `%s` on the abstract type `%s` is ambiguous between "
                  "the constraints in scope; write it qualified",
                  op ? op : "?", tb);
    if (names[0])
        diag_note(g->dg, id, at, "candidates: %s", names);
}

/* ---- operation lookup ---- */

typedef struct OpHit {
    const Pred *fact;
    const Req *req;
    const ReqOp *op;
    uint32_t opi;
} OpHit;

/* Substitute the requirement's parameters in `op->sig` with the fact's
   arguments and return the result type, or NULL when the operation carries
   no collected signature. */
static const Type *op_result(GenCtx *g, const OpHit *h) {
    Subst sb;
    const Type *ft;

    if (!g || !h || !h->op || !h->op->sig || !h->req)
        return NULL;
    subst_init(&sb, g->ar);
    for (uint32_t i = 0; i < h->req->gen.nparams && h->fact && i < h->fact->nargs; i++) {
        TyArg v;

        memset(&v, 0, sizeof v);
        if (!h->fact->args[i])
            continue;
        v.k = TA_TYPE;
        v.ty = h->fact->args[i];
        subst_bind(&sb, h->req->gen.owner ? h->req->gen.owner : h->req->def, i, v);
        if (h->req->def && h->req->def != (h->req->gen.owner ? h->req->gen.owner : h->req->def))
            subst_bind(&sb, h->req->def, i, v);
    }
    ft = ty_prune(ty_apply(g->tc, h->op->sig, &sb));
    if (ft && ft->kind == TY_FN)
        return ty_prune(ft->elem);
    return NULL;
}

/* Shape fallback when the operation signature is not collected yet. */
static const Type *op_shape(const GenCtx *g, const OpHit *h, const Type *param) {
    PreludeReq k = kind_of_req(g, h && h->req ? h->req->id : 0);

    switch (k) {
    case PR_PARTIAL_EQ:
    case PR_PARTIAL_ORD:
        return ty_prim(g->tc, P_BOOL);
    case PR_ADD: case PR_SUB: case PR_MUL: case PR_DIV: case PR_REM:
        return param;
    case PR_INDEX: case PR_INDEX_REF: case PR_INDEX_MUT: case PR_INDEX_SET:
        if (h->fact->nargs >= 3)
            return h->fact->args[2];
        return NULL;
    case PR_DEREF: case PR_DEREF_MUT:
        if (h->fact->nargs >= 2)
            return h->fact->args[1];
        return NULL;
    case PR_ITERATOR:
        if (h->fact->nargs >= 2)
            return h->fact->args[1];
        return NULL;
    default:
        return NULL;
    }
}

/* an operation's result is rebuilt in the generics stage's (owner, position) key
   from the fact's arguments, while the type checker's elaborated signature and body types
   key a parameter by (parameter declaration, per-kind index). Coercing the
   result to the signature's type (the `return` of a generic body) then sees
   two distinct TY_PARAMs with the same spelling: E300 'T' with 'T'. Rewrite
   every generics-keyed parameter of the body's Generics back into the type checker's keying so
   the result is the very type the type checker's `ty_elab` produced for the signature. */
static const HirDef *body_param_def(GenCtx *g, Decl owner, const Generics *gen, uint32_t i) {
    const HirDef *hd = genh_def(owner);
    const HirDefs *hp;
    uint32_t k;

    if (!g || !hd)
        return NULL;
    hp = genh_gparams(hd);
    if (hp && i < hp->n)
        return hp->v[i];
    if (i >= gen->nparams)
        return NULL;
    /* A method's own parameters follow its type head's list (collect_gen.c's
       layout), and a satisfaction's are synthesized by the collect pass and
       have no HIR declaration to map back to. */
    if (hd->kind != DK_FN && hd->kind != DK_CTFN && hd->kind != DK_METHOD &&
        hd->kind != DK_FOREIGN_FN)
        return NULL;
    k = hp ? hp->n : 0;
    for (uint32_t j = 0; j < hd->as.fn.params.n; j++) {
        const HirDef *p = hd->as.fn.params.v[j];
        DefKind dk = p ? p->kind : DK_NONE;

        if (dk != DK_TPARAM && dk != DK_CPARAM && dk != DK_LPARAM)
            continue;
        if (k == i)
            return p;
        k++;
    }
    return NULL;
}

static uint32_t body_param_index(GenCtx *g, const HirDef *p, DefKind want) {
    if (!g || !p)
        return 0;
    if (g->tcx)
        return ty_param_index(g->tcx, p, want);
    return 0;
}

static const Type *body_keyed(GenCtx *g, const Env *e, const Type *t) {
    const Generics *gen;
    Subst sb;

    if (!g || !g->tc || !e || !e->gen || !e->gen->nparams || !t ||
        !(t->flags & TF_HAS_PARAM))
        return t;
    gen = e->gen;
    subst_init(&sb, g->ar);
    for (uint32_t i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];
        const HirDef *pdef = body_param_def(g, gen->owner, gen, i);
        TyArg v;

        if (!pdef)
            continue;
        memset(&v, 0, sizeof v);
        if (p->kind == GP_TYPE) {
            v.k = TA_TYPE;
            v.ty = ty_param(g->tc, pdef, body_param_index(g, pdef, DK_TPARAM));
        } else if (p->kind == GP_CONST) {
            v.k = TA_TERM;
            v.term = cterm_param(g->tc, pdef, body_param_index(g, pdef, DK_CPARAM));
        } else {
            continue;
        }
        subst_bind(&sb, gen->owner, i, v);
    }
    return ty_apply(g->tc, t, &sb);
}

static const Type *hit_result(GenCtx *g, const Env *e, const OpHit *h,
                              const Type *param) {
    const Type *r = op_result(g, h);

    if (!r)
        r = op_shape(g, h, param);
    return r ? body_keyed(g, e, r) : NULL;
}

/* Collect every constraint on `param` that declares an operation called
   `name`, restricted to `want_req` when nonzero. A zero `name` matches any
   operation of the requirement (the fact itself is the witness: a `for`
   loop, an index expression or a dereference names no operation), and the
   hit then carries no operation so `hit_result` answers from the fact's
   declared shape. Refusing a zero name here made every no-name lookup
   return nothing, so a `for` over a constrained parameter was always E512
   even with `Iterator(I, T)` in scope (#2). Returns the number of
   hits (capped at `max` collected in `out`); *nfound counts all hits. */
static uint32_t collect_hits(GenCtx *g, const Env *e, const Type *param, Sym name,
                             ReqId want_req, OpHit *out, uint32_t max, uint32_t *nfound) {
    uint32_t got = 0, total = 0;

    *nfound = 0;
    if (!g || !e)
        return 0;
    for (uint32_t i = 0; i < e->nfacts; i++) {
        const Pred *f = &e->facts[i];
        const Req *r;
        int oi = -1;

        if (want_req && f->req != want_req)
            continue;
        r = req_get(g, f->req);
        if (!r)
            continue;
        if (name) {
            oi = req_op_index(r, name);
            if (oi < 0)
                continue;
        }
        if (!fact_op_on(g, e, f, r, oi, param))
            continue;
        total++;
        if (got < max) {
            out[got].fact = f;
            out[got].req = r;
            out[got].op = oi >= 0 ? &r->ops[oi] : NULL;
            out[got].opi = oi >= 0 ? (uint32_t)oi : 0;
            got++;
        }
    }
    if (nfound)
        *nfound = total;
    return got;
}

/* One constraint `k` applied to `param`, with the named operation. */
static bool hit_in_kind(GenCtx *g, const Env *e, const Type *param, PreludeReq k,
                        Sym name, OpHit *out) {
    ReqId rid = known_req(g, k);
    uint32_t nf = 0, got;

    if (!rid)
        return false;
    got = collect_hits(g, e, param, name, rid, out, 1, &nf);
    return got == 1;
}

/* An operation of `want_req` on `param` with any name `name`. */
static bool hit_in_req(GenCtx *g, const Env *e, const Type *param, ReqId want_req,
                       Sym name, OpHit *out) {
    uint32_t nf = 0, got;

    if (!want_req || !name)
        return false;
    got = collect_hits(g, e, param, name, want_req, out, 1, &nf);
    return got == 1;
}

/* ---- qualified requirement operation `R.op(...)` ---- */

/* Recognises the call shape sema leaves for `R.op(args)`: HX_CALL whose callee
   is a member of a requirement declaration (`HX_MEMBER` with a `DK_REQ`
   base), or an `HX_QUAL` whose definition is a requirement operation. the resolver's
   resolver does not yet resolve requirement members, so the base stays a
   declaration reference. */
static bool qualified_op(GenCtx *g, HirExpr *e, ReqId *rid, Sym *opname) {
    HirExpr *callee = e && e->kind == HX_CALL ? e->a : e;
    HirDef *base;
    HirDef *def;

    if (!callee)
        return false;
    if (callee->kind == HX_QUAL && callee->def && callee->def->kind == DK_REQ_OP) {
        def = callee->def->parent;
        base = def && def->kind == DK_REQ ? def : NULL;
    } else if (callee->kind == HX_MEMBER || callee->kind == HX_QUAL) {
        base = callee->a ? callee->a->def : NULL;
    } else {
        return false;
    }
    if (!base || base->kind != DK_REQ || !callee->name)
        return false;
    *rid = req_by_decl(g, genh_canon_def(base));
    *opname = callee->name;
    return *rid != 0;
}

/* ---- per-kind entries ---- */

/* Determine the receiver passing mode of a matched requirement operation.
   Prefer the elaborated operation signature when present so imported
   requirements and `self: ^T`/`&T` forms agree with source `self: mut(T)`. */
static SelfMode op_self_mode(const OpHit *h) {
    if (!h || !h->op)
        return SELF_NONE;
    if (h->op->self == SELF_REF || h->op->self == SELF_MUT ||
        h->op->self == SELF_OWN)
        return h->op->self;
    if (h->op->sig) {
        const Type *sig = ty_prune(h->op->sig);

        if (sig && sig->kind == TY_FN && sig->n > 0 && sig->kids && sig->kids[0]) {
            const Type *p0 = ty_prune(sig->kids[0]);

            if (p0 && p0->kind == TY_REF)
                return SELF_REF;
            if (p0 && p0->kind == TY_MUT)
                return SELF_MUT;
            if (p0 && p0->kind == TY_OWN)
                return SELF_OWN;
        }
    }
    return h->op->self;
}

/* Auto-borrow a TY_PARAM method receiver (`x.m(...)`) when the matched
   requirement operation takes `self: ref(T)` or `self: mut(T)`. */
static void autoborrow_param_recv(GenCtx *g, Tc *tc, HirExpr *e, const OpHit *h) {
    HirExpr *recv_e, *br;
    const Type *rt;
    SelfMode sm;
    bool excl;

    if (!g || !g->tc || !tc || !tc->sema || !e || e->kind != HX_CALL ||
        !e->a || e->a->kind != HX_MEMBER || !e->a->a)
        return;
    recv_e = e->a->a;
    rt = ty_prune(recv_e->ty);
    if (!rt || rt->kind != TY_PARAM)
        return;
    sm = op_self_mode(h);
    if (sm != SELF_REF && sm != SELF_MUT)
        return;
    excl = (sm == SELF_MUT);
    br = hir_mk_borrow(tc->sema, recv_e->pos, excl, recv_e,
                       !tc_is_place(recv_e), BO_RECV);
    br->ty = excl ? ty_mut(g->tc, region_elided(g->tc), rt)
                  : ty_ref(g->tc, region_elided(g->tc), rt);
    e->a->a = br;
}

static const Type *method_use(GenCtx *g, Tc *tc, HirExpr *e, const Env *env,
                              const Type *param, const Type *recv) {
    char what[160];
    ReqId qreq = 0;
    Sym qname = 0, name = 0;
    OpHit hits[8], one;
    uint32_t nf = 0;
    const Type *r;
    const char *ns;

    if (qualified_op(g, e, &qreq, &qname)) {
        if (!hit_in_req(g, env, param, qreq, qname, &one)) {
            const Req *qr = req_get(g, qreq);

            snprintf(what, sizeof what, "operation `%s.%s`",
                     qr && qr->name && g->in ? intern_str(g->in, qr->name, NULL) : "?",
                     g->in && qname ? intern_str(g->in, qname, NULL) : "?");
            gen_e512(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, what);
            return ty_err(g->tc);
        }
        r = hit_result(g, env, &one, param);
        if (r)
            return r;
        gen_e512(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, "operation");
        return ty_err(g->tc);
    }

    if (e && e->kind == HX_CALL && e->a)
        name = e->a->name;
    if (!name && e)
        name = e->name;
    ns = name && g->in ? intern_str(g->in, name, NULL) : "?";
    snprintf(what, sizeof what, "method `%s`", ns ? ns : "?");
    collect_hits(g, env, param, name, 0, hits, sizeof hits / sizeof hits[0], &nf);
    if (nf == 0) {
        gen_e512(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, what);
        return ty_err(g->tc);
    }
    if (nf > 1) {
        e512_ambiguous(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, name);
        return ty_err(g->tc);
    }
    r = hit_result(g, env, &hits[0], param);
    if (r) {
        autoborrow_param_recv(g, tc, e, &hits[0]);
        if (e && e->kind == HX_CALL && e->a && !e->a->def &&
            hits[0].op && hits[0].op->def)
            e->a->def = (HirDef *)hits[0].op->def;
        return r;
    }
    gen_e512(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, what);
    return ty_err(g->tc);
}

static const Type *binary_use(GenCtx *g, Tc *tc, HirExpr *e, const Env *env,
                              const Type *param, const Type *recv) {
    PreludeReq k;
    const char *opname, *what;
    OpHit one;
    Sym nsym;
    const Type *r;
    Pos at = e ? e->pos : (Pos){ 0, 0 };

    switch (e ? e->op : 0) {
    case BIN_ADD: k = PR_ADD; opname = "add"; what = "operator `+`"; break;
    case BIN_SUB: k = PR_SUB; opname = "sub"; what = "operator `-`"; break;
    case BIN_MUL: k = PR_MUL; opname = "mul"; what = "operator `*`"; break;
    case BIN_DIV: k = PR_DIV; opname = "div"; what = "operator `/`"; break;
    case BIN_REM: k = PR_REM; opname = "rem"; what = "operator `%`"; break;
    case BIN_EQ: k = PR_PARTIAL_EQ; opname = "equals"; what = "operator `==`"; break;
    case BIN_NE: k = PR_PARTIAL_EQ; opname = "equals"; what = "operator `!=`"; break;
    case BIN_LT: k = PR_PARTIAL_ORD; opname = "lt"; what = "operator `<`"; break;
    case BIN_LE: k = PR_PARTIAL_ORD; opname = "le"; what = "operator `<=`"; break;
    case BIN_GT: k = PR_PARTIAL_ORD; opname = "lt"; what = "operator `>`"; break;
    case BIN_GE: k = PR_PARTIAL_ORD; opname = "le"; what = "operator `>=`"; break;
    case BIN_SHL: what = "operator `<<`"; opname = NULL; k = PR__COUNT; break;
    case BIN_SHR: what = "operator `>>`"; opname = NULL; k = PR__COUNT; break;
    case BIN_BITAND: what = "operator `&`"; opname = NULL; k = PR__COUNT; break;
    case BIN_BITXOR: what = "operator `^`"; opname = NULL; k = PR__COUNT; break;
    case BIN_BITOR: what = "operator `|`"; opname = NULL; k = PR__COUNT; break;
    case BIN_LAND: what = "operator `&&`"; opname = NULL; k = PR__COUNT; break;
    case BIN_LOR: what = "operator `||`"; opname = NULL; k = PR__COUNT; break;
    default: what = "this binary operator"; opname = NULL; k = PR__COUNT; break;
    }
    if (k == PR__COUNT || !opname || !g->in) {
        gen_e512(g, at, env, recv, what);
        return ty_err(g->tc);
    }
    nsym = intern(g->in, opname, strlen(opname));
    if (!hit_in_kind(g, env, param, k, nsym, &one)) {
        gen_e512(g, at, env, recv, what);
        return ty_err(g->tc);
    }
    r = hit_result(g, env, &one, param);
    if (r) {
        uint32_t flags = 0;
        bool negate = e && e->op == BIN_NE;
        bool swap = e && (e->op == BIN_GT || e->op == BIN_GE);

        if (swap)
            flags = RQ_SWAP | RQ_ORDER_AB;
        (void)req_binop_rewrite(tc, e, one.req ? one.req->def : NULL, opname,
                                param, r, flags, negate);
    }
    if (r)
        return r;
    gen_e512(g, at, env, recv, what);
    return ty_err(g->tc);
}

static const Type *unary_use(GenCtx *g, HirExpr *e, const Env *env, const Type *recv) {
    const char *what = "this unary operator";

    if (e) {
        switch (e->op) {
        case UN_NEG: what = "unary operator `-`"; break;
        case UN_NOT: what = "unary operator `!`"; break;
        case UN_BITNOT: what = "unary operator `~`"; break;
        default: break;
        }
    }
    gen_e512(g, e ? e->pos : (Pos){ 0, 0 }, env, recv, what);
    return ty_err(g->tc);
}

static const Type *index_use(GenCtx *g, HirExpr *e, const Env *env, const Type *param,
                             const Type *recv) {
    static const PreludeReq order[4] = { PR_INDEX, PR_INDEX_REF, PR_INDEX_MUT, PR_INDEX_SET };
    OpHit one;
    Pos at = e ? e->pos : (Pos){ 0, 0 };

    for (unsigned i = 0; i < sizeof order / sizeof order[0]; i++) {
        ReqId rid = known_req(g, order[i]);
        uint32_t nf = 0;

        if (!rid)
            continue;
        if (collect_hits(g, env, param, 0, rid, &one, 1, &nf) == 1 && nf == 1) {
            const Type *r = hit_result(g, env, &one, param);

            if (r)
                return r;
        }
    }
    /* A requirement that carries an operation suitable for indexing but is
       not one of the four known spellings (prelude not bound yet). */
    for (uint32_t i = 0; env && i < env->nfacts; i++) {
        const Pred *f = &env->facts[i];
        const Req *r;

        if (!fact_on(g, env, f, param))
            continue;
        r = req_get(g, f->req);
        if (r && req_op_index(r, g->in ? intern(g->in, "get", 3) : 0) >= 0) {
            OpHit h;

            h.fact = f;
            h.req = r;
            h.op = &r->ops[req_op_index(r, g->in ? intern(g->in, "get", 3) : 0)];
            h.opi = (uint32_t)req_op_index(r, h.op->name);
            {
                const Type *res = hit_result(g, env, &h, param);

                if (res)
                    return res;
            }
        }
    }
    gen_e512(g, at, env, recv, "indexing");
    return ty_err(g->tc);
}

static const Type *for_use(GenCtx *g, HirExpr *e, const Env *env, const Type *param,
                           const Type *recv) {
    OpHit one;
    Pos at = e ? e->pos : (Pos){ 0, 0 };
    ReqId iter = known_req(g, PR_ITERATOR);
    ReqId into = known_req(g, PR_INTO_ITER);
    uint32_t nf = 0;

    if (iter && collect_hits(g, env, param, 0, iter, &one, 1, &nf) == 1 && nf == 1) {
        const Type *r = hit_result(g, env, &one, param);

        if (r)
            return r;
    }
    if (into && collect_hits(g, env, param, 0, into, &one, 1, &nf) == 1 && nf == 1) {
        /* IntoIter(C, I) gives the iterator type I; the item type is the
           second argument of an Iterator(I, T) fact in the environment. */
        const Type *it = one.fact->nargs >= 2 ? one.fact->args[1] : NULL;

        if (it && iter) {
            for (uint32_t i = 0; env && i < env->nfacts; i++) {
                const Pred *f = &env->facts[i];
                const Req *r;

                if (f->req != iter || f->nargs < 2 || !same_type(f->args[0], it))
                    continue;
                r = req_get(g, f->req);
                if (r) {
                    if (f->args[1])
                        return body_keyed(g, env, f->args[1]);
                }
            }
        }
        if (one.fact->nargs >= 2 && one.fact->args[1])
            return body_keyed(g, env, one.fact->args[1]);
    }
    gen_e512(g, at, env, recv, "`for` loop");
    return ty_err(g->tc);
}

static const Type *deref_use(GenCtx *g, HirExpr *e, const Env *env, const Type *param,
                             const Type *recv) {
    static const PreludeReq order[2] = { PR_DEREF, PR_DEREF_MUT };
    OpHit one;
    Pos at = e ? e->pos : (Pos){ 0, 0 };

    for (unsigned i = 0; i < 2; i++) {
        uint32_t nf = 0;

        if (hit_in_kind(g, env, param, order[i], 0, &one) || nf) {
            /* hit_in_kind needs a name; look the fact up directly below. */
        }
        {
            ReqId rid = known_req(g, order[i]);

            nf = 0;
            if (rid && collect_hits(g, env, param, 0, rid, &one, 1, &nf) == 1 && nf == 1) {
                const Type *r = hit_result(g, env, &one, param);

                if (r) {
                    /* `*p` is a place of the target type U; the operation's
                       declared result is ref(a, U) / mut(a, U). */
                    r = ty_prune(r);
                    if (r && (r->kind == TY_REF || r->kind == TY_MUT))
                        return ty_prune(r->elem);
                    return r;
                }
                if (one.fact->nargs >= 2 && one.fact->args[1])
                    return body_keyed(g, env, one.fact->args[1]);
            }
        }
    }
    gen_e512(g, at, env, recv, "dereference");
    return ty_err(g->tc);
}

/* ---- body keying (see body_keyed above) ---- */

/* ---- the hook ---- */

const Type *gen_param_use(void *self, Tc *tc, HirExpr *e, ParamUse use, const Type *recv) {
    GenCtx *g = self;
    const Env *env;
    const Type *param, *r;
    Pos at = e ? e->pos : (Pos){ 0, 0 };

    if (!g || !g->tc)
        return NULL;
    env = body_env(g, tc);
    param = recv_param(recv);
    if (!param) {
        /* tc_param_route only calls us for TY_PARAM or a borrow of one; if
           the operand has already become concrete, let the type checker's own rules run. */
        return NULL;
    }
    if (recv && has_err(recv))
        return ty_err(g->tc);

    switch (use) {
    case PU_METHOD:
        r = method_use(g, tc, e, env, param, recv);
        break;
    case PU_FIELD:
        gen_e512(g, at, env, recv, "field access");
        return ty_err(g->tc);
    case PU_UNARY:
        r = unary_use(g, e, env, recv);
        break;
    case PU_BINARY:
        r = binary_use(g, tc, e, env, param, recv);
        break;
    case PU_INDEX:
        r = index_use(g, e, env, param, recv);
        break;
    case PU_FOR:
        r = for_use(g, e, env, param, recv);
        break;
    case PU_DEREF:
        r = deref_use(g, e, env, param, recv);
        break;
    default:
        gen_e512(g, at, env, recv, "operation");
        return ty_err(g->tc);
    }
    return body_keyed(g, env, r);
}
