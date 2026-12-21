#include "resolve.h"

#include <string.h>

#include "sema.h"
#include "scope.h"
#include "hir_int.h"
#include "prelude.h"
#include "ast_view.h"
#include "ct/ct.h"
#include "ct/expand_call.h"
#include "syntax/parser.h"

static HirDef *declare(Sema *s, HirScope *sc, HirDef *d) {
    HirDef *clash;

    if (!d || !d->name)
        return d;
    if (sc->kind == 1 && !(sc->unit && sc->unit->provided)) {
        ReservedClass r = prelude_reserved(s, d->name);
        HirDef *pre = prelude_prim(s, d->name);

        if (r == RS_ALWAYS)
            sema_diag(s, SEV_ERROR, 209, d->pos, 0, "'%s' is reserved for a future primitive",
                      intern_str(s->in, d->name, NULL));
        else if (pre && pre->kind != DK_CTOR && !(pre->flags & DF_COMPTIME_ONLY))
            sema_diag(s, SEV_ERROR, 209, d->pos, 0, "'%s' is a prelude name",
                      intern_str(s->in, d->name, NULL));
    }
    hdef_hyg(s, d, d->ast);   /* Q152: an expanded declaration carries its origin */
    clash = scope_declare(sc, d);
    if (clash && clash->ast != d->ast && clash->pos.file == d->pos.file &&
        ((clash->kind == DK_FN && d->kind == DK_CTFN) || (clash->kind == DK_CTFN && d->kind == DK_FN))) {
        sema_diag(s, SEV_ERROR, 210, d->pos, 0, "'%s' is declared both as fn and comptime fn",
                  intern_str(s->in, d->name, NULL));
        return clash;
    }
    if (clash) {
        /* Q65 source 1: `extern "C" { type NAME; }` yields to a cinclude'd
           header declaration of NAME; the header supplies its definition. */
        if (d->kind == DK_FOREIGN_TYPE && d->ast && d->ast->kind == NK_FOREIGN_TYPE &&
            (clash->flags & DF_CINCLUDE) != 0 &&
            (clash->kind == DK_FOREIGN_TYPE || clash->kind == DK_ALIAS ||
             clash->kind == DK_STRUCT || clash->kind == DK_UNION))
            return clash;
        if (clash->kind == DK_NONE || (clash->ast && clash->ast == d->ast)) {
            uint32_t i;

            *clash = *d;                     /* pass-0 placeholder: keep the pointer stable */
            /* Children built before the copy still point at the temporary
               def; retarget them so one declaration has one HirDef. */
            if (clash->kind == DK_ENUM)
                for (i = 0; i < clash->as.en.variants.n; i++)
                    if (clash->as.en.variants.v[i])
                        clash->as.en.variants.v[i]->parent = clash;
            if (clash->kind == DK_STRUCT || clash->kind == DK_UNION)
                for (i = 0; i < clash->as.agg.fields.n; i++)
                    if (clash->as.agg.fields.v[i])
                        clash->as.agg.fields.v[i]->parent = clash;
            return clash;
        }
        sema_diag(s, SEV_ERROR, 201, d->pos, 0, "'%s' is already declared",
                  intern_str(s->in, d->name, NULL));
    }
    return d;
}

/* A `const`/`var` written inside an item-level `when` arrives as a let
 * statement (the branch is parsed as a block); give it an item def. */
static HirDef *item_from_let(Sema *s, HirScope *sc, const Node *n) {
    HirDef *d;
    const Node *binder = n->a;

    if (!binder || binder->kind != NK_PAT_BIND || !binder->name)
        return NULL;
    d = hdef_new(s, n->aux == LET_CONST ? DK_CONST : DK_VAR, binder->name, node_pos(n), sc->unit);
    d->ast = n;
    d->as.cnst.ty = n->b ? hir_type(s, sc, n->b) : NULL;
    {
        bool prev = s->ct_const_init;

        s->ct_const_init = n->aux == LET_CONST;
        d->as.cnst.init = n->c ? hir_expr(s, sc, UINT32_MAX, n->c) : NULL;
        s->ct_const_init = prev;
        return declare(s, sc, d);
    }
}

static HirDef *build_agg(Sema *s, HirScope *sc, const Node *n, DefKind kind) {
    HirDef *d = hdef_new(s, kind, n->name, node_pos(n), sc->unit);
    HirScope *members = scope_new(s, sc, 5);
    uint32_t nf = n->list.n;

    d->ast = n;
    d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
    d->as.agg.members = members;
    if (n->a && n->a->kind == NK_GENERICS && n->a->list.n) {
        uint32_t ng = n->a->list.n;

        d->as.agg.gen.params.v = arena_alloc(s->arena, ng * sizeof *d->as.agg.gen.params.v);
        for (uint32_t i = 0; i < ng; i++) {
            const Node *gp = n->a->list.v[i];
            HirDef *gd = hdef_new(s, gp->aux == GP_CONST ? DK_CPARAM : gp->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM,
                                  gp->name, node_pos(gp), sc->unit);

            gd->parent = d;
            if (gp->a)
                gd->as.local.ty = hir_type(s, members, gp->a);
            scope_declare(members, gd);
            d->as.agg.gen.params.v[d->as.agg.gen.params.n++] = gd;
        }
    }
    if (nf) {
        d->as.agg.fields.v = arena_alloc(s->arena, nf * sizeof *d->as.agg.fields.v);
        d->as.agg.fields.n = 0;
        for (uint32_t i = 0; i < nf; i++) {
            const Node *f = n->list.v[i];
            HirDef *fd = hdef_new(s, DK_FIELD, f->name, node_pos(f), sc->unit);

            fd->parent = d;
            fd->flags |= (f->flags & NF_PUB) ? DF_PUB : 0;
            fd->as.field.ty = f->a ? hir_type(s, members, f->a) : NULL;
            scope_declare(members, fd);
            d->as.agg.fields.v[d->as.agg.fields.n++] = fd;
        }
    }
    return d;
}

static HirDef *build_enum(Sema *s, HirScope *sc, const Node *n) {
    HirDef *d = hdef_new(s, DK_ENUM, n->name, node_pos(n), sc->unit);
    HirScope *members = scope_new(s, sc, 5);
    uint32_t nv = n->list.n;

    d->ast = n;
    d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
    d->as.en.members = members;
    if (n->a && n->a->kind == NK_GENERICS && n->a->list.n) {
        uint32_t ng = n->a->list.n;

        d->as.en.gen.params.v = arena_alloc(s->arena, ng * sizeof *d->as.en.gen.params.v);
        for (uint32_t i = 0; i < ng; i++) {
            const Node *gp = n->a->list.v[i];
            HirDef *gd = hdef_new(s, gp->aux == GP_CONST ? DK_CPARAM : gp->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM,
                                  gp->name, node_pos(gp), sc->unit);

            gd->parent = d;
            if (gp->a)
                gd->as.local.ty = hir_type(s, members, gp->a);
            scope_declare(members, gd);
            d->as.en.gen.params.v[d->as.en.gen.params.n++] = gd;
        }
    }
    if (n->c)
        d->as.en.underlying = hir_type(s, members, n->c);
    if (nv) {
        d->as.en.variants.v = arena_alloc(s->arena, nv * sizeof *d->as.en.variants.v);
        d->as.en.variants.n = 0;
        for (uint32_t i = 0; i < nv; i++) {
            const Node *v = n->list.v[i];
            HirDef *vd = hdef_new(s, DK_VARIANT, v->name, node_pos(v), sc->unit);

            vd->parent = d;
            vd->as.variant.value = v->a ? hir_expr(s, members, UINT32_MAX, v->a) : NULL;
            if (v->list.n) {
                vd->as.variant.payload.v = arena_alloc(s->arena, v->list.n * sizeof *vd->as.variant.payload.v);
                vd->as.variant.payload.n = v->list.n;
                for (uint32_t k = 0; k < v->list.n; k++)
                    vd->as.variant.payload.v[k] = hir_type(s, members, v->list.v[k]);
            }
            scope_declare(members, vd);
            d->as.en.variants.v[d->as.en.variants.n++] = vd;
        }
    }
    return d;
}

static void apply_item_pragmas(Sema *s, HirDef *d, const Node *n) {
    for (uint32_t i = 0; i < n->pragmas.n; i++)
        (void)pragma_item(s, d, n->pragmas.v[i]);
}

HirDef *hir_item(Sema *s, HirScope *sc, const Node *n) {
    HirDef *d;

    if (!n)
        return NULL;
    switch (n->kind) {
    case NK_FN:
        d = hir_fn(s, sc, n);
        if (!d->as.fn.body && !(d->flags & (DF_FOREIGN | DF_UNSAFE)) &&
            !(sc->unit && sc->unit->provided))
            sema_diag(s, SEV_ERROR, 116, node_pos(n), 0,
                      "a bodiless declaration is an intrinsic and is only allowed in a compiler-provided unit");
        if (d->kind != DK_METHOD)
            d = declare(s, sc, d);
        apply_item_pragmas(s, d, n);
        return d;
    case NK_STRUCT:
    case NK_UNION:
        d = build_agg(s, sc, n, n->kind == NK_STRUCT ? DK_STRUCT : DK_UNION);
        d = declare(s, sc, d);
        /* Aggregate pragmas set PR_* on the declaration: adt_host derives
           ADF_NO_COPY / ADF_NONEXH_OUTSIDE from them and the layout layer
           reads PR_PACKED / PR_ALIGN.  They used to be applied only to
           functions and const/var items, so a locally declared aggregate
           silently ignored pragma(packed) and pragma(no_copy). */
        apply_item_pragmas(s, d, n);
        return d;
    case NK_ENUM:
        d = build_enum(s, sc, n);
        if (d->kind != DK_METHOD)
            d = declare(s, sc, d);
        apply_item_pragmas(s, d, n);
        return d;
    case NK_TYPE_ALIAS: {
        /* ISS-675 #4: the alias's own compile-time parameters are declared in
           a child scope before the target type is built.  They were never
           built at all, so `type P2(A: type, B: type) = Option(A)` resolved
           `A` in the enclosing scope and reported E200. */
        HirScope *targs = scope_new(s, sc, 3);

        d = hdef_new(s, DK_ALIAS, n->name, node_pos(n), sc->unit);
        d->ast = n;
        d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
        if (n->a && n->a->kind == NK_GENERICS && n->a->list.n) {
            uint32_t ng = n->a->list.n;

            d->as.alias.gen.params.v =
                arena_alloc(s->arena, ng * sizeof *d->as.alias.gen.params.v);
            for (uint32_t i = 0; i < ng; i++) {
                const Node *gp = n->a->list.v[i];
                HirDef *gd;

                if (!gp || gp->kind != NK_GPARAM)
                    continue;
                gd = hdef_new(s, gp->aux == GP_CONST ? DK_CPARAM
                                  : gp->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM,
                              gp->name, node_pos(gp), sc->unit);
                gd->ast = gp;
                gd->parent = d;
                if (gp->a)
                    gd->as.local.ty = hir_type(s, targs, gp->a);
                scope_declare(targs, gd);
                d->as.alias.gen.params.v[d->as.alias.gen.params.n++] = gd;
            }
        }
        d->as.alias.target = n->b ? hir_type(s, targs, n->b) : NULL;
        return declare(s, sc, d);
    }
    case NK_CONST:
    case NK_VAR:
        d = hdef_new(s, n->kind == NK_CONST ? DK_CONST : DK_VAR, n->name, node_pos(n), sc->unit);
        apply_item_pragmas(s, d, n);
        d->ast = n;
        d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
        d->flags |= (n->kind == NK_VAR) ? DF_MUTABLE : 0;
        d->as.cnst.ty = n->a ? hir_type(s, sc, n->a) : NULL;
        {
            bool prev = s->ct_const_init;

            s->ct_const_init = n->kind == NK_CONST;
            d->as.cnst.init = n->b ? hir_expr(s, sc, UINT32_MAX, n->b) : NULL;
            s->ct_const_init = prev;
        }
        return declare(s, sc, d);
    case NK_EXTERN: {
        HirDef *blk = hdef_new(s, DK_MODULE, n->name, node_pos(n), sc->unit);

        blk->ast = n;
        for (uint32_t i = 0; i < n->list.n; i++) {
            const Node *m = n->list.v[i];

            if (m->kind == NK_FN) {
                HirDef *fd = hir_fn(s, sc, m);

                fd->flags |= DF_FOREIGN;
                (void)declare(s, sc, fd);
            } else if (m->kind == NK_FOREIGN_TYPE) {
                HirDef *td = hdef_new(s, DK_FOREIGN_TYPE, m->name, node_pos(m), sc->unit);

                td->ast = m;
                td->flags |= DF_FOREIGN;
                (void)declare(s, sc, td);
            } else if (m->kind == NK_VAR || m->kind == NK_CONST) {
                HirDef *vd = hdef_new(s, m->kind == NK_CONST ? DK_CONST : DK_VAR,
                                      m->name, node_pos(m), sc->unit);

                vd->ast = m;
                vd->flags |= DF_FOREIGN;
                if (m->kind == NK_VAR)
                    vd->flags |= DF_MUTABLE;
                vd->as.cnst.ty = m->a ? hir_type(s, sc, m->a) : NULL;
                (void)declare(s, sc, vd);
            }
        }
        return blk;
    }
    case NK_TEST:
        d = hdef_new(s, DK_TEST, (n->a && n->a->kind == NK_STRING) ? n->a->name : 0,
                     node_pos(n), sc->unit);
        d->ast = n;
        if (n->a && n->a->kind != NK_STRING)
            sema_diag(s, SEV_ERROR, 212, node_pos(n), 0, "a test name must be a string literal");
        if (s->opts.test_mode && n->b) {
            HirScope *tsc = scope_new(s, sc, 2);
            d->as.fn.body = hir_block(s, tsc, n->b);
        }
        return d;
    case NK_REQUIREMENT:
        d = hdef_new(s, DK_REQ, n->name, node_pos(n), sc->unit);
        d->ast = n;
        d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
        return declare(s, sc, d);
    case NK_LAW:
        d = hdef_new(s, DK_LAW, n->name, node_pos(n), sc->unit);
        d->ast = n;
        d->flags |= (n->flags & NF_PUB) ? DF_PUB : 0;
        d->as.law.prop = n->a;
        if (n->b && n->b->kind == NK_DISCHARGE) {
            const char *m = n->b->aux == DIS_PROOF ? "proof"
                          : n->b->aux == DIS_CHECK ? "check"
                          : n->b->aux == DIS_ASSUME ? "assume" : "test";

            d->as.law.mode = intern(s->in, m, strlen(m));
        }
        return declare(s, sc, d);
    case NK_SATISFY: {
        ResolvedPath rp;
        HirScope *sat_scope = scope_new(s, sc, 2);

        d = hdef_new(s, DK_SATISFY, 0, node_pos(n), sc->unit);
        d->ast = n;
        /* The satisfaction's own parameters are in scope for its argument
           list: `satisfy(T: type) Has(Vec(T))` resolves T to the
           satisfaction's parameter, not a unit name. */
        if (n->a && n->a->kind == NK_GENERICS && n->a->list.n) {
            uint32_t ng = n->a->list.n;

            d->as.sat.gen.params.v = arena_alloc(s->arena, ng * sizeof *d->as.sat.gen.params.v);
            for (uint32_t i = 0; i < ng; i++) {
                const Node *gp = n->a->list.v[i];
                HirDef *gd = hdef_new(s, gp->aux == GP_CONST ? DK_CPARAM
                                        : gp->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM,
                                      gp->name, node_pos(gp), sc->unit);

                gd->parent = d;
                if (gp->a)
                    gd->as.local.ty = hir_type(s, sat_scope, gp->a);
                scope_declare(sat_scope, gd);
                d->as.sat.gen.params.v[d->as.sat.gen.params.n++] = gd;
            }
        }
        if (n->c) {
            const Node *pth = n->c;

            /* a single-segment requirement name is often a prelude item
               (Hash, Send, ...); resolve those without a failed resolve_path
               diagnostic, which imported units would otherwise emit */
            if (pth->kind == NK_PATH && pth->name && !pth->list.n) {
                HirDef *pd = scope_member(sc, pth->name);

                if (!pd)
                    pd = scope_member(prelude_scope(s), pth->name);
                if (pd)
                    d->as.sat.req = pd;
            }
            if (!d->as.sat.req && resolve_path(s, sc, UINT32_MAX, pth, &rp) == 0 && rp.def)
                d->as.sat.req = rp.def;
        }
        if (n->list.n) {
            HirTy **v = arena_alloc(s->arena, n->list.n * sizeof *v);
            uint32_t k = 0;

            for (uint32_t i = 0; i < n->list.n; i++) {
                HirTy *t = hir_type(s, sat_scope, n->list.v[i]);

                if (t)
                    v[k++] = t;
            }
            d->as.sat.args.v = v;
            d->as.sat.args.n = k;
        }
        if (n->flags & NF_UNSAFE)
            d->flags |= DF_UNSAFE;
        apply_item_pragmas(s, d, n);
        return d;
    }
    default:
        return NULL;
    }
}

static void push(Sema *s, HirDefs *ds, uint32_t *cap, HirDef *d) {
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

/* An item-level call expands where it stands when its callee is a `comptime fn`:
 * a registered intrinsic (`meta.static_assert(...);`) or an ordinary macro
 * returning a `decl` quote.  Returns 1 when expanded (DST receives the
 * items), 0 when the callee is not a compile-time function, -1 after a
 * diagnostic. */
static int expand_item_call(Sema *s, HirUnit *u, HirScope *sc, const Node *call,
                            HirDefs *dst) {
    HirDef *callee;
    Expansion x;
    uint32_t dcap = 0;

    if (!s || !call || call->kind != NK_CALL || !s->hooks.expand || ct_expand_ctfn_active())
        return 0;
    callee = ct_ctfn_callee(s, sc, call->a);
    if (!callee || callee->kind != DK_CTFN)
        return 0;
    memset(&x, 0, sizeof x);
    x.pos_kind = CT_POS_ITEM;
    x.call = call;
    x.fn = callee;
    x.scope = sc;
    x.seq = UINT32_MAX;
    x.unit = u;
    if (s->hooks.expand(s, &x) != 0)
        return -1;
    for (uint32_t i = 0; i < x.out_items.n; i++)
        push(s, dst, &dcap, x.out_items.v[i]);
    return 1;
}

void hir_items(Sema *s, HirUnit *u, const Node *const *items, uint32_t n) {
    uint32_t cap = u->items.n;

    if (!u->scope)
        u->scope = scope_new(s, NULL, 1);
    for (uint32_t i = 0; i < n; i++) {
        const Node *node = items[i];
        HirDef *d;

        if (!node)
            continue;
        if (node->kind == NK_PRAGMA) {
            (void)pragma_file(s, u, node);
            continue;
        }
        if (node->kind == NK_WHEN) {
            const Node *seq = ct_when_branch(s, u, u->scope, UINT32_MAX, node);

            if (seq && seq->kind == NK_BLOCK) {
                for (uint32_t k = 0; k < seq->list.n; k++) {
                    const Node *el = seq->list.v[k];
                    const Node *call = (el->kind == NK_ITEM_CALL || el->kind == NK_EXPR_STMT)
                                           ? el->a : NULL;
                    HirDefs x = { 0 };
                    int r;

                    if (call && (r = expand_item_call(s, u, u->scope, call, &x)) != 0) {
                        if (r > 0)
                            for (uint32_t j = 0; j < x.n; j++)
                                push(s, &u->items, &cap, x.v[j]);
                        continue;
                    }
                    d = el->kind == NK_LET ? item_from_let(s, u->scope, el)
                                           : hir_item(s, u->scope, el);
                    if (d)
                        push(s, &u->items, &cap, d);
                }
            }
            continue;
        }
        if (node->kind == NK_THEOREM) {
            for (uint32_t k = 0; k < node->list.n; k++) {
                d = hir_item(s, u->scope, node->list.v[k]);
                if (d)
                    push(s, &u->items, &cap, d);
            }
            continue;
        }
        if (node->kind == NK_ITEM_CALL) {
            HirDefs x = { 0 };
            int r = expand_item_call(s, u, u->scope, node->a, &x);

            if (r > 0) {
                for (uint32_t j = 0; j < x.n; j++)
                    push(s, &u->items, &cap, x.v[j]);
                continue;
            }
            if (r < 0)
                continue;
        }
        d = hir_item(s, u->scope, node);
        if (d)
            push(s, &u->items, &cap, d);
    }
}
