#include "lower/emit.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/ctype.h"
#include "sema/types.h"
#include "syntax/ast.h"

/* ISS-211(1): emit_expr.c's braced constant spelling of a `str` literal, used
   at a field position of a brace initialiser so a `str` inside an aggregate
   is a constant expression instead of a `sc_str_from_c` call (declared here
   as the other cross-file emitter helpers are, leaving emit.h unchanged). */
const char *emit_str_const_init(EmitCx *cx, const HirExpr *e);

/* n1b: struct and union literals and struct-field access in expression
   position.  This is the only renderer for a struct literal (LE-C2: the
   separate text builder in emit_type.c that put_expr used to be is gone), so
   a field value is rendered by the same expression dispatcher as any other
   value.  Atom syntax follows its compound-literal convention: a plain decimal
   integer, the source float text, and `(-x)` for a negation. */

static const TyHost *host_of(const EmitCx *cx) {
    return cx && cx->tctx ? tyctx_host(cx->tctx) : NULL;
}

static const char *sym_of(const EmitCx *cx, Sym s) {
    if (!cx || !cx->tctx || s == 0)
        return "";
    return tyctx_sym_str(cx->tctx, s);
}

static const char *fmt(EmitCx *cx, const char *f, ...) {
    char *s;
    va_list ap, aq;
    int n;

    va_start(ap, f);
    va_copy(aq, ap);
    n = vsnprintf(NULL, 0, f, ap);
    va_end(ap);
    if (n < 0) {
        va_end(aq);
        return NULL;
    }
    s = arena_alloc(cx->arena, (size_t)n + 1);
    vsnprintf(s, (size_t)n + 1, f, aq);
    va_end(aq);
    return s;
}

static bool pointerish(const Type *t) {
    switch (lv_ty_kind(t)) {
    case TY_PTR: case TY_REF: case TY_MUT: case TY_OWN: case TY_GC:
        return true;
    default:
        return false;
    }
}

static const char *zero_text(const Type *t) {
    switch (lv_ty_kind(t)) {
    case TY_ADT: case TY_ARRAY: case TY_TUPLE: case TY_SLICE: case TY_STR:
        return "{0}";
    default:
        return "0";
    }
}

static const char *render(EmitCx *cx, const HirExpr *e);
static const char *lit(EmitCx *cx, const HirExpr *e);
static const char *member(EmitCx *cx, const HirExpr *e);
static const char *render_init(EmitCx *cx, const HirExpr *e);

static const char *def_name(EmitCx *cx, const HirExpr *e) {
    const HirDef *d = lv_expr_def(e);
    DefKind k;

    if (!d)
        return NULL;
    k = lv_def_kind(d);
    if (k == DK_LOCAL || k == DK_PARAM || k == DK_FN || k == DK_FOREIGN_FN ||
        k == DK_CONST || k == DK_VAR) {
        const char *nm = emit_name(cx, d);

        /* ISS-179: an array-typed parameter is a box struct; its array is the
           box's `d` member. */
        if (nm != NULL && k == DK_PARAM &&
            lv_ty_kind(lv_def_type(d)) == TY_ARRAY)
            return fmt(cx, "%s.d", nm);
        return nm;
    }
    return NULL;
}

static const char *render(EmitCx *cx, const HirExpr *e) {
    uint32_t k;

    if (!cx || !e)
        return NULL;
    k = lv_expr_kind(e);
    switch (k) {
    case HX_INT:
        return fmt(cx, "%" PRIu64, lv_expr_u64(e));
    case HX_FLOAT: {
        const char *s = lv_expr_float(e);

        return s ? arena_strndup(cx->arena, s, strlen(s)) : NULL;
    }
    case HX_BOOL:
        cw_include(cx->w, "stdbool.h", true);   /* ISS-195, as in emit_expr.c */
        return lv_expr_bool(e) ? "true" : "false";
    case HX_CHAR:
        return fmt(cx, "%u", (unsigned)lv_expr_char(e));
    case HX_LOCAL:
    case HX_DEF:
        return def_name(cx, e);
    case HX_QUAL:
        if (lv_expr_a(e) != NULL && lv_expr_name(e) != 0)
            return member(cx, e);
        return def_name(cx, e);
    case HX_MEMBER:
        return member(cx, e);
    case HX_STRUCTLIT:
        return lit(cx, e);
    case HX_UNARY:
        if (lv_expr_op(e) == UN_NEG) {
            const char *x = render(cx, lv_expr_a(e));

            return x ? fmt(cx, "(-%s)", x) : NULL;
        }
        return emit_text(cx, e);
    case HK_COERCE: {
        uint32_t co = lv_expr_co_kind(e);

        if (co == CO_ADD_CONST || co == CO_FN_LIT || co == CO_REBORROW)
            return render(cx, lv_expr_co_operand(e));
        return emit_text(cx, e);
    }
    default:
        /* Anything this file does not specialise still renders through the
           general dispatcher, so a call or a binary expression can appear as a
           field initialiser or a member base instead of failing the build. */
        return emit_text(cx, e);
    }
}

/* ISS-168: the value of a designated field in a brace initialiser is itself
   in initialiser position only when it is an aggregate literal.  Any other
   field value is an ordinary expression, so a literal inside it (a call
   argument, a cast operand) keeps its compound-literal spelling -- a bare
   brace list there is not C.  Same rule as emit_index_expr.c's sub_init.

   ISS-190(a): the decision is made from the value's own kind, not inherited
   from the enclosing `static_init`.  A member designator `.a = ...` is an
   initialiser element whether the literal around it is a file-scope brace
   initialiser (`= { ... }`) or a compound literal (`((T){ ... })`), and C99
   6.7.9p2 initialises a member of array type only from a brace-enclosed list.
   With the flag inherited from the outer context, `S { a: [1, 2], n: 3 }` at
   block scope produced `.a = ((int32_t [2]){ 1, 2 })` and gcc rejected it;
   forcing the flag here for an aggregate literal (and clearing it for
   anything else) is the rule ISS-168 applied one level down.  A transparent
   coercion is looked through, because `render` renders its operand directly. */
static bool agg_lit_kind(const HirExpr *e) {
    uint32_t k = e ? lv_expr_kind(e) : HX_ERR;

    while (e != NULL && k == HK_COERCE) {
        uint32_t co = lv_expr_co_kind(e);

        if (co != CO_ADD_CONST && co != CO_FN_LIT && co != CO_REBORROW)
            return false;
        e = lv_expr_co_operand(e);
        k = e ? lv_expr_kind(e) : HX_ERR;
    }
    return k == HX_ARRAY || k == HX_TUPLE || k == HX_STRUCTLIT;
}

static const char *render_init(EmitCx *cx, const HirExpr *e) {
    bool saved = cx->static_init;
    const char *s, *lit;

    /* ISS-211(1): the value of a designated field is a brace-initialiser
       element when the enclosing literal is written as a brace list.  A
       string literal there must be the braced sc_str constant -- C99 6.6p7
       rejects the `sc_str_from_c(...)` call in a static initialiser. */
    if (saved && (lit = emit_str_const_init(cx, e)) != NULL)
        return lit;
    cx->static_init = agg_lit_kind(e);
    s = render(cx, e);
    cx->static_init = saved;
    return s;
}

static bool field_index(const EmitCx *cx, const TyHost *h, const void *decl,
                        uint32_t nf, const char *name, uint32_t *out) {
    uint32_t i;

    for (i = 0; i < nf; i++)
        if (strcmp(name, sym_of(cx, h->field_name(h->self, decl, i))) == 0) {
            *out = i;
            return true;
        }
    return false;
}

/* A literal is a compound literal in declaration-field order.  A struct names
   every field so an omitted one is explicitly zeroed; a union names only the
   supplied ones, because a later designated member would overwrite the active
   one. */
static const char *lit(EmitCx *cx, const HirExpr *e) {
    const Type *t = lv_expr_type(e);
    const void *decl = lv_ty_adt_decl(t);
    const TyHost *h = host_of(cx);
    const HirExpr *const *vals;
    const Sym *fnames;
    const char *tag;
    uint32_t flags, nv = 0, nfn = 0, nf, i, j;
    bool uni, first = true;
    Sb b;

    if (!h || !decl || lv_ty_kind(t) != TY_ADT)
        return NULL;
    if (!h->flags || !h->nfields || !h->field_name)
        return NULL;
    flags = h->flags(h->self, decl, NULL);
    if (!(flags & (ADF_STRUCT | ADF_UNION)))
        return NULL;
    tag = ctype_adt_tag(cx->w, t);
    if (tag == NULL)
        return NULL;
    nf = h->nfields(h->self, t);
    if (nf == 0) {
        /* Q68: a field-less struct lowers to a one-member `uint8_t` struct,
           so its literal is one initialiser for that member.  `{ 0 }` names no
           field, which keeps the placeholder out of the generated expression;
           the alternative was E600-slice on a type the spec calls legal. */
        if (cx->static_init)
            return "{ 0 }";                 /* ISS-164: file-scope initialiser */
        return fmt(cx, "((%s){ 0 })", tag);
    }
    vals = lv_expr_list(e, &nv);
    fnames = lv_expr_fnames(e, &nfn);
    if (nfn != nv || (!fnames && nv > nf))
        return NULL;
    for (j = 0; fnames && j < nv; j++) {
        uint32_t dummy;

        if (!field_index(cx, h, decl, nf, sym_of(cx, fnames[j]), &dummy))
            return NULL;
    }

    uni = (flags & ADF_UNION) != 0;
    sb_init(&b);
    /* ISS-164: a file-scope initialiser must be a constant expression, so at
       static storage duration the literal is written as the brace initialiser
       the declaration already accepts (`= { .x = 7 }`) instead of a compound
       literal (`= ((T){ .x = 7 })`, which is not an initializer element
       constant).  Nested literals see the same flag through `render`. */
    if (cx->static_init)
        sb_puts(&b, "{");
    else
        sb_printf(&b, "((%s){", tag);
    for (i = 0; i < nf; i++) {
        const char *fnm = sym_of(cx, h->field_name(h->self, decl, i));
        const HirExpr *v = NULL;
        const char *txt;

        if (fnm[0] == 0) {
            sb_free(&b);
            return NULL;
        }
        if (fnames) {
            for (j = 0; j < nv; j++)
                if (strcmp(fnm, sym_of(cx, fnames[j])) == 0) {
                    v = vals[j];
                    break;
                }
        } else if (i < nv) {
            v = vals[i];
        }
        if (v == NULL && uni)
            continue;
        txt = v ? render_init(cx, v) : NULL;
        if (v && !txt) {
            sb_free(&b);
            return NULL;
        }
        sb_printf(&b, "%s .%s = ", first ? "" : ",", fnm);
        if (txt)
            sb_puts(&b, txt);
        else
            sb_puts(&b, zero_text(h->field ? h->field(h->self, t, i) : NULL));
        first = false;
    }
    if (first) {
        sb_free(&b);
        return NULL;
    }
    sb_puts(&b, cx->static_init ? " }" : " })");
    {
        const char *r = arena_strndup(cx->arena, sb_str(&b), sb_len(&b));

        sb_free(&b);
        return r;
    }
}

/* `v.f` for a value base, `p->f` for a base whose checked type is a pointer.
   The name must be a declaration field, which keeps a method or a non-field
   path out of this claim. */
static const char *member(EmitCx *cx, const HirExpr *e) {
    const HirExpr *base = lv_expr_a(e);
    const char *name = sym_of(cx, lv_expr_name(e));
    const Type *bt, *st;
    const void *decl;
    const TyHost *h = host_of(cx);
    uint32_t nf, i;
    bool ptr;
    const char *btxt;
    Sb b;
    const char *r;

    if (!base || name[0] == 0)
        return NULL;
    bt = lv_expr_type(base);
    /* `.len` is not a declaration field: the checker synthesises it for a
       slice, a str and possibly-deref'd array, and it lowers to the width the
       runtime already carries. */
    if (strcmp(name, "len") == 0) {
        const Type *lt = pointerish(bt) ? lv_ty_elem(bt) : bt;
        uint64_t n;
        const char *btxt;

        switch (lv_ty_kind(lt)) {
        case TY_SLICE:
        case TY_SLICE_MUT:
        case TY_STR:
            btxt = render(cx, base);
            if (!btxt)
                return NULL;
            sb_init(&b);
            sb_printf(&b, "(%s).len", btxt);
            r = arena_strndup(cx->arena, sb_str(&b), sb_len(&b));
            sb_free(&b);
            return r;
        case TY_ARRAY:
            if (!lv_ty_len_val(lt, &n))
                return NULL;
            sb_init(&b);
            sb_printf(&b, "((size_t)%" PRIu64 "u)", n);
            r = arena_strndup(cx->arena, sb_str(&b), sb_len(&b));
            sb_free(&b);
            return r;
        default:
            return NULL;
        }
    }
    if (!h || !h->flags || !h->nfields || !h->field_name)
        return NULL;
    ptr = pointerish(bt);
    st = ptr ? lv_ty_elem(bt) : bt;
    if (lv_ty_kind(st) != TY_ADT)
        return NULL;
    decl = lv_ty_adt_decl(st);
    if (!decl || !(h->flags(h->self, decl, NULL) & (ADF_STRUCT | ADF_UNION)))
        return NULL;
    nf = h->nfields(h->self, st);
    for (i = 0; i < nf; i++)
        if (strcmp(name, sym_of(cx, h->field_name(h->self, decl, i))) == 0)
            break;
    if (i == nf)
        return NULL;
    btxt = render(cx, base);
    if (!btxt)
        return NULL;
    sb_init(&b);
    sb_printf(&b, "(%s)%s%s", btxt, ptr ? "->" : ".", name);
    r = arena_strndup(cx->arena, sb_str(&b), sb_len(&b));
    sb_free(&b);
    return r;
}

const char *ex_struct(EmitCx *cx, const HirExpr *e) {
    if (!cx || !e)
        return NULL;
    switch (lv_expr_kind(e)) {
    case HX_STRUCTLIT:
        return lit(cx, e);
    case HX_MEMBER:
        return member(cx, e);
    case HX_QUAL:
        if (lv_expr_a(e) != NULL && lv_expr_name(e) != 0)
            return member(cx, e);
        return NULL;
    default:
        return NULL;
    }
}
