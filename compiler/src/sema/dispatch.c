#include <string.h>
#include <stdlib.h>

#include "sema/reqs.h"
#include "sema/gen_hir.h"

/* generics A18: dispatch (rules.md H.4, language Q185, Requirement 12).

   H.4 has four steps: substitute the call's arguments, find the implementation
   whose tuple one-way matches them, check that candidate's `where` clause
   recursively, and call the operation it names. This file is steps 2 and
   3, plus the two answers that are not implementations at all:

    - the environment, for a *leaf* predicate whose every argument is a bare
      type parameter: inside `fn f(T: type) where PartialEq(T)` the only ground
      for `PartialEq(T)` is the assumption (Requirement 13, language §9.8,
      Q99). A blanket `implement(U: type) R(U)` must not be taken as the answer
      for `R(T)`, because that is exactly the wrong answer. A tuple that
      merely *mentions* a parameter (`Iterator(Vec(T), _)`, `Deref(Cell(T), _)`)
      is a table question like any other (H.4 step 2 has no environment step):
      the implementation matches, its `where` clause is checked recursively, and
      the environment answers only a leaf that recursion reaches. The
      environment is also the fallback when no candidate matches, so a `where`
      fact the table cannot hold still answers;
    - the compiler's own answers (req_builtin), for Copy, Zeroable, Integer,
      a plain enum's PartialEq/Eq and Send/Sync.

   There is no fallback among implementations and no specialisation: the first
   matching candidate is the answer, and if its `where` clause fails that is
   RES_WHERE_FAILED, not a second attempt. The one exception is RM_QUERY
   (§8.5, Q185), the "implements `Iterator`" test of the iterator `for`, where a
   failed `where` clause means "not implemented" and lets the loop fall through
   to `IntoIter`.

   A resolution that re-enters a tuple it is already checking is a cycle
   (Requirement 12) and is reported with the chain of predicates. */

enum { DISPATCH_MAX_DEPTH = 32 };

typedef struct DPath {
    Pred pred;                        /* the `where` predicate being resolved */
    ReqId req;
    const Type *const *args; uint32_t n;
} DPath;

typedef struct DState {
    GenCtx *g;
    const Env *e;
    ResMode mode;
    DPath path[DISPATCH_MAX_DEPTH];
    uint32_t depth;
} DState;

static bool same_args(const Type *const *a, uint32_t na, const Type *const *b, uint32_t nb) {
    uint32_t i;

    if (na != nb)
        return false;
    for (i = 0; i < na; i++) {
        const Type *x = a[i], *y = b[i];

        if (x == y)
            continue;
        if (!x || !y || ty_erase(x) != ty_erase(y))
            return false;
    }
    return true;
}

/* Is one of the first `ndet` arguments unknown? `ndet` 0 means every argument
   (a protocol that does not determine its first argument cannot answer while
   any of them is open).

   `bare` asks whether the deciding argument itself is an unsolved variable. A
   variable *inside* a constructor (`Option(_)`, `Index(Box, i32, _)`) is not a
   bare unknown: the head is known and one-way matching (H.4 step 2) can still
   find the candidate the implementation table holds, while `ty_match` treats the
   hole as a wildcard that binds nothing. `index.c` queries `Index*` with a
   fresh variable for the element type and reads the type back from
   out_args; an implementation that matches the known positions settles it. */
static bool any_unknown(const Type *const *args, uint32_t n, uint32_t ndet) {
    uint32_t i, m = ndet == 0 ? n : (ndet < n ? ndet : n);

    for (i = 0; i < m; i++) {
        const Type *t = ty_prune(args[i]);

        if (!t || t->kind == TY_VAR || (t->flags & TF_HAS_VAR))
            return true;
    }
    return false;
}

/* An unsolved variable in a deciding position that the table could still
   settle: only a bare variable (or a type that mentions one) is undecided
   before matching. */
static bool bare_unknown(const Type *const *args, uint32_t n, uint32_t ndet) {
    (void)ndet;
    if (n == 0)
        return false;
    {
        const Type *t = ty_prune(args[0]);

        /* The first argument selects the bucket (H.2): while it is an unsolved
           variable nothing is decided. A later argument that is a variable is
           a hole the matched implementation fills in (Requirement 20's out_args;
           the type checker's index desugar queries `Index*` that way). */
        return !t || t->kind == TY_VAR;
    }
}

/* A leaf: every argument is a bare type parameter. Only the environment can
   answer it (language §9.8, Q99); a table entry that would match it is a
   blanket implementation and must not decide a body's assumption. */
static bool param_leaf(const Type *const *args, uint32_t n) {
    uint32_t i;

    if (!n)
        return false;
    for (i = 0; i < n; i++) {
        const Type *t = ty_prune(args[i]);

        if (!t || t->kind != TY_PARAM)
            return false;
    }
    return true;
}

/* The environment's facts key a parameter in the generics stage's owner form
   `(gen->owner, position)`, while an operand the typer hands dispatch
   carries the type checker's parameter-declaration key `(param decl, index)`. The two
   spell the same parameter under different owners, and the type checker's index is not the
   owner's position (it counts within the declaration's own list). The
   fallback matches the parameter by name against the body's Generics and
   rewrites the argument through `ty_apply`; `check_call.c`'s env_holds
   carries the index-keyed form for gcall. Needed for an abstract key with
   `where Integer(K)` (`a[k]`, prelude/index.craft). */
static void bind_param_names(GenCtx *g, const Env *e, const Type *t, Subst *sb) {
    uint32_t i;

    t = ty_prune(t);
    if (!t)
        return;
    if (t->kind == TY_PARAM) {
        const HirDef *d = genh_def(t->decl);
        const Generics *gen = e->gen;

        if (!d || !d->name || !gen)
            return;
        for (i = 0; i < gen->nparams; i++) {
            const GParam *p = &gen->params[i];
            TyArg v;

            if (p->kind != GP_TYPE || p->name != d->name)
                continue;
            memset(&v, 0, sizeof v);
            v.k = TA_TYPE;
            v.ty = ty_param(g->tc, gen->owner, i);
            subst_bind(sb, t->decl, t->idx, v);
            return;
        }
        return;
    }
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC: case TY_MASK:
        bind_param_names(g, e, t->elem, sb);
        return;
    case TY_FN:
        for (i = 0; i < t->n; i++)
            bind_param_names(g, e, t->kids[i], sb);
        bind_param_names(g, e, t->elem, sb);
        return;
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        for (i = 0; i < t->n; i++)
            bind_param_names(g, e, t->kids[i], sb);
        return;
    default:
        return;
    }
}

static bool env_holds(GenCtx *g, const Env *e, ReqId r, const Type *const *args,
                      uint32_t n) {
    Subst sb;
    const Type **np;
    uint32_t i;

    if (env_has(g, e, r, args, n))
        return true;
    if (!e || !e->gen || !e->gen->nparams || !n)
        return false;
    subst_init(&sb, g->ar);
    for (i = 0; i < n; i++)
        bind_param_names(g, e, args[i], &sb);
    if (!sb.n)
        return false;
    np = arena_alloc(g->ar, (size_t)n * sizeof *np);
    for (i = 0; i < n; i++)
        np[i] = args[i] ? ty_apply(g->tc, args[i], &sb) : NULL;
    return env_has(g, e, r, (const Type *const *)np, n);
}

static bool any_param(const Type *const *args, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        const Type *t = ty_prune(args[i]);

        if (t && (t->flags & TF_HAS_PARAM))
            return true;
    }
    return false;
}

/* The `where` predicates being resolved, outermost first. A frame without a
   predicate is the request the caller asked about (the top of the chain), which
   the diagnostic names separately. */
static Pred *chain_copy(DState *st, uint32_t n, uint32_t *out_n) {
    Pred *out;
    uint32_t i, m = 0;

    *out_n = 0;
    if (!n)
        return NULL;
    out = arena_alloc(st->g->ar, (size_t)n * sizeof *out);
    for (i = 0; i < n; i++)
        if (st->path[i].pred.req)
            out[m++] = st->path[i].pred;
    *out_n = m;
    return out;
}

static void resolve_in(DState *st, ReqId r, const Type *const *args, uint32_t n,
                       const Pred *via, Resolution *out);

/* The matched candidate's `where` clause, recursively (H.4 step 3). Returns
   true when every predicate holds; `out` describes the failure otherwise. */
static bool check_where(DState *st, const Sat *s, const Subst *sb, Resolution *out) {
    uint32_t i, j;

    for (i = 0; i < s->gen.nwhere; i++) {
        const Pred *p = &s->gen.where[i];
        Pred np;
        const Type **na = NULL;
        Resolution inner;
        bool ok;

        np.req = p->req;
        np.nargs = p->nargs;
        np.at = p->at;
        if (p->nargs) {
            na = arena_alloc(st->g->ar, (size_t)p->nargs * sizeof *na);
            for (j = 0; j < p->nargs; j++)
                na[j] = p->args[j] ? ty_apply(st->g->tc, p->args[j], sb) : NULL;
        }
        np.args = na;

        /* resolve_in records its own frame, so the path holds exactly the
           predicates whose resolution is in progress (the ancestors of this
           request). The chain of a failure is the outermost-first list of
           them, this predicate last. */
        resolve_in(st, np.req, np.args, np.nargs, &np, &inner);

        ok = inner.kind == RES_FOUND || inner.kind == RES_ASSUMED || inner.kind == RES_BUILTIN;
        if (ok)
            continue;
        /* The chain is built once, at the point that failed, where the whole
           path (the ancestors and this predicate) is still on the stack; every
           level above passes it through unchanged. */
        if (inner.chain) {
            out->chain = inner.chain;
            out->nchain = inner.nchain;
        } else {
            /* This predicate failed on its own (nothing matched): the chain is
               the ancestors plus it. Its frame was already popped. */
            uint32_t n0 = 0;
            Pred *anc = chain_copy(st, st->depth, &n0);

            out->chain = arena_alloc(st->g->ar, (size_t)(n0 + 1) * sizeof *out->chain);
            for (i = 0; i < n0; i++)
                out->chain[i] = anc[i];
            out->chain[n0] = np;
            out->nchain = n0 + 1;
        }
        if (st->mode == RM_QUERY
            && (inner.kind == RES_WHERE_FAILED || inner.kind == RES_NONE)) {
            /* §8.5/Q185: the query asks whether Iterator holds; a candidate
               whose `where` clause fails - because a predicate has no
               implementation or because one of its own failed - counts as no, and
               the loop tries IntoIter. Only this one query works this way. */
            out->kind = RES_NONE;
            return false;
        }
        if (inner.kind == RES_NONE || inner.kind == RES_WHERE_FAILED) {
            out->kind = RES_WHERE_FAILED;
            out->sat = s;
            out->failed = (inner.kind == RES_NONE) ? np : inner.failed;
        } else {
            out->kind = inner.kind;          /* CYCLE, STUCK */
            out->failed = inner.kind == RES_CYCLE ? inner.failed : np;
        }
        return false;
    }
    return true;
}

static void resolve_body(DState *st, ReqId r, const Type *const *args, uint32_t n,
                         Resolution *out) {
    GenCtx *g = st->g;
    const Sat *found = NULL;
    Subst match;
    SatList cands;
    uint32_t i, hits = 0;
    uint32_t ndet = 0;

    memset(out, 0, sizeof *out);
    out->kind = RES_NONE;
    subst_init(&match, g->ar);

    /* An unsolved inference variable in a position that decides the answer
       means nothing is decided yet (Requirement 20). A determining protocol
       decides its answer from the first argument alone, so a variable in the
       rest does not stop it: that is exactly the case improvement fills in
       (Requirement 22, `for x in it` with no annotation of the item type). */
    {
        const Req *req = req_get(g, r);

        /* a protocol with `out` parameters decides its answer from
           the input tuple alone, so a variable in an `out` position does not
           stop it: that is exactly the case improvement fills in (Requirement
           22). `ndet` is the number of leading input parameters; 0 means
           every argument must be known. */
        if (req && req_nout(req) > 0)
            ndet = req_nin(req);
        if (bare_unknown(args, n, ndet)) {
            out->kind = RES_STUCK;
            return;
        }
    }

    /* A leaf whose every argument is a bare type parameter is answered from
       the environment and by nothing else: the assumption is its only ground,
       and a blanket `implement(U) R(U)` must not answer for `R(T)` (language
       §9.8, Q99). */
    if (param_leaf(args, n)) {
        out->kind = env_holds(g, st->e, r, args, n) ? RES_ASSUMED : RES_NONE;
        return;
    }

    /* The compiler's own answers come first: they cannot be written in a unit
       (coh_add refuses), so no table entry competes with them. */
    {
        PreludeReq k = req_prelude_of(g, r);

        if (k != PR__COUNT && n > 0 && req_builtin(g, st->e, k, args[0])) {
            out->kind = RES_BUILTIN;
            return;
        }
    }

    /* One-way match against the candidates of the first argument's bucket and
       the headless bucket (H.4 step 2, Requirement 12). */
    cands = sattab_candidates(g, r, n ? args[0] : NULL);
    for (i = 0; i < cands.n; i++) {
        const Sat *s = sat_get(g, cands.ids[i]);
        Subst m;
        uint32_t j;

        if (!s || s->nargs != n)
            continue;
        subst_init(&m, g->ar);
        for (j = 0; j < n; j++)
            if (!ty_match(g->tc, s->args[j], args[j], s->def, &m))
                break;
        if (j < n)
            continue;
        /* ty_match deliberately leaves a right-hand inference variable
           unbound. For an output position (`Iterator(I, out T)` queried with
           a fresh T), bind the implementation's own parameter to that variable
           so the `where` predicates below can resolve it through the chain
           (e.g. `Iterator(Enumerate(I,T), ...) where Iterator(I,T)`). */
        for (j = 0; j < n; j++) {
            const Type *pa = s->args[j];
            const Type *ga = args[j] ? ty_prune(args[j]) : NULL;
            TyArg bv;

            if (!pa || pa->kind != TY_PARAM || pa->decl != s->def ||
                subst_get(&m, s->def, pa->idx) || !ga || ga->kind != TY_VAR)
                continue;
            memset(&bv, 0, sizeof bv);
            bv.k = TA_TYPE;
            bv.ty = ga;
            subst_bind(&m, s->def, pa->idx, bv);
        }
        if (hits == 0) {
            found = s;
            match = m;
        }
        hits++;
    }
    if (!found) {
        /* H.4 step 2 has no environment step, but a `where` fact is not a
           implementation and can only be in the environment: a tuple that
           mentions a parameter (`Iterator(Vec(T), _)` inside a body) falls
           back to the assumption when the table has no candidate. This is
           the last resort, not a short circuit: an implementation whose tuple
           one-way matches is the answer (H.4 step 2) and its `where` clause is
           what has to hold (step 3). */
        if (any_param(args, n) && env_holds(g, st->e, r, args, n)) {
            out->kind = RES_ASSUMED;
            return;
        }
        /* No candidate matched. A variable inside a deciding argument may
           still resolve to a type that matches; a concrete head with none is
           NONE (the table holds no implementation for it). */
        out->kind = any_unknown(args, n, ndet) ? RES_STUCK : RES_NONE;
        return;
    }

    if (!check_where(st, found, &match, out))
        return;

    out->kind = RES_FOUND;
    out->sat = found;
    out->sb = match;
}

/* A tuple whose resolution is already in progress is a cycle (Requirement 12);
   the chain is the predicates being resolved, outermost first, and the failed
   one is the tuple that came round again. */
static void resolve_in(DState *st, ReqId r, const Type *const *args, uint32_t n,
                       const Pred *via, Resolution *out) {
    uint32_t i;

    memset(out, 0, sizeof *out);
    out->kind = RES_NONE;
    for (i = 0; i < st->depth; i++)
        if (st->path[i].req == r && same_args(st->path[i].args, st->path[i].n, args, n)) {
            out->kind = RES_CYCLE;
            out->failed.req = r;
            out->failed.args = (const Type **)args;
            out->failed.nargs = n;
            out->failed.at = via ? via->at : (Pos){ 0, 0 };
            out->chain = chain_copy(st, st->depth, &out->nchain);
            return;
        }
    if (st->depth >= DISPATCH_MAX_DEPTH) {
        out->kind = RES_NONE;
        return;
    }
    st->path[st->depth].pred = via ? *via : (Pred){ 0, NULL, 0, (Pos){ 0, 0 } };
    st->path[st->depth].req = r;
    st->path[st->depth].args = args;
    st->path[st->depth].n = n;
    st->depth++;
    resolve_body(st, r, args, n, out);
    st->depth--;
}

Resolution req_resolve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n,
                       ResMode mode) {
    DState st;
    Resolution res;

    memset(&st, 0, sizeof st);
    st.g = g;
    st.e = e;
    st.mode = mode;
    if (!g || !r) {
        memset(&res, 0, sizeof res);
        res.kind = RES_NONE;
        return res;
    }
    resolve_in(&st, r, args, n, NULL, &res);
    return res;
}

bool req_holds(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n) {
    Resolution res = req_resolve(g, e, r, args, n, RM_STRICT);

    return res.kind == RES_FOUND || res.kind == RES_ASSUMED || res.kind == RES_BUILTIN;
}
