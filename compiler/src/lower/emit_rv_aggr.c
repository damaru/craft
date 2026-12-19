/* M6c1 c24: RV_AGG (aggregate literals).
 *
 * SAG_STRUCT emits designated initialisers in declared field order, skipping
 * a Held field because it has no C member (Q205), and skipping an omitted
 * (zero) field so C's zero-fill covers it.  SAG_TUPLE and SAG_ARRAY are
 * positional; an array wrapper is the struct `{ T a[N]; }` (requirement 6),
 * and a trailing `..` leaves the rest zero (Q164).  SAG_VARIANT writes the
 * discriminant into `.tag` with the enum's tag type and the payload into the
 * matching union member (Q200).  Enum-with-`: T` and plain enums cast the
 * discriminant literal. */

#include "lower/emit_int.h"

#include <inttypes.h>

#include "ct/value.h"

static TyCtx *tc_of(Emit *e) {
    if (e && e->tc)
        return e->tc;
    return (e && e->cw) ? cw_tyctx(e->cw) : NULL;
}

static const TyHost *host_of(Emit *e) {
    TyCtx *tc = tc_of(e);

    return tc ? tyctx_host(tc) : NULL;
}

const char *emit_enum_tag_ctype(Emit *e, const Type *enum_ty) {
    Type *under = em_enum_underlying(e, (Type *)enum_ty);
    const TyHost *h = host_of(e);
    uint32_t nv;

    if (under) {
        const char *ct = ctype_of(e->cw, under);

        if (ct)
            return ct;
    }
    nv = (enum_ty && h && h->nvariants && enum_ty->kind == TY_ADT)
             ? h->nvariants(h->self, enum_ty->decl)
             : 0;
    cw_include(e->cw, "stdint.h", true);
    if (nv <= 256)
        return "uint8_t";
    if (nv <= 65536)
        return "uint16_t";
    return "uint32_t";
}

uint32_t emit_enum_variant_index(Emit *e, const Type *enum_ty, uint64_t disc) {
    const TyHost *h = host_of(e);
    uint32_t nv, v;

    if (!enum_ty || enum_ty->kind != TY_ADT || !h || !h->nvariants)
        return 0;
    nv = h->nvariants(h->self, enum_ty->decl);
    for (v = 0; v < nv; v++) {
        uint64_t bits = v;
        uint64_t want = v;

        if (h->variant_disc &&
            h->variant_disc(h->self, enum_ty->decl, v, &bits))
            want = bits;
        else if (h->variant_nfields) {
            /* Without a written discriminant the builder's value is the
               declaration index. */
            want = v;
        }
        if (want == disc)
            return v;
    }
    return disc < nv ? (uint32_t)disc : 0;
}

static bool type_is_held(Emit *e, const Type *t) {
    const TyHost *h = host_of(e);

    if (!t || t->kind != TY_ADT || !h || !h->flags)
        return false;
    return (h->flags(h->self, t->decl, NULL) & ADF_HELD) != 0;
}

static const char *tree_join(Emit *e, char *acc, const char *piece) {
    return acc ? em_fmt(e, "%s, %s", acc, piece) : em_fmt(e, "%s", piece);
}

static const char *disc_literal(Emit *e, const Type *en, uint64_t disc) {
    Type *under = em_enum_underlying(e, (Type *)en);
    bool is_signed = under ? ty_is_signed(under) : true;

    if (is_signed)
        return em_fmt(e, "%" PRId64, (int64_t)disc);
    return em_fmt(e, "%" PRIu64 "u", disc);
}

bool emit_rv_aggr(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rt;
    const char *ct, *dname, *expr;
    uint32_t n, i;
    uint8_t sub;

    if (!e || !dst || !rv)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    if (!rt)
        return false;
    ct = ctype_of(e->cw, rt);
    if (!ct)
        return false;
    n = lv_rvalue_nops(rv);
    sub = lv_rvalue_sub(rv);
    dname = emit_place_text(e, dst);

    if (sub == SAG_TUPLE) {
        char *parts = NULL;

        for (i = 0; i < n; i++) {
            const SirOperand *op = lv_rvalue_op(rv, i);

            parts = (char *)tree_join(e, parts, emit_operand_text(e, op));
        }
        expr = parts ? em_fmt(e, "((%s){ %s })", ct, parts)
                     : em_fmt(e, "((%s){0})", ct);
    } else if (sub == SAG_ARRAY) {
        char *parts = NULL;

        for (i = 0; i < n; i++) {
            const SirOperand *op = lv_rvalue_op(rv, i);

            parts = (char *)tree_join(e, parts, emit_operand_text(e, op));
        }
        expr = parts ? em_fmt(e, "((%s){ .a = { %s } })", ct, parts)
                     : em_fmt(e, "((%s){0})", ct);
    } else if (sub == SAG_STRUCT) {
        char *parts = NULL;
        const TyHost *h = host_of(e);

        if (rt->kind == TY_ADT || rt->kind == TY_TUPLE) {
            for (i = 0; i < n; i++) {
                const SirOperand *op = lv_rvalue_op(rv, i);
                const Type *ft = NULL;
                SirConst k;
                const char *val, *nm;

                if (!op)
                    continue;
                if (h && h->field && rt->kind == TY_ADT)
                    ft = h->field(h->self, rt, i);
                else if (rt->kind == TY_TUPLE && i < rt->n)
                    ft = rt->kids[i];
                if (type_is_held(e, ft ? em_ty(e, ft) : NULL))
                    continue;
                k = lv_operand_const(op);
                if (lv_operand_kind(op) == SO_CONST && k == NULL && ft != NULL)
                    continue;                 /* omitted field: C zero-fills */
                nm = emit_field_cname(e, rt, i);
                val = emit_operand_text(e, op);
                parts = (char *)tree_join(e, parts,
                                          em_fmt(e, ".%s = %s", nm, val));
            }
        }
        expr = parts ? em_fmt(e, "((%s){ %s })", ct, parts)
                     : em_fmt(e, "((%s){0})", ct);
    } else if (sub == SAG_VARIANT) {
        const SirOperand *op0 = lv_rvalue_op(rv, 0);
        const SirConst k0 = op0 ? lv_operand_const(op0) : NULL;
        uint64_t disc = 0;
        uint32_t vidx;
        const TyHost *h = host_of(e);
        uint32_t nf = 0;

        if (k0 && k0->k == CV_INT)
            disc = (uint64_t)k0->as.i;
        vidx = emit_enum_variant_index(e, rt, disc);
        if (em_is_plain_enum(e, rt)) {
            expr = em_fmt(e, "((%s)%s)", ct, disc_literal(e, rt, disc));
        } else {
            const char *tagty = emit_enum_tag_ctype(e, rt);
            const char *dl = disc_literal(e, rt, disc);
            char *parts = em_fmt(e, ".tag = (%s)%s", tagty, dl);

            if (h && h->variant_nfields)
                nf = h->variant_nfields(h->self, rt, vidx);
            if (nf > 0) {
                const char *vn = emit_variant_cname(e, rt, vidx);
                char *pay = NULL;
                uint32_t j;

                for (j = 0; j < nf && 1 + j < n; j++) {
                    const SirOperand *op = lv_rvalue_op(rv, 1 + j);

                    pay = (char *)tree_join(e, pay, emit_operand_text(e, op));
                }
                if (nf == 1)
                    parts = (char *)tree_join(e, parts,
                                              em_fmt(e, ".payload = { .%s = %s }",
                                                     vn, pay ? pay : "0"));
                else
                    parts = (char *)tree_join(e, parts,
                                              em_fmt(e, ".payload = { .%s = { %s } }",
                                                     vn, pay ? pay : "0"));
            }
            expr = em_fmt(e, "((%s){ %s })", ct, parts);
        }
    } else {
        return false;
    }
    em_printf(e, "%s = %s;", dname, expr);
    return true;
}
