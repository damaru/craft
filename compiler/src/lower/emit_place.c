/* M6c1 c19: SIR places to C lvalues.
 *
 * A place is a root (local or global) followed by projections.  The C
 * spelling follows the layout contract of requirement 6 / D5:
 *   - struct and union fields by name (escaped through names.c);
 *   - tuple members `_0`, `_1`;
 *   - an auto-dereference chain fused to `p->f` when a PJ_DEREF is followed
 *     by a field or downcast, `(*p)` otherwise;
 *   - `[N]T` is a struct with the C array in member `a`;
 *   - slice/str are `{ ptr, len }` structs, an element is `s.ptr[i]`;
 *   - a payload enum downcast is `e.payload.variant`;
 *   - a run-time index is checked through chelp_index (requirement 5),
 *     unless --f-disable-boundscheck is in effect.
 *
 * Reading a place is the same C lvalue; SIR has already linearised all
 * evaluation order and moves, so SO_MOVE and SO_COPY both name the place. */

#include "lower/emit_int.h"
#include "lower/consts.h"

#include <inttypes.h>
#include <string.h>

static TyCtx *tc_of(Emit *e) {
    if (e->tc)
        return e->tc;
    return e->cw ? cw_tyctx(e->cw) : NULL;
}

static const TyHost *host_of(Emit *e) {
    TyCtx *tc = tc_of(e);

    return tc ? tyctx_host(tc) : NULL;
}

static bool bounds_on(const Emit *e) {
    return e->o ? e->o->bounds_checks : true;
}

static const Type *local_type(Emit *e, uint32_t idx) {
    if (!e->body || idx >= lv_body_nlocals(e->body))
        return NULL;
    return em_ty(e, lv_body_local_ty(e->body, idx));
}

static const Type *global_type(Emit *e, uint32_t idx) {
    if (!e->body || !e->body->globals || idx >= e->body->nglobals)
        return NULL;
    return em_ty(e, e->body->globals[idx].ty);
}

/* The pointee of a pointer-like type, peeling `const`.  NULL when T is not
   one. */
static const Type *pointee(const Type *t) {
    if (!t)
        return NULL;
    t = ty_prune(t);
    while (t && t->kind == TY_CONST)
        t = ty_prune(t->elem);
    if (!t)
        return NULL;
    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
    case TY_PTR:
        return t->elem;
    default:
        return NULL;
    }
}

const char *emit_field_cname(Emit *e, const Type *adt, uint32_t idx) {
    const TyHost *h;
    TyCtx *tc;
    Sym s;
    const char *nm;

    while (adt && adt->kind == TY_CONST)
        adt = adt->elem;
    if (adt && adt->kind == TY_TUPLE)
        return em_fmt(e, "f%u", idx);
    if (!adt || adt->kind != TY_ADT)
        return em_fmt(e, "f%u", idx);
    tc = tc_of(e);
    h = host_of(e);
    if (!h || !h->field_name)
        return em_fmt(e, "f%u", idx);
    s = h->field_name(h->self, adt->decl, idx);
    nm = (tc && s) ? tyctx_sym_str(tc, s) : NULL;
    if (!nm || !nm[0])
        return em_fmt(e, "f%u", idx);
    return name_escape(cw_arena(e->cw), nm, e->hdr);
}

const char *emit_variant_cname(Emit *e, const Type *en, uint32_t idx) {
    const TyHost *h = host_of(e);
    TyCtx *tc = tc_of(e);
    Sym s;
    const char *nm;

    if (en && en->kind == TY_ADT && h && h->variant_name) {
        s = h->variant_name(h->self, en->decl, idx);
        nm = (tc && s) ? tyctx_sym_str(tc, s) : NULL;
        if (nm && nm[0])
            return name_escape(cw_arena(e->cw), nm, e->hdr);
    }
    return em_fmt(e, "v%u", idx);
}

static const Type *field_type(Emit *e, const Type *t, uint32_t idx) {
    const TyHost *h;

    while (t && t->kind == TY_CONST)
        t = t->elem;
    if (!t)
        return NULL;
    if (t->kind == TY_TUPLE)
        return idx < t->n ? em_ty(e, t->kids[idx]) : NULL;
    if (t->kind != TY_ADT)
        return NULL;
    h = host_of(e);
    if (!h || !h->field)
        return NULL;
    return em_ty(e, h->field(h->self, t, idx));
}

static const Type *variant_payload(Emit *e, const Type *en, uint32_t v) {
    const TyHost *h = host_of(e);
    TyCtx *tc = tc_of(e);
    uint32_t nf, i;
    const Type **kids;
    const Type *pt;

    if (!en || en->kind != TY_ADT || !h || !h->variant_nfields ||
        !h->variant_field)
        return NULL;
    nf = h->variant_nfields(h->self, en, v);
    if (nf == 0)
        return NULL;
    if (nf == 1)
        return em_ty(e, h->variant_field(h->self, en, v, 0));
    if (!tc)
        return NULL;
    kids = arena_alloc(cw_arena(e->cw), (size_t)nf * sizeof *kids);
    for (i = 0; i < nf; i++)
        kids[i] = em_ty(e, h->variant_field(h->self, en, v, i));
    pt = ty_tuple(tc, kids, nf);
    return pt;
}

static const Type *proj_source(Emit *e, const SirProj *pr, const Type *cur) {
    const Type *pty = lv_proj_ty(pr);

    return pty ? em_ty(e, pty) : cur;
}

const Type *emit_place_type(Emit *e, const SirPlace *p) {
    const Type *cur;
    uint32_t i, n;
    uint8_t base;

    if (!e || !p)
        return NULL;
    base = lv_place_base(p);
    if (base == PB_LOCAL)
        cur = local_type(e, lv_place_id(p));
    else if (base == PB_GLOBAL)
        cur = global_type(e, lv_place_id(p));
    else
        return NULL;
    n = lv_place_nproj(p);
    for (i = 0; i < n; i++) {
        const SirProj *pr = lv_place_proj(p, i);
        const Type *src;

        if (!pr)
            break;
        src = proj_source(e, pr, cur);
        switch (lv_proj_kind(pr)) {
        case PJ_DEREF:
            cur = pointee(src);
            break;
        case PJ_FIELD:
            cur = field_type(e, src, lv_proj_index(pr));
            break;
        case PJ_INDEX:
            cur = (src && (src->kind == TY_ARRAY || src->kind == TY_SLICE ||
                           src->kind == TY_SLICE_MUT || src->kind == TY_STR ||
                           src->kind == TY_PTR))
                      ? em_ty(e, src->elem)
                      : NULL;
            break;
        case PJ_DOWNCAST:
            cur = variant_payload(e, src, lv_proj_index(pr));
            break;
        default:
            cur = NULL;
            break;
        }
    }
    return cur;
}

/* Hoisted pointer name for a slice parameter (Q201), or NULL. */
static const char *place_hoist(const Emit *e, const SirPlace *p) {
    uint32_t id;

    if (!e->param_hoist || !e->hoist_name || p->base != PB_LOCAL)
        return NULL;
    id = p->id;
    if (id < e->nhoist && e->param_hoist[id])
        return e->hoist_name[id];
    return NULL;
}

typedef struct {
    Emit *e;
    char *s;
    const Type *cur;
    bool ptr;                /* s is a pointer to the current place */
} PB;

static void pb_resolve(PB *b) {
    if (b->ptr) {
        b->s = em_fmt(b->e, "(*%s)", b->s);
        b->ptr = false;
    }
}

static const char *index_expr(Emit *e, const SirProj *pr, const Type *src,
                              const char *len_expr) {
    uint32_t idx = lv_proj_index(pr);
    SirLocal key = lv_proj_key(pr);
    bool unchecked = lv_proj_unchecked(pr);

    if (src && src->kind == TY_PTR)
        len_expr = NULL;                  /* raw pointer: unsized, no check */
    if (key == SIR_NONE || !e->body || key >= lv_body_nlocals(e->body)) {
        if (src && src->kind == TY_ARRAY && src->len) {
            uint64_t k = 0;

            if (lv_ty_len_val(src, &k) && (uint64_t)idx < k)
                return em_fmt(e, "((size_t)%" PRIu32 "u)", idx);
        }
        if (len_expr && bounds_on(e) && !unchecked) {
            const char *fn = chelp_index(e->cw, IK_USIZE);
            unsigned line = 1, col = 1;

            if (fn) {
                em_line_col(e, &line, &col);
                return em_fmt(e, "%s((size_t)%" PRIu32 "u, (size_t)(%s), %s, %uu, %uu)",
                              fn, idx, len_expr, em_file(e), line, col);
            }
        }
        return em_fmt(e, "((size_t)%" PRIu32 "u)", idx);
    }
    {
        const char *kname = emit_local_cname(e, key);
        const char *ksub = emit_inline_expr(e, key);
        const Type *kt = local_type(e, key);
        IntKind ik = em_int_kind(kt);

        if (ksub)
            kname = em_fmt(e, "(%s)", ksub);
        if (len_expr && bounds_on(e) && !unchecked && ik != IK_COUNT) {
            const char *fn = chelp_index(e->cw, ik);
            unsigned line = 1, col = 1;

            if (fn) {
                em_line_col(e, &line, &col);
                return em_fmt(e, "%s(%s, (size_t)(%s), %s, %uu, %uu)", fn,
                              kname, len_expr, em_file(e), line, col);
            }
        }
        return em_fmt(e, "((size_t)(%s))", kname);
    }
}


const char *emit_place_text(Emit *e, const SirPlace *p) {
    PB b;
    uint32_t i, n;
    uint8_t base;
    const Type *pend_en = NULL;
    uint32_t pend_v = SIR_NONE;
    bool raw_c_arr = false;

    if (!e || !p)
        return "";
    b.e = e;
    b.ptr = false;
    base = lv_place_base(p);
    if (base == PB_LOCAL) {
        const char *sub = lv_place_nproj(p) == 0
                              ? emit_inline_expr(e, lv_place_id(p)) : NULL;

        b.s = sub ? em_fmt(e, "(%s)", sub)
                  : (char *)emit_local_cname(e, lv_place_id(p));
        b.cur = local_type(e, lv_place_id(p));
    } else if (base == PB_GLOBAL) {
        const HirDef *d = (e->body && e->body->globals &&
                           lv_place_id(p) < e->body->nglobals)
                              ? e->body->globals[lv_place_id(p)].decl
                              : NULL;
        raw_c_arr = d &&
                    (lv_def_kind(d) == DK_VAR || lv_def_kind(d) == DK_CONST) &&
                    (lv_def_flags(d) & DF_FOREIGN) != 0;
        if (d)
            emit_global_ref(e, d);
        b.s = (char *)(d ? name_def(e, d)
                         : em_fmt(e, "g_%u", lv_place_id(p)));
        b.cur = global_type(e, lv_place_id(p));
    } else {
        return em_fmt(e, "sc_invalid_place");
    }

    n = lv_place_nproj(p);
    for (i = 0; i < n; i++) {
        const SirProj *pr = lv_place_proj(p, i);
        const Type *src;

        if (!pr)
            break;
        src = proj_source(e, pr, b.cur);
        switch (lv_proj_kind(pr)) {
        case PJ_DEREF: {
            const Type *pt;

            raw_c_arr = false;

            if (b.ptr)
                pb_resolve(&b);
            if (src && src->kind == TY_REF && em_interior_mut(e, src->elem)) {
                const char *ct = em_type_name(e, src->elem);

                if (ct)
                    b.s = em_fmt(e, "((%s *)(%s))", ct, b.s);
            }
            pt = pointee(src);
            b.ptr = true;
            b.cur = pt ? pt : src;
            break;
        }
        case PJ_FIELD: {
            raw_c_arr = false;
            if (pend_v != SIR_NONE && pend_en) {
                const TyHost *h = host_of(e);
                uint32_t nf = (h && h->variant_nfields)
                                  ? h->variant_nfields(h->self, pend_en, pend_v) : 0;
                const Type *ft = variant_payload(e, pend_en, pend_v);
                const Type *fld = (h && h->variant_field)
                                      ? h->variant_field(h->self, pend_en, pend_v,
                                                         lv_proj_index(pr))
                                      : NULL;

                if (nf <= 1) {
                    b.cur = fld ? em_ty(e, fld) : ft;
                    pend_v = SIR_NONE;
                    pend_en = NULL;
                    break;
                }
                src = ft ? ft : src;
                pend_v = SIR_NONE;
                pend_en = NULL;
            }
            {
                const char *nm;
                const Type *adt = src;

                while (adt && adt->kind == TY_CONST)
                    adt = adt->elem;
                if (adt && adt->kind == TY_ADT && e->cw)
                    cty_define(e->cw, adt);
                nm = emit_field_cname(e, src, lv_proj_index(pr));

                if (b.ptr) {
                    b.s = em_fmt(e, "(%s)->%s", b.s, nm);
                    b.ptr = false;
                } else {
                    b.s = em_fmt(e, "(%s).%s", b.s, nm);
                }
                b.cur = field_type(e, src, lv_proj_index(pr));
            }
            break;
        }
        case PJ_DOWNCAST: {
            const char *vn = emit_variant_cname(e, src, lv_proj_index(pr));

            raw_c_arr = false;

            if (b.ptr) {
                b.s = em_fmt(e, "(%s)->payload.%s", b.s, vn);
                b.ptr = false;
            } else {
                b.s = em_fmt(e, "(%s).payload.%s", b.s, vn);
            }
            b.cur = variant_payload(e, src, lv_proj_index(pr));
            pend_en = src;
            pend_v = lv_proj_index(pr);
            break;
        }
        case PJ_INDEX: {
            const char *len_expr = NULL;
            const char *idx;
            const char *base_s;

            pb_resolve(&b);
            if (src && src->kind == TY_ARRAY) {
                uint64_t k = 0;

                if (src->len && lv_ty_len_val(src, &k))
                    len_expr = em_fmt(e, "%" PRIu64 "u", k);
                base_s = raw_c_arr ? em_fmt(e, "(%s)", b.s)
                                   : em_fmt(e, "(%s).a", b.s);
            } else if (src && (src->kind == TY_SLICE ||
                               src->kind == TY_SLICE_MUT ||
                               src->kind == TY_STR)) {
                const char *hp = (n == 1 && i == 0) ? place_hoist(e, p) : NULL;

                len_expr = em_fmt(e, "(%s).len", b.s);
                base_s = hp ? hp : em_fmt(e, "(%s).ptr", b.s);
            } else {
                base_s = em_fmt(e, "(%s)", b.s);
            }
            idx = index_expr(e, pr, src, len_expr);
            b.s = em_fmt(e, "%s[%s]", base_s, idx);
            b.cur = (src && (src->kind == TY_ARRAY || src->kind == TY_SLICE ||
                             src->kind == TY_SLICE_MUT ||
                             src->kind == TY_STR || src->kind == TY_PTR))
                        ? em_ty(e, src->elem)
                        : NULL;
            break;
        }
        default:
            return em_fmt(e, "sc_invalid_place");
        }
    }
    pb_resolve(&b);
    return b.s;
}

const char *emit_slice_ptr(Emit *e, const SirPlace *p) {
    const char *hp;

    if (!e || !p)
        return "";
    hp = place_hoist(e, p);
    if (hp)
        return hp;
    return em_fmt(e, "(%s).ptr", emit_place_text(e, p));
}
