/* lower i12: memory and volatile intrinsic emitters. */

#include "lower/emit_int.h"
#include "lower/mono.h"

#include <stdio.h>

#include "sir/intrin.h"

static void mem_fail(Emit *e) {
    if (e)
        e->failed = true;
}

static const Type *mut_elem_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;

    /* Prefer the operand's own type: for a generic body it is the abstract
       parameter that the current instance substitutes, while a recorded call
       type argument can be a declaration-context type. */
    if (lv_call_nargs(c) > 0) {
        const SirOperand *a = lv_call_arg(c, 0);
        const Type *at = a ? ty_prune(lv_operand_ty(a)) : NULL;

        if (!at && a && lv_operand_place(a))
            at = ty_prune(emitx_place_type(e, lv_operand_place(a)));
        if (at && (at->kind == TY_MUT || at->kind == TY_REF))
            t = at->elem;
        else
            t = at;
    }
    if (!t && lv_call_ntargs(c) > 0)
        t = lv_call_targ(c, 0);
    t = t ? ty_prune(t) : NULL;
    if (t && e && e->mono)
        t = ty_prune(mono_ty(e->mono, t));
    return t;
}

static const Type *volatile_elem_ty(Emit *e, const SirCall *c) {
    const Type *t = NULL;

    if (lv_call_nargs(c) > 0) {
        const SirOperand *a = lv_call_arg(c, 0);
        const Type *at = a ? ty_prune(lv_operand_ty(a)) : NULL;

        if (!at && a && lv_operand_place(a))
            at = ty_prune(emitx_place_type(e, lv_operand_place(a)));
        if (at && at->kind == TY_PTR)
            t = at->elem;
        else
            t = at;
    }
    if (!t && lv_call_ntargs(c) > 0)
        t = lv_call_targ(c, 0);
    if (t && t->kind == TY_CONST)
        t = t->elem;
    t = t ? ty_prune(t) : NULL;
    if (t && e && e->mono)
        t = ty_prune(mono_ty(e->mono, t));
    return t;
}

static const char *mem_decl(Emit *e, const Type *t, const char *name) {
    return t ? em_type_decl(e, t, name) : NULL;
}

void intrin_mem_swap(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *a, *b;
    const char *pa, *pb, *decl;
    char tmp[32];
    uint32_t n;

    (void)dst;
    if (!e || !e->cw || !c || lv_call_nargs(c) < 2) {
        mem_fail(e);
        return;
    }
    a = lv_call_arg(c, 0);
    b = lv_call_arg(c, 1);
    pa = a ? emit_operand_text(e, a) : NULL;
    pb = b ? emit_operand_text(e, b) : NULL;
    elem = mut_elem_ty(e, c);
    if (!pa || !pb || !elem) {
        mem_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_sw%u", n);
    decl = mem_decl(e, elem, tmp);
    if (!decl) {
        mem_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "{");
    em_printf(e, "%s = *%s;", decl, pa);
    em_printf(e, "*%s = *%s;", pa, pb);
    em_printf(e, "*%s = %s;", pb, tmp);
    em_printf(e, "}");
}

void intrin_mem_replace(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *p, *v;
    const char *pp, *vp, *decl;
    char tmp[32];
    uint32_t n;

    if (!e || !e->cw || !c || !dst || lv_call_nargs(c) < 2) {
        mem_fail(e);
        return;
    }
    p = lv_call_arg(c, 0);
    v = lv_call_arg(c, 1);
    pp = p ? emit_operand_text(e, p) : NULL;
    vp = v ? emit_operand_text(e, v) : NULL;
    elem = mut_elem_ty(e, c);
    if (!pp || !vp || !elem) {
        mem_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_rp%u", n);
    decl = mem_decl(e, elem, tmp);
    if (!decl) {
        mem_fail(e);
        return;
    }
    em_printf(e, "{");
    em_printf(e, "%s = *%s;", decl, pp);
    em_printf(e, "*%s = %s;", pp, vp);
    em_printf(e, "%s = %s;", dst, tmp);
    em_printf(e, "}");
}

void intrin_mem_take(Emit *e, const SirCall *c, const char *dst) {
    const SirOperand *p;
    const char *pp;

    if (!e || !e->cw || !c || !dst || lv_call_nargs(c) < 1) {
        mem_fail(e);
        return;
    }
    p = lv_call_arg(c, 0);
    pp = p ? emit_operand_text(e, p) : NULL;
    if (!pp) {
        mem_fail(e);
        return;
    }
    /* Prelude Option declares None = 0. */
    em_printf(e, "{");
    em_printf(e, "%s = *%s;", dst, pp);
    em_printf(e, "%s->tag = (uint8_t)0;", pp);
    em_printf(e, "}");
}

void intrin_mem_volatile_read(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *p;
    const char *pp, *ct;

    if (!e || !e->cw || !c || !dst || lv_call_nargs(c) < 1) {
        mem_fail(e);
        return;
    }
    p = lv_call_arg(c, 0);
    pp = p ? emit_operand_text(e, p) : NULL;
    elem = volatile_elem_ty(e, c);
    ct = elem ? ctype_of(e->cw, elem) : NULL;
    if (!pp || !ct) {
        mem_fail(e);
        return;
    }
    cw_include(e->cw, "craft_base.h", false);
    em_printf(e, "%s = *((volatile %s *)%s);", dst, ct, pp);
}

void intrin_mem_volatile_write(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *p, *v;
    const char *pp, *vp, *ct;

    (void)dst;
    if (!e || !e->cw || !c || lv_call_nargs(c) < 2) {
        mem_fail(e);
        return;
    }
    p = lv_call_arg(c, 0);
    v = lv_call_arg(c, 1);
    pp = p ? emit_operand_text(e, p) : NULL;
    vp = v ? emit_operand_text(e, v) : NULL;
    elem = volatile_elem_ty(e, c);
    ct = elem ? ctype_of(e->cw, elem) : NULL;
    if (!pp || !vp || !ct) {
        mem_fail(e);
        return;
    }
    cw_include(e->cw, "craft_base.h", false);
    em_printf(e, "*((volatile %s *)%s) = %s;", ct, pp, vp);
}

void intrin_mem_get_unchecked(Emit *e, const SirCall *c, const char *dst) {
    const SirOperand *base, *idx;
    const char *bp, *ip;
    const Type *vt, *pointee, *elem;
    uint32_t na = 0;
    const Type *const *args;

    if (!e || !e->cw || !c || !dst || lv_call_nargs(c) < 2) {
        mem_fail(e);
        return;
    }
    base = lv_call_arg(c, 0);
    idx = lv_call_arg(c, 1);
    bp = base ? emit_operand_text(e, base) : NULL;
    ip = idx ? emit_operand_text(e, idx) : NULL;
    vt = base ? ty_prune(lv_operand_ty(base)) : NULL;
    if (!bp || !ip || !vt) {
        mem_fail(e);
        return;
    }
    if (vt->kind == TY_REF || vt->kind == TY_MUT) {
        pointee = ty_prune(vt->elem);
    } else {
        pointee = vt;
    }
    if (!pointee) {
        mem_fail(e);
        return;
    }
    if (pointee->kind == TY_ARRAY) {
        elem = pointee->elem;
    } else if (pointee->kind == TY_SLICE || pointee->kind == TY_SLICE_MUT) {
        elem = pointee->elem;
    } else {
        mem_fail(e);
        return;
    }
    if (lv_call_ntargs(c) > 0)
        elem = ty_prune(lv_call_targ(c, 0));
    if (!elem) {
        mem_fail(e);
        return;
    }
    if (pointee->kind == TY_ARRAY) {
        const char *ct = ctype_of(e->cw, elem);

        if (!ct) {
            mem_fail(e);
            return;
        }
        em_printf(e, "%s = (%s *)((void *)%s) + (%s);", dst, ct, bp, ip);
    } else {
        if (vt->kind == TY_REF || vt->kind == TY_MUT)
            em_printf(e, "%s = %s->ptr + (%s);", dst, bp, ip);
        else
            em_printf(e, "%s = %s.ptr + (%s);", dst, bp, ip);
    }
    (void)na;
    (void)args;
}

void intrin_mem_get_unchecked_mut(Emit *e, const SirCall *c,
                                 const char *dst) {
    /* Same address arithmetic as the shared form; mutability is in the
       result type, not in the emitted expression. */
    intrin_mem_get_unchecked(e, c, dst);
}

void intrin_mem_raw_ptr(Emit *e, const SirCall *c, const char *dst) {
    const SirOperand *arg;
    const char *ap;
    const Type *vt, *pt, *elem;
    const char *ct;
    bool is_ptr_wrap = false;

    if (!e || !e->cw || !c || !dst || lv_call_nargs(c) < 1) {
        mem_fail(e);
        return;
    }
    arg = lv_call_arg(c, 0);
    vt = arg ? ty_prune(lv_operand_ty(arg)) : NULL;
    if (!vt && arg && lv_operand_place(arg))
        vt = ty_prune(emitx_place_type(e, lv_operand_place(arg)));
    if (vt && e->mono)
        vt = ty_prune(mono_ty(e->mono, vt));
    ap = arg ? emit_operand_text(e, arg) : NULL;
    if (!ap || !vt) {
        mem_fail(e);
        return;
    }
    if (vt->kind == TY_REF || vt->kind == TY_MUT) {
        is_ptr_wrap = true;
        pt = ty_prune(vt->elem);
    } else {
        pt = vt;
    }
    if (!pt) {
        mem_fail(e);
        return;
    }
    if (pt->kind == TY_ARRAY) {
        elem = pt->elem;
        ct = elem ? ctype_of(e->cw, elem) : NULL;
        if (!ct) {
            mem_fail(e);
            return;
        }
        /* For a C array (value or pointer-to-array), decay to element pointer. */
        em_printf(e, "%s = (%s *)((void *)%s%s);", dst, ct,
                  is_ptr_wrap ? "" : "&", ap);
        return;
    }
    if (pt->kind == TY_SLICE || pt->kind == TY_SLICE_MUT) {
        elem = pt->elem;
        ct = elem ? ctype_of(e->cw, elem) : NULL;
        if (!ct) {
            mem_fail(e);
            return;
        }
        em_printf(e, "%s = (%s *)(%s%sptr);", dst, ct, ap,
                  is_ptr_wrap ? "->" : ".");
        return;
    }
    if (pt->kind == TY_STR) {
        cw_include(e->cw, "stdint.h", true);
        em_printf(e, "%s = (uint8_t *)(%s%sptr);", dst, ap,
                  is_ptr_wrap ? "->" : ".");
        return;
    }
    /* Fallback: place of T yields &T cast to pointer type. */
    ct = ctype_of(e->cw, pt);
    if (!ct) {
        mem_fail(e);
        return;
    }
    em_printf(e, "%s = (%s *)(%s%s);", dst, ct, is_ptr_wrap ? "" : "&", ap);
}
