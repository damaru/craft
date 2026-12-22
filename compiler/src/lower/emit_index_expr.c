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

/* emit_expr.c: records the deepest failing operand of an operator in cx->err
   (ISS-192(a)), so the diagnostic names it rather than the enclosing node. */
void emit_note_unsupported(EmitCx *cx, const HirExpr *e);

/* ISS-211(1): emit_expr.c's braced constant spelling of a `str` literal, for
   a brace initialiser's element position (declared here as the other
   cross-file emitter helpers are, leaving emit.h unchanged). */
const char *emit_str_const_init(EmitCx *cx, const HirExpr *e);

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
    if (!l) {
        emit_note_unsupported(cx, a);
        return NULL;
    }
    r = sub(cx, b);
    if (!r) {
        emit_note_unsupported(cx, b);
        return NULL;
    }
    ot = lv_expr_type(a);
    k = ik_of(ot);

    switch (op) {
    case BIN_ADD:
    case BIN_SUB:
    case BIN_MUL: {
        char c = op == BIN_ADD ? '+' : op == BIN_SUB ? '-' : '*';

        /* ISS-185: same pointer-arithmetic arm as emit_expr.c's ex_binary, so
           `p + i` inside an array literal or an index key (both rendered by
           this file's `sub`) lowers the same way.  C99 6.5.6p8 scales by
           sizeof(*p). */
        if (lv_ty_kind(ot) == TY_PTR &&
            (op == BIN_ADD || op == BIN_SUB))
            return s_fmt(w, "((%s) %c (%s))", l, c, r);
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
    case BIN_EQ:
    case BIN_NE: {
        bool ne = op == BIN_NE;

        /* LE-H10: a `str` is a struct, so a C `==` is a struct comparison
           (rejected by C99) rather than the byte comparison the language
           defines; sc_str_eq is that comparison.  `!=` is its negation. */
        if (lv_ty_kind(lv_expr_type(a)) == TY_STR) {
            cw_include(w, "craft_str.h", false);
            return s_fmt(w, "%ssc_str_eq(%s, %s)", ne ? "!" : "", l, r);
        }
        return s_fmt(w, ne ? "((%s) != (%s))" : "((%s) == (%s))", l, r);
    }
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
    const Type *from_ty = lv_expr_type(lv_expr_a(e));
    const char *x, *ct, *fn;
    IntKind from, tk;

    x = sub(cx, lv_expr_a(e));
    if (!x)
        return NULL;
    from = ik_of(from_ty);
    tk = ik_of(to);
    /* LE-C4: same rule as emit_expr.c's ex_cast -- this emitter was a copy
       and had the same hole.  A float source into an integer target must
       trap (language.md §4.8) instead of reaching C99 6.3.1.4p1's undefined
       conversion. */
    if (from == IK_COUNT && tk != IK_COUNT && is_float_ty(from_ty)) {
        fn = chelp_f2i(w, tk, lv_ty_prim(from_ty) == P_F32);
        if (fn)
            return s_fmt(w, "%s(%s, \"\", 0u, 0u)", fn, x);
    }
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
        cw_include(w, "stdbool.h", true);   /* ISS-195, as in emit_expr.c */
        return lv_expr_bool(e) ? "true" : "false";
    case HX_CHAR:
        return cint_lit(w, IK_CHAR, lv_expr_char(e), false);
    case HX_STR: {
        size_t n = 0;
        const uint8_t *p = lv_expr_str(e, &n);

        if (!p || (n && memchr(p, 0, n) != NULL))
            return NULL;              /* an embedded NUL needs the length form */
        cw_include(w, "craft_str.h", false);
        return s_fmt(w, "sc_str_from_c(%s)", cstr_bytes(w, p, n));
    }
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *d = lv_expr_def(e);
        DefKind dk;

        if (!d) {
            /* ISS-178: a field access has no def of its own, so `s.a` is
               HX_QUAL with a null def (or HX_MEMBER).  Without this the base
               of `s.a[i]` did not render and the whole index fell to
               E600-slice HK_INDEX_BI even though `(s).a` is ordinary C. */
            if (k == HX_QUAL || k == HX_MEMBER)
                return ex_struct(cx, e);
            return NULL;
        }
        dk = lv_def_kind(d);
        if (dk == DK_LOCAL || dk == DK_PARAM || dk == DK_FN ||
            dk == DK_FOREIGN_FN || dk == DK_CONST || dk == DK_VAR) {
            const char *nm = emit_name(cx, d);

            /* ISS-179: an array-typed parameter is a box struct; the raw C
               array its operators index is the box's `d` member. */
            if (nm != NULL && dk == DK_PARAM &&
                lv_ty_kind(lv_def_type(d)) == TY_ARRAY)
                return s_fmt(w, "%s.d", nm);
            return nm;
        }
        return NULL;
    }
    case HX_MEMBER:
        return ex_struct(cx, e);
    case HX_NULL:
        /* A bare `null` is a null pointer constant in C too, and `0` is the
           spelling that stays one whatever the target pointer type is. */
        return "0";
    case HK_COERCE: {
        const HirExpr *op = lv_expr_co_operand(e);
        const char *x;
        uint32_t co = lv_expr_co_kind(e);

        /* ISS-165: `null` (and the integer-zero spelling the typer accepts for
           a pointer) reaches the emitter as a CO_NULL coercion.  Emitting `0`
           rather than the operand keeps it a null pointer constant: a cast
           operand such as `((int32_t)0)` would no longer be one. */
        if (co == CO_NULL)
            return "0";
        x = sub(cx, op);
        if (!x)
            return NULL;
        if (co == CO_STR_FROM_C) {
            cw_include(w, "craft_str.h", false);
            return s_fmt(w, "sc_str_from_c(%s)", x);
        }
        if (co == CO_ADD_CONST || co == CO_FN_LIT || co == CO_REBORROW)
            return x;
        return NULL;
    }
    case HK_BORROW_CORE:
    case HK_DEREF_BI:
    case HK_TEMP: {
        /* ISS-165: the node kinds the typer builds for `&place`, `*p` and a
           temporary have no spelling of their own, they name the shape around
           a sub-expression.  A pointer-valued array element is exactly
           `(&i) as ptr i32`, i.e. a cast over HK_BORROW_CORE, so without these
           arms the element was not lowerable. */
        const char *x = sub(cx, lv_expr_a(e));

        if (!x)
            return NULL;
        if (k == HK_TEMP)
            return x;
        if (k == HK_DEREF_BI)
            return s_fmt(w, "(*(%s))", x);
        /* A borrow of a pointer-wrapping place is a deref-borrow (own/gc,
           Q122) or a reborrow (mut, Q124): the C value is already `T *` (or
           the const equivalent), so emitting `&(x)` would make it `T **`.
           ISS-210 accepts `^g` inside `unsafe`; that exposed this lowering
           shape on an accepted construct. */
        {
            const Type *ot = ty_prune(lv_expr_type(lv_expr_a(e)));

            if (ot && (ot->kind == TY_OWN || ot->kind == TY_GC ||
                       ot->kind == TY_MUT))
                return x;
        }
        return s_fmt(w, "(&(%s))", x);
    }
    case HX_UNARY:
        return sub_unary(cx, e);
    case HX_BINARY:
        return sub_binary(cx, e);
    case HX_CAST:
        return sub_cast(cx, e);
    case HX_CALL:
        /* ISS-190(b): a call is legal C as an element of a *local* brace
           initialiser (`int a[2] = { f(1), f(2) };`), but `sub` had no arm for
           it, so the element did not render and the declaration fell to
           E600-slice even though nothing about it was unsupported.  The call
           renderer is the general dispatcher's ex_call; at file scope it
           refuses with the constant-expression rule on its own, because the
           same arm is reached from a global initialiser (ISS-190(b)). */
        return emit_text(cx, e);
    case HX_SIZEOF:
    case HX_ALIGNOF:
        /* ISS-192(b): sizeof/alignof lower to a layout constant; `sub` has no
           layout machinery of its own but the general dispatcher does. */
        return emit_text(cx, e);
    case HX_ARRAY:
    case HX_TUPLE:
    case HX_INDEX:
        return ex_index(cx, e);
    case HX_STRUCTLIT:
        /* An array or tuple literal may hold struct values: `[P { .. },
           P { .. }]`.  Without this arm an element failed to render and the
           declaration dropped to E600-slice after emitting half an initialiser
           (`= { ;`).  A struct literal is the compound literal ex_struct
           already builds for every other expression position. */
        return ex_struct(cx, e);
    default:
        if (k == HK_INDEX_BI || k == HK_FIELD_TUPLE || k == HK_VIEW)
            return ex_index(cx, e);
        return NULL;
    }
}

/* ISS-168: an element of a brace initialiser is itself in initialiser
   position only when it is an aggregate literal; `static_init` changes the
   spelling of a literal, so it must not reach a literal that sits inside an
   ordinary expression (a call argument, a cast operand, an arithmetic
   operand) -- `f({ .x = 1 })` is not C, while `f(((sc_T1P){ .x = 1 }))` is.
   The flag is cleared for such an element and restored afterwards, so a
   nested literal still sees the position it really is in. */
static bool agg_lit_kind(uint32_t k) {
    return k == HX_ARRAY || k == HX_TUPLE || k == HX_STRUCTLIT;
}

static const char *sub_init(EmitCx *cx, const HirExpr *e) {
    bool saved = cx->static_init;
    const char *s, *lit;

    /* ISS-211(1): an array or tuple element of a brace initialiser that is a
       string literal must be the braced sc_str constant, not the
       `sc_str_from_c(...)` call a static initialiser rejects (C99 6.6p7). */
    if (saved && (lit = emit_str_const_init(cx, e)) != NULL)
        return lit;
    if (e != NULL && !agg_lit_kind(lv_expr_kind(e)))
        cx->static_init = false;
    s = sub(cx, e);
    cx->static_init = saved;
    return s;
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
        const char *s = sub_init(cx, v[i]);

        if (!s)
            return NULL;
        acc = s_fmt(w, "%s%s%s", acc, i ? ", " : "", s);
    }
    /* C zero-fills the elements the literal did not write, which is exactly
       the NF_ZERO_FILL tail.  A local declaration already writes the brace
       form (emit_agg_init); static_init makes a nested literal do the same,
       because C99 6.7.9p2 initialises an array element of array type from a
       brace-enclosed list, not from an array expression (ISS-168, the same
       shape ISS-164 fixed at file scope). */
    if (cx->static_init)
        return s_fmt(w, "{ %s }", acc);   /* ISS-164, ISS-168: initialiser */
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
        const char *s = sub_init(cx, v[i]);

        if (!s)
            return NULL;
        acc = s_fmt(w, "%s%s.f%u = %s", acc, i ? ", " : "", i, s);
    }
    if (cx->static_init)
        return s_fmt(w, "{ %s }", acc);   /* ISS-164, ISS-168: initialiser */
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
    cw_include(w, "craft_bounds.h", true);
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
    case TY_PTR: {
        /* ISS-216: raw-pointer indexing `p[i]` is the built-in `*(p + i)`;
           C's subscript scales by the pointee size exactly as §7.3 requires,
           and there is no bounds check.  The base and key each occur once. */
        const char *k = sub(cx, key);

        return k ? s_fmt(w, "((%s)[%s])", b, k) : NULL;
    }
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

/* Walks E for range views whose bounds have an effect and emits one size_t
   temporary per bound, lower bound first, as statements before the current
   statement.  C leaves the evaluation order of call arguments unspecified, so
   passing two effectful bounds to the make-helper would let the upper bound
   run first; hoisting at statement level is the only ISO-C way to keep
   source order and single evaluation. */
static bool hoist_walk(EmitCx *cx, const HirExpr *e);

static bool hoist_one(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *lo = lv_expr_view_lo(e), *hi = lv_expr_view_hi(e);
    const char *lo_e, *hi_e, *lo_n = NULL, *hi_n = NULL;
    char buf[32];
    unsigned id;

    if (cx->nvb >= (uint32_t)(sizeof cx->vb / sizeof cx->vb[0]))
        return false;
    id = cx->ntemp++;
    if (lo && !simple_bound(lo)) {
        lo_e = emit_text(cx, lo);
        if (!lo_e)
            return false;
        snprintf(buf, sizeof buf, "sc_vb%u_lo", id);
        lo_n = arena_strndup(cx->arena, buf, strlen(buf));
    }
    if (hi && !simple_bound(hi)) {
        hi_e = emit_text(cx, hi);
        if (!hi_e)
            return false;
        snprintf(buf, sizeof buf, "sc_vb%u_hi", id);
        hi_n = arena_strndup(cx->arena, buf, strlen(buf));
    }
    /* Emit in source order: the lower bound's statement precedes the
       upper's, so an effect in each runs left to right. */
    if (lo_n) {
        cw_printf(w, CW_FUNCS, "%*s", cx->indent * 2, "");
        cw_printf(w, CW_FUNCS, "size_t %s = (size_t)(%s);\n", lo_n, lo_e);
    }
    if (hi_n) {
        cw_printf(w, CW_FUNCS, "%*s", cx->indent * 2, "");
        cw_printf(w, CW_FUNCS, "size_t %s = (size_t)(%s);\n", hi_n, hi_e);
    }
    cx->vb[cx->nvb].e = e;
    cx->vb[cx->nvb].lo = lo_n;
    cx->vb[cx->nvb].hi = hi_n;
    cx->nvb++;
    return true;
}

static bool hoist_walk(EmitCx *cx, const HirExpr *e) {
    const HirExpr *const *list;
    uint32_t n = 0, i;

    if (!e)
        return true;
    if (lv_expr_kind(e) == HK_VIEW || lv_expr_kind(e) == HX_SLICEOP) {
        const HirExpr *lo = lv_expr_view_lo(e), *hi = lv_expr_view_hi(e);

        if ((lo && !simple_bound(lo)) || (hi && !simple_bound(hi)))
            return hoist_one(cx, e);
    }
    if (!hoist_walk(cx, lv_expr_a(e)) || !hoist_walk(cx, lv_expr_b(e)) ||
        !hoist_walk(cx, lv_expr_c(e)))
        return false;
    list = lv_expr_list(e, &n);
    for (i = 0; list && i < n; i++)
        if (!hoist_walk(cx, list[i]))
            return false;
    return true;
}

bool emit_hoist_bounds(EmitCx *cx, const HirExpr *e) {
    if (!cx || !e)
        return true;
    cx->nvb = 0;
    return hoist_walk(cx, e);
}

/* HK_VIEW: `base[lo..hi]` and `base[lo..=hi]`.  The check runs before the
   pointer is formed, so an inverted or out-of-range range traps at its own
   source position; `..hi` starts at 0, `lo..` ends at the base length, and
   `..=hi` makes the upper bound exclusive with hi + 1.

   A bound that is not a place or a literal may have an effect (`s[f()..g()]`),
   and the check, the pointer and the length all name it.  Such bounds are
   passed to <slice type>_new / sc_str_new, whose parameters are evaluated once
   at the call, so each bound expression runs exactly once without needing a
   statement expression (a GNU extension) or statement-level temporaries. */
static const char *view_read(EmitCx *cx, const HirExpr *e) {
    Cw *w = cx->w;
    const HirExpr *base = lv_expr_a(e);
    const HirExpr *lo = lv_expr_view_lo(e), *hi = lv_expr_view_hi(e);
    const Type *bt, *rt;
    const char *b, *lo_s, *hi_s, *len_s, *hi_x, *ptr, *chk, *ct;
    const char *hlo = NULL, *hhi = NULL;
    bool incl;
    uint64_t n;
    uint32_t i;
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

    /* A bound with an effect was hoisted to a size_t temporary at the
       enclosing statement, in source order; look it up rather than rendering
       the bound here, where it would be evaluated more than once and in an
       order C does not specify. */
    for (i = 0; i < cx->nvb; i++)
        if (cx->vb[i].e == e) {
            hlo = cx->vb[i].lo;
            hhi = cx->vb[i].hi;
            break;
        }
    if ((lo && !simple_bound(lo) && hlo == NULL) ||
        (hi && !simple_bound(hi) && hhi == NULL))
        return NULL;

    lo_s = hlo ? hlo : (lo ? sub(cx, lo) : "0u");
    if (!lo_s)
        return NULL;
    hi_s = hhi ? hhi : (hi ? sub(cx, hi) : len_s);
    if (!hi_s)
        return NULL;
    /* hi is exclusive in the check: `..=` adds one here, once. */
    hi_x = incl ? s_fmt(w, "(((size_t)(%s)) + 1u)", hi_s)
                : s_fmt(w, "((size_t)(%s))", hi_s);
    cw_include(w, "craft_bounds.h", true);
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

/* ISS-168: the brace form a local declaration needs is the form ISS-164 gave
   a file-scope initialiser, one level down.  `var a: [2][2]i32 = [[1, 2],
   [3, 4]]` wrote the brace list the declaration requires but rendered each
   element as an array expression -- a compound literal -- so gcc said "array
   initialized from non-constant array expression" and the unit did not
   compile.  Setting static_init here makes every nested literal a brace list
   too; sub_init restores expression spelling below an ordinary operand, so
   the flag never leaks into a call argument or a cast operand.

   The flag's name still fits: an automatic object's initialiser is not a
   constant expression, but the *shape* the renderers choose (a brace list
   rather than a compound literal) is the same, and it is what C99 6.7.9p2
   requires for an aggregate element whether the object is static or not. */
static bool agg_init_brace(EmitCx *cx, const HirExpr *e, CwSec sec) {
    Cw *w;
    const HirExpr *const *v;
    uint32_t n, i;
    uint64_t len;

    w = cx->w;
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
            const char *s = sub_init(cx, v[i]);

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
            const char *s = sub_init(cx, v[i]);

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

/* The one entry point: bind the C types, then lower the brace list with the
   initialiser flag set, so a nested literal is spelled as a brace list too. */
bool emit_agg_init(EmitCx *cx, const HirExpr *e, CwSec sec) {
    bool saved;
    bool ok;

    if (!cx || !cx->w || !e)
        return false;
    bind_types(cx->w, cx->tc);
    saved = cx->static_init;
    cx->static_init = true;
    ok = agg_init_brace(cx, e, sec);
    cx->static_init = saved;
    return ok;
}
