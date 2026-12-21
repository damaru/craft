/* M6c1 c25: RV_LEN and the range-view fallback.
 *
 * `.len` is the array's constant length or the `len` member of a slice/str
 * struct.  SIR has no rvalue kind for a range view (a documented header gap
 * in M5): the builder records an opaque constant and keeps the HK_VIEW HIR
 * node in the statement origin.  emit_rv_slice recognises that node and
 * emits a bounds-checked slice over an array or slice base: the two bounds
 * are checked against the source length (requirement 5), then the result's
 * `{ptr, len}` is built. */

#include "lower/emit_int.h"

#include <inttypes.h>
#include <string.h>

static TyCtx *tc_of(Emit *e) {
    if (e && e->tc)
        return e->tc;
    return (e && e->cw) ? cw_tyctx(e->cw) : NULL;
}

static const char *len_of_place(Emit *e, const SirPlace *base, const Type *bt) {
    const char *pt = emit_place_text(e, base);

    if (bt && bt->kind == TY_ARRAY) {
        uint64_t k = 0;

        if (bt->len && lv_ty_len_val(bt, &k))
            return em_fmt(e, "%" PRIu64 "u", k);
        return em_fmt(e, "(sizeof((%s).a) / sizeof((%s).a[0]))", pt, pt);
    }
    if (bt && (bt->kind == TY_SLICE || bt->kind == TY_SLICE_MUT ||
               bt->kind == TY_STR))
        return em_fmt(e, "(%s).len", pt);
    return NULL;
}

static bool emit_len(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirPlace *base = lv_rvalue_place(rv);
    const Type *bt = emit_place_type(e, base);
    const Type *rt = em_ty(e, lv_rvalue_ty(rv));
    const char *ct = rt ? em_type_name(e, rt) : NULL;
    const char *le = len_of_place(e, base, bt);
    const char *expr;

    if (!le)
        return false;
    expr = em_fmt(e, "((%s)(%s))", ct ? ct : "size_t", le);
    em_printf(e, "%s = %s;", emit_place_text(e, dst), expr);
    return true;
}

/* ---- range-view fallback over the preserved HIR node ---- */

static const char *hv_expr(Emit *e, const HirExpr *hx);

static const char *hv_name(Emit *e, const HirExpr *hx) {
    Sym s = lv_expr_name(hx);
    const HirDef *d = lv_expr_def(hx);

    if (!s && d)
        s = lv_def_name(d);
    if (!s)
        return NULL;
    if (e->body && d) {
        uint32_t n = lv_body_nlocals(e->body), i;
        HirId bid = d->ast ? (HirId)d->ast->id : SIR_NONE;
        Pos dp = lv_def_pos(d);

        /* Resolve by declaration identity/position first: two source locals
           with the same spelling (e.g. `var sp` in both branches) have
           distinct SIR locals and C names (`sp`, `sp_20`). */
        for (i = 0; i < n; i++) {
            const SirLocalDecl *ld = lv_body_local(e->body, i);

            if (ld && bid != SIR_NONE && bid != 0 && ld->bind == bid)
                return emit_local_cname(e, i);
        }
        for (i = 0; i < n; i++) {
            Pos lp = lv_body_local_pos(e->body, i);

            if (lp.file == dp.file && lp.off == dp.off &&
                lv_body_local_name(e->body, i) == s)
                return emit_local_cname(e, i);
        }
        if (lv_def_kind(d) == DK_VAR || lv_def_kind(d) == DK_CONST) {
            if (e->body->globals) {
                uint32_t g;

                for (g = 0; g < e->body->nglobals; g++)
                    if (e->body->globals[g].decl == d)
                        return name_def(e, d);
            }
            return name_def(e, d);
        }
    }
    {
        TyCtx *tc = tc_of(e);

        if (tc)
            return name_escape(cw_arena(e->cw), tyctx_sym_str(tc, s), e->hdr);
    }
    return NULL;
}

/* Auto-dereference for the HIR fallback's member access: a `ref`, `mut`,
   `own` or `gc` base is a C pointer, so its field is reached with `->`. */
static bool hv_field_derefs(const Type *t) {
    while (t) {
        t = ty_prune(t);
        if (t && t->kind == TY_CONST) {
            t = t->elem;
            continue;
        }
        break;
    }
    return t && (t->kind == TY_REF || t->kind == TY_MUT ||
                 t->kind == TY_OWN || t->kind == TY_GC);
}

static const char *hv_expr(Emit *e, const HirExpr *hx) {
    uint32_t k;

    if (!hx)
        return NULL;
    k = lv_expr_kind(hx);
    switch (k) {
    case HX_INT:
        return em_fmt(e, "((size_t)%" PRIu64 "u)", lv_expr_u64(hx));
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        return hv_name(e, hx);
    case HK_COERCE:
        return hv_expr(e, lv_expr_co_operand(hx));
    case HX_MEMBER: {
        const HirExpr *hxb = lv_expr_a(hx);
        const char *b = hv_expr(e, hxb);
        const Type *bt = hxb ? em_ty(e, lv_expr_type(hxb)) : NULL;
        Sym s = lv_expr_name(hx);
        const HirDef *d = lv_expr_def(hx);
        TyCtx *tc = tc_of(e);
        const char *nm = NULL;

        if (s && tc)
            nm = name_escape(cw_arena(e->cw), tyctx_sym_str(tc, s), e->hdr);
        else if (d && lv_def_name(d) && tc)
            nm = name_escape(cw_arena(e->cw),
                             tyctx_sym_str(tc, lv_def_name(d)), e->hdr);
        if (!b || !nm)
            return NULL;
        if (hv_field_derefs(bt))
            return em_fmt(e, "((%s)->%s)", b, nm);
        return em_fmt(e, "((%s).%s)", b, nm);
    }
    case HX_INDEX:
    case HK_INDEX_BI: {
        const HirExpr *b = lv_expr_a(hx);
        const HirExpr *ix = lv_expr_b(hx);
        const char *bs = hv_expr(e, b), *is = hv_expr(e, ix);
        const Type *bt = em_ty(e, lv_expr_type(b));

        if (!bs || !is)
            return NULL;
        if (bt && bt->kind == TY_ARRAY)
            return em_fmt(e, "((%s).a[%s])", bs, is);
        if (bt && (bt->kind == TY_SLICE || bt->kind == TY_SLICE_MUT ||
                   bt->kind == TY_STR))
            return em_fmt(e, "((%s).ptr[%s])", bs, is);
        return em_fmt(e, "((%s)[%s])", bs, is);
    }
    case HX_DEREF:
    case HK_DEREF_BI: {
        const char *b = hv_expr(e, lv_expr_a(hx));

        return b ? em_fmt(e, "(*%s)", b) : NULL;
    }
    case HX_UNARY:
        if (lv_expr_op(hx) == UN_DEREF) {
            const char *b = hv_expr(e, lv_expr_a(hx));

            return b ? em_fmt(e, "(*%s)", b) : NULL;
        }
        return NULL;
    case HX_BINARY: {
        const char *l = hv_expr(e, lv_expr_a(hx));
        const char *r = hv_expr(e, lv_expr_b(hx));
        const char *op = NULL;

        if (!l || !r)
            return NULL;
        switch (lv_expr_op(hx)) {
        case BIN_ADD: op = "+"; break;
        case BIN_SUB: op = "-"; break;
        case BIN_MUL: op = "*"; break;
        case BIN_DIV: op = "/"; break;
        case BIN_REM: op = "%"; break;
        default: return NULL;
        }
        return em_fmt(e, "((%s) %s (%s))", l, op, r);
    }
    default:
        return NULL;
    }
}

/* A checked [lo, hi) range: returns lo, trapping with the Q160 bounds
   message when lo > len, hi > len or hi < lo. */
static const char *range_helper(Emit *e) {
    Arena *a = cw_arena(e->cw);
    Mangler *m = mg_new(a);
    const char *name;

    mg_helper(m, "range");
    name = mg_finish(m);
    if (cw_once(e->cw, name)) {
        cw_include(e->cw, "stddef.h", true);
        cw_include(e->cw, "safec_trap.h", true);
        cw_printf(e->cw, CW_HELPERS,
                  "static inline size_t %s(size_t lo, size_t hi, size_t len, "
                  "const char *file, unsigned line, unsigned col)\n"
                  "{\n"
                  "    if (SC_UNLIKELY(lo > len)) {\n"
                  "        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)lo), (uint64_t)len);\n"
                  "        SC_UNREACHABLE();\n"
                  "    }\n"
                  "    if (SC_UNLIKELY(hi > len)) {\n"
                  "        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)hi), (uint64_t)len);\n"
                  "        SC_UNREACHABLE();\n"
                  "    }\n"
                  "    if (SC_UNLIKELY(hi < lo)) {\n"
                  "        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)lo), (uint64_t)hi);\n"
                  "        SC_UNREACHABLE();\n"
                  "    }\n"
                  "    return lo;\n"
                  "}\n\n",
                  name);
    }
    return name;
}

static bool emit_view(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const HirExpr *hx = e->org ? lv_origin_expr(e->org) : NULL;
    const HirExpr *bh;
    const Type *rt, *bt, *elem;
    const char *base, *lo, *hi, *len, *ct, *ctp, *fn;
    const char *ptr_field;
    unsigned line = 1, col = 1;
    uint32_t t0, t1;

    if (!hx || lv_expr_kind(hx) != HK_VIEW)
        return false;
    bh = lv_expr_a(hx);
    if (!bh)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    bt = em_ty(e, lv_expr_type(bh));
    if (!rt || !bt)
        return false;
    ct = em_type_name(e, rt);
    if (!ct)
        return false;
    base = hv_expr(e, bh);
    if (!base)
        return false;
    {
        int derefs = 0;

        while (bt && (bt->kind == TY_REF || bt->kind == TY_MUT ||
                      bt->kind == TY_OWN || bt->kind == TY_GC)) {
            bt = ty_prune(bt->elem);
            derefs++;
        }
        while (derefs-- > 0)
            base = em_fmt(e, "(*%s)", base);
    }
    lo = lv_expr_view_lo(hx) ? hv_expr(e, lv_expr_view_lo(hx)) : "0";
    if (!lo)
        return false;
    if (bt->kind == TY_ARRAY) {
        uint64_t k = 0;

        if (!bt->len || !lv_ty_len_val(bt, &k))
            return false;
        len = em_fmt(e, "(size_t)%" PRIu64 "u", k);
        elem = em_ty(e, bt->elem);
    } else if (bt->kind == TY_SLICE || bt->kind == TY_SLICE_MUT) {
        len = em_fmt(e, "(%s).len", base);
        elem = em_ty(e, bt->elem);
    } else if (bt->kind == TY_STR) {
        TyCtx *tc = tc_of(e);

        len = em_fmt(e, "(%s).len", base);
        elem = tc ? em_ty(e, ty_prim(tc, P_U8)) : NULL;
    } else {
        return false;
    }
    /* A `str` view has no element type node to resolve: its bytes are always
       `uint8_t` and the pointer is spelled from rt below.  Requiring
       `bt->elem` here rejected every str range view, so the opaque constant
       from the SIR builder was emitted as `{0}`. */
    if (bt->kind == TY_STR) {
        if (rt->kind != TY_STR)
            return false;
    } else if (!elem) {
        return false;
    }
    if (lv_expr_view_hi(hx)) {
        hi = hv_expr(e, lv_expr_view_hi(hx));
        if (!hi)
            return false;
        if (lv_expr_view_inclusive(hx))
            hi = em_fmt(e, "((%s) + 1u)", hi);
    } else {
        hi = len;
    }
    fn = range_helper(e);
    cw_include(e->cw, "stddef.h", true);
    em_line_col(e, &line, &col);
    t0 = e->ntmp++;
    t1 = e->ntmp++;
    em_printf(e, "size_t sc_t%u = %s((size_t)(%s), (size_t)(%s), (size_t)(%s), %s, %uu, %uu);",
              t0, fn, lo, hi, len, em_file(e), line, col);
    em_printf(e, "size_t sc_t%u = (size_t)(%s);", t1, hi);
    {
        const char *ect = elem ? em_type_name(e, elem) : NULL;
        const char *pbase;

        if (rt->kind == TY_STR) {
            ctp = "const uint8_t *";
        } else {
            ctp = em_fmt(e, "%s *", ect ? ect : "uint8_t");
        }
        if (bt->kind == TY_ARRAY)
            pbase = em_fmt(e, "((%s).a + sc_t%u)", base, t0);
        else
            pbase = em_fmt(e, "((%s).ptr + sc_t%u)", base, t0);
        ptr_field = "ptr";
        em_printf(e, "%s = ((%s){ .%s = (%s)(%s), .len = (sc_t%u - sc_t%u) });",
                  emit_place_text(e, dst), ct, ptr_field, ctp, pbase, t1, t0);
    }
    return true;
}

bool emit_rv_slice(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    if (!e || !dst || !rv)
        return false;
    if (lv_rvalue_kind(rv) == RV_LEN)
        return emit_len(e, dst, rv);
    if (lv_rvalue_kind(rv) == RV_USE)
        return emit_view(e, dst, rv);
    return false;
}
