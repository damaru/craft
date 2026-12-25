#include "resolve.h"

#include <string.h>

#include "sema.h"
#include "scope.h"
#include "ast_view.h"
#include "ct/rest.h"
#include "ct/expand_call.h"
#include "collect.h"


static bool node_has_typeof(const Node *n) {
    const Node *kids[5];
    int i;

    if (!n)
        return false;
    if (n->kind == NK_TY_TYPEOF)
        return true;
    kids[0] = n->a; kids[1] = n->b; kids[2] = n->c;
    kids[3] = n->d; kids[4] = n->e;
    for (i = 0; i < 5; i++)
        if (node_has_typeof(kids[i]))
            return true;
    for (uint32_t k = 0; k < n->list.n; k++)
        if (node_has_typeof(n->list.v[k]))
            return true;
    for (uint32_t k = 0; k < n->list2.n; k++)
        if (node_has_typeof(n->list2.v[k]))
            return true;
    for (uint32_t k = 0; k < n->pragmas.n; k++)
        if (node_has_typeof(n->pragmas.v[k]))
            return true;
    return false;
}
static HirGenerics build_generics(Sema *s, HirScope *sc, const Node *gen) {
    HirGenerics g;
    uint32_t n = 0;

    memset(&g, 0, sizeof g);
    if (!gen || gen->kind != NK_GENERICS)
        return g;
    n = gen->list.n;
    if (!n)
        return g;
    g.params.v = arena_alloc(s->arena, n * sizeof *g.params.v);
    for (uint32_t i = 0; i < n; i++) {
        const Node *gp = gen->list.v[i];
        DefKind kind = DK_TPARAM;
        HirDef *gd;

        if (gp->aux == GP_CONST)
            kind = DK_CPARAM;
        else if (gp->aux == GP_LIFETIME)
            kind = DK_LPARAM;
        gd = hdef_new(s, kind, gp->name, node_pos(gp), sc->unit);
        hdef_hyg(s, gd, gp);

        if (gp->a)
            gd->as.local.ty = hir_type(s, sc, gp->a);
        scope_declare(sc, gd);
        g.params.v[g.params.n++] = gd;
    }
    return g;
}

static bool std_meta_struct(const HirDef *d) {
    const Module *m;
    const char *real, *rel;
    const char *tail = "/std/meta.craft";
    size_t tl = strlen(tail);

    if (!d || d->kind != DK_STRUCT || !d->unit || !(m = d->unit->mod))
        return false;
    real = m->real ? m->real : "";
    rel = m->rel ? m->rel : "";
    if (strlen(real) >= tl && strcmp(real + strlen(real) - tl, tail) == 0)
        return true;
    if (strcmp(rel, "std/meta.craft") == 0)
        return true;
    return strlen(rel) >= tl && strcmp(rel + strlen(rel) - tl, tail) == 0;
}
static bool ct_only_type(Sema *s, const HirTy *t) {
    const char *n;

    if (!t || t->kind != HT_NAME || !t->def)
        return false;
    if (t->def->flags & DF_COMPTIME_ONLY)
        return true;
    n = intern_str(s->in, t->def->name, NULL);
    return strcmp(n, "token") == 0 || strcmp(n, "prop") == 0 ||
           (strcmp(n, "Tokens") == 0 && std_meta_struct(t->def));
}

static void check_rt_types(Sema *s, HirDef *d, HirScope *sc) {
    if ((sc->unit && sc->unit->provided) || d->kind == DK_CTFN)
        return;
    for (uint32_t i = 0; i < d->as.fn.params.n; i++)
        if (ct_only_type(s, d->as.fn.params.v[i]->as.local.ty))
            sema_diag(s, SEV_ERROR, 608, d->as.fn.params.v[i]->pos, 0,
                      "a compile-time-only type in run-time code");
    if (ct_only_type(s, d->as.fn.ret))
        sema_diag(s, SEV_ERROR, 608, d->pos, 0, "a compile-time-only type in run-time code");
}

HirDef *hir_fn(Sema *s, HirScope *sc, const Node *n) {
    bool is_ct = (n->flags & NF_CT) != 0;
    bool is_method = n->a != NULL;
    HirDef *d = hdef_new(s, is_ct ? DK_CTFN : (n->flags & NF_FOREIGN) ? DK_FOREIGN_FN : is_method ? DK_METHOD : DK_FN,
                         n->name, node_pos(n), sc->unit);
    HirScope *fn_scope = scope_new(s, sc, 2);
    uint32_t nparams = n->list.n;

    fn_scope->fn_ast = n;   /* Q93: the body can name a protocol operation unqualified */

    d->ast = n;
    hdef_hyg(s, d, n);   /* Q152: a fn introduced by a splice */
    d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
    d->flags |= (n->flags & NF_UNSAFE) ? DF_UNSAFE : 0;
    d->flags |= (n->flags & NF_FOREIGN) ? DF_FOREIGN : 0;
    d->flags |= (n->flags & NF_EXPORT) ? DF_EXPORT_C : 0;
    d->flags |= (n->flags & NF_DIVERGES) ? DF_DIVERGES : 0;
    /* The head parameters belong to this method's scope: declaring them in
       the unit scope (sc) made every later method's parameter types mention
       the first method's T (`Vec(T).push` used `new`'s T), so one generic
       type's methods could not share a head parameter name. */
    d->as.fn.gen = build_generics(s, fn_scope, (n->a && n->a->kind == NK_TYPE_HEAD) ? n->a->a : NULL);
    for (uint32_t gi = 0; gi < d->as.fn.gen.params.n; gi++)
        if (d->as.fn.gen.params.v[gi])
            d->as.fn.gen.params.v[gi]->parent = d;

    if (nparams) {
        d->as.fn.params.v = arena_alloc(s->arena, nparams * sizeof *d->as.fn.params.v);
        d->as.fn.params.n = 0;
        for (uint32_t i = 0; i < nparams; i++) {
            const Node *p = n->list.v[i];
            HirDef *pd;

            if (p->kind == NK_GPARAM || collect_is_lifetime_param(s, p)) {
                DefKind k = DK_TPARAM;

                if (p->kind == NK_GPARAM)
                    k = p->aux == GP_CONST ? DK_CPARAM
                      : p->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM;
                else
                    k = DK_LPARAM;
                pd = hdef_new(s, k, p->name, node_pos(p), sc->unit);
                hdef_hyg(s, pd, (p->e && p->e->kind == NK_IDENT) ? p->e : p);
                pd->ast = p;
                pd->parent = d;
                pd->flags |= (p->flags & NF_GHOST) ? DF_GHOST : 0;
                /* #4: every compile-time parameter of a function's
                   own list used to become a DK_TPARAM. A `const n: usize`
                   was then a type named n, so `[n]i32` rejected the length
                   (E308), and `a: lifetime` was elaborated as a type named
                   `lifetime` (E200). A lifetime parameter has no type; a
                   const parameter writes its value type; a type parameter
                   its optional bound. */
                if (k != DK_LPARAM && p->a)
                    pd->as.local.ty = hir_type(s, fn_scope, p->a);
            } else {
                bool declared = false;

                pd = hdef_new(s, DK_PARAM, p->name, node_pos(p), sc->unit);
                hdef_hyg(s, pd, (p->e && p->e->kind == NK_IDENT) ? p->e : p);   /* Q152: a parameter from a splice */
                pd->ast = p;
                pd->flags |= (p->flags & NF_REST) ? DF_REST : 0;
                pd->flags |= (p->flags & NF_VAR) ? DF_MUTABLE : 0;
                pd->flags |= (p->flags & NF_USING) ? DF_USING : 0;
                pd->flags |= (p->flags & NF_GHOST) ? DF_GHOST : 0;
                if ((pd->flags & DF_GHOST) && (d->flags & DF_FOREIGN))
                    sema_diag(s, SEV_ERROR, 300, node_pos(p), 0,
                              "ghost parameters are not allowed on extern \"C\" functions");
                /* A parameter named by a `typeof` in its own type must be in
                   scope with its type still unknown, so that self-reference
                   reaches the E325 cycle guard instead of an unresolved name. */
                if (p->a && node_has_typeof(p->a)) {
                    scope_declare(fn_scope, pd);
                    declared = true;
                }
                /* Refinement names (`expr`, `type`,...) are prelude
                 * compile-time-only types; `ct_rest_cat` reads the written
                 * name for the category. */
                pd->as.local.ty = p->a ? hir_type(s, fn_scope, p->a) : NULL;
                /* a parameter that shadows an enclosing declaration
                   (e.g. a struct of the same name) must diagnose E201 rather
                   than letting type lookups in the body hit the parameter and
                   fail with E308 ("not a type"). */
                if (p->name && !(d->flags & DF_FOREIGN) &&
                    !(sc->unit && sc->unit->provided)) {
                    HirDef *same = scope_member(fn_scope, p->name);
                    HirDef *outer = NULL;

                    for (HirScope *q = fn_scope->parent; q && !outer; q = q->parent)
                        outer = scope_member(q, p->name);
                    if (same && same != pd && same->hyg == pd->hyg &&
                        same->kind != DK_TPARAM && same->kind != DK_CPARAM) {
                        sema_diag(s, SEV_ERROR, 201, node_pos(p), 0,
                                  "'%s' is already declared here",
                                  intern_str(s->in, p->name, NULL));
                    } else if (outer && outer->hyg == pd->hyg &&
                               (outer->kind == DK_STRUCT ||
                                outer->kind == DK_ENUM ||
                                outer->kind == DK_UNION ||
                                outer->kind == DK_ALIAS ||
                                outer->kind == DK_REQ)) {
                        sema_diag(s, SEV_ERROR, 201, node_pos(p), 0,
                                  "'%s' shadows an enclosing declaration",
                                  intern_str(s->in, p->name, NULL));
                    }
                }
                if (declared) {
                    d->as.fn.params.v[d->as.fn.params.n++] = pd;
                    continue;
                }
            }
            scope_declare(fn_scope, pd);
            d->as.fn.params.v[d->as.fn.params.n++] = pd;
        }
    }
    ct_rest_check(s, d);

    if (n->b)
        d->as.fn.ret = hir_type(s, fn_scope, n->b);
    if (n->c) {
        bool prev = ct_expand_ctfn_active();

        if (is_ct)
            ct_expand_ctfn(true);
        d->as.fn.body = hir_block(s, fn_scope, n->c);
        if (is_ct)
            ct_expand_ctfn(prev);
    }
    check_rt_types(s, d, sc);
    return d;
}
