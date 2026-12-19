/* M6c2 i11: allocation intrinsic emitters (box/box_zeroed/try_box/
   try_box_zeroed/free/unbox).

   Every emitter has the IntrinEmitFn signature used by the run-time
   intrinsic table (lower/intrin.h), so the i40 registration table can wire
   them to the SIR intrinsic ids directly.  The generated code mirrors the
   box rvalue fallback in lower/emit_c.c and the free lowering in
   lower/emit_call.c: calloc(1, sizeof(*p)) gives box_zeroed/try_box_zeroed
   a zeroed allocation, box/try_box store their value into it, and the
   trapping forms report SC_TRAP_ALLOC at the call site.  The try forms keep
   the value in the error arm on allocation failure; unbox moves the T out
   before releasing the shell. */

#include "lower/emit_int.h"

#include <stdio.h>

#include "sir/intrin.h"

/* Resolve the allocated element type T from the intrinsic's type argument,
   a value operand (box/try_box/unbox), or the destination place's type.
   `from_elem` unwraps an own(T)/gc(T) value operand, as unbox does. */
static const Type *alloc_elem_ty(Emit *e, const SirCall *c, bool from_elem) {
    const Type *t = NULL;
    const Type *dt;
    uint32_t na = 0;
    const Type *const *args;

    if (!e || !c)
        return NULL;
    if (lv_call_ntargs(c) > 0)
        t = lv_call_targ(c, 0);
    if (!t && lv_call_nargs(c) > 0) {
        const SirOperand *a = lv_call_arg(c, 0);
        const Type *at = a ? ty_prune(lv_operand_ty(a)) : NULL;

        if (from_elem)
            t = (at && (at->kind == TY_OWN || at->kind == TY_GC)) ? at->elem
                                                                  : at;
        else
            t = at;
    }
    if (t)
        return ty_prune(t);
    dt = ty_prune(emitx_place_type(e, lv_call_dest(c)));
    if (!dt)
        return NULL;
    if (dt->kind == TY_OWN || dt->kind == TY_GC)
        return dt->elem;
    if (dt->kind == TY_ADT) {
        args = lv_ty_args(dt, &na);
        if (na > 0 && args && args[0]) {
            const Type *a0 = ty_prune(args[0]);

            if (a0 && (a0->kind == TY_OWN || a0->kind == TY_GC))
                return a0->elem;
            if (a0)
                return a0;
        }
    }
    return NULL;
}

/* The C spelling of own(T) for the allocated element type. */
static const char *alloc_own_ctype(Emit *e, const Type *elem) {
    const Type *own_ty;

    if (!e || !e->cw || !elem || !e->tc)
        return NULL;
    own_ty = ty_own(e->tc, elem);
    return own_ty ? ctype_of(e->cw, own_ty) : NULL;
}

static void alloc_fail(Emit *e) {
    if (e)
        e->failed = true;
}

void intrin_alloc_box(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *val, *ct;
    unsigned line = 1, col = 1;
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    val = arg ? emit_operand_text(e, arg) : NULL;
    elem = alloc_elem_ty(e, c, false);
    ct = val && elem ? alloc_own_ctype(e, elem) : NULL;
    if (!val || !ct) {
        alloc_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    cw_include(e->cw, "safec_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct,
              n);
    em_printf(e, "if (sc_bx%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_ALLOC);", n,
              em_file(e), line, col);
    em_printf(e, "*sc_bx%u = %s;", n, val);
    em_printf(e, "%s = sc_bx%u;", dst, n);
    em_printf(e, "}");
}

void intrin_alloc_box_zeroed(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const char *ct;
    unsigned line = 1, col = 1;
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    elem = alloc_elem_ty(e, c, false);
    ct = elem ? alloc_own_ctype(e, elem) : NULL;
    if (!ct) {
        alloc_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    cw_include(e->cw, "safec_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct,
              n);
    em_printf(e, "if (sc_bx%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_ALLOC);", n,
              em_file(e), line, col);
    em_printf(e, "%s = sc_bx%u;", dst, n);
    em_printf(e, "}");
}

void intrin_alloc_try_box(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *val, *ct;
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    val = arg ? emit_operand_text(e, arg) : NULL;
    elem = alloc_elem_ty(e, c, false);
    ct = val && elem ? alloc_own_ctype(e, elem) : NULL;
    if (!val || !ct) {
        alloc_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    n = e->ntmp++;
    /* The Result destination is already declared by its defining place;
       write its Ok/Err arms directly so no separate Result type spelling is
       needed here.  Prelude Result declares Ok = 0 and Err = 1. */
    em_printf(e, "{");
    em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct,
              n);
    em_printf(e, "if (sc_bx%u == 0) { %s.tag = (uint8_t)1; "
                 "%s.payload.Err = %s; }",
              n, dst, dst, val);
    em_printf(e, "else { *sc_bx%u = %s; %s.tag = (uint8_t)0; "
                 "%s.payload.Ok = sc_bx%u; }",
              n, val, dst, dst, n);
    em_printf(e, "}");
}

void intrin_alloc_try_box_zeroed(Emit *e, const SirCall *c,
                                const char *dst) {
    const Type *elem;
    const char *ct;
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    elem = alloc_elem_ty(e, c, false);
    ct = elem ? alloc_own_ctype(e, elem) : NULL;
    if (!ct) {
        alloc_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    n = e->ntmp++;
    /* Option dest: None = 0, Some = 1 (prelude core.sc). */
    em_printf(e, "{");
    em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct,
              n);
    em_printf(e, "if (sc_bx%u == 0) { %s.tag = (uint8_t)0; }", n, dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_bx%u; }",
              dst, dst, n);
    em_printf(e, "}");
}

void intrin_alloc_free(Emit *e, const SirCall *c, const char *dst) {
    const SirOperand *arg;
    const char *ex = NULL;

    (void)dst;
    if (!e || !e->cw || !c) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    if (arg)
        ex = emit_operand_text(e, arg);
    cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "free((void *)%s);", ex ? ex : "0");
}

void intrin_alloc_unbox(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *ptr, *decl;
    char tmp[32];
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    ptr = arg ? emit_operand_text(e, arg) : NULL;
    elem = alloc_elem_ty(e, c, true);
    if (!ptr || !elem) {
        alloc_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_ub%u", n);
    decl = ctype_of_decl(e->cw, elem, tmp);
    if (!decl) {
        alloc_fail(e);
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "{");
    em_printf(e, "%s = *%s;", decl, ptr);
    em_printf(e, "free((void *)%s);", ptr);
    em_printf(e, "%s = %s;", dst, tmp);
    em_printf(e, "}");
}
