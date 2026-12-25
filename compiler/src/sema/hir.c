#include "hir.h"
#include "sema/hir_core.h"

#include <stdio.h>
#include <string.h>

#include "sema.h"
#include "ast_view.h"
#include "ct/hyg.h"

HirDef *hdef_new(Sema *s, DefKind kind, Sym name, Pos pos, HirUnit *unit) {
    HirDef *d = arena_alloc(s->arena, sizeof *d);

    d->kind = kind;
    d->name = name;
    d->pos = pos;
    d->unit = unit;
    d->state = DS_DECLARED;
    return d;
}

/* Q152: a declaration introduced by expanded code belongs to that expansion's
 * origin, so a use written elsewhere cannot see it. A def built from ordinary
 * source has no origin and keeps stamp 0, which every lookup accepts. Callers
 * pass the AST node that introduced the def. */
void hdef_hyg(Sema *s, HirDef *d, const Node *n) {
    if (d && n)
        d->hyg = hyg_of(s, n);
}

HirTy *hty_new(Sema *s, HirTyKind kind, Pos pos) {
    HirTy *t = arena_alloc(s->arena, sizeof *t);

    t->kind = kind;
    t->pos = pos;
    return t;
}

HirExpr *hexpr_new(Sema *s, HirExprKind kind, Pos pos) {
    HirExpr *e = arena_alloc(s->arena, sizeof *e);

    memset(e, 0, sizeof *e);
    e->kind = (uint32_t)kind;
    e->pos = pos;
    return e;
}

/* Deep-clone an expression's HIR shape for a fresh elaboration (field
   defaults are checked at the definition and instantiated afresh at each
   omitted-field site, so typeck state from one use cannot leak into another). */
HirExpr *hir_expr_clone(Sema *s, const HirExpr *e) {
    HirExpr *n;
    uint32_t i;

    if (!s || !e)
        return NULL;
    n = arena_alloc(s->arena, sizeof *n);
    *n = *e;
    n->ty = NULL;
    n->ext = NULL;
    n->cval = NULL;
    n->flags2 &= ~(uint32_t)(F2_USE_MASK | F2_NEEDS_UNSAFE);
    n->a = hir_expr_clone(s, e->a);
    n->b = hir_expr_clone(s, e->b);
    n->c = hir_expr_clone(s, e->c);
    if (e->list.n && e->list.v) {
        HirExpr **v = arena_alloc(s->arena, e->list.n * sizeof *v);

        for (i = 0; i < e->list.n; i++)
            v[i] = hir_expr_clone(s, e->list.v[i]);
        n->list.v = v;
        n->list.n = e->list.n;
    }
    if (e->fnames && e->list.n) {
        n->fnames = arena_alloc(s->arena, e->list.n * sizeof *n->fnames);
        memcpy(n->fnames, e->fnames, e->list.n * sizeof *n->fnames);
    }
    return n;
}

HirArm *hir_arm_new(Sema *s, HirPat *pat, HirExpr *guard, HirExpr *body, HirScope *scope, Pos pos) {
    HirArm *a = arena_alloc(s->arena, sizeof *a);

    a->pat = pat;
    a->guard = guard;
    a->body = body;
    a->scope = scope;
    a->pos = pos;
    return a;
}

HirCapture *hir_capture_new(Sema *s, HirDef *var, int mode, Pos pos) {
    HirCapture *c = arena_alloc(s->arena, sizeof *c);

    c->var = var;
    c->mode = mode;
    c->pos = pos;
    return c;
}

const char *hir_field_name(Sema *s, Sym name) {
    return intern_str(s->in, name, NULL);
}

static const char *def_name(Sema *s, const HirDef *d) {
    return d ? intern_str(s->in, d->name, NULL) : "?";
}

static void ty_print(Sema *s, const HirTy *t, char *buf, size_t n, size_t *off);

static void ty_put(char *buf, size_t n, size_t *off, const char *text) {
    size_t k = strlen(text);

    if (*off + k < n) {
        memcpy(buf + *off, text, k);
        *off += k;
        buf[*off] = 0;
    }
}

static void ty_print(Sema *s, const HirTy *t, char *buf, size_t n, size_t *off) {
    if (!t) {
        ty_put(buf, n, off, "?");
        return;
    }
    switch (t->kind) {
    case HT_ERR: ty_put(buf, n, off, "<error>"); break;
    case HT_NAME:
        ty_put(buf, n, off, def_name(s, t->def));
        if (t->args.n) {
            ty_put(buf, n, off, "(");
            for (uint32_t i = 0; i < t->args.n; i++) {
                if (i)
                    ty_put(buf, n, off, ", ");
                ty_print(s, t->args.v[i], buf, n, off);
            }
            ty_put(buf, n, off, ")");
        }
        break;
    case HT_ARRAY:
        ty_put(buf, n, off, "[<len>]");
        ty_print(s, t->inner, buf, n, off);
        break;
    case HT_SLICE: ty_put(buf, n, off, "[]"); ty_print(s, t->inner, buf, n, off); break;
    case HT_TUPLE:
        ty_put(buf, n, off, "(");
        for (uint32_t i = 0; i < t->args.n; i++) {
            if (i)
                ty_put(buf, n, off, ", ");
            ty_print(s, t->args.v[i], buf, n, off);
        }
        ty_put(buf, n, off, ")");
        break;
    case HT_FN:
        ty_put(buf, n, off, "(");
        for (uint32_t i = 0; i < t->args.n; i++) {
            if (i)
                ty_put(buf, n, off, ", ");
            ty_print(s, t->args.v[i], buf, n, off);
        }
        ty_put(buf, n, off, ") -> ");
        ty_print(s, t->inner, buf, n, off);
        break;
    case HT_RESULT:
        ty_print(s, t->inner, buf, n, off);
        ty_put(buf, n, off, " or ");
        ty_print(s, t->inner2, buf, n, off);
        break;
    case HT_CONST: ty_put(buf, n, off, "const "); ty_print(s, t->inner, buf, n, off); break;
    case HT_PARAM: ty_put(buf, n, off, def_name(s, t->def)); break;
    case HT_LIFE: ty_put(buf, n, off, t->def ? def_name(s, t->def) : "static"); break;
    case HT_HOLE: ty_put(buf, n, off, "_"); break;
    case HT_VALUE: ty_put(buf, n, off, "<value>"); break;
    case HT_TYPEOF: ty_put(buf, n, off, "typeof(...)"); break;
    case HT_REFINE:
        ty_put(buf, n, off, "{ ");
        ty_put(buf, n, off, t->refine_var ? intern_str(s->in, t->refine_var, NULL) : "_");
        ty_put(buf, n, off, ": ");
        ty_print(s, t->inner, buf, n, off);
        ty_put(buf, n, off, " | ... }");
        break;
    case HT_PROP: ty_put(buf, n, off, "prop(...)"); break;
    }
}

const char *hty_str(Sema *s, const HirTy *t, char *buf, size_t n) {
    size_t off = 0;

    if (!n)
        return buf;
    buf[0] = 0;
    ty_print(s, t, buf, n, &off);
    return buf;
}

/* SH-H3: this walk follows DK_ALIAS targets with no visited set, so a cyclic
   alias chain would hang it. Such a chain can no longer be built - the
   elaborator rejects a type expression that reaches itself (sema/ty_elab.c,
   "cyclic type alias", E300) - so the bound below is the second line of
   defence, for a chain that arrives from an interface or a future
   construction path: it stops at the chain limit and returns the alias
   itself rather than looping. */
#define HTY_HEAD_MAX 256

HirDef *hty_head(const HirTy *t) {
    const HirDef *d;
    uint32_t steps = 0;

    if (!t || t->kind != HT_NAME)
        return NULL;
    d = t->def;
    while (d && d->kind == DK_ALIAS) {
        if (d->as.alias.head)
            return d->as.alias.head;
        if (d->as.alias.target && d->as.alias.target->kind == HT_NAME) {
            if (++steps >= HTY_HEAD_MAX)
                return (HirDef *)d;
            d = d->as.alias.target->def;
        } else
            return (HirDef *)d;
    }
    return (HirDef *)d;
}

