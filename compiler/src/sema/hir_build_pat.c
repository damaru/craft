#include "resolve.h"

#include "sema.h"
#include "scope.h"
#include "ast_view.h"

static HirPat *mk(Sema *s, uint32_t kind, const Node *n) {
    HirPat *p = arena_alloc(s->arena, sizeof *p);

    p->kind = kind;
    p->pos = node_pos(n);
    p->ast = n;
    return p;
}

static void kids(Sema *s, HirScope *sc, const NodeList *nl, HirPat *p) {
    if (!nl->n)
        return;
    p->kids = arena_alloc(s->arena, nl->n * sizeof *p->kids);
    p->n = nl->n;
    for (uint32_t i = 0; i < nl->n; i++)
        p->kids[i] = hir_pat(s, sc, nl->v[i]);
}

HirPat *hir_pat(Sema *s, HirScope *sc, const Node *n) {
    HirPat *p;

    if (!n)
        return NULL;
    switch (n->kind) {
    case NK_PAT_WILD:
        return mk(s, HP_WILD, n);
    case NK_PAT_BIND: {
        HirDef *same = scope_member(sc, n->name);
        HirDef *outer = NULL;
        HirDef *d;

        for (HirScope *p = sc->parent; p && !outer; p = p->parent)
            outer = scope_member(p, n->name);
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
            d->hyg = 0;
            scope_declare(sc, d);
        }
        p = mk(s, HP_BIND, n);
        p->def = d;
        return p;
    }
    case NK_PAT_LIT:
        p = mk(s, HP_LIT, n);
        p->lit = hir_expr(s, sc, UINT32_MAX, n->a);
        return p;
    case NK_PAT_VARIANT: {
        ResolvedPath rp;

        p = mk(s, HP_VARIANT, n);
        if (n->a && resolve_path(s, sc, UINT32_MAX, n->a, &rp) == 0)
            p->def = rp.def;
        kids(s, sc, &n->list, p);
        return p;
    }
    case NK_PAT_STRUCT: {
        ResolvedPath rp;

        p = mk(s, HP_STRUCT, n);
        if (n->a && resolve_path(s, sc, UINT32_MAX, n->a, &rp) == 0)
            p->def = rp.def;
        kids(s, sc, &n->list, p);
        if (p->n) {
            p->fnames = arena_alloc(s->arena, p->n * sizeof *p->fnames);
            for (uint32_t i = 0; i < p->n; i++)
                p->fnames[i] = n->list.v[i]->name;
        }
        return p;
    }
    case NK_PAT_TUPLE:
        p = mk(s, HP_TUPLE, n);
        kids(s, sc, &n->list, p);
        return p;
    case NK_PAT_OR:
        p = mk(s, HP_OR, n);
        kids(s, sc, &n->list, p);
        return p;
    case NK_PAT_RANGE:
        p = mk(s, HP_RANGE, n);
        p->lit = hir_expr(s, sc, UINT32_MAX, n->a);
        p->lit2 = hir_expr(s, sc, UINT32_MAX, n->b);
        return p;
    default:
        return mk(s, HP_OTHER, n);
    }
}
