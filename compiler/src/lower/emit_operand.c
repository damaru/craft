/* SIR operands, constants, copy and move, and the small shared
 * text helpers the other emitters use.
 *
 * SIR has already linearised evaluation order, so an operand is a C
 * expression: SO_COPY and SO_MOVE name the place (the move is SIR's
 * ownership bookkeeping, not a C difference), SO_CONST is the literal
 * spelling. Float constants arrive as an IEEE-754 binary64 bit pattern in a
 * CV_INT (see sir/build_operand.c); non-finite values spell the SC_INF_/
 * SC_NAN_ macros of craft_base.h and never need <math.h> (protocol 9). */

#include "lower/emit_int.h"
#include "lower/mono.h"
#include "base/strbuf.h"

#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ct/value.h"
#include "sema/traits.h"

/* ---- arena formatting and output ---- */

static char *vfmt(Emit *e, const char *fmt, va_list ap) {
    va_list cp;
    int n;
    char *s;

    va_copy(cp, ap);
    n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0)
        return arena_strndup(e->a, "", 0);
    s = arena_alloc(e->a, (size_t)n + 1);
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    return s;
}

char *em_fmt(Emit *e, const char *fmt, ...) {
    va_list ap;
    char *s;

    va_start(ap, fmt);
    s = vfmt(e, fmt, ap);
    va_end(ap);
    return s;
}

void em_printf(Emit *e, const char *fmt, ...) {
    char pad[64];
    char *s;
    size_t k, i;
    va_list ap;

    if (!e || !e->cw)
        return;
    va_start(ap, fmt);
    s = vfmt(e, fmt, ap);
    va_end(ap);
    k = e->indent ? (size_t)e->indent * 4u : 0u;
    if (k >= sizeof pad)
        k = sizeof pad - 1;
    for (i = 0; i < k; i++)
        pad[i] = ' ';
    pad[k] = 0;
    cw_printf(e->cw, CW_FUNCS, "%s%s\n", pad, s);
}

const char *em_file(Emit *e) {
    Arena *a = cw_arena(e->cw);
    Mangler *m = mg_new(a);
    const char *name;
    const char *path = (e->o && e->o->display_path) ? e->o->display_path : "";
    const char *lit;

    mg_helper(m, "file");
    name = mg_finish(m);
    if (cw_once(e->cw, name)) {
        lit = cstr_bytes(e->cw, (const uint8_t *)path, strlen(path));
        cw_printf(e->cw, CW_DATA, "static const char %s[] = %s;\n", name, lit);
    }
    return name;
}

void em_line_col(Emit *e, unsigned *line, unsigned *col) {
    Pos p = e->org ? lv_origin_pos(e->org) : (Pos){ 0, 0 };
    unsigned l = 1, c = 1;

    if (e->cw)
        cw_pos_loc(e->cw, p, NULL, &l, &c);
    if (line)
        *line = l ? l : 1;
    if (col)
        *col = c ? c : 1;
}

/* ---- type helpers ---- */

const Type *em_ty(const Emit *e, const Type *t) {
    if (!t)
        return NULL;
    if (e && e->mono)
        return mono_ty(e->mono, t);
    return t;
}

const char *em_type_name(Emit *e, const Type *t) {
    if (!e || !t)
        return NULL;
    t = em_ty(e, t);
    t = t ? ty_prune(t) : NULL;
    if (!t)
        return NULL;
    if (t->kind == TY_VEC || t->kind == TY_MASK)
        return emit_vec_type(e, t);
    if (e->cw)
        return cty_name(e->cw, t);
    return NULL;
}

const char *em_type_decl(Emit *e, const Type *t, const char *name) {
    const char *base;

    if (!e || !t)
        return NULL;
    t = em_ty(e, t);
    t = t ? ty_prune(t) : NULL;
    if (!t)
        return NULL;
    if (t->kind == TY_VEC || t->kind == TY_MASK) {
        base = emit_vec_type(e, t);
        return base ? em_fmt(e, "%s %s", base, name ? name : "") : NULL;
    }
    if (e->cw)
        return cty_decl(e->cw, t, name);
    return NULL;
}

IntKind em_int_kind(const Type *t) {
    if (!t)
        return IK_COUNT;
    t = ty_prune(t);
    if (!t || t->kind != TY_PRIM)
        return IK_COUNT;
    switch ((PrimKind)t->prim) {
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
    case P_CHAR: return IK_CHAR;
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
    default: return IK_COUNT;
    }
}

bool em_is_int(const Type *t) {
    return em_int_kind(t) != IK_COUNT;
}

bool em_is_bool(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && (PrimKind)t->prim == P_BOOL;
}

bool em_is_float(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    return t && t->kind == TY_PRIM &&
           ((PrimKind)t->prim == P_F32 || (PrimKind)t->prim == P_F64);
}

bool em_is_f32(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && (PrimKind)t->prim == P_F32;
}

bool em_is_ptr(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    if (!t)
        return false;
    return t->kind == TY_PTR || t->kind == TY_REF || t->kind == TY_MUT ||
           t->kind == TY_OWN || t->kind == TY_GC;
}

bool em_is_void(const Type *t) {
    if (!t)
        return true;
    t = ty_prune(t);
    return !t || (t->kind == TY_PRIM && (PrimKind)t->prim == P_VOID) ||
           t->kind == TY_ERR;
}

bool em_is_aggregate(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_ADT:
        return true;
    case TY_ARRAY:
    case TY_TUPLE:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
    case TY_VEC:
    case TY_MASK:
        return true;
    default:
        return false;
    }
}

static TyCtx *tc_of(Emit *e) {
    if (e && e->tc)
        return e->tc;
    return (e && e->cw) ? cw_tyctx(e->cw) : NULL;
}

static const TyHost *host_of(Emit *e) {
    TyCtx *tc = tc_of(e);

    return tc ? tyctx_host(tc) : NULL;
}

bool em_interior_mut(Emit *e, const Type *t) {
    if (!e || !e->tv || !e->tv->interior_mut || !t)
        return false;
    return e->tv->interior_mut(e->tv->cx, t);
}

bool em_is_gc_carrying(const Emit *e, const Type *t) {
    const Type *mt;
    TyCtx *tc;

    if (!e || !t)
        return false;
    mt = em_ty(e, t);
    mt = ty_prune(mt);
    if (!mt)
        return false;
    if (e->tv && e->tv->gc_carrying)
        return e->tv->gc_carrying(e->tv->cx, mt);
    tc = e->tc ? e->tc : e->tctx;
    if (!tc && e->cw)
        tc = cw_tyctx(e->cw);
    if (!tc)
        return false;
    return ty_is_gc_carrying(tc, mt);
}

bool em_is_plain_enum(Emit *e, const Type *t) {
    const TyHost *h = host_of(e);
    uint32_t nv, v;

    if (!t)
        return false;
    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || !h || !h->flags || !h->nvariants ||
        !h->variant_nfields)
        return false;
    if (!(h->flags(h->self, t->decl, NULL) & ADF_ENUM))
        return false;
    nv = h->nvariants(h->self, t->decl);
    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

Type *em_enum_underlying(Emit *e, const Type *enum_ty) {
    const TyHost *h = host_of(e);

    if (!enum_ty || enum_ty->kind != TY_ADT || !h || !h->enum_underlying)
        return NULL;
    return (Type *)h->enum_underlying(h->self, enum_ty->decl);
}

/* ---- constants ---- */

static const char *float_const(Emit *e, uint64_t bits, bool is_f32) {
    double d;

    memcpy(&d, &bits, sizeof d);
    if (is_f32) {
        float f = (float)d;
        double fd = (double)f;

        if (isnan(fd) || isinf(fd)) {
            cw_include(e->cw, "craft_base.h", false);
            return isnan(fd) ? "SC_NAN_F32" : (signbit(fd) ? "(-SC_INF_F32)" : "SC_INF_F32");
        }
        return cfloat_lit(e->cw, fd, true);
    }
    if (isnan(d) || isinf(d)) {
        cw_include(e->cw, "craft_base.h", false);
        return isnan(d) ? "SC_NAN_F64" : (signbit(d) ? "(-SC_INF_F64)" : "SC_INF_F64");
    }
    return cfloat_lit(e->cw, d, false);
}

static const char *zero_const(Emit *e, const Type *ty);

static const char *string_const(Emit *e, const uint8_t *p, size_t n, const Type *ty) {
    const char *lit;
    const Type *t = ty ? ty_prune(ty) : NULL;
    const char *ct = t ? em_type_name(e, t) : NULL;
    const char *ptr_ty = "const uint8_t *";
    const char *elem = NULL;

    /* An aggregate-query result (meta.fields_of/variants_of/params_of) has
       no run-time element values: the materialiser keeps a typed [N]Elem
       node with a NULL byte payload; only its length is meaningful. */
    if (!p && n)
        return zero_const(e, ty);
    if (t && t->kind == TY_STR) {
        (void)em_type_name(e, t);
        ptr_ty = "const char *";
    }
    if (t && t->kind == TY_ARRAY) {
        uint64_t alen = (t->len && t->len->k == CONST_VAL) ? t->len->val : 0;
        Sb b = { 0 };
        size_t i;
        const char *body;

        if (!ct)
            return zero_const(e, ty);
        if (alen == 0)
            return em_fmt(e, "((%s){ ._dummy = 0 })", ct);
        sb_puts(&b, "{ .a = {");
        for (i = 0; i < n && i < (size_t)alen; i++)
            sb_printf(&b, "%s0x%02x", i ? ", " : " ", (unsigned)(p ? p[i] : 0));
        sb_puts(&b, " } }");
        body = arena_strndup(e->a, sb_str(&b), sb_len(&b));
        sb_free(&b);
        return em_fmt(e, "((%s)%s)", ct, body);
    }
    lit = cstr_bytes(e->cw, p, n);
    if (t && (t->kind == TY_SLICE || t->kind == TY_SLICE_MUT) && t->elem) {
        elem = em_type_name(e, t->elem);
        if (elem)
            ptr_ty = em_fmt(e, "%s *", elem);
    }
    if (!ct)
        ct = (t && t->kind == TY_STR) ? "sc_str" : "sc_str";
    return em_fmt(e, "((%s){ (%s)%s, (size_t)%" PRIu64 "u })", ct, ptr_ty, lit,
                  (uint64_t)n);
}

static const char *zero_const(Emit *e, const Type *ty) {
    const char *ct;

    if (!ty)
        return "0";
    ct = em_type_name(e, ty);
    if (!ct)
        return "0";
    if (em_is_aggregate(ty) || em_is_void(ty))
        return em_fmt(e, "((%s){0})", ct);
    return em_fmt(e, "((%s)0)", ct);
}

const char *emit_const_text(Emit *e, const CtVal *k, const Type *ty) {
    if (!k) {
        const HirExpr *hx = e && e->org ? lv_origin_expr(e->org) : NULL;

        if (hx && (hx->kind == HX_DEF || hx->kind == HX_QUAL) && hx->def) {
            const HirDef *d = hx->def;

            if (d->kind == DK_FN || d->kind == DK_METHOD ||
                d->kind == DK_FOREIGN_FN) {
                const char *n = name_def(e, d);

                if (n && *n)
                    return n;
            }
        }
        return zero_const(e, ty);
    }
    switch (k->k) {
    case CV_INT: {
        if (em_is_float(ty)) {
            bool f32 = em_is_f32(ty);

            return float_const(e, (uint64_t)k->as.i, f32);
        }
        if (em_is_bool(ty))
            return k->as.i ? "true" : "false";
        {
            IntKind ik = em_int_kind(ty);
            uint64_t mag;
            bool neg = false;

            if (k->sgn) {
                if (k->as.i < 0) {
                    neg = true;
                    mag = (uint64_t)(-(k->as.i + 1)) + 1u;
                } else {
                    mag = (uint64_t)k->as.i;
                }
            } else {
                mag = (uint64_t)k->as.i;
            }
            if (ik != IK_COUNT)
                return cint_lit(e->cw, ik, mag, neg);
            {
                /* plain enum (or an unknown integer-like type): cast the
                   written discriminant to the C enum type (Q200). */
                const char *ct = ty ? em_type_name(e, ty) : NULL;

                if (!ct)
                    return cint_lit(e->cw, IK_U64, mag, neg);
                if (neg)
                    return em_fmt(e, "((%s)(-(int64_t)%" PRIu64 "))", ct, mag);
                return em_fmt(e, "((%s)%" PRIu64 "u)", ct, mag);
            }
        }
    }
    case CV_BOOL:
        if (em_is_bool(ty) || !ty)
            return k->as.b ? "true" : "false";
        return em_fmt(e, "((%s)%s)", em_type_name(e, ty), k->as.b ? "true" : "false");
    case CV_CHAR:
        return cint_lit(e->cw, IK_CHAR, (uint64_t)k->as.ch, false);
    case CV_STR:
    case CV_BYTES:
        return string_const(e, (const uint8_t *)k->as.s.p, k->as.s.n, ty);
    case CV_ARRAY:
    case CV_TUPLE: {
        const char *ct = ty ? em_type_name(e, ty) : NULL;
        char *s = NULL;

        if (!ct || k->as.arr.n == 0)
            return zero_const(e, ty);
        for (size_t i = 0; i < k->as.arr.n; i++) {
            const Type *et = NULL;
            const char *sub;

            if (ty && ty->kind == TY_ARRAY)
                et = em_ty(e, ty->elem);
            else if (ty && ty->kind == TY_TUPLE && i < ty->n)
                et = em_ty(e, ty->kids[i]);
            sub = emit_const_text(e, &k->as.arr.v[i], et);
            s = s ? em_fmt(e, "%s, %s", s, sub) : em_fmt(e, "%s", sub);
        }
        return em_fmt(e, "((%s){ %s })", ct, s ? s : "");
    }
    case CV_STRUCT: {
        const char *ct = ty ? em_type_name(e, ty) : NULL;
        char *s = NULL;

        if (!ct || k->as.agg.n == 0)
            return zero_const(e, ty);
        for (size_t i = 0; i < k->as.agg.n; i++) {
            const Type *ft = NULL;
            const char *sub, *nm;

            if (ty && ty->kind == TY_ADT) {
                const TyHost *h = host_of(e);

                if (h && h->field)
                    ft = em_ty(e, h->field(h->self, ty, (uint32_t)i));
            }
            nm = ty && ty->kind == TY_ADT
                     ? emit_field_cname(e, ty, (uint32_t)i)
                     : em_fmt(e, "_%u", (unsigned)i);
            sub = emit_const_text(e, &k->as.agg.v[i], ft);
            s = s ? em_fmt(e, "%s, .%s = %s", s, nm, sub)
                  : em_fmt(e, ".%s = %s", nm, sub);
        }
        return em_fmt(e, "((%s){ %s })", ct, s ? s : "");
    }
    case CV_ENUM: {
        const char *ct = ty ? em_type_name(e, ty) : NULL;

        if (!ct)
            return "0";
        return em_fmt(e, "((%s)%" PRIu32 "u)", ct, k->as.agg.variant);
    }
    default:
        return zero_const(e, ty);
    }
}

/* A sizeof/alignof expression lowers to an opaque constant whose origin
   still names the HIR node; the operand type of that node's tyarg is the
   type measured (Q146). */
static const char *size_align_text(Emit *e, const Type *ty) {
    const HirExpr *hx = e->org ? lv_origin_expr(e->org) : NULL;
    uint32_t kind = lv_expr_kind(hx);
    const Type *t = (hx && hx->tyarg) ? hx->tyarg->ty : NULL;
    const char *ct;

    if (!t)
        return zero_const(e, ty);
    t = em_ty(e, t);
    ct = em_type_name(e, t);
    if (!ct)
        return zero_const(e, ty);
    if (kind == HX_ALIGNOF) {
        cw_include(e->cw, "craft_base.h", false);
        return em_fmt(e, "((size_t)SC_ALIGNOF(%s))", ct);
    }
    return em_fmt(e, "((size_t)sizeof(%s))", ct);
}

static const char *cparam_value_text(Emit *e, uint64_t bits, const Type *ty) {
    CtVal c;

    memset(&c, 0, sizeof c);
    ty = ty ? ty_prune(ty) : NULL;
    if (em_is_bool(ty)) {
        c.k = CV_BOOL;
        c.as.b = bits != 0;
        return emit_const_text(e, &c, ty);
    }
    if (ty && ty->kind == TY_PRIM && ty->prim == P_CHAR) {
        c.k = CV_CHAR;
        c.as.ch = (uint32_t)bits;
        return emit_const_text(e, &c, ty);
    }
    c.k = CV_INT;
    c.bits = 64;
    c.sgn = ty && ty->kind == TY_PRIM ? prim_is_signed((PrimKind)ty->prim) : false;
    c.as.i = (int64_t)bits;
    return emit_const_text(e, &c, ty);
}

/* Q205: a const parameter used as a run-time value is materialized as its
   instantiation's argument. Inside a generic body the term may name the
   enclosing definition's parameter; e->inst / e->mono carry the instance. */
static const char *cparam_text(Emit *e, const ConstTerm *ct, const Type *ty) {
    TyCtx *tc = tc_of(e);
    const ConstTerm *val = ct;

    if (!tc || !val)
        return zero_const(e, ty);
    if (e->inst) {
        uint32_t nc = 0;
        const ConstTerm *const *ca = inst_cargs(e->inst, &nc);

        if (ca && nc)
            val = cterm_subst_idx(tc, val, ca, nc);
    }
    val = cterm_prune(tc, val);
    if (val && val->k == CONST_VAL)
        return cparam_value_text(e, val->val, ty);
    return zero_const(e, ty);
}

const char *emit_operand_text(Emit *e, const SirOperand *o) {
    const Type *ty;

    if (!e || !o)
        return "0";
    ty = em_ty(e, (const Type *)lv_operand_ty(o));
    switch (lv_operand_kind(o)) {
    case SO_CONST: {
        SirConst k = lv_operand_const(o);
        const ConstTerm *ct = lv_operand_cterm(o);

        if (ct)
            return cparam_text(e, ct, ty);
        if (!k && e->org) {
            uint32_t hk = lv_expr_kind(lv_origin_expr(e->org));

            if (hk == HX_SIZEOF || hk == HX_ALIGNOF)
                return size_align_text(e, ty);
        }
        return emit_const_text(e, k, ty);
    }
    case SO_COPY:
    case SO_MOVE:
        return emit_place_text(e, lv_operand_place(o));
    default:
        return "0";
    }
}

bool emit_rv_use(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirOperand *op = lv_rvalue_op(rv, 0);

    if (!dst || !op)
        return false;
    /* A range view has no SIR rvalue kind (borrowck header gap): the builder
       leaves an opaque constant and the HK_VIEW node in the origin. */
    if (lv_operand_kind(op) == SO_CONST && lv_operand_const(op) == NULL &&
        e->org && lv_expr_kind(lv_origin_expr(e->org)) == HK_VIEW) {
        if (emit_rv_slice(e, dst, rv))
            return true;
    }
    {
        const Type *rt = em_ty(e, lv_rvalue_ty(rv));
        const Type *ot = em_ty(e, (const Type *)lv_operand_ty(op));

        if (rt && ot && rt->kind == TY_STR && ot->kind == TY_SLICE) {
            const char *x = emit_operand_text(e, op);
            const char *ct = em_type_name(e, rt);

            em_printf(e, "%s = ((%s){ (const char *)((%s).ptr), (%s).len });",
                      emit_place_text(e, dst), ct ? ct : "sc_str", x, x);
            return true;
        }
    }
    em_printf(e, "%s = %s;", emit_place_text(e, dst), emit_operand_text(e, op));
    return true;
}
