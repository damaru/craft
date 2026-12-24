/* ==========================================================================
 * lower SIR statement emission and shared SIR text helpers.
 * ========================================================================== */

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ct/value.h"
#include "base/strbuf.h"
#include "base/codes.h"
#include "base/intern.h"
#include "driver/sumry.h"
#include "lower/cconst.h"
#include "lower/emit_int.h"
#include "lower/consts.h"
#include "lower/mono.h"
#include "lower/chelp.h"
#include "syntax/ast.h"

static char *dup_arena(Emit *e, const char *s, size_t n) {
    Arena *a = e && e->a ? e->a : (e && e->cw ? cw_arena(e->cw) : NULL);

    if (!a)
        return NULL;
    return arena_strndup(a, s ? s : "", n);
}

bool emitx_place_present(const SirPlace *p) {
    if (!p)
        return false;
    if (p->base == PB_LOCAL && p->id == SIR_NONE && p->nproj == 0)
        return false;
    return true;
}

const char *emitx_local(Emit *e, uint32_t id) {
    const SirLocalDecl *ld;
    const char *n;
    char buf[32];

    if (!e || !e->body || id == SIR_NONE)
        return "0";
    ld = lv_body_local(e->body, id);
    (void)ld;
    n = emit_local_cname(e, id);
    if (n && *n)
        return n;
    if (id == 0)
        return "_0";
    snprintf(buf, sizeof buf, "l_%u", (unsigned)id);
    return dup_arena(e, buf, strlen(buf));
}

const char *emitx_block(Emit *e, SirBlock b) {
    const char *n = name_block_label(e, b);
    char buf[32];

    if (n && *n)
        return n;
    snprintf(buf, sizeof buf, "sc_bb%u", (unsigned)b);
    return dup_arena(e, buf, strlen(buf));
}

const char *emitx_type(Emit *e, const Type *t) {
    return em_type_name(e, t);
}

static const TyHost *host_of(Emit *e) {
    const TyCtx *tc = NULL;

    if (!e)
        return NULL;
    if (e->tctx)
        tc = e->tctx;
    else if (e->sema_tc && e->sema_tc->tctx)
        tc = e->sema_tc->tctx;
    else if (e->cw)
        tc = cw_tyctx(e->cw);
    return tc ? tyctx_host(tc) : NULL;
}

static const char *sym_text(Emit *e, Sym s) {
    const TyCtx *tc = NULL;
    const char *t;

    if (!s)
        return "";
    if (e) {
        if (e->tctx)
            tc = e->tctx;
        else if (e->sema_tc && e->sema_tc->tctx)
            tc = e->sema_tc->tctx;
        else if (e->cw)
            tc = cw_tyctx(e->cw);
    }
    t = tc ? tyctx_sym_str(tc, s) : intern_str_any(s);
    return t ? t : "";
}

static const Type *field_type(Emit *e, const Type *cur, uint32_t idx,
                              uint32_t *pending_variant) {
    const TyHost *h = host_of(e);

    if (!cur)
        return NULL;
    if (cur->kind == TY_TUPLE)
        return idx < cur->n ? cur->kids[idx] : NULL;
    if (!h)
        return NULL;
    if (pending_variant && *pending_variant != SIR_NONE) {
        const Type *r = h->variant_field
                            ? h->variant_field(h->self, cur, *pending_variant, idx)
                            : NULL;

        *pending_variant = SIR_NONE;
        return r;
    }
    return h->field ? h->field(h->self, cur, idx) : NULL;
}

const Type *emitx_place_type(Emit *e, const SirPlace *p) {
    const Type *cur = NULL;
    uint32_t i, pending = SIR_NONE;

    if (!e || !e->body || !p)
        return NULL;
    if (p->base == PB_LOCAL) {
        cur = lv_body_local_ty(e->body, p->id);
    } else if (p->base == PB_GLOBAL) {
        if (e->body->nglobals && p->id < e->body->nglobals)
            cur = e->body->globals[p->id].ty;
    } else {
        return NULL;
    }
    for (i = 0; i < lv_place_nproj(p); i++) {
        const SirProj *pr = lv_place_proj(p, i);
        uint8_t k = lv_proj_kind(pr);

        if (!pr || !cur)
            return NULL;
        switch (k) {
        case PJ_FIELD:
            cur = field_type(e, cur, lv_proj_index(pr), &pending);
            break;
        case PJ_INDEX:
            if (cur->kind == TY_ARRAY || cur->kind == TY_SLICE ||
                cur->kind == TY_SLICE_MUT || cur->kind == TY_STR)
                cur = cur->elem;
            else
                cur = NULL;
            break;
        case PJ_DEREF:
            cur = cur->elem;
            break;
        case PJ_DOWNCAST:
            pending = lv_proj_index(pr);
            break;
        default:
            cur = NULL;
            break;
        }
        if (!cur)
            return NULL;
    }
    if (e->mono && cur)
        cur = mono_ty(e->mono, cur);
    return cur;
}

const char *emitx_place(Emit *e, const SirPlace *p) {
    Sb b;
    const Type *cur = NULL;
    uint32_t i;
    uint32_t pending = SIR_NONE;
    const char *out;

    if (!e || !p || !e->body)
        return "0";
    sb_init(&b);
    if (p->base == PB_LOCAL) {
        const char *n = emitx_local(e, p->id);
        const char *sub = lv_place_nproj(p) == 0
                              ? emit_inline_expr(e, p->id) : NULL;

        if (sub)
            sb_printf(&b, "(%s)", sub);
        else
            sb_puts(&b, n ? n : "0");
        cur = lv_body_local_ty(e->body, p->id);
    } else if (p->base == PB_GLOBAL) {
        if (e->body->nglobals && p->id < e->body->nglobals &&
            e->body->globals[p->id].decl) {
            const HirDef *gd = e->body->globals[p->id].decl;
            const char *n;

            emit_global_ref(e, gd);
            n = name_def(e, gd);
            sb_puts(&b, n && *n ? n : sym_text(e, e->body->globals[p->id].name));
            cur = e->body->globals[p->id].ty;
        } else {
            sb_puts(&b, "0");
        }
    } else {
        sb_puts(&b, "0");
    }
    for (i = 0; i < lv_place_nproj(p); i++) {
        const SirProj *pr = lv_place_proj(p, i);
        uint8_t k = lv_proj_kind(pr);
        uint32_t idx = lv_proj_index(pr);
        const TyHost *h = host_of(e);

        if (!pr)
            break;
        while (cur && cur->kind == TY_CONST)
            cur = cur->elem;
        switch (k) {
        case PJ_FIELD: {
            if (pending != SIR_NONE && cur && h) {
                const Type *vt = field_type(e, cur, idx, &pending);
                uint32_t nf = h->variant_nfields
                                  ? h->variant_nfields(h->self, cur, (uint32_t)idx) : 0;

                (void)nf;
                /* The union member for a single-field variant is the field
                   itself; a multi-field variant is a tuple there. */
                if (cur->kind == TY_TUPLE) {
                    sb_printf(&b, ".f%u", (unsigned)idx);
                } else if (cur->kind == TY_ADT) {
                    /* determine whether the variant was a tuple-packed
                       multi-field payload by checking the variant field
                       count of the downcast stored in the previous proj */
                    uint32_t pv = lv_place_proj_index(p, i - 1);
                    uint32_t nv = h->variant_nfields
                                      ? h->variant_nfields(h->self, cur, pv) : 0;

                    if (nv > 1)
                        sb_printf(&b, ".f%u", (unsigned)idx);
                }
                cur = vt;
                break;
            }
            if (cur && cur->kind == TY_ADT && e->cw)
                cty_define(e->cw, cur);
            if (cur && cur->kind == TY_TUPLE) {
                sb_printf(&b, ".f%u", (unsigned)idx);
                cur = cur->kids && idx < cur->n ? cur->kids[idx] : NULL;
            } else if (cur && h) {
                Sym fs = h->field_name
                             ? h->field_name(h->self, cur->decl, idx) : 0;
                const char *fn = sym_text(e, fs);

                if (!*fn)
                    fn = "f";
                sb_putc(&b, '.');
                sb_puts(&b, cname_escape(e->a, fn, NULL));
                cur = field_type(e, cur, idx, NULL);
            }
            break;
        }
        case PJ_INDEX: {
            const char *key;
            char kbuf[32];
            const char *pname;

            if (lv_proj_key(pr) == SIR_NONE) {
                snprintf(kbuf, sizeof kbuf, "%" PRIu64, (uint64_t)idx);
                key = kbuf;
            } else {
                const char *ksub = emit_inline_expr(e, lv_proj_key(pr));

                key = ksub ? em_fmt(e, "(%s)", ksub)
                           : emitx_local(e, lv_proj_key(pr));
            }
            if (cur && cur->kind == TY_ARRAY) {
                sb_puts(&b, ".a[");
                sb_puts(&b, key ? key : "0");
                sb_putc(&b, ']');
                cur = cur->elem;
            } else if (cur && (cur->kind == TY_SLICE ||
                               cur->kind == TY_SLICE_MUT ||
                               cur->kind == TY_STR)) {
                sb_puts(&b, ".ptr[");
                sb_puts(&b, key ? key : "0");
                sb_putc(&b, ']');
                cur = cur->elem;
            } else {
                sb_putc(&b, '[');
                sb_puts(&b, key ? key : "0");
                sb_putc(&b, ']');
                pname = NULL;
                (void)pname;
            }
            break;
        }
        case PJ_DEREF: {
            Sb t;

            sb_init(&t);
            sb_puts(&t, "(*");
            sb_puts(&t, sb_str(&b));
            sb_putc(&t, ')');
            sb_free(&b);
            b = t;
            if (cur)
                cur = cur->elem;
            break;
        }
        case PJ_DOWNCAST: {
            uint32_t pv = idx;
            Sym vs = (cur && h && h->variant_name)
                         ? h->variant_name(h->self, cur->decl, pv) : 0;
            const char *vn = sym_text(e, vs);

            sb_puts(&b, ".payload.");
            sb_puts(&b, cname_escape(e->a, (*vn ? vn : "v"), NULL));
            pending = pv;
            break;
        }
        default:
            break;
        }
    }
    out = dup_arena(e, sb_str(&b), b.n);
    sb_free(&b);
    return out ? out : "0";
}

static IntKind int_kind_of(Emit *e, const Type *t) {
    (void)e;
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
    case P_USIZE: return IK_USIZE;
    case P_ISIZE: return IK_ISIZE;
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


const char *emitx_lit_i64(Emit *e, int64_t v, const Type *ty) {
    const Type *t = ty;
    char b[80];
    uint64_t mag;
    bool neg;

    if (e && e->mono && t)
        t = mono_ty(e->mono, t);
    if (t && t->kind == TY_PRIM) {
        if (t->prim == P_BOOL)
            return v ? "1" : "0";
        {
            IntKind ik = int_kind_of(e, t);

            if (ik != IK_COUNT) {
                const CInt *ci = cint_get(cw_model(e->cw), ik);

                if (ci && ci->is_signed) {
                    neg = v < 0;
                    mag = neg ? (uint64_t)(-(v + 1)) + 1u : (uint64_t)v;
                } else {
                    neg = false;
                    mag = (uint64_t)v;
                }
                if (e && e->cw)
                    return cint_lit(e->cw, ik, mag, neg);
            }
        }
    }
    neg = v < 0;
    mag = neg ? (uint64_t)(-(v + 1)) + 1u : (uint64_t)v;
    if (neg)
        snprintf(b, sizeof b, "(-%lluLL)", (unsigned long long)mag);
    else if ((uint64_t)v > (uint64_t)INT32_MAX)
        snprintf(b, sizeof b, "%lluULL", (unsigned long long)(uint64_t)v);
    else
        snprintf(b, sizeof b, "%lld", (long long)v);
    return dup_arena(e, b, strlen(b));
}

static const char *const_expr(Emit *e, const SirConst k, const Type *ty) {
    const Type *t = ty;
    Cw *w = e ? e->cw : NULL;

    if (e && e->mono && t)
        t = mono_ty(e->mono, t);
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
        return "0";
    }
    switch (k->k) {
    case CV_VOID:
        return "(void)0";
    case CV_INT: {
        uint64_t bits = (uint64_t)k->as.i;
        IntKind ik;

        if (t && t->kind == TY_PRIM && (t->prim == P_F32 || t->prim == P_F64)) {
            char b[64];
            const char *lit;

            if (t->prim == P_F32) {
                double d;
                float f;

                /* SIR carries every float literal as binary64 bits; narrow
                   once to f32 before formatting (a literal in f32 context is
                   still stored in its binary64 source value). */
                memcpy(&d, &bits, sizeof d);
                f = (float)d;
                if (isfinite((double)f))
                    lit = cfloat_lit(w, (double)f, true);
                else {
                    cw_include(w, "craft_base.h", false);
                    lit = (f != f) ? "((float)SC_NAN_F32)"
                                   : (f < 0 ? "((float)-SC_INF_F32)" : "((float)SC_INF_F32)");
                }
                (void)b;
                return lit;
            } else {
                double d;

                memcpy(&d, &bits, sizeof d);
                if (isfinite(d))
                    lit = cfloat_lit(w, d, false);
                else {
                    cw_include(w, "craft_base.h", false);
                    lit = (d != d) ? "((double)SC_NAN_F64)"
                                   : (d < 0 ? "((double)-SC_INF_F64)" : "((double)SC_INF_F64)");
                }
                return lit;
            }
        }
        if (t && t->kind == TY_PRIM && t->prim == P_BOOL) {
            (void)em_type_name(e, t);
            return bits ? "true" : "false";
        }
        if (t && t->kind == TY_PRIM) {
            bool sgn = ty_is_signed(t);
            uint64_t mag;
            bool neg;

            if (sgn) {
                int64_t sv = (int64_t)bits;

                neg = sv < 0;
                mag = neg ? (uint64_t)(-(sv + 1)) + 1u : (uint64_t)sv;
            } else {
                neg = false;
                mag = bits;
            }
            ik = int_kind_of(e, t);
            if (ik != IK_COUNT && w)
                return cint_lit(w, ik, mag, neg);
        }
        if (w)
            return cint_lit(w, IK_I64, (uint64_t)(k->as.i), k->as.i < 0);
        return "0";
    }
    case CV_BOOL:
        if (w && t)
            (void)em_type_name(e, t);
        return k->as.b ? "true" : "false";
    case CV_CHAR:
        return w ? cint_lit(w, IK_CHAR, k->as.ch, false) : "0";
    case CV_STR:
    case CV_BYTES: {
        const uint8_t *p = (const uint8_t *)k->as.s.p;
        size_t n = k->as.s.n;
        char *buf;
        const char *lit;

        if (!w)
            return "0";
        if (t && t->kind == TY_ARRAY) {
            uint64_t alen = (t->len && t->len->k == CONST_VAL) ? t->len->val : 0;
            const char *ct = em_type_name(e, t);
            Sb b = { 0 };
            size_t i;
            const char *body;

            if (!ct)
                return "0";
            if (alen == 0)
                return em_fmt(e, "((%s){ ._dummy = 0 })", ct);
            sb_puts(&b, "{ .a = {");
            for (i = 0; i < n && i < (size_t)alen; i++)
                sb_printf(&b, "%s0x%02x", i ? ", " : " ", (unsigned)(p ? p[i] : 0));
            sb_puts(&b, " } }");
            body = dup_arena(e, sb_str(&b), sb_len(&b));
            sb_free(&b);
            buf = em_fmt(e, "((%s)%s)", ct, body);
            return buf ? buf : "0";
        }
        if (t && (t->kind == TY_SLICE || t->kind == TY_SLICE_MUT)) {
            const char *ct = em_type_name(e, t);
            const char *nm = const_bytes_static(w, p ? p : (const uint8_t *)"", n, false);

            if (!ct || !nm)
                return "0";
            buf = em_fmt(e, "((%s){ (uint8_t *)%s, (size_t)%zu })", ct, nm, n);
            return buf ? buf : "0";
        }
        if (t && t->kind == TY_STR)
            (void)em_type_name(e, t);
        lit = cstr_bytes(w, p ? p : (const uint8_t *)"", n);
        buf = em_fmt(e, "((sc_str){ (const char *)%s, (size_t)%zu })",
                     lit, n);
        return buf ? buf : "0";
    }
    case CV_ENUM:
        if (w && t)
            return cint_lit(w, IK_I32, (uint64_t)k->as.agg.variant, false);
        return "0";
    default: {
        const char *ts = emitx_type(e, t);

        if (ts && ts[0])
            return em_fmt(e, "((%s){0})", ts);
        return "0";
    }
    }
}

const char *emitx_operand(Emit *e, const SirOperand *o) {
    if (!o)
        return "0";
    switch (lv_operand_kind(o)) {
    case SO_COPY:
    case SO_MOVE:
        if (!emitx_place_present(lv_operand_place(o)))
            return "0";
        return emitx_place(e, lv_operand_place(o));
    case SO_CONST:
        return const_expr(e, lv_operand_const(o), lv_operand_ty(o));
    default:
        return "0";
    }
}

static const char *loc_file(Emit *e, Pos p, unsigned *line, unsigned *col) {
    const char *file = NULL;
    Cw *w = e ? e->cw : NULL;

    if (w) {
        cw_pos_loc(w, p, &file, line, col);
        /* A trap expanded from an imported macro carries the macro's file;
           report the caller unit's file when the enclosing fn lives in e->hu. */
        if (e && e->hu && e->display_path && e->fn &&
            lv_def_unit(e->fn) == e->hu &&
            p.file && lv_def_pos(e->fn).file && p.file != lv_def_pos(e->fn).file) {
            file = e->display_path;
        }
    } else {
        file = e && e->display_path ? e->display_path : "<input>";
        if (line) *line = 1;
        if (col) *col = 1;
    }
    if (!file)
        file = "";
    return w ? cstr_bytes(w, (const uint8_t *)file, strlen(file))
             : "\"\"";
}

void emitx_trap_unreachable(Emit *e, Pos pos) {
    unsigned line = 1, col = 1;
    const char *flit;

    if (!e || !e->cw)
        return;
    cw_include(e->cw, "craft_trap.h", false);
    flit = loc_file(e, pos, &line, &col);
    cw_printf(e->cw, CW_FUNCS, "sc_trap_unreachable(%s, %u, %u);\n",
              flit, line, col);
}

void emitx_trap_explicit(Emit *e, Pos pos, const SirOperand *msg) {
    unsigned line = 1, col = 1;
    const char *flit;

    if (!e || !e->cw)
        return;
    cw_include(e->cw, "craft_trap.h", false);
    flit = loc_file(e, pos, &line, &col);
    if (msg && lv_operand_kind(msg) == SO_CONST &&
        lv_operand_const(msg) &&
        (lv_operand_const(msg)->k == CV_STR ||
         lv_operand_const(msg)->k == CV_BYTES)) {
        const SirConst k = lv_operand_const(msg);
        const char *lit = cstr_bytes(e->cw, (const uint8_t *)(k->as.s.p ? k->as.s.p : ""),
                                     k->as.s.n);

        cw_printf(e->cw, CW_FUNCS,
                  "sc_trap_explicit(%s, %u, %u, (const uint8_t *)%s, (size_t)%zu);\n",
                  flit, line, col, lit, k->as.s.n);
        return;
    }
    if (msg && emitx_place_present(lv_operand_place(msg)) &&
        lv_operand_kind(msg) != SO_CONST) {
        const char *ex = emitx_operand(e, msg);
        char tn[32];

        snprintf(tn, sizeof tn, "sc_tmp%u", (unsigned)e->ntemp++);
        cw_printf(e->cw, CW_FUNCS, "{\n");
        cw_printf(e->cw, CW_FUNCS, "    sc_str %s = %s;\n", tn, ex ? ex : "((sc_str){ 0, 0 })");
        cw_printf(e->cw, CW_FUNCS,
                  "    sc_trap_explicit(%s, %u, %u, (const uint8_t *)%s.ptr, %s.len);\n",
                  flit, line, col, tn, tn);
        cw_printf(e->cw, CW_FUNCS, "}\n");
        return;
    }
    cw_printf(e->cw, CW_FUNCS,
              "sc_trap(%s, %u, %u, 1);\n", flit, line, col);
}

/* ---- rvalue dispatch ---- */

bool emit_rv_by_kind(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    uint8_t k;

    if (!e || !rv)
        return false;
    k = lv_rvalue_kind(rv);
    if (k == RV_BINARY || k == RV_UNARY) {
        const Type *rt = lv_rvalue_ty(rv);

        if (rt && e->mono)
            rt = mono_ty(e->mono, rt);
        if (rt && (rt->kind == TY_VEC || rt->kind == TY_MASK))
            return emit_vec_op(e, dst, rv);
        return k == RV_BINARY ? emit_rv_arith(e, dst, rv)
                              : emit_rv_unop(e, dst, rv);
    }
    switch (k) {
    case RV_CAST:
        return emit_rv_cast(e, dst, rv);
    case RV_REF:
        return emit_rv_ref(e, dst, rv);
    case RV_AGG:
        return emit_rv_aggr(e, dst, rv);
    case RV_LEN:
        return emit_rv_slice(e, dst, rv);
    case RV_CLOSURE:
        return emit_rv_closure(e, dst, rv);
    case RV_USE:
    case RV_BOX:
    case RV_DISCR:
    default:
        return emit_rv_other(e, dst, rv);
    }
}

static void put_place_lhs(Emit *e, const SirPlace *p, char *buf, size_t cap) {
    const char *s = emitx_place(e, p);

    snprintf(buf, cap, "%s", s ? s : "0");
}

bool emit_stmt_assign(Emit *e, const SirStmt *s) {
    const SirPlace *dst;
    const SirRvalue *rv;
    bool ok;

    if (!e || !e->cw || !s)
        return false;
    dst = lv_stmt_assign_dst(s);
    rv = lv_stmt_rvalue(s);
    if (!dst || !rv)
        return false;
    ok = emit_rv_by_kind(e, dst, rv);
    if (!ok) {
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: SIR assign rvalue kind %u */\n",
                  (unsigned)lv_rvalue_kind(rv));
    }
    return ok;
}

bool emit_stmt_drop(Emit *e, const SirStmt *s) {
    const SirPlace *p;
    const Type *t;
    const char *ex;

    if (!e || !e->cw || !s)
        return false;
    p = lv_stmt_drop_place(s);
    if (!p)
        return false;
    t = emitx_place_type(e, p);
    ex = emitx_place(e, p);
    if (t)
        emit_drop(e, (Type *)t, ex);
    else
        cw_printf(e->cw, CW_FUNCS, "(void)0; /* drop of untyped place */\n");
    return true;
}

bool emit_stmt_storage(Emit *e, const SirStmt *s) {
    const SirPlace *p;
    char b[64];

    if (!e || !e->cw || !s)
        return false;
    p = lv_stmt_place(s);
    put_place_lhs(e, p, b, sizeof b);
    cw_printf(e->cw, CW_FUNCS, "/* %s %s */\n",
              lv_stmt_kind(s) == ST_STORAGE_LIVE ? "storage-live" : "storage-dead",
              b);
    return true;
}

bool emit_stmt_noop(Emit *e, const SirStmt *s) {
    static const char *const names[] = {
        "assign", "storage-live", "storage-dead", "drop", "free", "consume",
        "defer-arm", "unsafe-begin", "unsafe-end"
    };
    uint8_t k;

    if (!e || !e->cw || !s)
        return false;
    k = lv_stmt_kind(s);
    cw_printf(e->cw, CW_FUNCS, "/* %s */\n",
              k < sizeof names / sizeof names[0] ? names[k] : "marker");
    return true;
}

bool emit_sir_stmt(Emit *e, const SirStmt *s) {
    Pos p;
    uint8_t k;

    if (!e || !e->cw || !s)
        return false;
    p = lv_origin_pos(lv_stmt_origin(s));
    cw_line(e->cw, CW_FUNCS, p);
    k = lv_stmt_kind(s);
    switch (k) {
    case ST_ASSIGN:
        return emit_stmt_assign(e, s);
    case ST_DROP:
        return emit_stmt_drop(e, s);
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        return emit_stmt_storage(e, s);
    case ST_FREE: {
        const SirPlace *pl = lv_stmt_place(s);
        const Type *pt = pl ? emitx_place_type(e, pl) : NULL;
        const char *ex = emitx_place(e, pl);

        if (pt && pt->kind == TY_OWN && pt->elem &&
            em_is_gc_carrying(e, pt->elem)) {
            cw_include(e->cw, "craft_gc.h", false);
            sumry_note_cap(e, CAP_GC);
            cw_printf(e->cw, CW_FUNCS, "sc_gc_free_traced((void *)%s);\n",
                      ex ? ex : "0");
        } else {
            cw_include(e->cw, "stdlib.h", true);
            cw_printf(e->cw, CW_FUNCS, "free((void *)%s);\n", ex ? ex : "0");
        }
        return true;
    }
    case ST_CONSUME:
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
        return emit_stmt_noop(e, s);
    default:
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: SIR statement kind %u */\n", (unsigned)k);
        return false;
    }
}

bool emit_sir_block(Emit *e, SirBlock b) {
    uint32_t i;

    if (!e || !e->body)
        return false;
    for (i = 0; i < lv_block_nstmt(e->body, b); i++)
        if (!emit_sir_stmt(e, lv_block_stmt(e->body, b, i)))
            return false;
    return true;
}
