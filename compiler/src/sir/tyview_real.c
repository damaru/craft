/* Real TyView adapter over the typeck type layer and generics requirements.
 *
 * SIR and the checker see types only through the TyView vtable; this file is
 * the only place that maps an typeck `Type` onto the `SirTyKind` / callback
 * model of `tyview.h`.
 *
 * Mapping notes (all typeck `TyKind` values are handled):
 *   - primitives map by `PrimKind`: ints and C integer types to STK_INT,
 *     f32/f64 to STK_FLOAT, bool to STK_BOOL, char to STK_CHAR, void to
 *     STK_VOID;
 *   - `TY_ADT` uses the declaration flags: `ADF_HELD` is STK_HELD (before the
 *     struct/enum tests, because Held is declared as a struct); an enum
 *     without payloads is STK_PLAIN_ENUM, another enum STK_ENUM; a union is
 *     STK_UNION; structs, opaque foreign types and any other ADT are
 *     STK_STRUCT;
 *   - `TY_REF`/`TY_MUT`/`TY_OWN`/`TY_GC` over a `TY_FN` are the closure
 *     kinds, and the pointee of every pointer-like kind is `arg(0)` (for a
 *     closure that is the `STK_FN` pointee);
 *   - `TY_FN` exposes its parameters first and its result last:
 *     `nargs = nparams + 1`, `arg(nparams)` is the result type;
 *   - `TY_CONST` is transparent to the structural walkers (it only occurs as
 *     a `ptr` pointee);
 *   - `TY_VEC` and `TY_MASK` are Copy, no-drop leaf values: they expose no
 *     children and map to the leaf kind of their lane / mask element
 *     (STK_FLOAT for a float vector, STK_INT for an integer vector,
 *     STK_BOOL for a mask);
 *   - `TY_ERR` and an unbound `TY_VAR` are STK_VOID leaves.
 *
 * `is_copy`, `needs_drop` and `sat` run under the body's generics where-environment
 * (the Env of `fn`, built by `env_of`), installed temporarily around the typeck
 * trait queries so the ParamOracle sees the same assumptions as generics.
 *
 * `slots` and `drop_slots` delegate to the canonical region-slot enumeration
 * (`check/tyslots.c`) and the Drop-Check Rule slot mask (`check/dropck.c`);
 * `drop_slots` runs with the body's where-environment, so a `Drop`
 * implementation carrying `may_dangle` is answered exactly. */

#include <stdio.h>
#include <string.h>

#include "base.h"
#include "check/check.h"
#include "check/slots.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/traits.h"
#include "sema/types.h"
#include "tyview.h"

typedef struct TvReal {
    CheckCx *cx;
    const HirItem *fn;
    TyCtx *tc;
    const TyHost *host;
    const Env *env;
    const void *from_unit;
} TvReal;

static const Type *tv_norm(SirTy t) {
    const Type *ty = (const Type *)t;

    ty = ty_prune(ty);
    while (ty && ty->kind == TY_CONST && ty->elem)
        ty = ty_prune(ty->elem);
    return ty;
}

static uint32_t tv_adt_flags(const TvReal *r, const Type *t) {
    const TyHost *h;

    if (!r || !r->tc || !t || t->kind != TY_ADT || !t->decl)
        return 0;
    h = r->host;
    if (!h || !h->flags)
        return 0;
    return h->flags(h->self, t->decl, r->from_unit);
}

static bool tv_enum_is_plain(const TvReal *r, const Type *t) {
    const TyHost *h = r->host;
    uint32_t nv, v;

    if (!h || !h->nvariants || !h->variant_nfields)
        return true;
    nv = h->nvariants(h->self, t->decl);
    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

static const Env *tv_env_push(const TvReal *r) {
    const Env *old = NULL;

    if (!r || !r->cx || !r->cx->gen)
        return NULL;
    old = gen_env(r->cx->gen);
    gen_set_env(r->cx->gen, r->env);
    return old;
}

static void tv_env_pop(const TvReal *r, const Env *old) {
    if (!r || !r->cx || !r->cx->gen)
        return;
    gen_set_env(r->cx->gen, old);
}

/* ---- structural queries ---- */

static SirTyKind tv_kind(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);

    if (!ty)
        return STK_VOID;
    switch (ty->kind) {
    case TY_ERR:
        return STK_VOID;
    case TY_PRIM:
        switch ((PrimKind)ty->prim) {
        case P_I8: case P_I16: case P_I32: case P_I64:
        case P_U8: case P_U16: case P_U32: case P_U64:
        case P_ISIZE: case P_USIZE:
        case P_C_CHAR: case P_C_SCHAR: case P_C_UCHAR:
        case P_C_SHORT: case P_C_USHORT: case P_C_INT: case P_C_UINT:
        case P_C_LONG: case P_C_ULONG: case P_C_LLONG: case P_C_ULLONG:
        case P_C_SSIZE:
            return STK_INT;
        case P_F32: case P_F64:
            return STK_FLOAT;
        case P_BOOL:
            return STK_BOOL;
        case P_CHAR:
            return STK_CHAR;
        case P_VOID:
        case P_COUNT:
        default:
            return STK_VOID;
        }
    case TY_STR:
        return STK_STR;
    case TY_PTR:
        return STK_PTR;
    case TY_CONST:
        return tv_kind(cx, (SirTy)ty->elem);
    case TY_OWN:
        return ty_is_closure(ty) ? STK_CLOSURE_OWN : STK_OWN;
    case TY_GC:
        return ty_is_closure(ty) ? STK_CLOSURE_GC : STK_GC;
    case TY_REF:
        return ty_is_closure(ty) ? STK_CLOSURE_REF : STK_REF;
    case TY_MUT:
        return ty_is_closure(ty) ? STK_CLOSURE_MUT : STK_MUT;
    case TY_SLICE:
        return STK_SLICE;
    case TY_SLICE_MUT:
        return STK_SLICE_MUT;
    case TY_ARRAY:
        return STK_ARRAY;
    case TY_TUPLE:
        return STK_TUPLE;
    case TY_FN:
        return STK_FN;
    case TY_ADT: {
        uint32_t f = tv_adt_flags(r, ty);

        if (f & ADF_HELD)
            return STK_HELD;
        if (f & ADF_ENUM)
            return tv_enum_is_plain(r, ty) ? STK_PLAIN_ENUM : STK_ENUM;
        if (f & ADF_UNION)
            return STK_UNION;
        return STK_STRUCT;
    }
    case TY_DYN:
        switch ((DynKind)(ty->aux & 3)) {
        case DYN_REF:
            return STK_DYN_REF;
        case DYN_MUT:
            return STK_DYN_MUT;
        case DYN_OWN:
            return STK_DYN_OWN;
        default:
            return STK_DYN_REF;
        }
    case TY_PARAM:
        return STK_PARAM;
    case TY_VEC:
        if (ty->elem && ty->elem->kind == TY_PRIM &&
            (ty->elem->prim == P_F32 || ty->elem->prim == P_F64))
            return STK_FLOAT;
        return STK_INT;
    case TY_MASK:
        return STK_BOOL;
    case TY_VAR:
    case TY_COUNT:
    default:
        return STK_VOID;
    }
}

static uint32_t tv_nargs(void *cx, SirTy t) {
    const Type *ty = tv_norm(t);

    (void)cx;
    if (!ty)
        return 0;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY:
        return ty->elem ? 1u : 0u;
    case TY_TUPLE:
        return ty->n;
    case TY_ADT:
        return ty->n;
    case TY_DYN:
        return ty->n;
    case TY_FN:
        return ty->n + 1u;                 /* parameters, then the result */
    case TY_STR: case TY_VEC: case TY_MASK:
    case TY_PRIM: case TY_ERR: case TY_PARAM: case TY_VAR:
    case TY_CONST: case TY_COUNT:
    default:
        return 0;
    }
}

static SirTy tv_arg(void *cx, SirTy t, uint32_t i) {
    const Type *ty = tv_norm(t);

    (void)cx;
    if (!ty)
        return NULL;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY:
        return i == 0 ? ty->elem : NULL;
    case TY_TUPLE:
    case TY_ADT:
    case TY_DYN:
        return (i < ty->n && ty->kids) ? ty->kids[i] : NULL;
    case TY_FN:
        if (i < ty->n)
            return ty->kids ? ty->kids[i] : NULL;
        if (i == ty->n)
            return ty->elem;
        return NULL;
    default:
        return NULL;
    }
}

static uint32_t tv_nfields(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const TyHost *h;
    uint32_t f;

    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return 0;
    f = tv_adt_flags(r, ty);
    if (!(f & (ADF_STRUCT | ADF_UNION)) || (f & ADF_HELD))
        return 0;
    h = r ? r->host : NULL;
    if (!h || !h->nfields)
        return 0;
    return h->nfields(h->self, ty);
}

static SirTy tv_field(void *cx, SirTy t, uint32_t i) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const TyHost *h;
    uint32_t f;

    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return NULL;
    f = tv_adt_flags(r, ty);
    if (!(f & (ADF_STRUCT | ADF_UNION)) || (f & ADF_HELD))
        return NULL;
    h = r ? r->host : NULL;
    if (!h || !h->field)
        return NULL;
    return h->field(h->self, ty, i);
}

static uint32_t tv_nvariants(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const TyHost *h;
    uint32_t f;

    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return 0;
    f = tv_adt_flags(r, ty);
    if (!(f & ADF_ENUM) || (f & ADF_HELD))
        return 0;
    h = r ? r->host : NULL;
    if (!h || !h->nvariants)
        return 0;
    return h->nvariants(h->self, ty->decl);
}

static uint32_t tv_nvfields(void *cx, SirTy t, uint32_t v) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const TyHost *h;
    uint32_t f;

    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return 0;
    f = tv_adt_flags(r, ty);
    if (!(f & ADF_ENUM) || (f & ADF_HELD))
        return 0;
    h = r ? r->host : NULL;
    if (!h || !h->variant_nfields)
        return 0;
    return h->variant_nfields(h->self, ty, v);
}

static SirTy tv_vfield(void *cx, SirTy t, uint32_t v, uint32_t i) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const TyHost *h;
    uint32_t f;

    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return NULL;
    f = tv_adt_flags(r, ty);
    if (!(f & ADF_ENUM) || (f & ADF_HELD))
        return NULL;
    h = r ? r->host : NULL;
    if (!h || !h->variant_field)
        return NULL;
    return h->variant_field(h->self, ty, v, i);
}

/* ---- trait queries and requirements ---- */

static bool tv_is_copy(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const Env *old;
    bool v;

    if (!ty)
        return true;
    old = tv_env_push(r);
    if (!r || !r->tc)
        v = true;
    else if (r->cx && r->cx->gen)
        v = req_builtin(r->cx->gen, r->env, PR_COPY, ty);
    else
        v = ty_is_copy(r->tc, ty);
    tv_env_pop(r, old);
    return v;
}

static bool tv_needs_drop(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);
    const Env *old;
    bool v;

    if (!ty)
        return false;
    if (!r || !r->tc)
        return false;
    old = tv_env_push(r);
    v = ty_needs_drop(r->tc, ty);
    tv_env_pop(r, old);
    return v;
}

static ReqId tv_req_id(GenCtx *g, PreludeReq k) {
    ReqId r = req_known(g, k);

    if (!r && g && g->host.wk) {
        Decl d = g->host.wk(g->host.ud, (uint32_t)k);

        if (d)
            r = req_by_decl(g, d);
    }
    return r;
}

/* Does `ty` implement the given protocol? Copy and Zeroable are the
 * compiler-provided answers; Drop, Deref, DerefMut and Send/Sync come from
 * the protocol tables and the body's environment (generics answers only explicit
 * Send/Sync implementations; the structural Send/Sync table belongs to the
 * checker). */
static bool tv_sat_req(TvReal *r, const Type *ty, SirReq which) {
    GenCtx *g = r && r->cx ? r->cx->gen : NULL;
    PreludeReq k;
    ReqId rid;
    const Type *args[2];
    const Type *var = NULL;
    uint32_t n = 1;
    Resolution res;
    const Env *old;

    if (!ty)
        return false;
    switch (which) {
    case SRQ_COPY: k = PR_COPY; break;
    case SRQ_DROP: k = PR_DROP; break;
    case SRQ_SEND: k = PR_SEND; break;
    case SRQ_SYNC: k = PR_SYNC; break;
    case SRQ_DEREF: k = PR_DEREF; break;
    case SRQ_DEREF_MUT: k = PR_DEREF_MUT; break;
    case SRQ_ZEROABLE: k = PR_ZEROABLE; break;
    default: return false;
    }
    if (!r || !r->tc)
        return false;
    if (!g) {
        switch (which) {
        case SRQ_COPY: return ty_is_copy(r->tc, ty);
        case SRQ_ZEROABLE: return ty_is_zeroable(r->tc, ty);
        case SRQ_DROP: return (tv_adt_flags(r, ty) & ADF_HAS_DROP) != 0;
        default: return false;
        }
    }
    if (which == SRQ_COPY || which == SRQ_ZEROABLE) {
        old = tv_env_push(r);
        res.kind = req_builtin(g, r->env, k, ty) ? RES_BUILTIN : RES_NONE;
        tv_env_pop(r, old);
        return res.kind == RES_BUILTIN;
    }
    rid = tv_req_id(g, k);
    if (!rid)
        return which == SRQ_DROP ? (tv_adt_flags(r, ty) & ADF_HAS_DROP) != 0 : false;
    args[0] = ty;
    if (which == SRQ_DEREF || which == SRQ_DEREF_MUT) {
        /* Deref(T, out U): the second argument is a fresh variable so the
         * one-way match can bind it; only existence is queried. */
        var = ty_var(r->tc, VK_GENERAL, (Pos){ 0, 0 }, false);
        args[1] = var;
        n = 2;
    }
    res = req_resolve(g, r->env, rid, args, n, RM_STRICT);
    return res.kind == RES_FOUND || res.kind == RES_ASSUMED;
}

static bool tv_has_drop_sat(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);

    if (!ty || ty->kind == TY_ERR)
        return false;
    return tv_sat_req(r, ty, SRQ_DROP);
}

static bool tv_sat(void *cx, SirTy t, SirReq req) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);

    if (!ty)
        return false;
    return tv_sat_req(r, ty, req);
}

static bool tv_gc_carrying(void *cx, SirTy t) {
    TvReal *r = cx;
    const Type *ty = tv_norm(t);

    if (!ty || !r || !r->tc)
        return false;
    return ty_is_gc_carrying(r->tc, ty);
}

/* ---- interior mutability (the closed list of language §7.2) ---- */

static bool tv_interior_name(const TvReal *r, const Type *t) {
    static const char *const names[] = {
        "Atomic", "Mutex", "RwLock", "Condvar", "Cell", "RefCell", "Dyn",
        "Task", "Channel", "Arena", "Rc", "Arc", "Weak", "ArcWeak",
        "Logger", "Signals"
    };
    const TyHost *h = r ? r->host : NULL;
    Sym nm = 0;
    const char *s;
    size_t i;

    if (!r || !r->tc || !t || t->kind != TY_ADT || !t->decl)
        return false;
    if (h && h->name)
        nm = h->name(h->self, t->decl);
    if (!nm)
        return false;
    s = tyctx_sym_str(r->tc, nm);
    if (!s)
        return false;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(s, names[i]) == 0)
            return true;
    return false;
}

typedef struct ImWalk {
    const TvReal *r;
    const Type *path[64];
    uint32_t depth;
} ImWalk;

static bool im_walk(ImWalk *w, const Type *t);

static bool im_any_kids(ImWalk *w, const Type *const *kids, uint32_t n) {
    uint32_t i;

    for (i = 0; kids && i < n; i++)
        if (im_walk(w, kids[i]))
            return true;
    return false;
}

static bool im_walk(ImWalk *w, const Type *t) {
    const Type *ty = tv_norm(t);
    uint32_t i, f;
    bool res = false;

    if (!ty)
        return false;
    for (i = 0; i < w->depth; i++)
        if (w->path[i] == ty)
            return false;                  /* recursive type: no new information */
    if (w->depth >= sizeof w->path / sizeof w->path[0])
        return false;
    w->path[w->depth++] = ty;
    switch (ty->kind) {
    case TY_GC:
        res = true;                        /* the target of gc is interior-mutable */
        break;
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
    case TY_VEC:
        res = im_walk(w, ty->elem);
        break;
    case TY_TUPLE:
        res = im_any_kids(w, ty->kids, ty->n);
        break;
    case TY_ADT: {
        const TyHost *h;
        uint32_t n, v, nv;

        f = tv_adt_flags(w->r, ty);
        if (f & ADF_HELD) {
            res = false;                   /* marker only: no stored data */
            break;
        }
        if (f & ADF_GC_CARRYING) {
            res = true;                    /* Dyn, DynList, DynMap, DynFn, HostObj, DynStr */
            break;
        }
        if (tv_interior_name(w->r, ty)) {
            res = true;
            break;
        }
        h = w->r ? w->r->host : NULL;
        if (!h) {
            res = false;
            break;
        }
        if (f & ADF_ENUM) {
            nv = (h->nvariants) ? h->nvariants(h->self, ty->decl) : 0;
            for (v = 0; v < nv && !res; v++) {
                if (!h->variant_nfields || !h->variant_field)
                    break;
                n = h->variant_nfields(h->self, ty, v);
                for (i = 0; i < n; i++) {
                    if (im_walk(w, h->variant_field(h->self, ty, v, i))) {
                        res = true;
                        break;
                    }
                }
            }
        } else if (f & (ADF_STRUCT | ADF_UNION)) {
            if (!h->nfields || !h->field)
                break;
            n = h->nfields(h->self, ty);
            for (i = 0; i < n; i++) {
                if (im_walk(w, h->field(h->self, ty, i))) {
                    res = true;
                    break;
                }
            }
        }
        break;
    }
    case TY_DYN:
        /* A trait object is a pointer-like value; only the types of its
         * concrete arguments can carry interior mutability by value. */
        res = im_any_kids(w, ty->kids, ty->n);
        break;
    case TY_CONST:
        res = im_walk(w, ty->elem);
        break;
    case TY_STR:
    case TY_PTR:
    case TY_FN:
    case TY_PRIM:
    case TY_PARAM:
    case TY_MASK:
    case TY_ERR:
    case TY_VAR:
    case TY_COUNT:
    default:
        res = false;
        break;
    }
    w->depth--;
    return res;
}

static bool tv_interior_mut(void *cx, SirTy t) {
    TvReal *r = cx;
    ImWalk w;

    memset(&w, 0, sizeof w);
    w.r = r;
    return im_walk(&w, (const Type *)t);
}

/* ---- region slots and the Drop-Check Rule mask ---- */

static uint32_t tv_slots(void *cx, SirTy t, SirSlot *out, uint32_t cap) {
    TvReal *r = cx;

    if (!r || !r->tc)
        return 0;
    return ty_slots(r->tc, (const Type *)t, out, cap);
}

static uint32_t tv_drop_slots(void *cx, SirTy t, uint8_t *mask, uint32_t cap) {
    TvReal *r = cx;
    GenCtx *g;

    if (!r || !r->tc)
        return 0;
    g = r->cx ? r->cx->gen : NULL;
    return drop_slots(r->tc, g, r->env, (const Type *)t, mask, cap);
}

static void tv_print(void *cx, SirTy t, FILE *out) {
    TvReal *r = cx;

    if (!out)
        return;
    if (!t) {
        fputs("<null>", out);
        return;
    }
    if (r && r->tc) {
        ty_fmt(r->tc, (const Type *)t, out);
        return;
    }
    fputs("<type>", out);
}

const TyView *tyview_real(struct CheckCx *cx, const HirItem *fn) {
    Arena *ar;
    TvReal *r;
    TyView *tv;

    if (!cx || !cx->tc)
        return NULL;
    ar = tyctx_arena(cx->tc);
    if (!ar)
        return NULL;
    r = arena_alloc(ar, sizeof *r);
    memset(r, 0, sizeof *r);
    r->cx = cx;
    r->fn = fn;
    r->tc = cx->tc;
    r->host = tyctx_host(cx->tc);
    r->from_unit = fn ? fn->unit : NULL;
    if (cx->gen)
        r->env = fn ? env_of(cx->gen, fn) : gen_env(cx->gen);

    tv = arena_alloc(ar, sizeof *tv);
    memset(tv, 0, sizeof *tv);
    tv->cx = r;
    tv->kind = tv_kind;
    tv->nargs = tv_nargs;
    tv->arg = tv_arg;
    tv->nfields = tv_nfields;
    tv->field = tv_field;
    tv->nvariants = tv_nvariants;
    tv->nvfields = tv_nvfields;
    tv->vfield = tv_vfield;
    tv->is_copy = tv_is_copy;
    tv->needs_drop = tv_needs_drop;
    tv->has_drop_sat = tv_has_drop_sat;
    tv->gc_carrying = tv_gc_carrying;
    tv->interior_mut = tv_interior_mut;
    tv->sat = tv_sat;
    tv->slots = tv_slots;
    tv->drop_slots = tv_drop_slots;
    tv->print = tv_print;
    return tv;
}
