#include "lower/emit_int.h"
#include "lower/mono.h"

#include <stdio.h>
#include <string.h>

#include "base/intern.h"
#include "lower/ctype.h"

/* Q201 parameter qualifiers and the freeze analysis. The closed list
   of interior-mutable heads is the one of language.md §7.2 / Q155 and the borrow checker's
   tyview_real.c; the walk mirrors it, substituting the current instance
   first. */

static bool interior_name(const char *s) {
    static const char *const names[] = {
        "Atomic", "Mutex", "RwLock", "Condvar", "Cell", "RefCell", "Dyn",
        "Task", "Channel", "Arena", "Rc", "Arc", "Weak", "ArcWeak",
        "Logger", "Signals"
    };
    size_t i;

    if (!s)
        return false;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(s, names[i]) == 0)
            return true;
    return false;
}

typedef struct FreezeWalk {
    Emit *e;
    const TyHost *h;
    const TyCtx *tc;
    const Type *path[64];
    uint32_t depth;
} FreezeWalk;

static bool freeze_walk(FreezeWalk *w, const Type *t);

static bool freeze_kids(FreezeWalk *w, const Type *const *kids, uint32_t n) {
    uint32_t i;

    for (i = 0; kids && i < n; i++)
        if (!freeze_walk(w, kids[i]))
            return false;
    return true;
}

static bool adt_interior(const FreezeWalk *w, const Type *t) {
    const TyHost *h = w->h;
    uint32_t f = 0;
    Sym nm;
    const char *s;

    if (h && h->flags)
        f = h->flags(h->self, t->decl, NULL);
    if (f & ADF_HELD)
        return false;
    if (f & ADF_GC_CARRYING)
        return true;
    if (h && h->name)
        nm = h->name(h->self, t->decl);
    else
        nm = 0;
    s = nm && w->tc ? tyctx_sym_str(w->tc, nm) : NULL;
    return interior_name(s);
}

static bool freeze_walk(FreezeWalk *w, const Type *t) {
    const Type *ty = t;
    uint32_t i, f = 0;

    if (ty && w->e && w->e->mono)
        ty = mono_ty(w->e->mono, ty);
    if (!ty)
        return true;
    for (i = 0; i < w->depth; i++)
        if (w->path[i] == ty)
            return true;
    if (w->depth >= sizeof w->path / sizeof w->path[0])
        return false;
    w->path[w->depth++] = ty;
    switch (ty->kind) {
    case TY_GC:
        w->depth--;
        return false;
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_ARRAY:
    case TY_VEC:
    case TY_CONST: {
        bool ok = freeze_walk(w, ty->elem);

        w->depth--;
        return ok;
    }
    case TY_TUPLE: {
        bool ok = freeze_kids(w, ty->kids, ty->n);

        w->depth--;
        return ok;
    }
    case TY_DYN: {
        bool ok = freeze_kids(w, ty->kids, ty->n);

        w->depth--;
        return ok;
    }
    case TY_ADT: {
        const TyHost *h = w->h;
        bool ok = true;

        if (h && h->flags)
            f = h->flags(h->self, ty->decl, NULL);
        if (f & ADF_HELD) {
            w->depth--;
            return true;                /* Held(a, T) has no storage */
        }
        if (adt_interior(w, ty)) {
            w->depth--;
            return false;
        }
        if (!h) {
            w->depth--;
            return true;
        }
        if (f & ADF_ENUM) {
            uint32_t nv = h->nvariants ? h->nvariants(h->self, ty->decl) : 0;
            uint32_t v, k;

            for (v = 0; v < nv && ok; v++) {
                uint32_t nf = h->variant_nfields
                                  ? h->variant_nfields(h->self, ty, v) : 0;

                for (k = 0; k < nf; k++)
                    if (!freeze_walk(w, h->variant_field
                                            ? h->variant_field(h->self, ty, v, k)
                                            : NULL)) {
                        ok = false;
                        break;
                    }
            }
        } else if (f & (ADF_STRUCT | ADF_UNION)) {
            uint32_t nf = h->nfields ? h->nfields(h->self, ty) : 0;

            for (i = 0; i < nf && ok; i++)
                if (!freeze_walk(w, h->field
                                        ? h->field(h->self, ty, i) : NULL))
                    ok = false;
        }
        w->depth--;
        return ok;
    }
    default:
        w->depth--;
        return true;
    }
}

bool ty_is_freeze(Emit *e, const Type *t) {
    FreezeWalk w;
    const TyCtx *tc = NULL;

    if (!t)
        return true;
    if (e) {
        if (e->tctx)
            tc = e->tctx;
        else if (e->sema_tc && e->sema_tc->tctx)
            tc = e->sema_tc->tctx;
        else if (e->cw)
            tc = cw_tyctx(e->cw);
    }
    memset(&w, 0, sizeof w);
    w.e = e;
    w.tc = tc;
    w.h = tc ? tyctx_host(tc) : NULL;
    return freeze_walk(&w, t);
}

RestrictQual restrict_param(Emit *e, const struct HirDef *fn, const Type *param_ty) {
    const Type *t = param_ty;
    const Type *elem;

    if (!e || !fn || !t)
        return RSQ_NONE;
    if (e->restrict_off || (fn->attrs.flags & PA_NO_RESTRICT))
        return RSQ_NONE;
    if (e->mono)
        t = mono_ty(e->mono, t);
    if (!t)
        return RSQ_NONE;
    switch (t->kind) {
    case TY_MUT:
        elem = t->elem;
        if (!elem || elem->kind == TY_FN)
            return RSQ_NONE;
        return RSQ_RESTRICT;
    case TY_REF:
        elem = t->elem;
        if (!elem || elem->kind == TY_FN)
            return RSQ_NONE;
        return ty_is_freeze(e, elem) ? RSQ_CONST_RESTRICT : RSQ_NONE;
    case TY_SLICE_MUT:
        elem = t->elem;
        if (!elem || elem->kind == TY_FN)
            return RSQ_NONE;
        return RSQ_HOIST;
    case TY_SLICE:
        elem = t->elem;
        if (!elem || elem->kind == TY_FN)
            return RSQ_NONE;
        return ty_is_freeze(e, elem) ? RSQ_HOIST : RSQ_NONE;
    case TY_STR:
        return RSQ_HOIST;
    default:
        return RSQ_NONE;
    }
}

const char *restrict_qual(RestrictQual q) {
    switch (q) {
    case RSQ_RESTRICT:
    case RSQ_CONST_RESTRICT:
    case RSQ_HOIST:
        return "restrict";
    default:
        return "";
    }
}

static const char *type_text(Emit *e, const Type *t) {
    if (!e || !t)
        return NULL;
    if (t->kind == TY_VEC || t->kind == TY_MASK) {
        const char *v = emit_vec_type(e, t);

        return v;
    }
    if (e->cw)
        return ctype_of(e->cw, t);
    return NULL;
}

const char *restrict_prologue_decl(Emit *e, const struct HirDef *fn,
                                   const Type *param_ty, const char *param_cname,
                                   uint32_t idx) {
    RestrictQual q;
    const Type *t, *elem;
    const char *ts;
    Arena *a;
    char *out;
    int n;

    if (!e || !fn || !param_ty || !param_cname)
        return NULL;
    q = restrict_param(e, fn, param_ty);
    if (q != RSQ_HOIST)
        return NULL;
    t = e->mono ? mono_ty(e->mono, param_ty) : param_ty;
    if (!t)
        return NULL;
    a = e->a ? e->a : (e->cw ? cw_arena(e->cw) : NULL);
    if (!a)
        return NULL;
    if (t->kind == TY_STR) {
        n = snprintf(NULL, 0, "const uint8_t *restrict p%u = %s.ptr;",
                     (unsigned)idx, param_cname);
        if (n < 0)
            return NULL;
        out = arena_alloc(a, (size_t)n + 1);
        snprintf(out, (size_t)n + 1, "const uint8_t *restrict p%u = %s.ptr;",
                 (unsigned)idx, param_cname);
        return out;
    }
    if (!t->elem)
        return NULL;
    elem = t->elem;
    ts = type_text(e, elem);
    if (!ts)
        return NULL;
    if (t->kind == TY_SLICE) {
        n = snprintf(NULL, 0, "const %s *restrict p%u = %s.ptr;", ts,
                     (unsigned)idx, param_cname);
        if (n < 0)
            return NULL;
        out = arena_alloc(a, (size_t)n + 1);
        snprintf(out, (size_t)n + 1, "const %s *restrict p%u = %s.ptr;", ts,
                 (unsigned)idx, param_cname);
        return out;
    }
    n = snprintf(NULL, 0, "%s *restrict p%u = %s.ptr;", ts,
                 (unsigned)idx, param_cname);
    if (n < 0)
        return NULL;
    out = arena_alloc(a, (size_t)n + 1);
    snprintf(out, (size_t)n + 1, "%s *restrict p%u = %s.ptr;", ts,
             (unsigned)idx, param_cname);
    return out;
}
