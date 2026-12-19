#include "resolve.h"

#include "base/vec.h"
#include "sema.h"
#include "scope.h"
#include "ast_view.h"
#include "sema/prelude.h"
#include "ct/hyg.h"
#include <string.h>

/* Binders of an or-pattern are one declaration: an alternative may bind the
   name (and so reuse the first alternative's HirDef) only when it is a
   sibling alternative, never twice inside the same alternative subtree. */
typedef struct Branch Branch;
struct Branch { const Branch *up; };

typedef struct OrBind { Sym name; HirDef *def; const Branch *at; } OrBind;
typedef VEC(OrBind) OrBinds;

static HirPat *pat_build(Sema *s, HirScope *sc, const Node *n, OrBinds *ob,
                         const Branch *br, bool value);

static HirPat *mk(Sema *s, uint32_t kind, const Node *n) {
    HirPat *p = arena_alloc(s->arena, sizeof *p);

    p->kind = kind;
    p->pos = node_pos(n);
    p->ast = n;
    return p;
}

static void kids(Sema *s, HirScope *sc, const NodeList *nl, HirPat *p,
                 OrBinds *ob, const Branch *br, bool value) {
    if (!nl->n)
        return;
    p->kids = arena_alloc(s->arena, nl->n * sizeof *p->kids);
    p->n = nl->n;
    for (uint32_t i = 0; i < nl->n; i++)
        p->kids[i] = pat_build(s, sc, nl->v[i], ob, br, value);
}

/* True when one path is a prefix of the other: both binders sit in the same
   alternative subtree and the name is a duplicate. */
static bool same_branch(const Branch *a, const Branch *b) {
    size_t da = 0, db = 0;

    for (const Branch *x = a; x; x = x->up)
        da++;
    for (const Branch *x = b; x; x = x->up)
        db++;
    while (da > db) {
        a = a->up;
        da--;
    }
    while (db > da) {
        b = b->up;
        db--;
    }
    for (; a && b; a = a->up, b = b->up)
        if (a != b)
            return false;
    return true;
}

/* A binder is compared only with defs of its own hygiene context (Q152): a
 * name the quote writes itself is private to the expansion, so it neither
 * clashes with nor shadows the caller's name of the same spelling (and the
 * caller cannot name it back).  Within one expansion the usual rules apply. */
static HirDef *member_hg(HirScope *sc, Sym name, uint32_t hyg) {
    if (!sc)
        return NULL;
    for (uint32_t i = 0; i < sc->n; i++)
        if (sc->v[i]->name == name && sc->v[i]->hyg == hyg)
            return sc->v[i];
    return NULL;
}

static HirPat *bind_pat(Sema *s, HirScope *sc, const Node *n, OrBinds *ob,
                        const Branch *br, bool value) {
    HirPat *p;
    HirDef *same = NULL;
    HirDef *outer = NULL;
    HirDef *d;
    uint32_t hyg = hyg_of(s, n);
    /* b09: in a match arm an identifier pattern is a variant or a const
       when one is in scope, and only otherwise a binder.  #4.3c makes
       `None`/`Some`/`Ok`/`Err` real prelude names, so they must not be
       taken as binders; a `let`/`for` binder is always a binder. */
    if (value) {
        HirDef *pd = scope_lookup(sc, n->name, hyg, UINT32_MAX);

        if (!pd) {
            HirDef *pre = prelude_prim(s, n->name);

            if (pre && pre->kind != DK_NONE)
                pd = pre;
        }
        if (pd && pd->kind == DK_VARIANT) {
            p = mk(s, HP_VARIANT, n);
            p->def = pd;
            return p;
        }
        if (pd && pd->kind == DK_CONST) {
            p = mk(s, HP_CONST, n);
            p->def = pd;
            return p;
        }
    }

    if (ob)
        for (size_t i = 0; i < ob->n; i++)
            if (ob->v[i].name == n->name) {
                if (same_branch(ob->v[i].at, br))
                    sema_diag(s, SEV_ERROR, 201, node_pos(n), 0,
                              "'%s' is already declared here",
                              intern_str(s->in, n->name, NULL));
                d = ob->v[i].def;
                ob->v[i].at = br;
                goto done;
            }
    same = member_hg(sc, n->name, hyg);
    for (HirScope *q = sc->parent; q && !outer; q = q->parent)
        outer = member_hg(q, n->name, hyg);
    /* ISS-685 (SI-016, proposal prelude-shadowing-for-locals): a binder may
       shadow a prelude name -- the prelude is an outer ambient scope, so a
       local/parameter/match/for binder wins by ordinary scope lookup and
       new prelude additions cannot break user locals.  Only a hit in the
       unit's own scopes (locals, parameters, qualifiers, unit items,
       unqualified imports) is E201 above.  Primitive scalar type names
       stay unshadowable (proposal §2.1/§5): they are DK_PRIM defs, so a
       binder spelled i32/u8/bool/... is still E201.  `str` is DK_PRIM too
       but is a view type, not a scalar, so it may be shadowed like any
       other prelude name; a `str` type use still resolves through the
       type path, which does not consult value scopes. */
    if (!outer) {
        HirDef *pre = member_hg(prelude_scope(s), n->name, hyg);

        if (pre && pre->kind == DK_PRIM) {
            const char *pn = intern_str(s->in, n->name, NULL);

            if (pn && strcmp(pn, "str") != 0)
                outer = pre;
        }
    }
    if (same && same->kind != DK_TPARAM && same->kind != DK_CPARAM) {
        sema_diag(s, SEV_ERROR, 201, node_pos(n), 0, "'%s' is already declared here",
                  intern_str(s->in, n->name, NULL));
        d = same;
    } else {
        if (outer)
            sema_diag(s, SEV_ERROR, 201, node_pos(n), 0,
                      "'%s' shadows an enclosing declaration",
                      intern_str(s->in, n->name, NULL));
        d = hdef_new(s, DK_LOCAL, n->name, node_pos(n), sc->unit);
        hdef_hyg(s, d, n);   /* Q152: a binder introduced by a splice */
        scope_declare(sc, d);
    }
    if (ob) {
        OrBind b = { n->name, d, br };

        vec_push(ob, b);
    }
done:
    p = mk(s, HP_BIND, n);
    p->def = d;
    return p;
}

static HirExpr *pat_lit_expr(Sema *s, HirScope *sc, const Node *n) {
    HirExpr *e;

    if (!n)
        return NULL;
    e = hir_expr(s, sc, UINT32_MAX, n);
    if (n->kind == NK_INT && (n->flags & NF_NEG) && e && e->kind == HX_INT) {
        HirExpr *u = arena_alloc(s->arena, sizeof *u);

        u->kind = HX_UNARY;
        u->op = UN_NEG;
        u->a = e;
        u->pos = node_pos(n);
        u->ast = n;
        return u;
    }
    return e;
}

static HirPat *pat_build(Sema *s, HirScope *sc, const Node *n, OrBinds *ob,
                         const Branch *br, bool value) {
    HirPat *p;

    if (!n)
        return NULL;
    switch (n->kind) {
    case NK_PAT_WILD:
        return mk(s, HP_WILD, n);
    case NK_PAT_BIND:
        return bind_pat(s, sc, n, ob, br, value);
    case NK_PAT_LIT:
        p = mk(s, HP_LIT, n);
        p->lit = pat_lit_expr(s, sc, n->a);
        return p;
    case NK_PAT_VARIANT: {
        ResolvedPath rp;

        p = mk(s, HP_VARIANT, n);
        if (n->a && resolve_path(s, sc, UINT32_MAX, n->a, &rp) == 0)
            p->def = rp.def;
        kids(s, sc, &n->list, p, ob, br, value);
        return p;
    }
    case NK_PAT_STRUCT: {
        ResolvedPath rp;

        p = mk(s, HP_STRUCT, n);
        if (n->a && resolve_path(s, sc, UINT32_MAX, n->a, &rp) == 0)
            p->def = rp.def;
        kids(s, sc, &n->list, p, ob, br, value);
        if (p->n) {
            p->fnames = arena_alloc(s->arena, p->n * sizeof *p->fnames);
            for (uint32_t i = 0; i < p->n; i++)
                p->fnames[i] = n->list.v[i]->name;
        }
        return p;
    }
    case NK_PAT_TUPLE:
        p = mk(s, HP_TUPLE, n);
        kids(s, sc, &n->list, p, ob, br, value);
        return p;
    case NK_PAT_OR:
        p = mk(s, HP_OR, n);
        if (n->list.n) {
            OrBinds local = { 0 };
            OrBinds *tab = ob ? ob : &local;

            p->kids = arena_alloc(s->arena, n->list.n * sizeof *p->kids);
            p->n = n->list.n;
            for (uint32_t i = 0; i < n->list.n; i++) {
                Branch *frame = arena_alloc(s->arena, sizeof *frame);

                frame->up = br;
                p->kids[i] = pat_build(s, sc, n->list.v[i], tab, frame, value);
            }
            if (!ob)
                vec_free(&local);
        }
        return p;
    case NK_PAT_RANGE: {
        /* The parser stores the endpoints as NK_PAT_LIT patterns, not as bare
           literals, so unwrap them before lowering to expressions; passing
           the NK_PAT_LIT node straight to hir_expr produced HX_OTHER with
           form 0 and every `a..=b` pattern died as E399. */
        const Node *lo = n->a && n->a->kind == NK_PAT_LIT ? n->a->a : n->a;
        const Node *hi = n->b && n->b->kind == NK_PAT_LIT ? n->b->a : n->b;

        p = mk(s, HP_RANGE, n);
        p->lit = pat_lit_expr(s, sc, lo);
        p->lit2 = pat_lit_expr(s, sc, hi);
        return p;
    }
    case NK_FIELD_PAT:
        /* `T { name }` shorthand is a binder of that name; `T { name: p }`
           carries its subpattern. */
        if (n->a)
            return pat_build(s, sc, n->a, ob, br, value);
        if (!n->name)
            return mk(s, HP_OTHER, n);
        {
            Node bind = *n;

            bind.kind = NK_PAT_BIND;
            bind.a = NULL;
            p = bind_pat(s, sc, &bind, ob, br, value);
            p->ast = n;
            return p;
        }
    default:
        return mk(s, HP_OTHER, n);
    }
}

HirPat *hir_pat(Sema *s, HirScope *sc, const Node *n) {
    return pat_build(s, sc, n, NULL, NULL, false);
}

/* A match arm's pattern: bare identifiers may denote a variant or a const. */
HirPat *hir_pat_match(Sema *s, HirScope *sc, const Node *n) {
    return pat_build(s, sc, n, NULL, NULL, true);
}
