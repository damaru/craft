#include "resolve.h"

#include <stdlib.h>
#include <string.h>

#include "sema.h"
#include "scope.h"
#include "ast_view.h"
#include "interface.h"

/* Pass 0 (R2-1): every top-level item written in the source is visible to
 * every signature and body, so names are reserved before any body is built. */
static void predeclare(Sema *s, HirUnit *u, const Node *item) {
    Sym name = 0;
    DefKind kind = DK_NONE;

    if (!item)
        return;
    if (item->kind == NK_THEOREM) {
        for (uint32_t i = 0; i < item->list.n; i++)
            predeclare(s, u, item->list.v[i]);
        return;
    }
    switch (item->kind) {
    case NK_FN:
        if (item->a)
            return; /* methods belong to their receiver type, not the flat unit scope */
        name = item->name;
        kind = (item->flags & NF_CT) ? DK_CTFN : DK_FN;
        break;
    case NK_STRUCT: name = item->name; kind = DK_STRUCT; break;
    case NK_UNION: name = item->name; kind = DK_UNION; break;
    case NK_ENUM: name = item->name; kind = DK_ENUM; break;
    case NK_TYPE_ALIAS: name = item->name; kind = DK_ALIAS; break;
    case NK_CONST: name = item->name; kind = DK_CONST; break;
    case NK_VAR: name = item->name; kind = DK_VAR; break;
    case NK_REQUIREMENT: name = item->name; kind = DK_REQ; break;
    case NK_LAW: name = item->name; kind = DK_LAW; break;
    case NK_EXTERN:
        for (uint32_t i = 0; i < item->list.n; i++) {
            const Node *m = item->list.v[i];

            if (m->kind == NK_FN || m->kind == NK_VAR || m->kind == NK_CONST)
                predeclare(s, u, m);
            else if (m->kind == NK_FOREIGN_TYPE) {
                HirDef *d = hdef_new(s, DK_FOREIGN_TYPE, m->name, node_pos(m), u);
                HirDef *clash;

                d->ast = m;
                d->flags |= DF_FOREIGN;
                clash = scope_declare(u->scope, d);
                if (clash && clash != d) {
                    /* Q65 source 1: a cinclude'd header's declaration of the
                       name is the one used; the hand-written opaque `type
                       NAME;` then refers to it rather than clashing (E201). */
                    bool cinc_type = (clash->flags & DF_CINCLUDE) != 0 &&
                        (clash->kind == DK_FOREIGN_TYPE || clash->kind == DK_ALIAS ||
                         clash->kind == DK_STRUCT || clash->kind == DK_UNION);

                    if (!cinc_type)
                        sema_diag(s, SEV_ERROR, 201, node_pos(m), 0,
                                  "'%s' is already declared",
                                  intern_str(s->in, m->name, NULL));
                }
            }
        }
        return;
    case NK_IMPORT: case NK_PRAGMA: case NK_WHEN: case NK_ITEM_CALL: case NK_TEST: case NK_SATISFY:
        return;
    default:
        return;
    }
    if (!name)
        return;
    {
        HirDef *d = hdef_new(s, kind, name, node_pos(item), u);

        d->ast = item;
        d->flags |= (item->flags & NF_PUB) ? DF_PUB : 0;
        d->flags |= (item->flags & NF_FOREIGN) ? DF_FOREIGN : 0;
        (void)scope_declare(u->scope, d);   /* a duplicate is reported when the item is built */
    }
}

/* Names the interface records as `(hidden NAME KIND)` so an importer can tell
 * E204 (known but private) from E200 (not declared).  Tests, laws and
 * satisfactions are not nameable across a unit boundary. */
static bool hidden_nameable(DefKind k) {
    switch (k) {
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN:
    case DK_FOREIGN_TYPE: case DK_STRUCT: case DK_UNION: case DK_ENUM:
    case DK_ALIAS: case DK_CONST: case DK_VAR: case DK_REQ:
        return true;
    default:
        return false;
    }
}

static void hidden_push(Sema *s, HirDefs *ds, uint32_t *cap, HirDef *d) {
    if (ds->n == *cap) {
        uint32_t ncap = *cap ? *cap * 2 : 16;
        HirDef **v = arena_alloc(s->arena, (size_t)ncap * sizeof *v);

        if (ds->n)
            memcpy(v, ds->v, (size_t)ds->n * sizeof *v);
        ds->v = v;
        *cap = ncap;
    }
    ds->v[ds->n++] = d;
}

int unit_process(Sema *s, HirUnit *u) {
    if (!s || !u || !u->ast)
        return 0;
    if (!u->scope)
        u->scope = scope_new(s, NULL, 1);
    u->scope->unit = u;
    if (u->mod && !u->mod->loading) {
        u->mod->loading = true;
        if (s->nunit_stack < 64)
            s->unit_stack[s->nunit_stack++] = u->mod;
        {
            for (uint32_t i = 0; i < u->ast->list.n; i++)
                if (u->ast->list.v[i] && u->ast->list.v[i]->kind == NK_IMPORT)
                    (void)resolve_import(s, u, u->ast->list.v[i]);
        }
        s->nunit_stack--;
        u->mod->loading = false;
    }
    for (uint32_t i = 0; i < u->ast->list.n; i++)
        predeclare(s, u, u->ast->list.v[i]);
    hir_items(s, u, u->ast->list.v, u->ast->list.n);
    if (u->mod) {
        Exports *exp = u->mod->exp;

        if (!exp) {
            exp = arena_alloc(s->arena, sizeof *exp);
            memset(exp, 0, sizeof *exp);
            exp->pub = scope_new(s, NULL, 1);
            exp->defscope = scope_new(s, NULL, 1);
            exp->hidden = (HirDefs){ NULL, 0 };
            exp->ctclosure = (HirDefs){ NULL, 0 };
            u->mod->exp = exp;
        }
        {
            uint32_t uh_cap = u->hidden.n;
            uint32_t eh_cap = exp->hidden.n;

            for (uint32_t i = 0; i < u->items.n; i++) {
                HirDef *d = u->items.v[i];

                if (!d || !d->name)
                    continue;
                scope_declare(exp->defscope, d);
                if (d->flags & DF_PUB)
                    scope_declare(exp->pub, d);
                else if (hidden_nameable(d->kind)) {
                    hidden_push(s, &u->hidden, &uh_cap, d);
                    hidden_push(s, &exp->hidden, &eh_cap, d);
                }
            }
        }
    }
    {
        /* E211: test names are unique within a unit */
        const char **names = NULL;
        uint32_t nnames = 0;

        for (uint32_t i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];
            const char *name;

            if (!d || d->kind != DK_TEST || !d->ast || !d->ast->a || d->ast->a->kind != NK_STRING)
                continue;
            name = intern_str(s->in, d->ast->a->name, NULL);
            for (uint32_t k = 0; k < nnames; k++)
                if (strcmp(names[k], name) == 0) {
                    sema_diag(s, SEV_ERROR, 211, d->pos, 0, "duplicate test '%s'", name);
                    break;
                }
            names = xrealloc(names, (nnames + 1) * sizeof *names);
            names[nnames++] = name;
        }
        free(names);
    }
    u->failed = diags_count(s->diags, SEV_ERROR) > 0;
    return u->failed ? 1 : 0;
}
