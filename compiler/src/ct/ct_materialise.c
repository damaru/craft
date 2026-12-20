#include "ct_materialise.h"

#include <string.h>
#include "base/intern.h"

#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/types.h"

/* e16: materialise the value subset that can reach run-time code.  Every
   node built here carries a resolved Type (never a TY_VAR), because
   hir_verify_core aborts on a reachable expression without one.  Bytes and
   arrays of u8 become HX_CTBYTES: a static byte array that keeps embedded
   NULs, which a C string literal cannot. */

enum { MAT_OK = 0, MAT_REPORTED = 1, MAT_REFUSED = 2 };

static Pos at_of(const Expansion *out) {
    return out && out->call ? node_pos(out->call) : (Pos){ 0, 0 };
}

static PrimKind int_prim(int bits, bool sgn) {
    switch (bits) {
    case 8:  return sgn ? P_I8 : P_U8;
    case 16: return sgn ? P_I16 : P_U16;
    case 32: return sgn ? P_I32 : P_U32;
    case 64: return sgn ? P_I64 : P_U64;
    default: return P_I32;
    }
}

static HirExpr *lit_new(Sema *s, HirExprKind k, Pos at, const Type *ty) {
    HirExpr *e = hexpr_new(s, k, at);

    e->ty = ty;
    return e;
}

/* Copy bytes into the Sema arena and point the literal at them.  The NUL is
   only a terminator; .n keeps the exact length, so embedded NULs survive. */
static void set_bytes(Sema *s, HirExpr *e, const uint8_t *src, size_t n) {
    uint8_t *p = arena_alloc(s->arena, n + 1);

    if (n)
        memcpy(p, src, n);

    e->lit.u.s.p = p;
    e->lit.u.s.n = n;
}

static int mat_int(Sema *s, TyCtx *tctx, const CtVal *v, Pos at, Expansion *out) {
    const Type *ty = ty_prim(tctx, int_prim(v->bits, v->sgn));
    bool neg = v->sgn && v->as.i < 0;
    uint64_t mag = neg ? (uint64_t)0 - (uint64_t)v->as.i : (uint64_t)v->as.i;
    HirExpr *e = lit_new(s, HX_INT, at, ty);

    e->lit.u.i.mag = mag;
    e->lit.u.i.base = 10;
    if (!neg) {
        out->out_expr = e;
        return MAT_OK;
    }
    {
        HirExpr *u = lit_new(s, HX_UNARY, at, ty);

        u->op = UN_NEG;
        u->a = e;
        out->out_expr = u;
    }
    return MAT_OK;
}

static int mat_str(Sema *s, TyCtx *tctx, const CtVal *v, Pos at, Expansion *out) {
    HirExpr *e = lit_new(s, HX_STR, at, ty_str(tctx, region_static(tctx)));

    set_bytes(s, e, (const uint8_t *)v->as.s.p, v->as.s.n);
    out->out_expr = e;
    return MAT_OK;
}

/* A unit enum variant is a value: materialise it as the reference to the
 * variant definition, typed as its enum.  Payload variants are refused. */
static int mat_enum(Sema *s, TyCtx *tctx, const CtVal *v, Pos at, Expansion *out) {
    const HirDef *en = v->as.agg.def;
    HirExpr *e;

    if (!en || en->kind != DK_ENUM || v->as.agg.variant >= en->as.en.variants.n)
        return MAT_REFUSED;
    if (en->as.en.variants.v[v->as.agg.variant]->as.variant.payload.n)
        return MAT_REFUSED;
    e = lit_new(s, HX_DEF, at, ty_adt(tctx, en, NULL, 0, NULL, 0, NULL, 0));
    e->def = en->as.en.variants.v[v->as.agg.variant];
    out->out_expr = e;
    return MAT_OK;
}

/* CV_BYTES carries the raw bytes in .as.s; CV_ARRAY and CV_SLICE carry CV_INT
   elements with the u8 width.  Only the u8 width is a byte array. */
static int bytes_of(const CtVal *v, const uint8_t **src, size_t *n, bool *slice) {
    *slice = false;
    if (v->k == CV_BYTES) {
        *src = (const uint8_t *)v->as.s.p;
        *n = v->as.s.n;
        return MAT_OK;
    }
    if (v->k == CV_SLICE)
        *slice = true;
    for (size_t i = 0; i < v->as.arr.n; i++) {
        const CtVal *el = &v->as.arr.v[i];

        if (el->k != CV_INT || el->bits != 8 || el->sgn)
            return MAT_REFUSED;
    }
    *n = v->as.arr.n;
    return MAT_OK;
}

static int mat_bytes(Sema *s, TyCtx *tctx, const CtVal *v, Pos at, Expansion *out) {
    const uint8_t *src = NULL;
    const Type *u8 = ty_prim(tctx, P_U8);
    size_t n = 0;
    bool slice = false;
    HirExpr *e;
    uint8_t *p;
    int rc = bytes_of(v, &src, &n, &slice);

    if (rc != MAT_OK)
        return rc;
    e = lit_new(s, HX_CTBYTES, at,
                slice ? ty_slice(tctx, region_static(tctx), u8, false)
                      : ty_array(tctx, u8, cterm_val(tctx, (uint64_t)n)));
    if (src) {
        set_bytes(s, e, src, n);
    } else {
        p = arena_alloc(s->arena, n + 1);
        for (size_t i = 0; i < n; i++)
            p[i] = (uint8_t)v->as.arr.v[i].as.i;
        p[n] = 0;
        e->lit.u.s.p = p;
        e->lit.u.s.n = n;
    }
    out->out_expr = e;
    return MAT_OK;
}

/* A structure query (`fields_of`, `variants_of`, `params_of`) yields a slice
 * of compile-time-only structs.  Such a slice has no run-time representation
 * (its elements hold `type`/`ident`), but `.len` is a plain `usize` and is the
 * only legal run-time projection.  Materialise it as an HX_CTBYTES node typed
 * as the fixed array [N]Elem: `.len` then folds to the constant length from
 * the array type (lower/emit_struct_expr.c: the TY_ARRAY case never renders
 * the base), and the compile-time interpreter reads the same length from the
 * node's byte count.  Any other run-time use stays unsupported and is refused
 * at emission, because there are no element values.
 *
 * A const initialiser is speculative and keeps the call, so the CT evaluator
 * owns the whole initialiser; only a run-time expression builds this node. */
static bool agg_query_name(Sema *s, const Expansion *out) {
    const HirDef *fn = out ? out->fn : NULL;
    const char *name;

    if (!fn || !fn->name)
        return false;
    name = intern_str(s->in, fn->name, NULL);
    return strcmp(name, "fields_of") == 0 || strcmp(name, "variants_of") == 0 ||
           strcmp(name, "params_of") == 0;
}

static bool agg_slice(Sema *s, const CtVal *v, const Expansion *out) {
    if (v->k != CV_SLICE)
        return false;
    if (v->as.arr.n > 0)
        return v->as.arr.v[0].k == CV_STRUCT;
    return agg_query_name(s, out);
}

static int mat_agg_len(Sema *s, TyCtx *tctx, const CtVal *v, Pos at, Expansion *out) {
    const Type *elem = ty_prim(tctx, P_U8);
    uint32_t n = (uint32_t)v->as.arr.n;
    HirExpr *e;

    if (n > 0 && v->as.arr.v[0].k == CV_STRUCT && v->as.arr.v[0].as.agg.def)
        elem = ty_adt(tctx, v->as.arr.v[0].as.agg.def, NULL, 0, NULL, 0, NULL, 0);
    e = lit_new(s, HX_CTBYTES, at, ty_array(tctx, elem, cterm_val(tctx, n)));
    e->lit.u.s.p = NULL;
    e->lit.u.s.n = n;
    out->out_expr = e;
    return MAT_OK;
}

int ct_materialise(Sema *s, const CtVal *v, HirScope *scope, Expansion *out) {
    Tc *tc;
    TyCtx *tctx;
    Pos at;

    (void)scope;
    if (!s || !v || !out)
        return MAT_REFUSED;
    tc = tc_for_sema(s);
    tctx = tc ? tc->tctx : NULL;
    if (!tctx)
        return MAT_REFUSED;
    at = at_of(out);
    out->out_expr = NULL;
    switch (v->k) {
    case CV_INT:
        return mat_int(s, tctx, v, at, out);
    case CV_FLOAT: {
        HirExpr *e = lit_new(s, HX_FLOAT, at, ty_prim(tctx, v->bits == 32 ? P_F32 : P_F64));
        char buf[64];
        int n = snprintf(buf, sizeof buf, "%.17g", v->as.f);

        if (n > 0 && !strchr(buf, '.') && !strchr(buf, 'e') && !strchr(buf, 'E')
            && (size_t)n + 2 < sizeof buf) {
            buf[n++] = '.';
            buf[n++] = '0';
            buf[n] = '\0';
        }
        e->lit.u.f.text = arena_strndup(s->arena, buf, (size_t)(n > 0 ? n : 0));
        out->out_expr = e;
        return MAT_OK;
    }
    case CV_BOOL: {
        HirExpr *e = lit_new(s, HX_BOOL, at, ty_prim(tctx, P_BOOL));

        e->lit.u.b = v->as.b;
        out->out_expr = e;
        return MAT_OK;
    }
    case CV_CHAR: {
        HirExpr *e = lit_new(s, HX_CHAR, at, ty_prim(tctx, P_CHAR));

        e->lit.u.ch = v->as.ch;
        out->out_expr = e;
        return MAT_OK;
    }
    case CV_STR:
        return mat_str(s, tctx, v, at, out);
    case CV_ENUM:
        return mat_enum(s, tctx, v, at, out);
    case CV_SLICE:
        if (!out->speculative && agg_slice(s, v, out))
            return mat_agg_len(s, tctx, v, at, out);
        return mat_bytes(s, tctx, v, at, out);
    case CV_BYTES:
    case CV_ARRAY:
        return mat_bytes(s, tctx, v, at, out);
    default:
        /* CV_TOKEN / CV_TYPE are syntax, not values; the splice path builds
           their HIR (and its ground types), so materialising them here would
           risk an untyped reachable node.  CV_STRUCT, CV_TUPLE and CV_ENUM
           are not part of the expression subset yet. */
        return MAT_REFUSED;
    }
}
