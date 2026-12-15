#include "sema/reqs.h"

#include <stdio.h>
#include <string.h>

/* M4b B08: the OB_REQ inference obligation handler and the scheme
   generalisation entry (Requirement 16, Requirement 22, Requirement 17).

   A `where` predicate of a generic call is a requirement obligation: it can
   be answered only once every type argument is concrete (or an abstract
   parameter of the enclosing body, which is not a variable).  M3's Infer
   defers obligations and retries them at the fixed point (`infer_solve`,
   `infer_finish`), so this file registers a handler with
   `infer_set_handler(in, OB_REQ, ...)`.

   What the handler carries.  M3's Oblig has two type slots and a `node` slot
   ("HirExpr* to patch on solve"), which is not enough for a requirement tuple
   of any arity.  The handler therefore defines its own payload, ReqOb, kept
   in the GenCtx arena and reachable through `o->node`; `o->req` also carries
   the requirement declaration so an obligation is inspectable without the
   payload.  Callers never build an Oblig themselves: `solve_req_defer` is the
   one entry point, so the convention cannot drift.

   Resolution follows rules.md H.4.  A determining requirement
   (RQ_DETERMINING: Iterator, IntoIter, Deref, DerefMut, AsSlice, AsSliceMut)
   improves the remaining argument positions through `req_improve` while one
   of them is still a variable, and the bound variables are unified with the
   improved tuple so other obligations see the concrete answer.  While anything
   is still a variable the handler returns OBR_STUCK (the fixed point retries
   it).  Only when the tuple is concrete does it call `req_resolve` and, for
   every failure shape (no satisfaction, a failed `where`, a cycle, stuck),
   `diag_unsat` (E505).  One E505 is built from the full Resolution, not from
   the host's SatResult, which cannot carry the failing clause or the cycle
   chain (ISS-650 EB-3; and CD-4: a cycle passed through the host would become
   SAT_NOMATCH).  Errors inside an argument to the tuple are suppressed: the
   operand already reported them, and a second E505 would be noise. */

typedef struct ReqOb {
    ReqId req;
    const Type **args;               /* immutable snapshot of the predicate's tuple */
    uint32_t nargs;
    const char *why;                 /* E505 note: where the constraint came from */
} ReqOb;

typedef struct ReqSolve {
    GenCtx *g;
    const Env *env;
} ReqSolve;

static bool is_unknown(const Type *t) {
    const Type *p = ty_prune(t);

    return p && (p->kind == TY_VAR || (p->flags & TF_HAS_VAR) != 0);
}

static bool has_err(const Type *t) {
    const Type *p = ty_prune(t);

    return p && (p->kind == TY_ERR || (p->flags & TF_HAS_ERR) != 0);
}

static ObResult req_ob(Infer *in, Oblig *o, void *user) {
    ReqSolve *rs = user;
    GenCtx *g = rs ? rs->g : NULL;
    ReqOb *ro = o ? (ReqOb *)o->node : NULL;
    const Req *req;
    ReqId r;
    const Type *small[16];
    const Type **con;
    Resolution res;
    uint32_t i, n;
    bool open = false;

    if (!in || !g || !g->tc || !o || !ro)
        return OBR_FAILED;
    r = ro->req ? ro->req : req_by_decl(g, o->req);
    req = req_get(g, r);
    if (!req)
        return OBR_FAILED;
    n = ro->nargs;
    for (i = 0; i < n; i++)
        if (has_err(ro->args[i]))
            return OBR_SOLVED;
    for (i = 0; i < n; i++)
        if (is_unknown(ro->args[i])) {
            open = true;
            break;
        }
    if (open && (req->flags & RQ_DETERMINING) && n > 0) {
        const Type **out = NULL;

        if (req_improve(g, rs->env, r, (const Type *const *)ro->args, n, &out) && out) {
            for (i = 0; i < n; i++) {
                if (!ro->args[i] || ro->args[i] == out[i] || !out[i] || is_unknown(out[i]))
                    continue;
                if (!infer_unify(in, ro->args[i], out[i],
                                 (InferOrigin){ o->at, "requirement argument" }))
                    return OBR_FAILED;
            }
        }
    }

    con = n <= sizeof small / sizeof small[0] ? small
                                              : arena_alloc(g->ar, (size_t)n * sizeof *con);
    for (i = 0; i < n; i++)
        con[i] = ro->args[i] ? ty_zonk(g->tc, ro->args[i]) : NULL;
    for (i = 0; i < n; i++)
        if (is_unknown(con[i]))
            return OBR_STUCK;

    res = req_resolve(g, rs->env, r, (const Type *const *)con, n, RM_STRICT);
    switch (res.kind) {
    case RES_FOUND:
    case RES_ASSUMED:
    case RES_BUILTIN:
        return OBR_SOLVED;
    case RES_STUCK:
        return OBR_STUCK;
    case RES_NONE:
    case RES_WHERE_FAILED:
    case RES_CYCLE:
        break;
    }
    (void)diag_unsat(g, o->at, &res, r, (const Type *const *)con, n, ro->why);
    return OBR_FAILED;
}

void solve_req_install(Infer *in, GenCtx *g, const Env *e) {
    ReqSolve *rs;

    if (!in || !g)
        return;
    rs = arena_alloc(g->ar, sizeof *rs);
    rs->g = g;
    rs->env = e;
    infer_set_handler(in, OB_REQ, req_ob, rs);
}

void solve_req_defer(Infer *in, GenCtx *g, Pos at, const Pred *p, const char *why) {
    ReqOb *ro;
    Oblig o;
    const Req *req;

    if (!in || !g || !p)
        return;
    ro = arena_alloc(g->ar, sizeof *ro);
    memset(ro, 0, sizeof *ro);
    ro->req = p->req;
    ro->nargs = p->nargs;
    if (p->nargs) {
        const Type **cp = arena_alloc(g->ar, (size_t)p->nargs * sizeof *cp);

        for (uint32_t i = 0; i < p->nargs; i++)
            cp[i] = p->args ? p->args[i] : NULL;
        ro->args = cp;
    }
    if (why && *why)
        ro->why = arena_strndup(g->ar, why, strlen(why));
    req = req_get(g, p->req);
    memset(&o, 0, sizeof o);
    o.k = OB_REQ;
    o.at = at;
    o.a = ro->nargs ? ro->args[0] : NULL;
    o.req = req ? req->def : NULL;
    o.node = ro;
    o.in_unsafe = false;
    infer_defer(in, &o);
}

/* ---- scheme generalisation (Requirement 17, scheme.c B16) ---- */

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

    if (!g || !fn)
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
    /* Bind each scheme variable to its parameter.  ty_zonk then rewrites every
       type that mentions the variable (the signature and the predicates). */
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
    return gen;
}
