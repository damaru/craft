/* lower i11: allocation intrinsic emitters (box/box_zeroed/try_box/
   try_box_zeroed/free/unbox).

   Every emitter has the IntrinEmitFn signature used by the run-time
   intrinsic table (lower/intrin.h), so the i40 registration table can wire
   them to the SIR intrinsic ids directly. The generated code mirrors the
   box rvalue fallback in lower/emit_c.c and the free lowering in
   lower/emit_call.c: calloc(1, sizeof(*p)) gives box_zeroed/try_box_zeroed
   a zeroed allocation, box/try_box store their value into it, and the
   trapping forms report SC_TRAP_ALLOC at the call site. The try forms keep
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
    if (lv_call_ntargs(c) > 0) {
        t = lv_call_targ(c, 0);
        if (t)
            t = em_ty(e, t);
        if (t && ty_prune(t)->kind == TY_ERR)
            t = NULL;
    }
    if (!t && lv_call_nargs(c) > 0) {
        const SirOperand *a = lv_call_arg(c, 0);
        const Type *at = a ? em_ty(e, lv_operand_ty(a)) : NULL;

        at = at ? ty_prune(at) : NULL;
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
    return own_ty ? cty_name(e->cw, own_ty) : NULL;
}

static void alloc_fail(Emit *e) {
    if (e)
        e->failed = true;
}

/* GC-carrying pointees allocate and release through the GC binding's traced
   uncollected storage (spec/language.md §11.4). */
static bool alloc_traced(Emit *e, const Type *elem) {
    return em_is_gc_carrying(e, elem);
}

static void alloc_gc_note(Emit *e) {
    cw_include(e->cw, "craft_gc.h", false);
    sumry_note_cap(e, CAP_GC);
}

static bool alloc_is_array(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_ARRAY;
}

static void alloc_emit_store(Emit *e, const Type *elem, const char *dst,
                             const char *src) {
    if (alloc_is_array(elem)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "memcpy(%s, &(%s), sizeof(*%s));", dst, src, dst);
    } else {
        em_printf(e, "*%s = %s;", dst, src);
    }
}

void intrin_alloc_box(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *val, *ct;
    unsigned line = 1, col = 1;
    uint32_t n;
    bool traced;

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
    traced = alloc_traced(e, elem);
    if (traced)
        alloc_gc_note(e);
    else
        cw_include(e->cw, "stdlib.h", true);
    cw_include(e->cw, "craft_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    if (traced)
        em_printf(e, "%s sc_bx%u = (%s)sc_gc_try_alloc_traced(sizeof(*sc_bx%u));",
                  ct, n, ct, n);
    else
        em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n,
                  ct, n);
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
    bool traced;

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
    traced = alloc_traced(e, elem);
    if (traced)
        alloc_gc_note(e);
    else
        cw_include(e->cw, "stdlib.h", true);
    cw_include(e->cw, "craft_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    if (traced)
        em_printf(e, "%s sc_bx%u = (%s)sc_gc_try_alloc_traced(sizeof(*sc_bx%u));",
                  ct, n, ct, n);
    else
        em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n,
                  ct, n);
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
    bool traced;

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
    traced = alloc_traced(e, elem);
    if (traced)
        alloc_gc_note(e);
    else
        cw_include(e->cw, "stdlib.h", true);
    n = e->ntmp++;
    /* The Result destination is already declared by its defining place;
       write its Ok/Err arms directly so no separate Result type spelling is
       needed here. Prelude Result declares Ok = 0 and Err = 1. */
    em_printf(e, "{");
    if (traced)
        em_printf(e, "%s sc_bx%u = (%s)sc_gc_try_alloc_traced(sizeof(*sc_bx%u));",
                  ct, n, ct, n);
    else
        em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n,
                  ct, n);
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
    bool traced;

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
    traced = alloc_traced(e, elem);
    if (traced)
        alloc_gc_note(e);
    else
        cw_include(e->cw, "stdlib.h", true);
    n = e->ntmp++;
    /* Option dest: None = 0, Some = 1 (prelude core.craft). */
    em_printf(e, "{");
    if (traced)
        em_printf(e, "%s sc_bx%u = (%s)sc_gc_try_alloc_traced(sizeof(*sc_bx%u));",
                  ct, n, ct, n);
    else
        em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n,
                  ct, n);
    em_printf(e, "if (sc_bx%u == 0) { %s.tag = (uint8_t)0; }", n, dst);
    em_printf(e, "else { %s.tag = (uint8_t)1; %s.payload.Some = sc_bx%u; }",
              dst, dst, n);
    em_printf(e, "}");
}

void intrin_alloc_free(Emit *e, const SirCall *c, const char *dst) {
    const SirOperand *arg;
    const Type *elem;
    const char *ex = NULL;

    (void)dst;
    if (!e || !e->cw || !c) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    if (arg)
        ex = emit_operand_text(e, arg);
    elem = alloc_elem_ty(e, c, true);
    if (alloc_traced(e, elem)) {
        alloc_gc_note(e);
        em_printf(e, "sc_gc_free_traced((void *)%s);", ex ? ex : "0");
        return;
    }
    cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "free((void *)%s);", ex ? ex : "0");
}

void intrin_alloc_unbox(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *ptr, *decl;
    char tmp[32];
    uint32_t n;
    bool traced;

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
    decl = cty_decl(e->cw, elem, tmp);
    if (!decl) {
        alloc_fail(e);
        return;
    }
    traced = alloc_traced(e, elem);
    if (traced)
        alloc_gc_note(e);
    else
        cw_include(e->cw, "stdlib.h", true);
    em_printf(e, "{");
    em_printf(e, "%s = *%s;", decl, ptr);
    if (traced)
        em_printf(e, "sc_gc_free_traced((void *)%s);", ptr);
    else
        em_printf(e, "free((void *)%s);", ptr);
    em_printf(e, "%s = %s;", dst, tmp);
    em_printf(e, "}");
}

static const char *gc_ptr_decl(Emit *e, const Type *elem, char *name) {
    const Type *gcty;

    if (!e || !e->tc || !elem || !name)
        return NULL;
    gcty = ty_gc(e->tc, elem);
    return gcty ? cty_decl(e->cw, gcty, name) : NULL;
}

void intrin_gc_new(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *val, *decl;
    char tmp[32];
    uint32_t n;

    if (!e || !e->cw || !c) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    val = arg ? emit_operand_text(e, arg) : NULL;
    elem = alloc_elem_ty(e, c, false);
    if (!val || !elem) {
        alloc_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_gc%u", n);
    decl = gc_ptr_decl(e, elem, tmp);
    if (!decl) {
        alloc_fail(e);
        return;
    }
    sumry_note_cap(e, CAP_GC);
    cw_include(e->cw, "craft_gc.h", false);
    em_printf(e, "{");
    em_printf(e, "%s = sc_gc_alloc(sizeof(*%s));", decl, tmp);
    alloc_emit_store(e, elem, tmp, val);
    if (dst)
        em_printf(e, "%s = %s;", dst, tmp);
    else
        em_printf(e, "(void)%s;", tmp);
    em_printf(e, "}");
}

void intrin_gc_zeroed(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const char *decl;
    char tmp[32];
    uint32_t n;

    if (!e || !e->cw || !c) {
        alloc_fail(e);
        return;
    }
    elem = alloc_elem_ty(e, c, false);
    if (!elem) {
        alloc_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_gc%u", n);
    decl = gc_ptr_decl(e, elem, tmp);
    if (!decl) {
        alloc_fail(e);
        return;
    }
    sumry_note_cap(e, CAP_GC);
    cw_include(e->cw, "craft_gc.h", false);
    em_printf(e, "{");
    em_printf(e, "%s = sc_gc_alloc(sizeof(*%s));", decl, tmp);
    if (dst)
        em_printf(e, "%s = %s;", dst, tmp);
    else
        em_printf(e, "(void)%s;", tmp);
    em_printf(e, "}");
}

void intrin_gc_try_new(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem;
    const SirOperand *arg;
    const char *val, *decl;
    char tmp[32];
    uint32_t n;

    if (!e || !e->cw || !c || !dst) {
        alloc_fail(e);
        return;
    }
    arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    val = arg ? emit_operand_text(e, arg) : NULL;
    elem = alloc_elem_ty(e, c, false);
    if (!val || !elem) {
        alloc_fail(e);
        return;
    }
    n = e->ntmp++;
    snprintf(tmp, sizeof tmp, "sc_gc%u", n);
    decl = gc_ptr_decl(e, elem, tmp);
    if (!decl) {
        alloc_fail(e);
        return;
    }
    sumry_note_cap(e, CAP_GC);
    cw_include(e->cw, "craft_gc.h", false);
    em_printf(e, "{");
    em_printf(e, "%s = sc_gc_try_alloc(sizeof(*%s));", decl, tmp);
    if (alloc_is_array(elem)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "if (%s == 0) { %s.tag = (uint8_t)1; "
                     "memcpy(&%s.payload.Err, &(%s), sizeof(%s.payload.Err)); }",
                  tmp, dst, dst, val, dst);
        em_printf(e, "else { memcpy(%s, &(%s), sizeof(*%s)); %s.tag = (uint8_t)0; "
                     "%s.payload.Ok = %s; }",
                  tmp, val, tmp, dst, dst, tmp);
    } else {
        em_printf(e, "if (%s == 0) { %s.tag = (uint8_t)1; "
                     "%s.payload.Err = %s; }",
                  tmp, dst, dst, val);
        em_printf(e, "else { *%s = %s; %s.tag = (uint8_t)0; "
                     "%s.payload.Ok = %s; }",
                  tmp, val, dst, dst, tmp);
    }
    em_printf(e, "}");
}

void intrin_gc_from_box(Emit *e, const SirCall *c, const char *dst) {
    const Type *elem, *own_ty;
    const SirOperand *arg;
    const char *ptr, *decl, *indecl;
    char tmp[32], itmp[32];
    uint32_t n;
    bool traced;

    if (!e || !e->cw || !c) {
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
    snprintf(tmp, sizeof tmp, "sc_gc%u", n);
    snprintf(itmp, sizeof itmp, "sc_in%u", n);
    decl = gc_ptr_decl(e, elem, tmp);
    own_ty = e->tc ? ty_own(e->tc, elem) : NULL;
    indecl = own_ty ? cty_decl(e->cw, own_ty, itmp) : NULL;
    if (!decl || !indecl) {
        alloc_fail(e);
        return;
    }
    sumry_note_cap(e, CAP_GC);
    cw_include(e->cw, "craft_gc.h", false);
    cw_include(e->cw, "stdlib.h", true);
    traced = alloc_traced(e, elem);
    em_printf(e, "{");
    em_printf(e, "%s = %s;", indecl, ptr);
    em_printf(e, "%s = sc_gc_alloc(sizeof(*%s));", decl, tmp);
    if (alloc_is_array(elem)) {
        cw_include(e->cw, "string.h", true);
        em_printf(e, "memcpy(%s, %s, sizeof(*%s));", tmp, itmp, tmp);
    } else {
        em_printf(e, "*%s = *%s;", tmp, itmp);
    }
    if (traced)
        em_printf(e, "sc_gc_free_traced((void *)%s);", itmp);
    else
        em_printf(e, "free((void *)%s);", itmp);
    if (dst)
        em_printf(e, "%s = %s;", dst, tmp);
    else
        em_printf(e, "(void)%s;", tmp);
    em_printf(e, "}");
}
