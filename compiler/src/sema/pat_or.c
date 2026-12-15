#include "sema/pat_int.h"
#include "sema/tc_chain.h"

#include <stdio.h>

#include "base/codes.h"

/* C05: an or-pattern matches when one alternative matches.  Every
   alternative must bind the same names with the same types and binding
   modes; the binders are taken from the first alternative and collected
   into the caller's list once (control-flow.md §2). */

static const char *mode_name(BindMode m) {
    switch (m) {
    case BM_REF: return "by reference";
    case BM_MUT: return "by exclusive reference";
    default:     return "by value";
    }
}

static const PatBind *find_bind(const PatBinds *bs, Sym name) {
    for (size_t i = 0; i < bs->v.n; i++)
        if (bs->v.v[i].var && bs->v.v[i].var->name == name)
            return &bs->v.v[i];
    return NULL;
}

/* The type of a binding is unified across alternatives.  When no inference
   frame is active the shapes are compared directly. */
static void unify_bind(Tc *tc, const PatBind *a, const PatBind *b) {
    char what[160];

    if (!a->ty || !b->ty || ty_prune(a->ty) == ty_prune(b->ty))
        return;
    snprintf(what, sizeof what, "or-pattern binding '%s'",
             intern_str(tc->names, a->var->name, NULL));
    if (tc->infer) {
        (void)tc_unify(tc, a->ty, b->ty,
                       (InferOrigin){ b->var->pos, what });
        return;
    }
    {
        char as[192], bs[192];

        ty_str_buf(tc->tctx, ty_prune(a->ty), as, sizeof as);
        ty_str_buf(tc->tctx, ty_prune(b->ty), bs, sizeof bs);
        (void)tc_err(tc, b->var->pos, E_300,
                     "or-pattern binding '%s': type mismatch: '%s' and '%s'",
                     intern_str(tc->names, a->var->name, NULL), as, bs);
    }
}

static void compare_alts(Tc *tc, const PatBinds *first, const PatBinds *alt, Pos at) {
    for (size_t i = 0; i < first->v.n; i++) {
        const PatBind *f = &first->v.v[i];
        const PatBind *b = find_bind(alt, f->var->name);

        if (!b) {
            (void)tc_err(tc, at, E_300,
                         "or-pattern alternative does not bind '%s'",
                         intern_str(tc->names, f->var->name, NULL));
        } else if (f->mode != b->mode) {
            (void)tc_err(tc, b->var->pos, E_300,
                         "or-pattern binding '%s' is %s in one alternative and %s in another",
                         intern_str(tc->names, f->var->name, NULL),
                         mode_name(f->mode), mode_name(b->mode));
        } else {
            unify_bind(tc, f, b);
        }
    }
    for (size_t i = 0; i < alt->v.n; i++) {
        const PatBind *b = &alt->v.v[i];

        if (!find_bind(first, b->var->name))
            (void)tc_err(tc, b->var->pos, E_300,
                         "or-pattern alternative binds '%s' but another alternative does not",
                         intern_str(tc->names, b->var->name, NULL));
    }
}

const Type *pat_check_or(PatCx *cx, HirPat *p) {
    Tc *tc;
    const Type *ty;
    PatBinds first = { 0 };
    bool have_first = false;
    bool irrefutable = false;

    if (!p)
        return NULL;
    tc = cx ? cx->tc : NULL;
    ty = cx && cx->scrut ? ty_prune(cx->scrut) : NULL;

    for (uint32_t i = 0; i < p->n; i++) {
        PatBinds alt = { 0 };
        PatCx sub;
        const Type *aty;

        if (!cx || !p->kids[i])
            continue;
        sub = *cx;
        sub.binds = &alt;
        sub.refutable = false;
        aty = pat_check(&sub, p->kids[i]);
        if (!p->kids[i]->ty)
            p->kids[i]->ty = aty ? aty : ty;
        if (!ty)
            ty = aty;
        if (!sub.refutable)
            irrefutable = true;
        if (!have_first) {
            first = alt;
            have_first = true;
        } else {
            compare_alts(tc, &first, &alt, p->kids[i]->pos);
            vec_free(&alt.v);
        }
    }

    if (cx && cx->binds && have_first)
        for (size_t i = 0; i < first.v.n; i++) {
            const PatBind *b = &first.v.v[i];
            const Type *bt = b->ty ? ty_prune(b->ty) : ty;
            BindMode save = cx->mode;

            cx->mode = b->mode;
            pat_bind_add(cx, b->var, bt);
            cx->mode = save;
        }
    vec_free(&first.v);

    if (cx)
        cx->refutable = !irrefutable;
    if (!ty && tc && tc->tctx)
        ty = ty_err(tc->tctx);
    p->ty = ty;
    return ty;
}
