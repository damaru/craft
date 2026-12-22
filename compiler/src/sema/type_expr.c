#include "sema/tc.h"

#include "base/codes.h"
#include "sema/sema.h"
#include "sema/hir_core.h"

/* Type expressions written in value position.
   The parser reads a type application `Vec(usize)` as a call of the type head
   and an associated function or method on it as `Vec(usize).new` (a member of
   that call): spec/language.md §6.7 gives `Type.name` and §1 gives methods on
   generic types. The typeck expression builder has no distinct node for it, so
   the checker recognises the shape here. A type expression is:
     - `HX_TYPE` (a type argument node),
     - a name that resolves to a type declaration (struct, enum, union, alias,
       primitive, type constructor or type parameter),
     - `HX_CALL` of such a name whose arguments are type expressions or
       compile-time constants (the leading type/const parameters). */

static bool type_def_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM:
        return true;
    default:
        return false;
    }
}

static bool const_expr(const HirExpr *a) {
    if (!a)
        return false;
    switch (a->kind) {
    case HX_INT: case HX_BOOL: case HX_CHAR:
        return true;
    case HX_DEF: case HX_QUAL:
        return a->def && a->def->kind == DK_CPARAM;
    default:
        return false;
    }
}

bool tc_is_type_expr(const HirExpr *a) {
    uint32_t i;

    if (!a)
        return false;
    if (a->kind == HX_TYPE)
        return true;
    if (a->kind == HX_CALL) {
        if (!a->a || (a->a->kind != HX_DEF && a->a->kind != HX_QUAL))
            return false;
        if (!a->a->def || !type_def_kind(a->a->def->kind))
            return false;
        for (i = 0; i < a->list.n; i++) {
            const HirExpr *arg = a->list.v[i];

            if (!arg)
                return false;
            if (!tc_is_type_expr(arg) && !const_expr(arg))
                return false;
        }
        return a->list.n > 0;
    }
    return (a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
           type_def_kind(a->def->kind);
}

static HirTy *hty_of_expr(Tc *tc, const HirExpr *a, int depth) {
    HirTy *ht;
    uint32_t i;

    if (!a || !tc || !tc->sema || depth > 32)
        return NULL;
    if (a->kind == HX_TYPE)
        return a->tyarg;
    if (a->kind == HX_CALL) {
        const HirExpr *head = a->a;

        if (!head || (head->kind != HX_DEF && head->kind != HX_QUAL) ||
            !head->def || !type_def_kind(head->def->kind) || !a->list.n)
            return NULL;
        ht = hty_new(tc->sema, HT_NAME, a->pos);
        if (!ht)
            return NULL;
        ht->def = head->def;
        ht->args.v = arena_alloc(tc->sema->arena, (size_t)a->list.n * sizeof *ht->args.v);
        for (i = 0; i < a->list.n; i++) {
            HirExpr *arg = a->list.v[i];
            HirTy *k;

            if (!arg)
                return NULL;
            if (tc_is_type_expr(arg)) {
                k = hty_of_expr(tc, arg, depth + 1);
                if (!k)
                    return NULL;
            } else if (const_expr(arg)) {
                k = hty_new(tc->sema, HT_VALUE, arg->pos);
                if (!k)
                    return NULL;
                k->expr = arg;
            } else {
                return NULL;
            }
            ht->args.v[ht->args.n++] = k;
        }
        return ht;
    }
    if ((a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
        type_def_kind(a->def->kind)) {
        ht = hty_new(tc->sema, HT_NAME, a->pos);
        if (ht)
            ht->def = a->def;
        return ht;
    }
    return NULL;
}

static void mark_err(Tc *tc, HirExpr *a) {
    uint32_t i;

    if (!a)
        return;
    if (a->kind == HX_CALL) {
        mark_err(tc, a->a);
        for (i = 0; i < a->list.n; i++)
            mark_err(tc, a->list.v[i]);
        if (!a->ty)
            a->ty = ty_err(tc->tctx);
        return;
    }
    if (!a->ty)
        a->ty = ty_err(tc->tctx);
}

const Type *tc_elab_type_expr(Tc *tc, HirExpr *e) {
    HirTy *ht;
    const Type *t;

    if (!tc || !e)
        return NULL;
    ht = hty_of_expr(tc, e, 0);
    if (!ht) {
        mark_err(tc, e);
        return ty_err(tc->tctx);
    }
    t = ty_elab(tc, ht, TYOF_LOCAL);
    /* Type syntax is not a value: every nested node still needs a type for
       the verifier, and the call node that stands for the application
       carries the elaborated type like a struct literal's head. */
    if (e->kind == HX_CALL) {
        uint32_t i;

        mark_err(tc, e->a);
        for (i = 0; i < e->list.n; i++)
            mark_err(tc, e->list.v[i]);
        e->ty = t ? t : ty_err(tc->tctx);
        if (e->a)
            e->a->ty = t ? t : ty_err(tc->tctx);
    } else {
        if (!e->ty)
            e->ty = t ? t : ty_err(tc->tctx);
    }
    return t ? t : ty_err(tc->tctx);
}
