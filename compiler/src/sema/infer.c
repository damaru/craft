#include "sema/infer_int.h"

#include <stdlib.h>

#include "base/codes.h"

static bool is_free(const Type *v) {
    return v && v->kind == TY_VAR && v->var && !v->var->bound;
}

Infer *infer_new(TyCtx *tc, Diags *d) {
    Infer *in = xcalloc(1, sizeof *in);

    in->tc = tc;
    in->d = d;
    return in;
}

void infer_free(Infer *in) {
    if (!in)
        return;
    free(in->st.obs);
    free(in->st.vars);
    free(in);
}

const Type *infer_fresh(Infer *in, VarKind vk, Pos at, bool scheme) {
    InferState *st;
    const Type *t;

    if (!in)
        return NULL;
    st = &in->st;
    t = ty_var(in->tc, vk, at, scheme);
    if (st->nvars == st->vcap) {
        st->vcap = st->vcap ? st->vcap * 2 : 16;
        st->vars = xrealloc(st->vars, st->vcap * sizeof *st->vars);
    }
    st->vars[st->nvars++] = t;
    return t;
}

void infer_set_handler(Infer *in, ObKind k, ObHandler h, void *user) {
    if (!in || (unsigned)k > OB_USER)
        return;
    in->st.handlers[k].fn = h;
    in->st.handlers[k].user = user;
}

void infer_defer(Infer *in, const Oblig *o) {
    InferState *st;

    if (!in || !o)
        return;
    st = &in->st;
    if (st->nobs == st->cap) {
        st->cap = st->cap ? st->cap * 2 : 8;
        st->obs = xrealloc(st->obs, st->cap * sizeof *st->obs);
    }
    st->obs[st->nobs++] = *o;
}

/* INT_RANGE and PLAIN_VALUE are finished by infer_finish, not by the fixed
   point.  Any other kind without a handler stays stuck. */
static bool run_one(Infer *in, Oblig *o) {
    InferHandler *h;

    if (o->k == OB_INT_RANGE || o->k == OB_PLAIN_VALUE)
        return false;
    h = &in->st.handlers[o->k];
    if (!h->fn)
        return false;
    return h->fn(in, o, h->user) != OBR_STUCK;
}

void infer_solve(Infer *in) {
    InferState *st;
    bool progress = true;

    if (!in)
        return;
    st = &in->st;
    while (progress && st->nobs) {
        Oblig *cur = st->obs;
        size_t ncur = st->nobs;

        st->obs = NULL;
        st->nobs = st->cap = 0;
        progress = false;
        for (size_t i = 0; i < ncur; i++) {
            Oblig o = cur[i];

            if (run_one(in, &o))
                progress = true;
            else
                infer_defer(in, &o);
        }
        free(cur);
    }
}

static void default_literals(Infer *in) {
    InferState *st = &in->st;

    for (size_t i = 0; i < st->nvars; i++) {
        const Type *v = st->vars[i];
        TyVar *tv;

        if (!is_free(v))
            continue;
        tv = v->var;
        if (tv->scheme)
            continue;
        if (tv->vk == VK_INT)
            tv->bound = ty_prim(in->tc, P_I32);
        else if (tv->vk == VK_FLOAT)
            tv->bound = ty_prim(in->tc, P_F64);
    }
}

static void check_range(Infer *in, const Oblig *o) {
    const Type *t = ty_prune(o->a);
    char ts[192];

    if (!t || t->kind != TY_PRIM || !ty_is_int(t))
        return;
    if (prim_fits_tcfg(t->prim, o->neg, o->mag, o->cfg))
        return;
    ty_str_buf(in->tc, t, ts, sizeof ts);
    if (in->d)
        diag_add(in->d, SEV_ERROR, E_313, o->at,
                 "integer literal %s%llu is out of range for type '%s'",
                 o->neg ? "-" : "", (unsigned long long)o->mag, ts);
}

static void check_plain(Infer *in, const Oblig *o) {
    const Type *t = ty_prune(o->a);
    char ts[192];

    if (!t || t->kind == TY_VAR || t->kind == TY_ERR)
        return;
    if (ty_is_plain_value(t))
        return;
    ty_str_buf(in->tc, t, ts, sizeof ts);
    if (in->d)
        diag_add(in->d, SEV_ERROR, E_305, o->at,
                 "omitted type resolves to '%s', which is not a plain value; "
                 "write the intended ownership or borrow type", ts);
}

static void report_stuck(Infer *in, const Oblig *o) {
    const char *what;

    switch (o->k) {
    case OB_HAS_FIELD: what = "field access"; break;
    case OB_HAS_METHOD: what = "method call"; break;
    case OB_REQ: what = "requirement"; break;
    case OB_USER: what = "type obligation"; break;
    default: what = "type"; break;
    }
    if (in->d)
        diag_add(in->d, SEV_ERROR, E_311, o->at,
                 "cannot resolve %s; add a type annotation", what);
}

static void report_vars(Infer *in) {
    InferState *st = &in->st;

    for (size_t i = 0; i < st->nvars; i++) {
        const Type *v = st->vars[i];

        if (!is_free(v) || v->var->scheme)
            continue;
        if (v->var->vk == VK_INT || v->var->vk == VK_FLOAT)
            continue;
        if (in->d)
            diag_add(in->d, SEV_ERROR, E_311, v->var->origin,
                     "type cannot be inferred; add a type annotation");
    }
}

void infer_finish(Infer *in) {
    InferState *st;

    if (!in)
        return;
    st = &in->st;
    infer_solve(in);
    default_literals(in);
    infer_solve(in);
    for (size_t i = 0; i < st->nobs; i++) {
        Oblig *o = &st->obs[i];

        switch (o->k) {
        case OB_INT_RANGE: check_range(in, o); break;
        case OB_PLAIN_VALUE: check_plain(in, o); break;
        default: report_stuck(in, o); break;
        }
    }
    st->nobs = 0;
    report_vars(in);
}

size_t infer_nscheme(const Infer *in) {
    size_t n = 0;

    if (!in)
        return 0;
    for (size_t i = 0; i < in->st.nvars; i++) {
        const Type *v = in->st.vars[i];

        if (is_free(v) && v->var->scheme)
            n++;
    }
    return n;
}
