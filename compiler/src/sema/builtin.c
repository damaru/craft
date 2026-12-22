#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/closure.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"

/* M3c C11: the builtin call table and its dispatch.  A builtin is a bodiless
   prelude `pub fn` (core.craft), so its call reaches the ordinary function path.
   This file recognises the prelude declaration by name and checks the call
   itself.  The written forms are those of language.md §13.1: the type
   parameter is never passed for the value forms (`box(x)`, `swap(^a, ^b)`),
   while the type forms pass one (`box_zeroed(i32)`); the type is inferred
   from the value where the form has no type argument.

   Only typing lives here; code generation and run-time checks are other
   milestones.  A rule whose result the M3 layer cannot express reports E399
   "builtin not implemented yet" instead of inventing a type.  The unsafe
   builtins mark the call F2_NEEDS_UNSAFE, the operation record check_expr's
   one gate turns into E400 outside an `unsafe` block (ISS-200).

   C12-C14 own the per-group files; this table remains the single mapping from
   a name to its rule id and argument kinds. */

/* The table cannot hold runtime Syms, and the lookup takes only a Sym, so the
   names are interned once through the unit's interner.  tc_new publishes that
   interner as tc_vec_interner for vec_method_lookup; reuse it rather than add
   a second publication path to tc.c. */
extern Interner *tc_vec_interner;

enum {
    BR_BOX, BR_BOX_ZEROED, BR_TRY_BOX, BR_TRY_BOX_ZEROED,
    BR_FREE, BR_DROP, BR_UNBOX,
    BR_SWAP, BR_REPLACE, BR_TAKE, BR_RAW_PTR,
    BR_VOLATILE_READ, BR_VOLATILE_WRITE,
    BR_TRAP, BR_UNREACHABLE, BR_SLEEP, BR_CHECKPOINT,
    BR_GET_UNCHECKED, BR_GET_UNCHECKED_MUT,
    BR_COUNT
};

static const char *const rule_names[BR_COUNT] = {
    "box", "box_zeroed", "try_box", "try_box_zeroed",
    "free", "drop", "unbox",
    "swap", "replace", "take", "raw_ptr",
    "volatile_read", "volatile_write",
    "trap", "unreachable", "sleep", "checkpoint",
    "get_unchecked", "get_unchecked_mut"
};

static const BuiltinArg k_value1[] = { BA_VALUE };
static const BuiltinArg k_value2[] = { BA_VALUE, BA_VALUE };
static const BuiltinArg k_type1[] = { BA_TYPE };

static BuiltinRule rules[BR_COUNT] = {
    [BR_BOX] = { 0, 1, k_value1, BR_BOX, builtin_alloc },
    [BR_BOX_ZEROED] = { 0, 1, k_type1, BR_BOX_ZEROED, builtin_alloc },
    [BR_TRY_BOX] = { 0, 1, k_value1, BR_TRY_BOX, builtin_alloc },
    [BR_TRY_BOX_ZEROED] = { 0, 1, k_type1, BR_TRY_BOX_ZEROED, builtin_alloc },
    [BR_FREE] = { 0, 1, k_value1, BR_FREE, builtin_alloc },
    [BR_DROP] = { 0, 1, k_value1, BR_DROP, builtin_alloc },
    [BR_UNBOX] = { 0, 1, k_value1, BR_UNBOX, builtin_alloc },
    [BR_SWAP] = { 0, 2, k_value2, BR_SWAP, builtin_misc },
    [BR_REPLACE] = { 0, 2, k_value2, BR_REPLACE, builtin_misc },
    [BR_TAKE] = { 0, 1, k_value1, BR_TAKE, builtin_misc },
    [BR_RAW_PTR] = { 0, 1, k_value1, BR_RAW_PTR, builtin_misc },
    [BR_VOLATILE_READ] = { 0, 1, k_value1, BR_VOLATILE_READ, builtin_misc },
    [BR_VOLATILE_WRITE] = { 0, 2, k_value2, BR_VOLATILE_WRITE, builtin_misc },
    [BR_TRAP] = { 0, 1, k_value1, BR_TRAP, builtin_misc },
    [BR_UNREACHABLE] = { 0, 0, NULL, BR_UNREACHABLE, builtin_misc },
    [BR_SLEEP] = { 0, 1, k_value1, BR_SLEEP, builtin_misc },
    [BR_CHECKPOINT] = { 0, 0, NULL, BR_CHECKPOINT, builtin_misc },
    [BR_GET_UNCHECKED] = { 0, 2, k_value2, BR_GET_UNCHECKED, builtin_misc },
    [BR_GET_UNCHECKED_MUT] = { 0, 2, k_value2, BR_GET_UNCHECKED_MUT, builtin_misc }
};

static bool named;
static Interner *names_of;

static bool ensure_named(void) {
    Interner *names = tc_vec_interner;

    if (named && names == names_of)
        return true;
    if (!names)
        return false;
    for (uint32_t i = 0; i < BR_COUNT; i++)
        rules[i].name = intern(names, rule_names[i], strlen(rule_names[i]));
    names_of = names;
    named = true;
    return true;
}

const BuiltinRule *builtin_lookup(Sym name) {
    if (!name || !ensure_named())
        return NULL;
    for (uint32_t i = 0; i < BR_COUNT; i++)
        if (rules[i].name == name)
            return &rules[i];
    return NULL;
}

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

/* A declaration that names a type rather than a value. */
static bool type_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM: case DK_REQ:
        return true;
    default:
        return false;
    }
}

static bool is_type_expr(const HirExpr *a) {
    if (!a)
        return false;
    if (a->kind == HX_TYPE)
        return true;
    return (a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
           type_kind(a->def->kind);
}

/* One type argument: HX_TYPE carries a HirTy already; a type written as an
   expression path is a HX_DEF naming the declaration, rebuilt as HT_NAME. */
static const Type *elab_type_arg(Tc *tc, HirExpr *a) {
    HirTy *ht;

    if (!a)
        return NULL;
    if (a->kind == HX_TYPE)
        return a->tyarg ? ty_elab(tc, a->tyarg, TYOF_LOCAL) : NULL;
    if (a->kind != HX_DEF && a->kind != HX_QUAL)
        return NULL;
    if (!a->def || !type_kind(a->def->kind))
        return NULL;
    ht = hty_new(tc->sema, HT_NAME, a->pos);
    if (!ht)
        return NULL;
    ht->def = a->def;
    return ty_elab(tc, ht, TYOF_LOCAL);
}

/* Type every argument on an error path so the verifier has nothing untyped to
   trip over; a type argument is elaborated, everything else checked. */
static void type_all(Tc *tc, HirExpr *call) {
    for (uint32_t i = 0; i < call->list.n; i++) {
        HirExpr *a = call->list.v[i];

        if (!a)
            continue;
        if (is_type_expr(a)) {
            a->ty = elab_type_arg(tc, a);
            if (!a->ty)
                a->ty = ty_err(tc->tctx);
        } else {
            (void)check_expr(tc, a, NULL);
        }
    }
}

/* A rule can fail before it reaches a later argument; fill only what is still
   untyped so the verifier does not abort on an error path. */
static void type_missing(Tc *tc, HirExpr *call) {
    for (uint32_t i = 0; i < call->list.n; i++) {
        HirExpr *a = call->list.v[i];

        if (!a || a->ty)
            continue;
        if (is_type_expr(a)) {
            a->ty = elab_type_arg(tc, a);
            if (!a->ty)
                a->ty = ty_err(tc->tctx);
        } else {
            (void)check_expr(tc, a, NULL);
        }
    }
}


const Type *check_builtin_call(Tc *tc, HirExpr *e, const Expect *ex) {
    const BuiltinRule *r;
    bool bad = false;

    if (!tc || !e)
        return NULL;
    if (!e->a || !e->a->def) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "builtin call without a declaration");
    }
    r = builtin_lookup(e->a->def->name);
    if (!r) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "call is not a known builtin");
    }

    if (e->list.n != r->nargs) {
        e->ty = ty_err(tc->tctx);
        type_all(tc, e);
        return tc_err(tc, e->pos, E_300,
                      "builtin '%s' expects %u argument%s, found %u",
                      rule_names[r->rule], (unsigned)r->nargs,
                      r->nargs == 1 ? "" : "s", (unsigned)e->list.n);
    }

    for (uint32_t i = 0; i < e->list.n; i++) {
        HirExpr *a = e->list.v[i];
        BuiltinArg k = r->argk ? r->argk[i] : BA_ANY;

        if (!a) {
            bad = true;
            continue;
        }
        if (k == BA_TYPE) {
            if (!is_type_expr(a)) {
                a->ty = ty_err(tc->tctx);
                (void)tc_err(tc, a->pos, E_308,
                             "builtin '%s' expects a type as argument %u",
                             rule_names[r->rule], (unsigned)i + 1);
                bad = true;
            } else {
                a->ty = elab_type_arg(tc, a);
                if (!a->ty || has_err(a->ty)) {
                    if (!a->ty)
                        a->ty = ty_err(tc->tctx);
                    bad = true;
                }
            }
        } else if (k == BA_VALUE) {
            if (is_type_expr(a)) {
                a->ty = ty_err(tc->tctx);
                (void)tc_err(tc, a->pos, E_308,
                             "builtin '%s' expects a value as argument %u",
                             rule_names[r->rule], (unsigned)i + 1);
                bad = true;
            }
        } else if (is_type_expr(a)) {
            a->ty = elab_type_arg(tc, a);
            if (!a->ty)
                a->ty = ty_err(tc->tctx);
        } else {
            (void)check_expr(tc, a, NULL);
        }
    }
    if (bad) {
        type_all(tc, e);
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    e->ty = r->fn(tc, r, e, ex);
    if (!e->ty)
        e->ty = ty_err(tc->tctx);
    if (has_err(e->ty))
        type_missing(tc, e);
    return e->ty;
}
