#include "lower/emit_int.h"
#include "lower/mono.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "lower/cconst.h"
#include "sema/tcfg.h"

/* c32: C types for vec(T, N) and mask(N) (Requirement 43, Q202).

   Portable lowering: vec is `typedef struct { T lane[N]; } v;`, mask is
   `typedef struct { uint8_t lane[N]; } m;`.  vector_size lowering: vec is
   the GCC/Clang `__attribute__((vector_size(N * sizeof(T))))` type; mask
   keeps the portable byte representation so a mask stored or passed has one
   representation in both modes, and emit_vec.c converts comparison results
   to the byte lanes.  One typedef per instance, identical in every unit. */

static const LayoutPrim prim_lp[P_COUNT] = {
    [P_I8] = LP_I8, [P_I16] = LP_I16, [P_I32] = LP_I32, [P_I64] = LP_I64,
    [P_U8] = LP_I8, [P_U16] = LP_I16, [P_U32] = LP_I32, [P_U64] = LP_I64,
    [P_ISIZE] = LP_ISIZE, [P_USIZE] = LP_USIZE,
    [P_C_CHAR] = LP_C_CHAR, [P_C_SCHAR] = LP_C_CHAR, [P_C_UCHAR] = LP_C_CHAR,
    [P_C_SHORT] = LP_C_SHORT, [P_C_USHORT] = LP_C_SHORT,
    [P_C_INT] = LP_C_INT, [P_C_UINT] = LP_C_INT,
    [P_C_LONG] = LP_C_LONG, [P_C_ULONG] = LP_C_LONG,
    [P_C_LLONG] = LP_C_LLONG, [P_C_ULLONG] = LP_C_LLONG,
    [P_C_SSIZE] = LP_C_SSIZE,
    [P_F32] = LP_F32, [P_F64] = LP_F64,
    [P_BOOL] = LP_BOOL, [P_CHAR] = LP_CHAR,
};

static const LayoutModel *model_of(Emit *e) {
    static LayoutModel host;
    static bool ready;

    if (e && e->model)
        return e->model;
    if (e && e->cfg) {
        layout_model_from(e->cfg, &host);
        return &host;
    }
    if (!ready) {
        TargetCfg t;

        tcfg_host(&t);
        layout_model_from(&t, &host);
        ready = true;
    }
    return &host;
}

static bool vec_bits(const Type *t, uint32_t *n) {
    if (!t || !t->len || t->len->k != CONST_VAL)
        return false;
    if (t->len->val == 0 || t->len->val > 64)
        return false;
    *n = (uint32_t)t->len->val;
    return true;
}

static const Type *subst(Emit *e, const Type *t) {
    if (e && e->mono)
        t = mono_ty(e->mono, t);
    return ty_prune(t);
}

static char *arena_fmt(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    int n;
    char *out;
    Arena *a = e && e->a ? e->a : (e && e->cw ? cw_arena(e->cw) : NULL);

    if (!a)
        return NULL;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return NULL;
    }
    out = arena_alloc(a, (size_t)n + 1);
    vsnprintf(out, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return out;
}

static const char *lane_ctype(Emit *e, const Type *lane) {
    const char *s = NULL;

    if (e && e->cw)
        s = ctype_of(e->cw, lane);
    return s;
}

static const char *mask_type(Emit *e, uint32_t n) {
    Cw *w = e ? e->cw : NULL;
    char *name;

    if (!w)
        return NULL;
    name = arena_fmt(e, "sc_mask_%u", (unsigned)n);
    if (!name)
        return NULL;
    if (cw_once_shared(w, name)) {
        cw_include(w, "stdint.h", true);
        cw_include(w, "safec_base.h", false);
        cw_printf(w, CW_TYPES,
                  "typedef struct { uint8_t lane[%u]; } %s;\n",
                  (unsigned)n, name);
        {
            SzAl mask_sa;

            if (layout_mask(n, &mask_sa)) {
                char *expr = arena_fmt(e, "sizeof(%s)", name);
                char *what = arena_fmt(e, "%s size", name);
                char *e2 = arena_fmt(e, "SC_ALIGNOF(%s)", name);
                char *w2 = arena_fmt(e, "%s align", name);

                if (expr && what)
                    cw_layout_chk(w, LC_SIZE, expr, mask_sa.size, what);
                if (e2 && w2)
                    cw_layout_chk(w, LC_ALIGN, e2, mask_sa.align, w2);
            }
        }
    }
    return name;
}

const char *emit_vec_type(Emit *e, const Type *t) {
    const Type *tt, *lane;
    uint32_t n;
    bool vec_mode;
    const char *lt;
    char *name;
    Cw *w;
    const LayoutModel *m;
    SzAl lane_sa, vec_sa;
    bool have_vec = false;

    if (!e || !t)
        return NULL;
    tt = subst(e, t);
    if (!tt)
        return NULL;
    if (tt->kind == TY_MASK) {
        if (!vec_bits(tt, &n))
            return NULL;
        return mask_type(e, n);
    }
    if (tt->kind != TY_VEC)
        return NULL;
    if (!vec_bits(tt, &n))
        return NULL;
    lane = subst(e, tt->elem);
    if (!lane || lane->kind != TY_PRIM)
        return NULL;
    w = e->cw;
    if (!w)
        return NULL;
    vec_mode = e->cfg && e->cfg->simd == SIMD_VECTOR_SIZE;
    if (vec_mode && e->cc && e->cc->fam != CC_GCC && e->cc->fam != CC_CLANG) {
        emitx_error(e, E_410, (Pos){0, 0},
                    "vector_size lowering is not available for C compiler family '%s'",
                    e->cc->name ? e->cc->name : "unknown");
        return NULL;
    }
    lt = lane_ctype(e, lane);
    if (!lt)
        return NULL;
    name = arena_fmt(e, "sc_vec_%s_%u", prim_name((PrimKind)lane->prim),
                     (unsigned)n);
    if (!name)
        return NULL;
    m = model_of(e);
    if (m && (unsigned)lane->prim < P_COUNT) {
        LayoutPrim lp = prim_lp[lane->prim];

        if ((unsigned)lp < LP_COUNT)
            lane_sa = m->p[lp];
        else
            memset(&lane_sa, 0, sizeof lane_sa);
    } else {
        memset(&lane_sa, 0, sizeof lane_sa);
    }
    if (cw_once_shared(w, name)) {
        cw_include(w, "stdint.h", true);
        if (vec_mode) {
            cw_include(w, "safec_base.h", false);
            emitx_note(e, "extension", name, "vector_size", name);
            cw_printf(w, CW_TYPES,
                      "typedef %s %s __attribute__((vector_size(%u * sizeof(%s))));\n",
                      lt, name, (unsigned)n, lt);
        } else {
            cw_printf(w, CW_TYPES,
                      "typedef struct { %s lane[%u]; } %s;\n",
                      lt, (unsigned)n, name);
        }
        if (lane_sa.size && lane_sa.align) {
            uint32_t cc_align = 0;

            if (vec_mode) {
                uint64_t total = (uint64_t)lane_sa.size * n;

                cc_align = total <= UINT32_MAX ? (uint32_t)total : 0;
            }
            have_vec = layout_vec(&lane_sa, n, vec_mode, cc_align, &vec_sa);
        }
        if (have_vec) {
            char *expr = arena_fmt(e, "sizeof(%s)", name);
            char *what = arena_fmt(e, "%s size", name);
            char *e2 = arena_fmt(e, "SC_ALIGNOF(%s)", name);
            char *w2 = arena_fmt(e, "%s align", name);

            if (expr && what)
                cw_layout_chk(w, LC_SIZE, expr, vec_sa.size, what);
            if (e2 && w2)
                cw_layout_chk(w, LC_ALIGN, e2, vec_sa.align, w2);
        }
        /* Ensure the mask typedef used by comparisons is defined too. */
        (void)mask_type(e, n);
    }
    return name;
}
