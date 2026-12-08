#include "hir.h"

#include <stdio.h>
#include <string.h>

#include "sema.h"
#include "ast_view.h"

HirDef *hdef_new(Sema *s, DefKind kind, Sym name, Pos pos, HirUnit *unit) {
    HirDef *d = arena_alloc(s->arena, sizeof *d);

    d->kind = kind;
    d->name = name;
    d->pos = pos;
    d->unit = unit;
    d->state = DS_DECLARED;
    return d;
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

HirDef *hty_head(const HirTy *t) {
    const HirDef *d;

    if (!t || t->kind != HT_NAME)
        return NULL;
    d = t->def;
    while (d && d->kind == DK_ALIAS) {
        if (d->as.alias.head)
            return d->as.alias.head;
        if (d->as.alias.target && d->as.alias.target->kind == HT_NAME)
            d = d->as.alias.target->def;
        else
            return (HirDef *)d;
    }
    return (HirDef *)d;
}

void hir_dump_unit(Sema *s, const HirUnit *u, FILE *out) {
    if (!u)
        return;
    for (uint32_t i = 0; i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];

        if (d)
            fprintf(out, "item %s\n", intern_str(s->in, d->name, NULL));
    }
}
