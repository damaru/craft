#include "sema/typer.h"

#include <string.h>

#include "sema/traits.h"

/* The level-0 host answers the compiler-provided requirements Copy, Zeroable and Integer from
   the type alone; it owns no satisfaction table and keeps `self` NULL. The type context arrives
   as the `tc` parameter (decision recorded in typer.h), so a static host needs no caller
   convention. The requirement is recognised by its declared name through TyHost.name. */

static const char *req_name(TyCtx *tc, const void *req) {
    const TyHost *h = tyctx_host(tc);
    Sym s;

    if (!h || !h->name)
        return NULL;
    s = h->name(h->self, req);
    return s ? tyctx_sym_str(tc, s) : NULL;
}

bool ty_is_integer_req(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t);
}

static SatResult builtin_query(void *self, TyCtx *tc, const void *req, const Type *const *args,
                               uint32_t n, const Type *const **out_args, const void **out_sat) {
    const Type *t;
    const char *nm;
    (void)self;

    if (out_args)
        *out_args = NULL;
    if (out_sat)
        *out_sat = NULL;
    if (!tc || !req || !args || n != 1 || !args[0])
        return SAT_NOMATCH;
    t = ty_prune(args[0]);
    if (!t)
        return SAT_NOMATCH;
    if (t->flags & TF_HAS_VAR)
        return SAT_STUCK;
    if (t->flags & TF_HAS_PARAM)
        return SAT_NOMATCH;
    if (t->flags & TF_HAS_ERR)
        return SAT_MATCH;
    nm = req_name(tc, req);
    if (!nm)
        return SAT_NOMATCH;
    if (strcmp(nm, "Copy") == 0) {
        if (!ty_is_copy(tc, t))
            return SAT_NOMATCH;
    } else if (strcmp(nm, "Zeroable") == 0) {
        if (!ty_is_zeroable(tc, t))
            return SAT_NOMATCH;
    } else if (strcmp(nm, "Integer") == 0) {
        if (!ty_is_integer_req(t))
            return SAT_NOMATCH;
    } else if (strcmp(nm, "Plain") == 0) {
        if (!ty_is_plain(tc, t))
            return SAT_NOMATCH;
    } else {
        return SAT_NOMATCH;
    }
    if (out_args)
        *out_args = args;
    return SAT_MATCH;
}

static const void *builtin_op(void *self, TyCtx *tc, const void *sat, Sym op_name) {
    (void)self;
    (void)tc;
    (void)sat;
    (void)op_name;
    return NULL;    /* Copy, Zeroable, Integer and Plain have no operations */
}

const SatHost sat_builtin_host = { NULL, builtin_query, builtin_op };
