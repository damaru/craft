#include "resolve.h"

#include <string.h>

#include "sema.h"
#include "ast_view.h"
#include "scope.h"
#include "sema/prelude.h"
#include "hir_int.h"

static HirTy *mk(Sema *s, HirTyKind k, Pos pos) { return hty_new(s, k, pos); }

/* Type arguments may be constant expressions (`vec(f32, 8)`, `Buf(N * 2)`)
   or dyn bounds. Only a type node goes through hir_type; anything else is
   kept as HT_VALUE so ty_elab can form its ConstTerm. */
static bool is_type_node(const Node *n) {
    if (!n)
        return false;
    switch (n->kind) {
    case NK_IDENT:
    case NK_PATH:
    case NK_TY_APP:
    case NK_TY_PREFIX:
    case NK_TY_ARRAY:
    case NK_TY_SLICE:
    case NK_TY_TUPLE:
    case NK_TY_FN:
    case NK_TY_RESULT:
    case NK_TY_HOLE:
    case NK_TY_TYPEOF:
    case NK_LIFETIME:
    case NK_GPARAM:
    case NK_DYN_BOUND:
        return true;
    default:
        return false;
    }
}

static HirTy *hir_type_arg(Sema *s, HirScope *sc, const Node *n) {
    HirTy *t;

    if (is_type_node(n))
        return hir_type(s, sc, n);
    t = mk(s, HT_VALUE, node_pos(n));
    t->expr = hir_expr(s, sc, UINT32_MAX, n);
    return t;
}

/* A compile-time-only refinement category (`type`, `expr`, `ident`,...).
   std/meta declares functions with some of these names (notably `ident`) in
   the same unit that uses the prelude type as a field/parameter annotation;
   the shared namespace resolves those to the function, but in type position
   the prelude refinement type is the intended meaning. */
static bool is_ct_refinement_def(const HirDef *d) {
    return d && (d->flags & DF_COMPTIME_ONLY) &&
           (d->kind == DK_STRUCT || d->kind == DK_UNION ||
            d->kind == DK_ENUM || d->kind == DK_ALIAS);
}

static bool is_type_def(const HirDef *d) {
    if (!d)
        return false;
    switch (d->kind) {
    case DK_PRIM:
    case DK_CTOR:
    case DK_STRUCT:
    case DK_UNION:
    case DK_ENUM:
    case DK_ALIAS:
    case DK_FOREIGN_TYPE:
    case DK_TPARAM:
        return true;
    default:
        return false;
    }
}

HirTy *hir_type(Sema *s, HirScope *sc, const Node *n) {
    HirTy *t;
    Pos pos;

    if (!n)
        return NULL;
    pos = node_pos(n);
    switch (n->kind) {
    case NK_IDENT:
    case NK_PATH: {
        ResolvedPath rp;
        HirDef *d;

        /* Requirement 41: a name reserved only in a type position
           (`shared`, `global`, `select`) is E209 here, never E200. */
        if (n->name && prelude_reserved(s, n->name) == RS_TYPEPOS) {
            sema_diag(s, SEV_ERROR, 209, pos, 0,
                      "'%s' is reserved for a future primitive",
                      intern_str(s->in, n->name, NULL));
            return mk(s, HT_ERR, pos);
        }
        if (resolve_path(s, sc, UINT32_MAX, n, &rp) != 0)
            return mk(s, HT_ERR, pos);
        d = rp.def;
        if (d && !is_type_def(d) && n->list.n <= 1) {
            Sym first = n->list.n ? n->list.v[0]->name : n->name;
            HirDef *pre = first ? prelude_prim(s, first) : NULL;

            if (is_ct_refinement_def(pre))
                d = pre;
        }
        if (d && d->kind == DK_STRUCT && d->as.agg.gen.params.n) {
            t = mk(s, HT_NAME, pos);
            t->def = d;
            return t;
        }
        t = mk(s, HT_NAME, pos);
        t->def = d;
        return t;
    }
    case NK_TY_APP: {
        HirTy *head = hir_type(s, sc, n->a);
        const NodeList args = n->list;

        if (!head || head->kind != HT_NAME)
            return head ? head : mk(s, HT_ERR, pos);
        t = mk(s, HT_NAME, pos);
        t->def = head->def;
        if (args.n) {
            t->args.v = arena_alloc(s->arena, args.n * sizeof *t->args.v);
            t->args.n = args.n;
            for (uint32_t i = 0; i < args.n; i++)
                t->args.v[i] = hir_type_arg(s, sc, args.v[i]);
        }
        return t;
    }
    case NK_TY_PREFIX: {
        t = mk(s, n->aux == TYPFX_CONST ? HT_CONST : HT_NAME, pos);
        t->inner = hir_type(s, sc, n->a);
        /* Keep the prefix node: `aux` distinguishes `&`, `^`, `? `and a word,
           and for a word n->name carries own/ptr/gc/ref/mut. Without this the
           operator is unrecoverable from HIR and the type checker's ty_ctor cannot
           build the type (typeck reported E399 for `&T`, `^T`, `own T`,...). */
        t->ast = n;
        if (n->aux == TYPFX_WORD) {
            t->args.v = arena_alloc(s->arena, sizeof *t->args.v);
            t->args.v[0] = t->inner;
            t->args.n = 1;
        }
        return t;
    }
    case NK_TY_ARRAY: {
        bool prev_len = s->in_array_len;

        t = mk(s, HT_ARRAY, pos);
        t->inner = hir_type(s, sc, n->b);
        s->in_array_len = true;
        t->len = n->a ? hir_expr(s, sc, UINT32_MAX, n->a) : NULL;
        s->in_array_len = prev_len;
        return t;
    }
    case NK_TY_SLICE:
        t = mk(s, HT_SLICE, pos);
        t->inner = hir_type(s, sc, n->a);
        return t;
    case NK_TY_TUPLE:
        t = mk(s, HT_TUPLE, pos);
        if (n->list.n) {
            t->args.v = arena_alloc(s->arena, n->list.n * sizeof *t->args.v);
            t->args.n = n->list.n;
            for (uint32_t i = 0; i < n->list.n; i++)
                t->args.v[i] = hir_type(s, sc, n->list.v[i]);
        }
        return t;
    case NK_TY_FN:
        t = mk(s, HT_FN, pos);
        t->variadic = (n->flags & NF_VARIADIC) != 0;
        t->inner = hir_type(s, sc, n->a);
        if (n->list.n) {
            t->args.v = arena_alloc(s->arena, n->list.n * sizeof *t->args.v);
            t->args.n = n->list.n;
            for (uint32_t i = 0; i < n->list.n; i++)
                t->args.v[i] = hir_type(s, sc, n->list.v[i]);
        }
        return t;
    case NK_TY_RESULT:
        t = mk(s, HT_RESULT, pos);
        t->inner = hir_type(s, sc, n->a);
        t->inner2 = hir_type(s, sc, n->b);
        return t;
    case NK_TY_HOLE: return mk(s, HT_HOLE, pos);
    case NK_LIFETIME:
        return mk(s, HT_LIFE, pos);
    case NK_TY_TYPEOF:
        t = mk(s, HT_TYPEOF, pos);
        t->expr = hir_expr(s, sc, UINT32_MAX, n->a);
        return t;
    case NK_DYN_BOUND: {
        /* A trait-object bound list `R + Send + Sync + a` (generics C08). Kept as
           an HT_TUPLE of the bound paths/lifetimes; ty_ctor_dyn.c reads it.
           (NK_DYN_BOUND was already in is_type_node but had no case here, so
           every bound list arrived as HT_ERR.) */
        t = mk(s, HT_TUPLE, pos);
        if (n->list.n) {
            t->args.v = arena_alloc(s->arena, n->list.n * sizeof *t->args.v);
            t->args.n = n->list.n;
            for (uint32_t i = 0; i < n->list.n; i++)
                t->args.v[i] = hir_type(s, sc, n->list.v[i]);
        }
        return t;
    }
    case NK_GPARAM: {
        ResolvedPath rp;

        if (resolve_path(s, sc, UINT32_MAX, n, &rp) == 0) {
            t = mk(s, HT_PARAM, pos);
            t->def = rp.def;
            return t;
        }
        return mk(s, HT_ERR, pos);
    }
    default:
        return mk(s, HT_ERR, pos);
    }
}
