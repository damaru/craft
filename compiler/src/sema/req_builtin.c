#include <string.h>

#include "sema/reqs.h"

#include "sema/traits.h"

/* generics A19: the compiler-provided implementations (Requirement 10, rules.md
   G.4.0, generics.md §4).

   Four requirements have answers the compiler gives itself, and no unit may
   write an implementation of them (that is E506, `req_builtin_domain` plus
   `coh_add`):

     Copy, Zeroable language §9.8/Q77/Q184, §6.1/Q52 - the type checker's ty_is_copy and
                      ty_is_zeroable already own the structural rule;
     Integer Q179: exactly the integer and `c_*` types;
     PartialEq, Eq Q136: every plain enum (equal discriminants iff the same
                      variant).

   `Send`/`Sync` are not in that list: a user may `unsafe implement` them, and
   the structural answer is the borrow checker's table, reached through `GenHooks.send_sync`
   (permissive until borrowck installs it).

   An abstract leaf `T` is answered from the environment, never from structure:
   inside `fn f(T: type) where Copy(T)`, `ty_is_copy(T)` must be true, and
   outside it false, which is what the ParamOracle below is for (typeck request R3,
   `tyctx_set_param_oracle`). */

static uint32_t adt_flags(GenCtx *g, Decl d) {
    const TyHost *h = tyctx_host(g->tc);

    if (!h || !h->flags || !d)
        return 0;
    return h->flags(h->self, d, NULL);
}

/* A plain enum: `enum E { A, B }` with no payloads (Q136, language §7.1). An
   enum with a `: T` underlying type is still plain; a payload makes it not. */
static bool is_plain_enum(GenCtx *g, const Type *t) {
    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    if (!(adt_flags(g, t->decl) & ADF_ENUM))
        return false;
    return ty_is_castable_plain_enum(g->tc, t);
}

static bool env_leaf(GenCtx *g, const Env *e, PreludeReq k, const Type *t) {
    ReqId r = req_known(g, k);
    uint32_t i;

    if (!r)
        return false;
    if (env_has(g, e, r, &t, 1))
        return true;
    /* MD-1: the body's operand carries the type checker's parameter-declaration key while
       the environment facts are keyed (gen->owner, position). Normalize by
       parameter name exactly as dispatch's `env_holds`/`bind_param_names`
       does, so structural Copy of an ADT over abstract parameters
       (`Copy(Entry(K, V))` with `where Copy(K), Copy(V)`) consults the
       assumption. */
    if (!t || t->kind != TY_PARAM || !e || !e->gen || !e->gen->nparams || !g->host.decl_name)
        return false;
    {
        Sym nm = g->host.decl_name(g->host.ud, t->decl);
        const Generics *gen = e->gen;

        if (!nm)
            return false;
        for (i = 0; i < gen->nparams; i++) {
            const GParam *p = &gen->params[i];

            if (p->kind != GP_TYPE || p->name != nm)
                continue;
            {
                const Type *cand = ty_param(g->tc, gen->owner, i);

                return env_has(g, e, r, &cand, 1);
            }
        }
    }
    return false;
}

bool req_builtin(GenCtx *g, const Env *e, PreludeReq k, const Type *t) {
    if (!g || !t || (unsigned)k >= (unsigned)PR__COUNT)
        return false;
    t = ty_prune(t);
    if (!t)
        return false;

    /* An abstract leaf: only the environment knows (Requirement 13, §9.8). */
    if (t->kind == TY_PARAM)
        return env_leaf(g, e, k, t);

    switch (k) {
    case PR_COPY:
        return ty_is_copy(g->tc, t);
    case PR_ZEROABLE:
        return ty_is_zeroable(g->tc, t);
    case PR_INTEGER:
        return ty_is_integer_req(t);
    case PR_PLAIN:
        /* Plain(T): no borrow, no GC handle, no `Drop` - exactly
           the types generics.md §3 admits as untagged union fields. */
        return wf_union_field_violation(g, t) == NULL;
    case PR_PARTIAL_EQ:
    case PR_EQ:
        return is_plain_enum(g, t);
    case PR_SEND:
    case PR_SYNC:
        /* The thread-safety table is the borrow checker's (concurrency.md §3); until it is
           installed every concrete type answers yes. */
        if (!g->hooks.send_sync)
            return false;
        return g->hooks.send_sync(g->hooks.ud, t, (uint32_t)k);
    /* Add, Sub, Mul, Div and Rem are not compiler-provided: the prelude
       writes a `implement` for each language-defined numeric pair (ints.craft and
       floats.craft). Answering them from here bypassed those implementations and
       lost their domain (Rem is integer-only, language §7.1; CB-3), so the
       candidate table is the one answer. An abstract `T` was answered from
       the environment above, before this switch. */
    default:
        return false;
    }
}

bool req_builtin_domain(GenCtx *g, PreludeReq k, const Type *t) {
    if (!g)
        return false;
    switch (k) {
    case PR_COPY:
    case PR_ZEROABLE:
    case PR_INTEGER:
    case PR_PLAIN:
        /* The compiler is the only satisfier for every type - including a
           blanket `implement(T: type) Copy(T)`, which would overlap every
           answer (Requirement 10, decision). */
        return true;
    case PR_PARTIAL_EQ:
    case PR_EQ:
        return is_plain_enum(g, t);
    default:
        return false;
    }
}

/* ---- the ParamOracle (typeck request R3) ---- */

/* typeck asks, for a TY_PARAM leaf inside ty_is_copy/ty_is_zeroable/ty_needs_drop,
   whether the current generic body knows the answer. The body is the one
   `gen_set_env` recorded, so the callback needs no Env argument.

   An unconstrained `T` is not Copy and not Zeroable, and it may own a resource,
   so it *does* need a drop; `Copy(T)` in scope implies it does not (language
   §9.8: a type that needs a drop is not Copy). */
static bool param_oracle(void *self, const Type *param, ParamQ q) {
    GenCtx *g = self;
    const Env *e;

    if (!g || !param || param->kind != TY_PARAM)
        return false;
    e = gen_env(g);
    switch (q) {
    case PQ_COPY:
        return env_leaf(g, e, PR_COPY, param);
    case PQ_ZEROABLE:
        return env_leaf(g, e, PR_ZEROABLE, param);
    case PQ_NEEDS_DROP:
        return !env_leaf(g, e, PR_COPY, param);
    case PQ_PLAIN:
        return env_leaf(g, e, PR_PLAIN, param);
    }
    return false;
}

void param_oracle_install(GenCtx *g) {
    if (!g || !g->tc)
        return;
    tyctx_set_param_oracle(g->tc, param_oracle, g);
}
