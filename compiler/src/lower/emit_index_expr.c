#include "lower/emit.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/cconst.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/ctype.h"
#include "lower/view.h"

/* n1c: array and tuple literals, array/slice/str indexing and tuple fields.
   Each entry point returns the C text for one expression, or NULL for a
   construct this file does not claim; the caller then reports E600-slice
   rather than emitting wrong C.

   `sub` renders the operands that appear inside a literal or an index.  It
   covers the scalar forms and the aggregate forms this file owns, and it
   mirrors emit_expr.c's helpers for the checked arithmetic so a nested
   expression is still a checked one.  It deliberately does not claim calls,
   matches, blocks or user Index/IndexSet dispatch: those remain expression
   positions for the dispatcher, not for a literal body. */

static void bind_types(Cw *w, Tc *tc) {
    if (w && tc && cw_tyctx(w) == NULL)
        ctype_bind(w, tc->tctx, cw_unit_path(w));
}

static const char *s_fmt(Cw *w, const char *f, ...) {
    va_list ap, aq;
    int n;
    char *s;

    va_start(ap, f);
    va_copy(aq, ap);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) {
        va_end(aq);
        return "";
    }
    s = arena_alloc(cw_arena(w), (size_t)n + 1);
    vsnprintf(s, (size_t)n + 1, f, aq);
    va_end(aq);
    return s;
}

static IntKind ik_of(const Type *t) {
    if (lv_ty_kind(t) != TY_PRIM)
        return IK_COUNT;
    switch (lv_ty_prim(t)) {
    case P_I8: return IK_I8;
    case P_I16: return IK_I16;
    case P_I32: return IK_I32;
    case P_I64: return IK_I64;
    case P_U8: return IK_U8;
    case P_U16: return IK_U16;
    case P_U32: return IK_U32;
    case P_U64: return IK_U64;
    case P_ISIZE: return IK_ISIZE;
    case P_USIZE: return IK_USIZE;
    case P_C_CHAR: return IK_C_CHAR;
    case P_C_SCHAR: return IK_C_SCHAR;
    case P_C_UCHAR: return IK_C_UCHAR;
    case P_C_SHORT: return IK_C_SHORT;
    case P_C_USHORT: return IK_C_USHORT;
    case P_C_INT: return IK_C_INT;
    case P_C_UINT: return IK_C_UINT;
    case P_C_LONG: return IK_C_LONG;
    case P_C_ULONG: return IK_C_ULONG;
    case P_C_LLONG: return IK_C_LLONG;
    case P_C_ULLONG: return IK_C_ULLONG;
    case P_C_SSIZE: return IK_C_SSIZE;
    case P_CHAR: return IK_CHAR;
    default: return IK_COUNT;
    }
}

static bool is_float_ty(const Type *t) {
    PrimKind p;

    if (lv_ty_kind(t) != TY_PRIM)
        return false;
    p = lv_ty_prim(t);
    return p == P_F32 || p == P_F64;
}

static const char *sub(EmitCx *cx, const HirExpr *e);

static const char *sub_unary(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *a = lv_expr_a(e);
    const char *x;
    IntKind k;

    if (lv_expr_op(e) == UN_NEG && a && lv_expr_kind(a) == HX_INT) {
        k = ik_of(lv_expr_type(e));
        if (k == IK_COUNT)
            return NULL;
        return cint_lit(w, k, lv_expr_u64(a), true);
    }
    x = sub(cx, a);
    if (!x)
        return NULL;
    switch (lv_expr_op(e)) {
    case UN_NEG:
        if (is_float_ty(lv_expr_type(e)))
            return s_fmt(w, "(-(%s))", x);
        k = ik_of(lv_expr_type(e));
        return k == IK_COUNT ? NULL : chelp_neg(w, k, x);
    case UN_NOT:
        return s_fmt(w, "(!(%s))", x);
    case UN_BITNOT:
        k = ik_of(lv_expr_type(e));
        return k == IK_COUNT ? NULL : chelp_not(w, k, x);
    case UN_DEREF:
        return s_fmt(w, "(*(%s))", x);
    case UN_ADDR:
    case UN_MUTADDR:
        return s_fmt(w, "(&(%s))", x);
    default:
        return NULL;
    }
}

static const char *sub_binary(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *a = lv_expr_a(e), *b = lv_expr_b(e);
    const Type *ot;
    const char *l, *r, *fn;
    IntKind k;
    unsigned op = lv_expr_op(e);

    l = sub(cx, a);
    if (!l)
        return NULL;
    r = sub(cx, b);
    if (!r)
        return NULL;
    ot = lv_expr_type(a);
    k = ik_of(ot);

    switch (op) {
    case BIN_ADD:
    case BIN_SUB:
    case BIN_MUL: {
        char c = op == BIN_ADD ? '+' : op == BIN_SUB ? '-' : '*';

        if (k != IK_COUNT)
            return chelp_wrap(w, k, c, l, r);
        if (is_float_ty(ot))
            return s_fmt(w, "((%s) %c (%s))", l, c, r);
        return NULL;
    }
    case BIN_DIV:
    case BIN_REM: {
        bool rem = op == BIN_REM;

        if (k != IK_COUNT) {
            fn = chelp_div(w, k, rem);
            if (!fn)
                return NULL;
            return s_fmt(w, "%s(%s, %s, \"\", 0u, 0u)", fn, l, r);
        }
        if (!rem && is_float_ty(ot))
            return s_fmt(w, "((%s) / (%s))", l, r);
        return NULL;
    }
    case BIN_SHL:
    case BIN_SHR: {
        IntKind ck = ik_of(lv_expr_type(b));

        if (k == IK_COUNT || ck == IK_COUNT)
            return NULL;
        fn = chelp_shift(w, k, ck, op == BIN_SHL);
        if (!fn)
            return NULL;
        return s_fmt(w, "%s(%s, %s, \"\", 0u, 0u)", fn, l, r);
    }
    case BIN_LT:  return s_fmt(w, "((%s) < (%s))", l, r);
    case BIN_LE:  return s_fmt(w, "((%s) <= (%s))", l, r);
    case BIN_GT:  return s_fmt(w, "((%s) > (%s))", l, r);
    case BIN_GE:  return s_fmt(w, "((%s) >= (%s))", l, r);
    case BIN_EQ:  return s_fmt(w, "((%s) == (%s))", l, r);
    case BIN_NE:  return s_fmt(w, "((%s) != (%s))", l, r);
    case BIN_LAND: return s_fmt(w, "((%s) && (%s))", l, r);
    case BIN_LOR:  return s_fmt(w, "((%s) || (%s))", l, r);
    case BIN_BITAND: return s_fmt(w, "((%s) & (%s))", l, r);
    case BIN_BITOR:  return s_fmt(w, "((%s) | (%s))", l, r);
    case BIN_BITXOR: return s_fmt(w, "((%s) ^ (%s))", l, r);
    default:
        return NULL;
    }
}

static const char *sub_cast(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const Type *to = lv_expr_type(e);
    const char *x, *ct, *fn;
    IntKind from, tk;

    x = sub(cx, lv_expr_a(e));
    if (!x)
        return NULL;
    from = ik_of(lv_expr_type(lv_expr_a(e)));
    tk = ik_of(to);
    if (from != IK_COUNT && tk != IK_COUNT) {
        fn = chelp_cast_int(w, from, tk);
        if (fn)
            return s_fmt(w, "%s(%s, \"\", 0u, 0u)", fn, x);
    }
    ct = ctype_of(w, to);
    if (!ct)
        return NULL;
    return s_fmt(w, "((%s)(%s))", ct, x);
}

static const char *sub(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    uint32_t k;

    if (!e)
        return NULL;
    k = lv_expr_kind(e);
    switch (k) {
    case HX_INT: {
        IntKind ik = ik_of(lv_expr_type(e));

        return ik == IK_COUNT ? NULL : cint_lit(w, ik, lv_expr_u64(e), false);
    }
    case HX_FLOAT: {
        const char *txt = lv_expr_float(e);
        bool f32;

        if (!txt)
            return NULL;
        f32 = lv_ty_kind(lv_expr_type(e)) == TY_PRIM &&
              lv_ty_prim(lv_expr_type(e)) == P_F32;
        return cfloat_lit(w, strtod(txt, NULL), f32);
    }
    case HX_BOOL:
        return lv_expr_bool(e) ? "true" : "false";
    case HX_CHAR:
        return cint_lit(w, IK_CHAR, lv_expr_char(e), false);
    case HX_STR: {
        size_t n = 0;
        const uint8_t *p = lv_expr_str(e, &n);

        if (!p || (n && memchr(p, 0, n) != NULL))
            return NULL;              /* an embedded NUL needs the length form */
        cw_include(w, "safec_str.h", false);
        return s_fmt(w, "sc_str_from_c(%s)", cstr_bytes(w, p, n));
    }
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *d = lv_expr_def(e);
        DefKind dk;

        if (!d)
            return NULL;
        dk = lv_def_kind(d);
        if (dk == DK_LOCAL || dk == DK_PARAM || dk == DK_FN ||
            dk == DK_FOREIGN_FN || dk == DK_CONST || dk == DK_VAR)
            return emit_name(cx, d);
        return NULL;
    }
    case HK_COERCE: {
        const HirExpr *op = lv_expr_co_operand(e);
        const char *x = sub(cx, op);
        uint32_t co = lv_expr_co_kind(e);

        if (!x)
            return NULL;
        if (co == CO_STR_FROM_C) {
            cw_include(w, "safec_str.h", false);
            return s_fmt(w, "sc_str_from_c(%s)", x);
        }
        if (co == CO_ADD_CONST || co == CO_FN_LIT || co == CO_REBORROW)
            return x;
        return NULL;
    }
    case HX_UNARY:
        return sub_unary(cx, e);
    case HX_BINARY:
        return sub_binary(cx, e);
    case HX_CAST:
        return sub_cast(cx, e);
    case HX_ARRAY:
    case HX_TUPLE:
    case HX_INDEX:
        return ex_index(cx, e);
    default:
        if (k == HK_INDEX_BI || k == HK_FIELD_TUPLE || k == HK_VIEW)
            return ex_index(cx, e);
        return NULL;
    }
}

/* ---- literals ---- */

static const char *array_lit(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const Type *t = lv_expr_type(e);
    const HirExpr *const *v;
    const char *ct, *acc = "";
    uint32_t n, i;
    uint64_t len;

    if (lv_ty_kind(t) != TY_ARRAY || !lv_ty_len_val(t, &len) || len == 0)
        return NULL;                  /* no inferred length, or a zero-length array */
    ct = ctype_of(w, t);
    if (!ct)
        return NULL;
    v = lv_expr_list(e, &n);
    if (n == 0 || n > len)
        return NULL;
    for (i = 0; i < n; i++) {
        const char *s = sub(cx, v[i]);

        if (!s)
            return NULL;
        acc = s_fmt(w, "%s%s%s", acc, i ? ", " : "", s);
    }
    /* C zero-fills the elements the literal did not write, which is exactly
       the NF_ZERO_FILL tail. */
    return s_fmt(w, "((%s){ %s })", ct, acc);
}

static const char *tuple_lit(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const Type *t = lv_expr_type(e);
    const HirExpr *const *v;
    const char *tn, *acc = "";
    uint32_t n, i, nel;

    if (lv_ty_kind(t) != TY_TUPLE)
        return NULL;
    nel = lv_ty_tuple_n(t);
    v = lv_expr_list(e, &n);
    if (nel == 0 || n != nel)
        return NULL;
    /* C compares struct types by name: two anonymous `struct { ... }`
       spellings are distinct types even with identical members, so a tuple
       literal could not initialise a tuple local spelled from tuple_base().
       ctype.c's tuple typedef gives both one name and hence one type. */
    tn = ctype_tuple_typedef(w, t);
    if (!tn)
        return NULL;
    for (i = 0; i < n; i++) {
        const char *s = sub(cx, v[i]);

        if (!s)
            return NULL;
        acc = s_fmt(w, "%s%s.f%u = %s", acc, i ? ", " : "", i, s);
    }
    return s_fmt(w, "((%s){ %s })", tn, acc);
}

/* ---- index ---- */

/* The `file, line, col` tail every runtime check takes, read from the access
   site so a trap names the source position rather than an empty location. */
static const char *loc_args(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const char *file;
    unsigned line, col;

    cw_pos_loc(w, lv_expr_pos(e), &file, &line, &col);
    return s_fmt(w, "%s, %uu, %uu",
                 cstr_bytes(w, (const uint8_t *)file, strlen(file)), line, col);
}

static const char *index_text(EmitCx *cx, const HirExpr *key, const char *len) {
    Cw *w = cx->w;
    const char *ix, *fn;

    ix = sub(cx, key);
    if (!ix)
        return NULL;
    fn = chelp_index(w, ik_of(lv_expr_type(key)));
    if (!fn)
        return NULL;
    return s_fmt(w, "%s(%s, %s, \"\", 0u, 0u)", fn, ix, len);
}

/* A slice or str index names its base twice (the pointer and the length), so
   the base must be a side-effect-free place; an array length is a constant
   and its base is named once. */
static bool simple_place(const HirExpr *e) {
    uint32_t k = lv_expr_kind(e);

    return k == HX_LOCAL || k == HX_DEF || k == HX_QUAL;
}

/* Slice and str indexing use the shared runtime check, not the generated
   per-kind chelp_index helper, so the source position is reported and the
   check is the same one a slice range uses.  A signed index is converted to
   size_t by the call, which maps a negative value above len; the check then
   traps exactly as it does for an index past the end. */
static const char *checked_index(EmitCx *cx, const HirExpr *e,
                                 const char *len) {
    Cw *w = cx->w;
    const char *ix = sub(cx, lv_expr_b(e));

    if (!ix)
        return NULL;
    cw_include(w, "safec_bounds.h", true);
    return s_fmt(w, "sc_index_check(%s, %s, %s)", ix, len, loc_args(cx, e));
}

static const char *index_read(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *base = lv_expr_a(e), *key = lv_expr_b(e);
    const Type *bt = lv_expr_type(base);
    const char *b, *call;
    uint64_t len;

    b = sub(cx, base);
    if (!b || !key)
        return NULL;
    switch (lv_ty_kind(bt)) {
    case TY_ARRAY:
        if (!lv_ty_len_val(bt, &len))
            return NULL;
        call = index_text(cx, key, s_fmt(w, "%" PRIu64 "u", len));
        return call ? s_fmt(w, "(%s)[%s]", b, call) : NULL;
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
        if (!simple_place(base))
            return NULL;
        call = checked_index(cx, e, s_fmt(w, "(%s).len", b));
        return call ? s_fmt(w, "(%s).ptr[%s]", b, call) : NULL;
    default:
        return NULL;                  /* a user Index/IndexSet, or an untyped base */
    }
}

/* A range bound is spelled in the check, the pointer offset and the length,
   so it must not carry an effect that would run three times.  A place or a
   literal (or a negated literal) is safe; anything else falls through to the
   E600-slice path rather than silently evaluating it more than once. */
static bool simple_bound(const HirExpr *e) {
    uint32_t k = lv_expr_kind(e);

    switch (k) {
    case HX_INT:
    case HX_CHAR:
    case HX_BOOL:
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        return true;
    case HX_UNARY:
        return lv_expr_op(e) == UN_NEG && simple_bound(lv_expr_a(e));
    default:
        return false;
    }
}

/* HK_VIEW: `base[lo..hi]` and `base[lo..=hi]`.  The check runs before the
   pointer is formed, so an inverted or out-of-range range traps at its own
   source position; `..hi` starts at 0, `lo..` ends at the base length, and
   `..=hi` makes the upper bound exclusive with hi + 1.

   A bound that is not a place or a literal may have an effect (`s[f()..g()]`),
   and the check, the pointer and the length all name it.  Such bounds are
   hoisted into `size_t` temporaries inside a GCC/clang statement expression,
   so each is evaluated exactly once.  A statement expression is used rather
   than statement-level temporaries because this file is an expression
   renderer: a bound can appear arbitrarily deep in an expression, and
   hoisting it to a `{ ... }` block would require restructuring the whole call
   path.  Every C compiler the driver runs (gcc, clang) supports `({ ... })`. */
static const char *view_read(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *base = lv_expr_a(e);
    const HirExpr *lo = lv_expr_view_lo(e), *hi = lv_expr_view_hi(e);
    const Type *bt, *rt;
    const char *b, *lo_s, *hi_s, *len_s, *hi_x, *ptr, *chk, *ct;
    bool incl;
    uint64_t n;
    TyKind bk;

    if (!base)
        return NULL;
    bt = lv_expr_type(base);
    rt = lv_expr_type(e);
    bk = lv_ty_kind(bt);
    b = sub(cx, base);
    if (!b)
        return NULL;
    switch (bk) {
    case TY_ARRAY:
        if (!lv_ty_len_val(bt, &n))
            return NULL;
        len_s = s_fmt(w, "%" PRIu64 "u", n);
        break;
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
        if (!simple_place(base))
            return NULL;
        len_s = s_fmt(w, "(%s).len", b);
        break;
    default:
        return NULL;
    }
    incl = lv_expr_view_inclusive(e);
    ct = ctype_of(w, rt);
    if (!ct)
        return NULL;
    if ((lo && !simple_bound(lo)) || (hi && !simple_bound(hi))) {
        char lo_n[32], hi_n[32];
        const char *lo_e = lo ? emit_text(cx, lo) : "0u";
        const char *hi_e = hi ? emit_text(cx, hi) : len_s;
        unsigned id = cx->ntemp++;

        if (!lo_e || !hi_e)
            return NULL;
        snprintf(lo_n, sizeof lo_n, "sc_sl%u_lo", id);
        snprintf(hi_n, sizeof hi_n, "sc_sl%u_hi", id);
        cw_include(w, "safec_bounds.h", true);
        hi_x = incl ? s_fmt(w, "((%s) + 1u)", hi_n) : hi_n;
        chk = s_fmt(w, "sc_slice_check(%s, %s, 1u, (size_t)(%s), %s)",
                    lo_n, hi_x, len_s, loc_args(cx, e));
        ptr = bk == TY_ARRAY ? s_fmt(w, "(%s) + %s", b, lo_n)
                             : s_fmt(w, "(%s).ptr + %s", b, lo_n);
        return s_fmt(w,
                     "({ size_t %s = (size_t)(%s); size_t %s = (size_t)(%s); "
                     "(%s){ .ptr = (%s, %s), .len = (%s - %s) }; })",
                     lo_n, lo_e, hi_n, hi_e, ct, chk, ptr, hi_x, lo_n);
    }
    lo_s = lo ? sub(cx, lo) : "0u";
    if (!lo_s)
        return NULL;
    hi_s = hi ? sub(cx, hi) : len_s;
    if (!hi_s)
        return NULL;
    hi_x = incl ? s_fmt(w, "(((size_t)(%s)) + 1u)", hi_s)
                : s_fmt(w, "((size_t)(%s))", hi_s);
    cw_include(w, "safec_bounds.h", true);
    chk = s_fmt(w, "sc_slice_check((size_t)(%s), %s, 1u, (size_t)(%s), %s)",
                lo_s, hi_x, len_s, loc_args(cx, e));
    ptr = bk == TY_ARRAY ? s_fmt(w, "(%s) + (size_t)(%s)", b, lo_s)
                         : s_fmt(w, "(%s).ptr + (size_t)(%s)", b, lo_s);
    return s_fmt(w, "((%s){ .ptr = (%s, %s), .len = (%s - (size_t)(%s)) })",
                 ct, chk, ptr, hi_x, lo_s);
}

const char *ex_index(EmitCx *cx, const HirExpr *e) {
    Cw *w;

    if (!cx || !cx->w || !e)
        return NULL;
    w = cx->w;
    bind_types(w, cx->tc);
    switch (lv_expr_kind(e)) {
    case HX_ARRAY:
        return array_lit(cx, e);
    case HX_TUPLE:
        return tuple_lit(cx, e);
    case HX_INDEX:
        return index_read(cx, e);
    case HK_FIELD_TUPLE: {
        const char *b = sub(cx, lv_expr_a(e));

        return b ? s_fmt(w, "(%s).f%u", b, lv_expr_op(e)) : NULL;
    }
    case HK_VIEW:
        return view_read(cx, e);
    default:
        if (lv_expr_kind(e) == HK_INDEX_BI)
            return index_read(cx, e);
        return NULL;
    }
}

/* ---- declaration initialisers ---- */

bool emit_agg_init(EmitCx *cx, const HirExpr *e, CwSec sec) {
    Cw *w;
    const HirExpr *const *v;
    uint32_t n, i;
    uint64_t len;

    if (!cx || !cx->w || !e)
        return false;
    w = cx->w;
    bind_types(w, cx->tc);
    switch (lv_expr_kind(e)) {
    case HX_ARRAY: {
        const Type *t = lv_expr_type(e);

        /* C cannot initialise an array object from an array expression, so a
           declaration uses the brace form, which is also what lets a `[..]`
           tail stay zero-filled. */
        if (lv_ty_kind(t) != TY_ARRAY || !lv_ty_len_val(t, &len) || len == 0)
            return false;
        v = lv_expr_list(e, &n);
        if (n == 0 || n > len)
            return false;
        cw_printf(w, sec, "{ ");
        for (i = 0; i < n; i++) {
            const char *s = sub(cx, v[i]);

            if (!s)
                return false;
            cw_printf(w, sec, "%s%s", i ? ", " : "", s);
        }
        cw_printf(w, sec, " }");
        return true;
    }
    case HX_TUPLE: {
        const char *tn = ctype_tuple_typedef(w, lv_expr_type(e));

        if (!tn)
            return false;
        v = lv_expr_list(e, &n);
        if (n == 0 || n != lv_ty_tuple_n(lv_expr_type(e)))
            return false;
        cw_printf(w, sec, "{ ");
        for (i = 0; i < n; i++) {
            const char *s = sub(cx, v[i]);

            if (!s)
                return false;
            cw_printf(w, sec, "%s.f%u = %s", i ? ", " : "", i, s);
        }
        cw_printf(w, sec, " }");
        return true;
    }
    default:
        return false;
    }
}
