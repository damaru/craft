#include <string.h>

#include "sema/reqs.h"

#include "hash.h"
#include "map.h"

/* generics A13: the requirement registry, the prelude binding and gen_new.

   The prelude names have exactly one source: the resolver's `wk_get`, reached through
   `GenHost.wk`. req_bind_known asks that callback for every PreludeReq and
   binds the record whose declaration the callback returns; nothing here holds
   a second name table, and `req_known_name` exists only to spell a PreludeReq
   in a diagnostic. A requirement that no `wk` entry names stays unbound and
   gets no flags, so a prelude requirement is recognised because the prelude
   declared it, not because its spelling matched. */

struct ReqReg {
    GenCtx *g;
    Req **reqs; uint32_t n, cap;         /* by id - 1 */
    Map *bydecl;                         /* Decl -> Req* */
    Map *gens;                           /* Decl -> const Generics* (A16: gen_def/gen_of) */
    ReqId known[PR__COUNT];
};

/* Display spellings only; binding never reads this table (see above). */
static const char *const prelude_req_names[PR__COUNT] = {
    "Copy", "Zeroable", "Integer", "Drop", "Send", "Sync", "Plain",
    "PartialEq", "Eq", "PartialOrd", "Ord",
    "Add", "Sub", "Mul", "Div", "Rem",
    "Index", "IndexRef", "IndexMut", "IndexSet",
    "AsSlice", "AsSliceMut", "AsStr",
    "Deref", "DerefMut", "Iterator", "IntoIter", "ErrFrom",
};

const char *req_known_name(PreludeReq k) {
    if ((unsigned)k >= (unsigned)PR__COUNT)
        return "?";
    return prelude_req_names[k];
}

static uint32_t flags_for(PreludeReq k) {
    switch (k) {
    case PR_DEREF:
    case PR_DEREF_MUT:
        /* H.2/Q155: satisfiable only in the type's own unit, with the declared
           type itself as the first argument (user smart pointers included),
           so `satisfy Deref(ref(a, Vec(T)), U)` is E507 everywhere. That the
           second parameter is `out` (determining) is the prelude's own
           declaration now, not a flag set here. */
        return RQ_UNIT_ONLY;
    case PR_COPY:
    case PR_ZEROABLE:
    case PR_INTEGER:
    case PR_PLAIN:
        return RQ_COMPILER_ONLY;
    case PR_SEND:
    case PR_SYNC:
        return RQ_UNIT_ONLY | RQ_UNSAFE_OK | RQ_STRUCTURAL;
    case PR_DROP:
        return RQ_UNIT_ONLY;
    default:
        return 0;
    }
}

static void reqs_ensure(GenCtx *g) {
    if (g->reqs)
        return;
    g->reqs = arena_alloc(g->ar, sizeof *g->reqs);
    g->reqs->g = g;
    g->reqs->bydecl = map_new_ptr();
    g->reqs->gens = map_new_ptr();
}

/* ---- the Generics of a declaration (A16) ---- */

void gen_def(GenCtx *g, Decl d, const Generics *gen) {
    if (!d)
        return;
    reqs_ensure(g);
    map_put(g->reqs->gens, d, (void *)gen);
}

const Generics *gen_of(const GenCtx *g, Decl d) {
    if (!g->reqs || !d)
        return NULL;
    return map_get(g->reqs->gens, d);
}

void gen_set_env(GenCtx *g, const Env *e) {
    g->curenv = e;
}

const Env *gen_env(const GenCtx *g) {
    return g ? g->curenv : NULL;
}

PreludeReq req_prelude_of(const GenCtx *g, ReqId r) {
    uint32_t k;

    if (!g || !r)
        return PR__COUNT;
    for (k = 0; k < (uint32_t)PR__COUNT; k++)
        if (g->reqs && g->reqs->known[k] == r)
            return (PreludeReq)k;
    return PR__COUNT;
}

ReqId req_add(GenCtx *g, const Req *r) {
    Req *copy;

    reqs_ensure(g);
    copy = arena_alloc(g->ar, sizeof *copy);
    *copy = *r;
    copy->id = g->reqs->n + 1;
    if (g->reqs->n == g->reqs->cap) {
        uint32_t cap = g->reqs->cap ? g->reqs->cap * 2u : 8u;
        Req **nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (g->reqs->n)
            memcpy(nv, g->reqs->reqs, (size_t)g->reqs->n * sizeof *nv);
        g->reqs->reqs = nv;
        g->reqs->cap = cap;
    }
    g->reqs->reqs[g->reqs->n++] = copy;
    if (copy->def)
        map_put(g->reqs->bydecl, copy->def, copy);
    return copy->id;
}

const Req *req_get(const GenCtx *g, ReqId id) {
    if (!g->reqs || id == 0 || id > g->reqs->n)
        return NULL;
    return g->reqs->reqs[id - 1];
}

ReqId req_by_decl(const GenCtx *g, Decl d) {
    const Req *r;

    if (!g->reqs || !d)
        return 0;
    r = map_get(g->reqs->bydecl, d);
    return r ? r->id : 0;
}

uint32_t req_count(const GenCtx *g) {
    return g->reqs ? g->reqs->n : 0;
}

ReqId req_known(const GenCtx *g, PreludeReq k) {
    if (!g->reqs || (unsigned)k >= (unsigned)PR__COUNT)
        return 0;
    return g->reqs->known[k];
}

/* Bind one registered requirement to the PreludeReq whose declaration the resolver's
   wk_get returns. A record already bound keeps its first binding. */
bool req_bind_known(GenCtx *g, ReqId id) {
    const Req *r = req_get(g, id);
    bool bound = false;
    uint32_t k;

    if (!r)
        return false;
    for (k = 0; k < (uint32_t)PR__COUNT; k++) {
        Decl d;

        if (!g->host.wk)
            break;
        d = g->host.wk(g->host.ud, k);
        if (!d || d != r->def)
            continue;
        if (g->reqs->known[k] == 0)
            g->reqs->known[k] = id;
        ((Req *)r)->flags |= flags_for((PreludeReq)k);
        if (g->host.unit_is_prelude && g->host.unit_is_prelude(g->host.ud, r->unit))
            ((Req *)r)->flags |= RQ_PRELUDE;
        bound = true;
    }
    return bound;
}

/* the `out` shape of a requirement. Inputs come first and `out`
   parameters last; a requirement with no `out` parameter is not determining. */
uint32_t req_nout(const Req *r) {
    uint32_t i, n, nout = 0;

    if (!r || !r->gen.params)
        return 0;
    n = r->gen.nparams;
    for (i = n; i > 0; i--)
        if (r->gen.params[i - 1].is_out)
            nout++;
        else
            break;
    /* an `out` in the middle is malformed: treat the requirement as plain */
    for (i = 0; i < n; i++)
        if (r->gen.params[i].is_out && i + nout < n)
            return 0;
    return nout;
}

uint32_t req_nin(const Req *r) {
    uint32_t nout = req_nout(r);

    if (!r || !r->gen.params)
        return 0;
    return r->gen.nparams - nout;
}

int req_op_index(const Req *r, Sym name) {
    uint32_t i;

    if (!r)
        return -1;
    for (i = 0; i < r->nops; i++)
        if (r->ops[i].name == name)
            return (int)i;
    return -1;
}

/* ---- prerequisite closure ---- */

typedef struct PredAcc { Pred *v; uint32_t n, cap; } PredAcc;

static void acc_push(GenCtx *g, PredAcc *a, const Pred *p) {
    if (a->n == a->cap) {
        uint32_t cap = a->cap ? a->cap * 2u : 4u;
        Pred *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (a->n)
            memcpy(nv, a->v, (size_t)a->n * sizeof *nv);
        a->v = nv;
        a->cap = cap;
    }
    a->v[a->n++] = *p;
}

/* Region-erased equality of two predicates. */
static bool pred_same(const Pred *a, const Pred *b) {
    uint32_t i;

    if (a->req != b->req || a->nargs != b->nargs)
        return false;
    for (i = 0; i < a->nargs; i++) {
        const Type *x = a->args[i], *y = b->args[i];

        if (x == y)
            continue;
        if (!x || !y || x->shape != y->shape)
            return false;
    }
    return true;
}

static bool acc_has(const PredAcc *a, const Pred *p) {
    uint32_t i;

    for (i = 0; i < a->n; i++)
        if (pred_same(&a->v[i], p))
            return true;
    return false;
}

/* Substitutes `args` into `r`'s prerequisites and adds each, with its own
   closure. Depth-limited as well as deduplicated: the declaration rule
   forbids a prerequisite cycle (Q94), so the limit only guards against a
   malformed table. */
static void closure_walk(GenCtx *g, PredAcc *acc, ReqId r, const Type *const *args,
                         uint32_t nargs, int depth) {
    const Req *req = req_get(g, r);
    Subst sb;
    uint32_t i;

    if (!req || depth > 16)
        return;
    subst_init(&sb, g->ar);
    for (i = 0; i < req->gen.nparams && i < nargs; i++) {
        TyArg v;

        v.k = TA_TYPE;
        v.ty = args[i];
        v.rg = NULL;
        v.term = NULL;
        subst_bind(&sb, req->def, i, v);
    }
    for (i = 0; i < req->gen.nwhere; i++) {
        const Pred *p = &req->gen.where[i];
        Pred np;
        uint32_t j;

        np.req = p->req;
        np.nargs = p->nargs;
        np.at = p->at;
        np.args = NULL;
        if (p->nargs) {
            const Type **na = arena_alloc(g->ar, (size_t)p->nargs * sizeof *na);

            for (j = 0; j < p->nargs; j++)
                na[j] = p->args[j] ? ty_apply(g->tc, p->args[j], &sb) : NULL;
            np.args = na;
        }
        if (acc_has(acc, &np))
            continue;
        acc_push(g, acc, &np);
        closure_walk(g, acc, np.req, np.args, np.nargs, depth + 1);
    }
}

uint32_t req_closure(GenCtx *g, ReqId r, const Type *const *args, uint32_t n, Pred **out) {
    PredAcc acc = { NULL, 0, 0 };

    closure_walk(g, &acc, r, args, n, 0);
    *out = acc.v;
    return acc.n;
}

/* ---- the context ---- */

static bool hooks_send_sync_permissive(void *ud, const Type *t, uint32_t prelude_req) {
    (void)ud;
    (void)t;
    (void)prelude_req;
    return true;                        /* borrowck installs the structural table */
}

void gen_free(GenCtx *g) {
    if (!g)
        return;
    sat_host_forget(g);
    if (g->reqs) {
        map_free(g->reqs->bydecl);
        g->reqs->bydecl = NULL;
        map_free(g->reqs->gens);
        g->reqs->gens = NULL;
    }
    sattab_free(g->sats);
    insts_free(g->insts);
}

GenCtx *gen_new(Arena *ar, TyCtx *tc, Interner *in, Diags *dg, const GenHost *host) {
    GenCtx *g = arena_alloc(ar, sizeof *g);

    g->ar = ar;
    g->tc = tc;
    g->in = in;
    g->dg = dg;
    if (host)
        g->host = *host;
    g->hooks.send_sync = hooks_send_sync_permissive;
    return g;
}
