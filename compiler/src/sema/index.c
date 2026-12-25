#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "syntax/ast.h"

/* typeck D06: `x[k]` in value, shared-place and exclusive-place context
   (language.md §4.3, §7.1, Q106, Q139).

  A built-in array, slice, str or raw-pointer index is typed here and
  rewritten to HK_INDEX_BI with its key; a constant out-of-range array key is
  E300. Raw-pointer indexing (language.md §7.2) is the built-in
  form `p[i]` = `*(p + i)`: it requires `unsafe` (E400 outside one), has no
  bounds check, rejects `ptr(void)` and function-pointer pointees (E300), and
  a `ptr(const(T))` base is read-only (E003 on write). Any other base type is
  resolved through the prelude requirements Index, IndexRef, IndexMut and
  IndexSet with the implementation host; the host answers NOMATCH for the
  level-0 requirements until D13 installs the full table, so that path only
  types and leaves the node in place.

  An array or slice base behind a shared borrow, and str, are read-only: an
  exclusive-place index or an assignment target through one is E003. The
  assignment-target flag selects IndexSet (and stops the copy fallback) but
  changes nothing for the built-in forms, where exclusive context already
  names the element place. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static const Type *set_err(Tc *tc, HirExpr *e, const Type *t) {
    e->ty = (t && has_err(t)) ? t : ty_err(tc->tctx);
    return e->ty;
}

static bool int_like(const Type *t) {
    t = ty_prune(t);
    return ty_is_int(t) ||
           (t && t->kind == TY_VAR && t->var && t->var->vk == VK_INT);
}

/* An abstract key type: `Integer(K)` must hold as a constraint of the body
   (language §7.1, §4.3: an array takes a key of any integer type, generics.md
   §4: `Integer` is a protocol, so a generic key carries it in `where`).
   The implementation host answers from the body's environment. */
static bool key_integer(Tc *tc, const Type *k) {
    const void *req = tc && tc->wk ? tc->wk->req_integer : NULL;
    const Type *args[1];

    if (!req || !k || k->kind != TY_PARAM)
        return false;
    args[0] = k;
    return tc_sat_query(tc, req, args, 1, NULL, NULL) == SAT_MATCH;
}

/* The key of an index accepts any integer type; a literal still an integer
   variable counts, because defaulting settles it after the body. */
static const Type *bad_key(Tc *tc, HirExpr *e, const Type *k) {
    char ks[192];

    ty_str_buf(tc->tctx, k, ks, sizeof ks);
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_300,
                  "index has type '%s', which is not an integer type", ks);
}

/* ---- compile-time bounds ---- */

/* Only forms that cannot diagnose when evaluated are handed to the CT hook: a
   literal, its negation, or an arithmetic expression over them and over
   `const` items. A run-time value fails the syntactic test and is never
   evaluated (ct_eval_u64 reports E511 for it). */
static bool const_form(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT:
    case HX_CHAR:
    case HX_DURATION:
        return true;
    case HX_DEF:
    case HX_QUAL:
    case HX_LOCAL:
        return e->def && e->def->kind == DK_CONST;
    case HX_UNARY:
        return e->op == UN_NEG && const_form(e->a);
    case HX_BINARY:
        return const_form(e->a) && const_form(e->b);
    default:
        return false;
    }
}

static bool const_key(Tc *tc, const HirExpr *e, uint64_t *v) {
    if (!tc->ct || !tc->ct->eval_u64 || !const_form(e))
        return false;
    return tc->ct->eval_u64(tc->ct->self, e, v);
}

static const Type *check_bounds(Tc *tc, HirExpr *e, const ConstTerm *len) {
    uint64_t v;

    if (!len || len->k != CONST_VAL)
        return NULL;
    if (len->val == 0) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300, "cannot index a zero-length array");
    }
    if (!const_key(tc, e->b, &v))
        return NULL;
    if (v >= len->val) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300,
                      "constant index %llu is out of range for an array of "
                      "length %llu", (unsigned long long)v,
                      (unsigned long long)len->val);
    }
    return NULL;
}

/* ---- built-in array, slice, str and raw pointer ---- */

typedef struct IdxBase {
    IndexBase base;
    const Type *elem;
    const ConstTerm *len;
    const Type *ptr;                /* IB_PTR: the pointer type indexed */
    bool ro;                        /* shared view or const pointee: no write */
} IdxBase;

/* A pointee type of known size (§7.3): `ptr(void)` and a pointer to a function
   type are rejected (E300); `const(T)` is peeled first. */
static bool ptr_pointee_sized(const Type *ptr) {
    const Type *el = ptr ? ty_prune(ptr->elem) : NULL;

    if (el && el->kind == TY_CONST)
        el = ty_prune(el->elem);
    if (!el)
        return false;
    if (el->kind == TY_FN)
        return false;
    return !(el->kind == TY_PRIM && el->prim == P_VOID);
}

static bool builtin_base(Tc *tc, const Type *t, IdxBase *b) {
    const Type *u;

    if (!t)
        return false;
    switch (t->kind) {
    case TY_ARRAY:
        b->base = IB_ARRAY;
        b->elem = t->elem;
        b->len = t->len;
        b->ro = false;
        return true;
    case TY_SLICE:
        b->base = IB_SLICE;
        b->elem = t->elem;
        b->len = NULL;
        b->ro = true;
        return true;
    case TY_SLICE_MUT:
        b->base = IB_SLICE;
        b->elem = t->elem;
        b->len = NULL;
        b->ro = false;
        return true;
    case TY_STR:
        b->base = IB_STR;
        b->elem = ty_prim(tc->tctx, P_U8);
        b->len = NULL;
        b->ro = true;
        return true;
    case TY_PTR: {
        const Type *el = ty_prune(t->elem);

        b->base = IB_PTR;
        b->ptr = t;
        b->len = NULL;
        if (el && el->kind == TY_CONST) {
            b->ro = true;
            b->elem = ty_prune(el->elem);
        } else {
            b->ro = false;
            b->elem = el;
        }
        return true;
    }
    case TY_REF:
        u = ty_prune(t->elem);
        if (!builtin_base(tc, u, b))
            return false;
        b->ro = true;
        return true;
    case TY_MUT:
        return builtin_base(tc, ty_prune(t->elem), b);
    case TY_OWN:
    case TY_GC:
        return builtin_base(tc, ty_prune(t->elem), b);
    default:
        return false;
    }
}

static HirCore *core_new(Tc *tc, HirExpr *e, uint32_t kind) {
    HirCore *c = arena_alloc(tc->sema->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->kind = kind;
    e->ext = c;
    return c;
}

static const Type *builtin_index(Tc *tc, HirExpr *e, const IdxBase *b,
                                 PlaceCx cx, bool assign_target) {
    HirCore *c;

    if (b->base == IB_PTR) {
        if (!ptr_pointee_sized(b->ptr)) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_300,
                          "pointer indexing requires a pointee type of known "
                          "size");
        }
        e->flags2 |= (uint32_t)F2_NEEDS_UNSAFE;
        if (!tc->in_unsafe && !tc->no_effect) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_400,
                          "indexing a raw pointer requires `unsafe` "
                          "(`p[i]` is `*(p + i)`)");
        }
    }
    if (b->ro && (assign_target || cx == CX_EXCL)) {
        e->ty = ty_err(tc->tctx);
        if (b->base == IB_STR)
            return tc_err(tc, e->pos, E_003,
                          "cannot write an element of a str");
        if (b->base == IB_PTR)
            return tc_err(tc, e->pos, E_003,
                          "cannot write through a 'ptr(const(T))'");
        return tc_err(tc, e->pos, E_003,
                      "cannot write through a shared reference");
    }
    if (b->base == IB_ARRAY) {
        const Type *bad = check_bounds(tc, e, b->len);

        if (bad)
            return bad;
    }
    e->kind = HK_INDEX_BI;
    e->ty = b->elem;
    c = core_new(tc, e, HK_INDEX_BI);
    c->u.index.base = b->base;
    c->u.index.bounds_check = b->base != IB_PTR;
    c->u.index.key = e->b;
    return e->ty;
}

/* ---- user Index/IndexRef/IndexMut/IndexSet ---- */

static const Region *base_region(Tc *tc, const Type *t) {
    t = ty_prune(t);
    if (t && (t->kind == TY_REF || t->kind == TY_MUT) && t->rg)
        return t->rg;
    return region_elided(tc->tctx);
}

/* Ask the implementation host for one of the four indexing requirements. The
   element type V is a fresh variable the host may bind; without a full host
   (the level-0 one answers NOMATCH) this reports no match. out_k receives
   the matched key type from the implementation tuple. */
static bool sat_index(Tc *tc, const void *req, const Type *T, const Type *key,
                      const Type **out_v, const Type **out_k) {
    const Type *args[3];
    const Type *const *out = NULL;
    const void *sat = NULL;
    SatResult r;

    if (out_k)
        *out_k = NULL;
    if (!req || !tc->sat || !tc->sat->query)
        return false;
    args[0] = T;
    args[1] = key;
    args[2] = ty_var(tc->tctx, VK_GENERAL, (Pos){ 0, 0 }, false);
    r = tc->sat->query(tc->sat->self, tc->tctx, req, args, 3, &out, &sat);
    if (r != SAT_MATCH)
        return false;
    *out_v = ty_prune(out && out[2] ? out[2] : args[2]);
    if (out_k && out && out[1])
        *out_k = ty_prune(out[1]);
    return true;
}

/* An unresolved integer literal key (a VK_INT variable, e.g. `v[1]`) is
   accepted against the implementation's key type, which the host reports in
   the matched tuple. Commit the literal's type to the matched key type so
   later HIR/SIR lowering constructs `Index(T, K, V)` with K = usize rather
   than the defaulted literal type i32. */
static void bind_index_key(HirExpr *e, const Type *key, const Type *matched) {
    if (!e || !e->b || !key || key->kind != TY_VAR || !matched)
        return;
    matched = ty_prune(matched);
    if (matched && matched->kind != TY_VAR && matched->kind != TY_ERR)
        e->b->ty = matched;
}

static const Type *no_index(Tc *tc, HirExpr *e, const Type *T, const Type *key,
                            const char *req) {
    char ts[192], ks[192];

    ty_str_buf(tc->tctx, T, ts, sizeof ts);
    ty_str_buf(tc->tctx, key, ks, sizeof ks);
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_505,
                  "type '%s' does not implement '%s' for key type '%s'",
                  ts, req, ks);
}

static const Type *user_index(Tc *tc, HirExpr *e, const Type *base,
                              const Type *key, PlaceCx cx,
                              bool assign_target) {
    const Type *T = ty_prune(base), *V = NULL, *mk = NULL;
    const Region *rg = base_region(tc, base);
    bool ro = false;

    if (T && T->kind == TY_REF) {
        ro = true;
        T = ty_prune(T->elem);
    } else if (T && (T->kind == TY_MUT || T->kind == TY_OWN ||
                     T->kind == TY_GC)) {
        T = ty_prune(T->elem);
    }
    if (!T || has_err(T))
        return set_err(tc, e, T);
    if (ro && (assign_target || cx == CX_EXCL)) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_003,
                      "cannot write through a shared reference");
    }

    if (assign_target) {
        if (sat_index(tc, tc->wk ? tc->wk->req_index_set : NULL, T, key, &V, &mk)) {
            bind_index_key(e, key, mk);
            return e->ty = V;
        }
        if (sat_index(tc, tc->wk ? tc->wk->req_index_mut : NULL, T, key, &V, &mk)) {
            bind_index_key(e, key, mk);
            return e->ty = V;
        }
        return no_index(tc, e, T, key, "IndexSet");
    }
    if (cx == CX_EXCL) {
        if (sat_index(tc, tc->wk ? tc->wk->req_index_mut : NULL, T, key, &V, &mk)) {
            bind_index_key(e, key, mk);
            return e->ty = ty_mut(tc->tctx, rg, V);
        }
        return no_index(tc, e, T, key, "IndexMut");
    }
    if (cx == CX_SHARED) {
        if (sat_index(tc, tc->wk ? tc->wk->req_index_ref : NULL, T, key, &V, &mk)) {
            bind_index_key(e, key, mk);
            return e->ty = ty_ref(tc->tctx, rg, V);
        }
        /* Reads may fall back to Index when the element is Copy; a write
           never does, and assign_target returned above. */
        if (sat_index(tc, tc->wk ? tc->wk->req_index : NULL, T, key, &V, &mk) &&
            V && ty_is_copy(tc->tctx, V)) {
            bind_index_key(e, key, mk);
            return e->ty = V;
        }
        return no_index(tc, e, T, key, "IndexRef");
    }
    if (sat_index(tc, tc->wk ? tc->wk->req_index : NULL, T, key, &V, &mk)) {
        bind_index_key(e, key, mk);
        return e->ty = V;
    }
    return no_index(tc, e, T, key, "Index");
}

/* ---- entry points ---- */

const Type *index_check(Tc *tc, HirExpr *e, const Expect *ex,
                        bool assign_target) {
    const Type *base, *key, *r;
    IdxBase ib;
    PlaceCx cx;

    if (!tc || !e)
        return NULL;
    if (!e->a || !e->b) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399,
                      "index expression without a base and a key");
    }

    cx = assign_target ? CX_EXCL : (ex ? ex->cx : CX_VALUE);
    {
        Expect sub;

        sub.ty = NULL;
        /* A base that is itself an index expression is read as a place, like
           a field base in strukt.c: shared context selects IndexRef for an
           enclosing index read, exclusive context keeps IndexMut. */
        if (cx != CX_EXCL && e->a &&
            (e->a->kind == HX_INDEX || e->a->kind == HK_INDEX_BI))
            sub.cx = CX_SHARED;
        else
            sub.cx = cx;
        base = ty_prune(check_expr(tc, e->a, &sub));
    }
    key = ty_prune(check_expr(tc, e->b, NULL));
    if (!base || has_err(base))
        return set_err(tc, e, base);
    if (!key || has_err(key))
        return set_err(tc, e, key);

    if (tc->dyn && tc->dyn->index) {
        r = tc->dyn->index(tc->dyn->self, tc, e, base, key,
                           assign_target ? 1 : 0);
        if (r)
            return e->ty = r;
    }

    if (builtin_base(tc, base, &ib)) {
        if (!int_like(key) && !key_integer(tc, ty_prune(key)))
            return bad_key(tc, e, key);
        return builtin_index(tc, e, &ib, cx, assign_target);
    }

    r = tc_param_route(tc, e, PU_INDEX, base);
    if (r)
        return e->ty = r;

    if (base->kind == TY_VAR) {
        /* Still an inference variable: leave the element open. */
        return e->ty = ty_var(tc->tctx, VK_GENERAL, e->pos, false);
    }
    return user_index(tc, e, base, key, cx, assign_target);
}

const Type *check_index(Tc *tc, HirExpr *e, const Expect *ex) {
    return index_check(tc, e, ex, false);
}
