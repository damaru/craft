#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "ct/ct.h"
#include "sema/hir_core.h"
#include "sema/traits.h"
#include "syntax/ast.h"

/* M3b B46: vector and mask typing (Q202, Requirement 52).  A vector is
   vec(T, N) with the lane type in `elem` and the lane count in `len`; a mask
   has the count only.  Operators are lane-wise, comparisons give mask(N), and
   a shift may take a lane scalar on the right. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static bool is_vec(const Type *t) {
    return t && t->kind == TY_VEC;
}

static bool is_mask(const Type *t) {
    return t && t->kind == TY_MASK;
}

static bool lane_int(const Type *t) {
    return t && t->kind == TY_PRIM && ty_is_int(t);
}

static bool lane_float(const Type *t) {
    return t && t->kind == TY_PRIM && ty_is_float(t);
}

static bool lane_numeric(const Type *t) {
    return lane_int(t) || lane_float(t);
}

static const char *bin_name(uint32_t op) {
    switch (op) {
    case BIN_ADD: return "+";
    case BIN_SUB: return "-";
    case BIN_MUL: return "*";
    case BIN_DIV: return "/";
    case BIN_REM: return "%";
    case BIN_SHL: return "<<";
    case BIN_SHR: return ">>";
    case BIN_BITAND: return "&";
    case BIN_BITXOR: return "^";
    case BIN_BITOR: return "|";
    case BIN_LT: return "<";
    case BIN_LE: return "<=";
    case BIN_GT: return ">";
    case BIN_GE: return ">=";
    case BIN_EQ: return "==";
    case BIN_NE: return "!=";
    case BIN_LAND: return "&&";
    case BIN_LOR: return "||";
    default: return "?";
    }
}

static const char *un_name(uint32_t op) {
    switch (op) {
    case UN_NEG: return "-";
    case UN_NOT: return "!";
    case UN_BITNOT: return "~";
    default: return "?";
    }
}

static const Type *bad_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    char ls[160], rs[160];

    ty_str_buf(tc->tctx, l, ls, sizeof ls);
    ty_str_buf(tc->tctx, r, rs, sizeof rs);
    return tc_err(tc, e->pos, E_300,
                  "operator '%s' is not defined for '%s' and '%s'",
                  bin_name(e->op), ls, rs);
}

static const Type *bad_un(Tc *tc, HirExpr *e, const Type *x) {
    char xs[160];

    ty_str_buf(tc->tctx, x, xs, sizeof xs);
    return tc_err(tc, e->pos, E_300,
                  "unary operator '%s' is not defined for '%s'",
                  un_name(e->op), xs);
}

static bool is_shift(uint32_t op) {
    return op == BIN_SHL || op == BIN_SHR;
}

static bool is_cmp(uint32_t op) {
    switch (op) {
    case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE: case BIN_EQ: case BIN_NE:
        return true;
    default:
        return false;
    }
}

/* Arithmetic and bitwise masks over a lane type.  Division is the only
   arithmetic operator shared by integer and float lanes; `%` and the bitwise
   operators need integer lanes. */
static bool lane_ok(uint32_t op, const Type *lane) {
    switch (op) {
    case BIN_ADD: case BIN_SUB: case BIN_MUL: case BIN_DIV:
        return lane_numeric(lane);
    case BIN_REM:
    case BIN_BITAND: case BIN_BITXOR: case BIN_BITOR:
        return lane_int(lane);
    default:
        return false;
    }
}

static const Type *vec_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    if (l != r)
        return bad_bin(tc, e, l, r);
    if (is_cmp(e->op))
        return ty_mask(tc->tctx, l->len);
    if (is_shift(e->op))
        return lane_int(l->elem) ? l : bad_bin(tc, e, l, r);
    if (!lane_ok(e->op, l->elem))
        return bad_bin(tc, e, l, r);
    return l;
}

static const Type *mask_bin(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    if (l != r)
        return bad_bin(tc, e, l, r);
    switch (e->op) {
    case BIN_BITAND: case BIN_BITXOR: case BIN_BITOR:
    case BIN_LAND: case BIN_LOR:
    case BIN_EQ: case BIN_NE:
        return l;
    default:
        return bad_bin(tc, e, l, r);
    }
}

const Type *tc_vec_binop(Tc *tc, HirExpr *e, const Type *l, const Type *r) {
    const Type *lt, *rt;

    if (!tc || !e)
        return NULL;
    lt = ty_prune(l);
    rt = ty_prune(r);
    if (!lt || !rt)
        return tc_err(tc, e->pos, E_399, "vector operand without a type");
    if (has_err(lt))
        return lt;
    if (has_err(rt))
        return rt;
    if (is_vec(lt)) {
        if (is_vec(rt))
            return vec_bin(tc, e, lt, rt);
        if (is_shift(e->op) && lane_int(rt))
            return lt;
        return bad_bin(tc, e, lt, rt);
    }
    if (is_mask(lt) && is_mask(rt))
        return mask_bin(tc, e, lt, rt);
    return bad_bin(tc, e, lt, rt);
}

const Type *tc_vec_unop(Tc *tc, HirExpr *e, const Type *x) {
    const Type *xt;

    if (!tc || !e)
        return NULL;
    xt = ty_prune(x);
    if (!xt)
        return tc_err(tc, e->pos, E_399, "vector operand without a type");
    if (has_err(xt))
        return xt;
    if (is_vec(xt)) {
        switch (e->op) {
        case UN_NEG:
            if ((lane_int(xt->elem) && ty_is_signed(xt->elem)) || lane_float(xt->elem))
                return xt;
            return bad_un(tc, e, xt);
        case UN_BITNOT:
            return lane_int(xt->elem) ? xt : bad_un(tc, e, xt);
        default:
            return bad_un(tc, e, xt);
        }
    }
    if (is_mask(xt)) {
        /* `!` and `~` on a mask complement every lane. */
        if (e->op == UN_NOT || e->op == UN_BITNOT)
            return xt;
        return bad_un(tc, e, xt);
    }
    return bad_un(tc, e, xt);
}

/* ---- vec/mask methods (Requirement 52) ---- */

enum {
    M_SPLAT, M_SELECT, M_LOAD, M_STORE, M_LOAD_UNCHECKED, M_STORE_UNCHECKED,
    M_SHUFFLE, M_TO_ARRAY, M_REDUCE_ADD, M_REDUCE_ADD_ORDERED, M_FMA,
    M_ABS, M_MIN, M_MAX, M_ALL, M_ANY, M_COUNT
};

static const char *const method_names[M_COUNT] = {
    "splat", "select", "load", "store", "load_unchecked", "store_unchecked",
    "shuffle", "to_array", "reduce_add", "reduce_add_ordered", "fma",
    "abs", "min", "max", "all", "any"
};

static const Type *check_splat(Tc *, HirExpr *, const Type *);
static const Type *check_select(Tc *, HirExpr *, const Type *);
static const Type *check_load(Tc *, HirExpr *, const Type *);
static const Type *check_store(Tc *, HirExpr *, const Type *);
static const Type *check_shuffle(Tc *, HirExpr *, const Type *);
static const Type *check_to_array(Tc *, HirExpr *, const Type *);
static const Type *check_reduce(Tc *, HirExpr *, const Type *);
static const Type *check_fma(Tc *, HirExpr *, const Type *);
static const Type *check_abs(Tc *, HirExpr *, const Type *);
static const Type *check_min(Tc *, HirExpr *, const Type *);
static const Type *check_max(Tc *, HirExpr *, const Type *);
static const Type *check_all_any(Tc *, HirExpr *, const Type *);
static const Type *check_load_u(Tc *, HirExpr *, const Type *);
static const Type *check_store_u(Tc *, HirExpr *, const Type *);

static VecMethod methods[M_COUNT] = {
    [M_SPLAT] = { 0, check_splat },
    [M_SELECT] = { 0, check_select },
    [M_LOAD] = { 0, check_load },
    [M_STORE] = { 0, check_store },
    [M_LOAD_UNCHECKED] = { 0, check_load_u },
    [M_STORE_UNCHECKED] = { 0, check_store_u },
    [M_SHUFFLE] = { 0, check_shuffle },
    [M_TO_ARRAY] = { 0, check_to_array },
    [M_REDUCE_ADD] = { 0, check_reduce },
    [M_REDUCE_ADD_ORDERED] = { 0, check_reduce },
    [M_FMA] = { 0, check_fma },
    [M_ABS] = { 0, check_abs },
    [M_MIN] = { 0, check_min },
    [M_MAX] = { 0, check_max },
    [M_ALL] = { 0, check_all_any },
    [M_ANY] = { 0, check_all_any }
};

static bool methods_named;
static Interner *method_interner;

extern Interner *tc_vec_interner;

/* The lookup takes only a Sym, so the method names are interned once through
   the unit's interner (published by tc_new) before the first comparison. */
static bool ensure_named(void) {
    Interner *names = tc_vec_interner;

    if (methods_named && names == method_interner)
        return true;
    if (!names)
        return false;
    for (unsigned i = 0; i < M_COUNT; i++)
        methods[i].name = intern(names, method_names[i], strlen(method_names[i]));
    method_interner = names;
    methods_named = true;
    return true;
}

const VecMethod *vec_method_lookup(Sym name) {
    if (!name || !ensure_named())
        return NULL;
    for (unsigned i = 0; i < M_COUNT; i++)
        if (methods[i].name == name)
            return &methods[i];
    return NULL;
}

static HirExpr *arg_at(HirExpr *call, uint32_t i) {
    if (!call || i >= call->list.n)
        return NULL;
    return call->list.v[i];
}

static uint32_t nargs(HirExpr *call) {
    return call ? call->list.n : 0;
}

static const Type *arg_check(Tc *tc, HirExpr *call, uint32_t i) {
    HirExpr *a = arg_at(call, i);

    if (!a)
        return tc_err(tc, call->pos, E_300, "missing argument %u", i + 1);
    return check_expr(tc, a, NULL);
}

static const Type *arg_want(Tc *tc, HirExpr *call, uint32_t i, const Type *want) {
    HirExpr *a = arg_at(call, i);

    if (!a)
        return tc_err(tc, call->pos, E_300, "missing argument %u", i + 1);
    return tc_coerce(tc, a, want);
}

static const Type *want_arity(Tc *tc, HirExpr *call, uint32_t want) {
    /* Type the arguments anyway: a rejected call must not leave a reachable
       expression untyped, because hir_verify_core aborts on that. */
    for (uint32_t i = 0; i < nargs(call); i++) {
        HirExpr *a = arg_at(call, i);

        if (a && !a->ty)
            check_expr(tc, a, NULL);
    }
    return tc_err(tc, call->pos, E_300,
                  "method expects %u argument(s), found %u", want, nargs(call));
}

static const Type *method_err(Tc *tc, HirExpr *call, const char *name,
                              const Type *found, const char *want) {
    char s[160];

    ty_str_buf(tc->tctx, found, s, sizeof s);
    return tc_err(tc, call->pos, E_300,
                  "'%s' expects %s, found '%s'", name, want, s);
}

static const Type *check_splat(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *a;

    if (!is_vec(recv))
        return method_err(tc, call, "splat", recv, "a vector receiver");
    if (nargs(call) != 1)
        return want_arity(tc, call, 1);
    a = arg_want(tc, call, 0, recv->elem);
    if (!a || has_err(a))
        return a ? a : ty_err(tc->tctx);
    return recv;
}

static const Type *check_select(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *a, *b;

    if (nargs(call) != 2)
        return want_arity(tc, call, 2);
    if (is_vec(recv)) {
        const Type *m = ty_mask(tc->tctx, recv->len);

        a = arg_want(tc, call, 0, m);
        b = arg_want(tc, call, 1, recv);
        if (!a || !b || has_err(a) || has_err(b))
            return ty_err(tc->tctx);
        return recv;
    }
    if (is_mask(recv)) {
        a = arg_check(tc, call, 0);
        b = arg_check(tc, call, 1);
        if (!a || !b || has_err(a) || has_err(b))
            return ty_err(tc->tctx);
        if ((is_vec(a) && a == b && a->len == recv->len) ||
            (is_mask(a) && a == b && a->len == recv->len))
            return a;
        return method_err(tc, call, "select", a, "two vectors of one type");
    }
    return method_err(tc, call, "select", recv, "a vector or mask receiver");
}

static bool slice_of(const Type *t, const Type *lane) {
    if (!t || t->elem != lane)
        return false;
    return t->kind == TY_SLICE || t->kind == TY_SLICE_MUT;
}

static bool slice_mut_of(const Type *t, const Type *lane) {
    return t && t->kind == TY_SLICE_MUT && t->elem == lane;
}

static const Type *check_load(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *s, *i;

    if (!is_vec(recv))
        return method_err(tc, call, "load", recv, "a vector receiver");
    if (nargs(call) != 2)
        return want_arity(tc, call, 2);
    s = arg_check(tc, call, 0);
    i = arg_check(tc, call, 1);
    if (!s || !i || has_err(s) || has_err(i))
        return ty_err(tc->tctx);
    if (!slice_of(s, recv->elem))
        return method_err(tc, call, "load", s, "a slice of the lane type");
    if (!lane_int(i))
        return method_err(tc, call, "load", i, "an integer index");
    return recv;
}

static const Type *check_load_u(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *r = check_load(tc, call, recv);

    if (r && r->kind == TY_VEC)
        call->flags2 |= F2_NEEDS_UNSAFE;
    return r;
}

static const Type *check_store(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *s, *i, *v;

    if (!is_vec(recv))
        return method_err(tc, call, "store", recv, "a vector receiver");
    if (nargs(call) != 3)
        return want_arity(tc, call, 3);
    s = arg_check(tc, call, 0);
    i = arg_check(tc, call, 1);
    v = arg_want(tc, call, 2, recv);
    if (!s || !i || !v || has_err(s) || has_err(i) || has_err(v))
        return ty_err(tc->tctx);
    if (!slice_mut_of(s, recv->elem))
        return method_err(tc, call, "store", s, "a mutable slice of the lane type");
    if (!lane_int(i))
        return method_err(tc, call, "store", i, "an integer index");
    return ty_prim(tc->tctx, P_VOID);
}

static const Type *check_store_u(Tc *tc, HirExpr *call, const Type *recv) {
    const Type *r = check_store(tc, call, recv);

    if (r && ty_is_prim(r, P_VOID))
        call->flags2 |= F2_NEEDS_UNSAFE;
    return r;
}

static bool lane_count(const Type *t, uint64_t *out) {
    if (!t || !t->len || t->len->k != CONST_VAL)
        return false;
    *out = t->len->val;
    return true;
}

/* One shuffle index array: an array literal whose elements are each a
   compile-time constant below `bound`.  A non-array, a non-constant element or
   an out-of-range element is E331. */
static bool shuffle_indices(Tc *tc, HirExpr *idx, uint64_t bound, uint32_t lanes) {
    if (!idx || idx->kind != HX_ARRAY || idx->list.n != lanes)
        return false;
    for (uint32_t i = 0; i < idx->list.n; i++) {
        HirExpr *el = idx->list.v[i];
        uint64_t v;

        /* Only a literal can be a constant index.  Checking the shape first
           keeps ct_eval_u64 from emitting E511 "has no compile-time value"
           for a variable index, so the caller's single E331 is the whole
           diagnostic. */
        if (!el || el->kind != HX_INT)
            return false;
        if (ct_eval_u64(tc->sema, el, &v) != 0 || v >= bound)
            return false;
    }
    return true;
}

static const Type *check_shuffle(Tc *tc, HirExpr *call, const Type *recv) {
    uint64_t n;
    HirExpr *idx;
    uint32_t na = nargs(call);

    if (!is_vec(recv))
        return method_err(tc, call, "shuffle", recv, "a vector receiver");
    if (!lane_count(recv, &n))
        return tc_err(tc, call->pos, E_331, "shuffle needs a constant lane count");
    if (na == 1) {
        idx = arg_at(call, 0);
        /* The index array literal must be typed before its elements can be
           evaluated; otherwise the node stays untyped and the verifier aborts. */
        if (idx && !idx->ty)
            check_expr(tc, idx, NULL);
        if (!shuffle_indices(tc, idx, n, (uint32_t)n))
            return tc_err(tc, call->pos, E_331,
                          "shuffle index is not a constant array of %u indices below %u",
                          (unsigned)n, (unsigned)n);
        return recv;
    }
    if (na == 2) {
        const Type *other = arg_check(tc, call, 0);

        if (!other || has_err(other))
            return other ? other : ty_err(tc->tctx);
        if (other != recv)
            return method_err(tc, call, "shuffle", other, "a vector of the receiver's type");
        idx = arg_at(call, 1);
        if (idx && !idx->ty)
            check_expr(tc, idx, NULL);
        if (!shuffle_indices(tc, idx, 2 * n, (uint32_t)n))
            return tc_err(tc, call->pos, E_331,
                          "shuffle index is not a constant array of %u indices below %u",
                          (unsigned)n, (unsigned)(2 * n));
        return recv;
    }
    return want_arity(tc, call, 1);
}

static const Type *check_to_array(Tc *tc, HirExpr *call, const Type *recv) {
    if (!is_vec(recv))
        return method_err(tc, call, "to_array", recv, "a vector receiver");
    if (nargs(call) != 0)
        return want_arity(tc, call, 0);
    return ty_array(tc->tctx, recv->elem, recv->len);
}

static const Type *check_reduce(Tc *tc, HirExpr *call, const Type *recv) {
    if (!is_vec(recv))
        return method_err(tc, call, "reduce", recv, "a vector receiver");
    if (nargs(call) != 0)
        return want_arity(tc, call, 0);
    return recv->elem;
}

static const Type *check_fma(Tc *tc, HirExpr *call, const Type *recv) {
    if (!is_vec(recv))
        return method_err(tc, call, "fma", recv, "a vector receiver");
    if (nargs(call) != 3)
        return want_arity(tc, call, 3);
    for (uint32_t i = 0; i < 3; i++) {
        const Type *a = arg_want(tc, call, i, recv);

        if (!a || has_err(a))
            return ty_err(tc->tctx);
    }
    return recv;
}

static const Type *check_abs(Tc *tc, HirExpr *call, const Type *recv) {
    if (!is_vec(recv))
        return method_err(tc, call, "abs", recv, "a vector receiver");
    if (nargs(call) != 0)
        return want_arity(tc, call, 0);
    if (!lane_numeric(recv->elem))
        return method_err(tc, call, "abs", recv->elem, "a numeric lane type");
    return recv;
}

static const Type *check_minmax(Tc *tc, HirExpr *call, const Type *recv, const char *name) {
    const Type *a;

    if (!is_vec(recv))
        return method_err(tc, call, name, recv, "a vector receiver");
    if (nargs(call) != 1)
        return want_arity(tc, call, 1);
    if (!lane_numeric(recv->elem))
        return method_err(tc, call, name, recv->elem, "a numeric lane type");
    a = arg_check(tc, call, 0);
    if (!a || has_err(a))
        return a ? a : ty_err(tc->tctx);
    if (a == recv || a == recv->elem)
        return recv;
    return method_err(tc, call, name, a, "the lane type or the receiver's type");
}

static const Type *check_min(Tc *tc, HirExpr *call, const Type *recv) {
    return check_minmax(tc, call, recv, "min");
}

static const Type *check_max(Tc *tc, HirExpr *call, const Type *recv) {
    return check_minmax(tc, call, recv, "max");
}

static const Type *check_all_any(Tc *tc, HirExpr *call, const Type *recv) {
    if (!is_mask(recv))
        return method_err(tc, call, "all/any", recv, "a mask receiver");
    if (nargs(call) != 0)
        return want_arity(tc, call, 0);
    return ty_prim(tc->tctx, P_BOOL);
}
