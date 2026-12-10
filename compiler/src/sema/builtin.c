#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/closure.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"

/* M3c C11: the builtin call table and its dispatch.  A builtin is a bodiless
   prelude `pub fn` (core.sc), so its call reaches the ordinary function path.
   This file recognises the prelude declaration by name and checks the call
   itself.  The written forms are those of language.md §13.1: the type
   parameter is never passed for the value forms (`box(x)`, `swap(^a, ^b)`),
   while the type forms pass one (`box_zeroed(i32)`); the type is inferred
   from the value where the form has no type argument.

   Only typing lives here; code generation and run-time checks are other
   milestones.  A rule whose result the M3 layer cannot express reports E399
   "builtin not implemented yet" instead of inventing a type.  The unsafe
   builtins mark the call F2_NEEDS_UNSAFE for M5, as cast.c and borrow.c do.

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

static const Type *run_alloc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                             const Expect *ex);
static const Type *run_misc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                            const Expect *ex);

static BuiltinRule rules[BR_COUNT] = {
    [BR_BOX] = { 0, 1, k_value1, BR_BOX, run_alloc },
    [BR_BOX_ZEROED] = { 0, 1, k_type1, BR_BOX_ZEROED, run_alloc },
    [BR_TRY_BOX] = { 0, 1, k_value1, BR_TRY_BOX, run_alloc },
    [BR_TRY_BOX_ZEROED] = { 0, 1, k_type1, BR_TRY_BOX_ZEROED, run_alloc },
    [BR_FREE] = { 0, 1, k_value1, BR_FREE, run_alloc },
    [BR_DROP] = { 0, 1, k_value1, BR_DROP, run_alloc },
    [BR_UNBOX] = { 0, 1, k_value1, BR_UNBOX, run_alloc },
    [BR_SWAP] = { 0, 2, k_value2, BR_SWAP, run_misc },
    [BR_REPLACE] = { 0, 2, k_value2, BR_REPLACE, run_misc },
    [BR_TAKE] = { 0, 1, k_value1, BR_TAKE, run_misc },
    [BR_RAW_PTR] = { 0, 1, k_value1, BR_RAW_PTR, run_misc },
    [BR_VOLATILE_READ] = { 0, 1, k_value1, BR_VOLATILE_READ, run_misc },
    [BR_VOLATILE_WRITE] = { 0, 2, k_value2, BR_VOLATILE_WRITE, run_misc },
    [BR_TRAP] = { 0, 1, k_value1, BR_TRAP, run_misc },
    [BR_UNREACHABLE] = { 0, 0, NULL, BR_UNREACHABLE, run_misc },
    [BR_SLEEP] = { 0, 1, k_value1, BR_SLEEP, run_misc },
    [BR_CHECKPOINT] = { 0, 0, NULL, BR_CHECKPOINT, run_misc },
    [BR_GET_UNCHECKED] = { 0, 2, k_value2, BR_GET_UNCHECKED, run_misc },
    [BR_GET_UNCHECKED_MUT] = { 0, 2, k_value2, BR_GET_UNCHECKED_MUT, run_misc }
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

static HirExpr *arg_at(HirExpr *call, uint32_t i) {
    return (call && i < call->list.n) ? call->list.v[i] : NULL;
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

static const Type *check_val(Tc *tc, HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    return a ? check_expr(tc, a, NULL) : NULL;
}

static const Type *coerce_val(Tc *tc, HirExpr *call, uint32_t i,
                              const Type *want) {
    HirExpr *a = arg_at(call, i);

    return a ? tc_coerce(tc, a, want) : NULL;
}


static const Type *type_arg(HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    if (!a || !is_type_expr(a) || !a->ty || has_err(a->ty))
        return NULL;
    return a->ty;
}

static bool is_place(const HirExpr *e) {
    switch (e->kind) {
    case HX_LOCAL: case HX_QUAL: case HX_DEF: case HX_MEMBER: case HX_INDEX:
    case HX_DEREF: case HK_INDEX_BI: case HK_DEREF_BI: case HK_FIELD_TUPLE:
        return true;
    default:
        return false;
    }
}

static const Type *fail(Tc *tc, HirExpr *call, const BuiltinRule *r,
                        const char *what) {
    call->ty = ty_err(tc->tctx);
    return tc_err(tc, call->pos, E_300, "builtin '%s' expects %s",
                  rule_names[r->rule], what);
}

static const Type *rule_err(Tc *tc, HirExpr *call, const BuiltinRule *r) {
    return tc_err(tc, call->pos, E_399, "builtin '%s' is not implemented yet",
                  rule_names[r->rule]);
}

static const Type *mk_option(Tc *tc, const Type *t) {
    const Type *args[1];

    if (!tc->wk || !tc->wk->option)
        return NULL;
    args[0] = t;
    return ty_adt(tc->tctx, tc->wk->option, args, 1, NULL, 0, NULL, 0);
}

static const Type *mk_result(Tc *tc, const Type *a, const Type *b) {
    const Type *args[2];

    if (!tc->wk || !tc->wk->result)
        return NULL;
    args[0] = a;
    args[1] = b;
    return ty_adt(tc->tctx, tc->wk->result, args, 2, NULL, 0, NULL, 0);
}

static const Type *mk_cancelled_result(Tc *tc) {
    HirDef *can = wk_get(tc->sema, WK_CANCELLED);
    const Type *ct;

    if (!can)
        return NULL;
    ct = ty_adt(tc->tctx, can, NULL, 0, NULL, 0, NULL, 0);
    if (!ct)
        return NULL;
    return mk_result(tc, ty_prim(tc->tctx, P_VOID), ct);
}

static const Type *run_alloc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                             const Expect *ex) {
    TyCtx *tt = tc->tctx;
    const Type *v, *T;

    (void)ex;
    switch (rule->rule) {
    case BR_BOX:
        v = check_val(tc, call, 0);
        if (!v || has_err(v))
            return ty_err(tt);
        return ty_own(tt, v);
    case BR_BOX_ZEROED:
        T = type_arg(call, 0);
        return T ? ty_own(tt, T) : ty_err(tt);
    case BR_TRY_BOX: {
        const Type *r;

        v = check_val(tc, call, 0);
        if (!v || has_err(v))
            return ty_err(tt);
        r = mk_result(tc, ty_own(tt, v), v);
        return r ? r : rule_err(tc, call, rule);
    }
    case BR_TRY_BOX_ZEROED: {
        const Type *r;

        T = type_arg(call, 0);
        if (!T)
            return ty_err(tt);
        r = mk_option(tc, ty_own(tt, T));
        return r ? r : rule_err(tc, call, rule);
    }
    case BR_FREE:
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_OWN)
            return fail(tc, call, rule, "an own(T) pointer");
        return ty_prim(tt, P_VOID);
    case BR_DROP:
        v = check_val(tc, call, 0);
        if (!v || has_err(v))
            return ty_err(tt);
        return ty_prim(tt, P_VOID);
    case BR_UNBOX:
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_OWN)
            return fail(tc, call, rule, "an own(T) pointer");
        call->flags2 |= F2_NEEDS_UNSAFE;
        return v->elem;
    default:
        return rule_err(tc, call, rule);
    }
}

static const Type *run_misc(Tc *tc, const BuiltinRule *rule, HirExpr *call,
                            const Expect *ex) {
    TyCtx *tt = tc->tctx;
    const Type *v, *T;

    (void)ex;
    switch (rule->rule) {
    case BR_TRAP:
        if (has_err(coerce_val(tc, call, 0, ty_str(tt, region_static(tt)))))
            return ty_err(tt);
        return ty_prim(tt, P_VOID);
    case BR_UNREACHABLE:
        return ty_prim(tt, P_VOID);
    case BR_SLEEP:
        if (has_err(coerce_val(tc, call, 0, ty_prim(tt, P_U64))))
            return ty_err(tt);
        T = mk_cancelled_result(tc);
        return T ? T : rule_err(tc, call, rule);
    case BR_CHECKPOINT:
        T = mk_cancelled_result(tc);
        return T ? T : rule_err(tc, call, rule);
    case BR_SWAP: {
        const Region *rg;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_MUT)
            return fail(tc, call, rule, "two exclusive borrows");
        T = v->elem;
        rg = v->rg;
        if (has_err(coerce_val(tc, call, 1, ty_mut(tt, rg, T))))
            return ty_err(tt);
        return ty_prim(tt, P_VOID);
    }
    case BR_REPLACE:
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_MUT)
            return fail(tc, call, rule, "an exclusive borrow");
        T = v->elem;
        if (has_err(coerce_val(tc, call, 1, T)))
            return ty_err(tt);
        return T;
    case BR_TAKE: {
        const Type *o;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_MUT)
            return fail(tc, call, rule, "an exclusive borrow of an Option");
        o = ty_prune(v->elem);
        if (!o || o->kind != TY_ADT || !tc->wk || o->decl != tc->wk->option)
            return fail(tc, call, rule, "an exclusive borrow of an Option");
        return o;
    }
    case BR_RAW_PTR: {
        const Type *rt;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind == TY_SLICE || v->kind == TY_SLICE_MUT)
            rt = ty_ptr(tt, v->elem);
        else if (v->kind == TY_ARRAY) {
            if (!is_place(arg_at(call, 0))) {
                call->ty = ty_err(tt);
                return tc_err(tc, call->pos, E_306,
                              "raw_ptr of an array requires a place");
            }
            rt = ty_ptr(tt, v->elem);
        } else if (v->kind == TY_STR)
            rt = ty_ptr(tt, ty_prim(tt, P_U8));
        else
            return fail(tc, call, rule, "a slice, array or str");
        call->flags2 |= F2_NEEDS_UNSAFE;
        return rt;
    }
    case BR_VOLATILE_READ:
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_PTR)
            return fail(tc, call, rule, "a ptr(T)");
        call->flags2 |= F2_NEEDS_UNSAFE;
        return v->elem;
    case BR_VOLATILE_WRITE:
        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind != TY_PTR)
            return fail(tc, call, rule, "a ptr(T)");
        T = v->elem;
        if (has_err(coerce_val(tc, call, 1, T)))
            return ty_err(tt);
        call->flags2 |= F2_NEEDS_UNSAFE;
        return ty_prim(tt, P_VOID);
    case BR_GET_UNCHECKED: {
        const Type *rt = NULL;
        const Region *rg = NULL;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind == TY_REF) {
            const Type *u = ty_prune(v->elem);

            if (u && (u->kind == TY_ARRAY || u->kind == TY_SLICE)) {
                T = u->elem;
                rg = v->rg;
                rt = ty_ref(tt, rg, T);
            }
        } else if (v->kind == TY_SLICE) {
            T = v->elem;
            rg = v->rg;
            rt = ty_ref(tt, rg, T);
        }
        if (!rt)
            return fail(tc, call, rule, "a ref to an array or slice");
        if (has_err(coerce_val(tc, call, 1, ty_prim(tt, P_USIZE))))
            return ty_err(tt);
        call->flags2 |= F2_NEEDS_UNSAFE;
        return rt;
    }
    case BR_GET_UNCHECKED_MUT: {
        const Type *rt = NULL;
        const Region *rg = NULL;

        v = ty_prune(check_val(tc, call, 0));
        if (!v || has_err(v))
            return ty_err(tt);
        if (v->kind == TY_MUT) {
            const Type *u = ty_prune(v->elem);

            if (u && (u->kind == TY_ARRAY || u->kind == TY_SLICE_MUT)) {
                T = u->elem;
                rg = v->rg;
                rt = ty_mut(tt, rg, T);
            }
        } else if (v->kind == TY_SLICE_MUT) {
            T = v->elem;
            rg = v->rg;
            rt = ty_mut(tt, rg, T);
        }
        if (!rt)
            return fail(tc, call, rule, "a mut to an array or slice_mut");
        if (has_err(coerce_val(tc, call, 1, ty_prim(tt, P_USIZE))))
            return ty_err(tt);
        call->flags2 |= F2_NEEDS_UNSAFE;
        return rt;
    }
    default:
        return rule_err(tc, call, rule);
    }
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
