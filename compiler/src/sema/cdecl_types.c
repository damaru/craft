/* C type size, alignment and completeness for the C declaration reader
   (cdecl.h, M2f f07).

   Sizes and alignments come from the one target description the build has,
   `TargetCfg` (spec/language.md §14.3, Q158): the reader never asks the C
   compiler and never assumes LP64.  `prim[]` holds the sizes and alignments
   of the primitives by the fixed index order of tcfg.h, so a target file that
   says `c_long = 4` is what this file reads.

   Deliberately not here:

     * a bit-field's allocation, a flexible array member, `long double` on a
       target that does not describe it, `__int128` and a vector type: each
       has a hat rather than a number, because C leaves it to the
       implementation and no SafeC type stands for it (§13.3 Q74, Q202).
     * any SafeC type.  This file answers "how big" and "is it complete"; what
       the type becomes is cmap_types.c. */

#include "cdecl.h"

#include <string.h>

/* --------------------------------------------------------------- helpers */

CType *ctype_resolve(CType *t) {
    uint32_t guard = 0;

    while (t && t->kind == CTY_TYPEDEF) {
        if (++guard > 64)
            return NULL;           /* a typedef cycle: no type at all */
        t = t->of;
    }
    return t;
}

/* The prim[] index of a basic C type, or -1.  The order is fixed by
   tcfg_host's defaults (see tcfg.h). */
static int prim_index(CTyKind k) {
    switch (k) {
    case CTY_BOOL: return 8;
    case CTY_CHAR: case CTY_SCHAR: case CTY_UCHAR: return 12;
    case CTY_SHORT: case CTY_USHORT: return 13;
    case CTY_INT: case CTY_UINT: return 14;
    case CTY_LONG: case CTY_ULONG: return 15;
    case CTY_LONGLONG: case CTY_ULONGLONG: return 16;
    case CTY_FLOAT: return 5;
    case CTY_DOUBLE: return 6;
    case CTY_PTR: return 4;
    default: return -1;
    }
}

static bool prim_layout(const TargetCfg *cfg, CTyKind k, CLayout *out) {
    int i = prim_index(k);

    if (i < 0)
        return false;
    if (!cfg || !cfg->prim[i].size || !cfg->prim[i].align)
        return false;
    out->size = cfg->prim[i].size;
    out->align = cfg->prim[i].align;
    return true;
}

bool ctype_complete(const CType *t) {
    CType *r = ctype_resolve((CType *)t);

    if (!r)
        return false;
    switch (r->kind) {
    case CTY_VOID: case CTY_BOOL: case CTY_CHAR: case CTY_SCHAR: case CTY_UCHAR:
    case CTY_SHORT: case CTY_USHORT: case CTY_INT: case CTY_UINT:
    case CTY_LONG: case CTY_ULONG: case CTY_LONGLONG: case CTY_ULONGLONG:
    case CTY_FLOAT: case CTY_DOUBLE: case CTY_LDOUBLE: case CTY_INT128:
    case CTY_PTR: case CTY_VECTOR: case CTY_FUNC:
        return true;
    case CTY_ARRAY:
        if (r->flex || r->len_unknown)
            return false;
        return ctype_complete(r->of);
    case CTY_STRUCT: case CTY_UNION:
        return r->tag && r->tag->complete;
    case CTY_ENUM:
        return r->tag && r->tag->complete;
    case CTY_TYPEDEF: case CTY_ERROR:
        break;
    }
    return false;
}

bool ctype_int(const TargetCfg *cfg, const CType *t, uint32_t *bits, bool *sgn) {
    CType *r = ctype_resolve((CType *)t);
    CLayout l;
    bool s = true;

    if (!r)
        return false;
    if (r->kind == CTY_ENUM) {
        CType *u = r->tag ? r->tag->underlying : NULL;

        return u ? ctype_int(cfg, u, bits, sgn) : false;
    }
    switch (r->kind) {
    case CTY_BOOL: case CTY_CHAR: case CTY_SCHAR: case CTY_UCHAR:
    case CTY_SHORT: case CTY_USHORT: case CTY_INT: case CTY_UINT:
    case CTY_LONG: case CTY_ULONG: case CTY_LONGLONG: case CTY_ULONGLONG:
        break;
    default:
        return false;
    }
    if (!prim_layout(cfg, r->kind, &l))
        return false;
    switch (r->kind) {
    case CTY_UCHAR: case CTY_USHORT: case CTY_UINT: case CTY_ULONG:
    case CTY_ULONGLONG: case CTY_BOOL:
        s = false;
        break;
    case CTY_CHAR:
        s = cfg ? cfg->c_char_signed : true;
        break;
    default:
        s = true;
        break;
    }
    if (bits)
        *bits = l.size * 8;
    if (sgn)
        *sgn = s;
    return true;
}

/* ----------------------------------------------------------- aggregate size */

static bool agg_layout(const TargetCfg *cfg, const CType *t, CLayout *out,
                       const char **why) {
    CTag *tag = t->tag;
    uint32_t size = 0, align = 1;

    if (!tag || !tag->complete) {
        *why = "an incomplete aggregate";
        return false;
    }
    if (tag->has_bitfield) {
        *why = "an aggregate with a bit-field has implementation-defined layout (Q74)";
        return false;
    }
    if (tag->has_flex) {
        *why = "an aggregate with a flexible array member has no fixed size (Q68)";
        return false;
    }
    if (tag->has_vector) {
        *why = "an aggregate with a vector member has no SafeC mapping (Q202)";
        return false;
    }
    if (tag->nmembers == 0) {
        *why = "an aggregate with no members has no C99 size";
        return false;
    }
    for (uint32_t i = 0; i < tag->nmembers; i++) {
        CLayout m;

        if (!tag->members[i].ty || !ctype_layout(cfg, tag->members[i].ty, &m, why))
            return false;
        if (m.align > align)
            align = m.align;
        if (t->kind == CTY_UNION) {
            if (m.size > size)
                size = m.size;
        } else {
            uint64_t off = ((uint64_t)size + m.align - 1) / m.align * m.align;

            if (off + m.size > 0xffffffffu) {
                *why = "an aggregate too large for this reader";
                return false;
            }
            size = (uint32_t)off + m.size;
        }
    }
    if (t->kind == CTY_STRUCT)
        size = (uint32_t)(((uint64_t)size + align - 1) / align * align);
    out->size = size;
    out->align = align;
    return true;
}

bool ctype_layout(const TargetCfg *cfg, const CType *t, CLayout *out, const char **why) {
    const char *dummy = NULL;
    CType *r = ctype_resolve((CType *)t);
    CLayout l;

    if (!why)
        why = &dummy;
    *why = NULL;
    if (!r) {
        *why = "a typedef cycle";
        return false;
    }
    switch (r->kind) {
    case CTY_VOID:
        /* spec/language.md §14.3: size 0, alignment 1, never given to C
           sizeof.  It is here so that `void *` and a struct of one `void *`
           still size. */
        out->size = 0;
        out->align = 1;
        return true;
    case CTY_INT128:
        *why = "__int128 has no SafeC type";
        return false;
    case CTY_LDOUBLE:
        *why = "long double has no SafeC type of its own";
        return false;
    case CTY_VECTOR:
        *why = "a vector type has no SafeC mapping (Q202)";
        return false;
    case CTY_FUNC:
        *why = "a function type has no size";
        return false;
    case CTY_ERROR:
        *why = "a type that did not parse";
        return false;
    case CTY_STRUCT: case CTY_UNION:
        return agg_layout(cfg, r, out, why);
    case CTY_ENUM: {
        CType *u = r->tag ? r->tag->underlying : NULL;

        if (!u) {
            *why = "an enum with no compatible integer type";
            return false;
        }
        return ctype_layout(cfg, u, out, why);
    }
    case CTY_ARRAY: {
        CLayout e;

        if (r->flex) {
            *why = "a flexible array member has no size (Q68)";
            return false;
        }
        if (r->len_unknown) {
            *why = "an array bound this reader cannot evaluate";
            return false;
        }
        if (!ctype_layout(cfg, r->of, &e, why))
            return false;
        if (e.size && r->nelem > 0xffffffffu / e.size) {
            *why = "an array too large for this reader";
            return false;
        }
        out->size = (uint32_t)(r->nelem * e.size);
        out->align = e.align ? e.align : 1;
        return true;
    }
    case CTY_TYPEDEF:
        break;
    default:
        break;
    }
    if (!prim_layout(cfg, r->kind, &l)) {
        *why = "the target configuration does not size this C type";
        return false;
    }
    *out = l;
    return true;
}

/* ----------------------------------------------------------- enum underlying */

CType *ctype_enum_underlying(CParse *p, const TargetCfg *cfg, CTag *tag) {
    static const CTyKind ladder[] = {
        CTY_INT, CTY_UINT, CTY_LONG, CTY_ULONG, CTY_LONGLONG, CTY_ULONGLONG
    };
    int64_t minv = 0, maxv = 0;

    if (!tag)
        return NULL;
    if (tag->underlying)
        return tag->underlying;
    for (uint32_t i = 0; i < tag->nvals; i++) {
        if (!tag->vals[i].val_ok)
            continue;
        if (i == 0 || tag->vals[i].val < minv)
            minv = tag->vals[i].val;
        if (i == 0 || tag->vals[i].val > maxv)
            maxv = tag->vals[i].val;
    }
    for (uint32_t i = 0; i < sizeof ladder / sizeof ladder[0]; i++) {
        uint32_t bits = 32;
        bool sgn = true;
        bool fits;

        {
            CType probe;
            bool s = true;

            memset(&probe, 0, sizeof probe);
            probe.kind = ladder[i];
            if (!ctype_int(cfg, &probe, &bits, &s))
                continue;
            sgn = s;
        }
        if (sgn) {
            int64_t lo = bits >= 64 ? INT64_MIN : -((int64_t)1 << (bits - 1));
            int64_t hi = bits >= 64 ? INT64_MAX
                                    : ((int64_t)1 << (bits - 1)) - 1;

            fits = minv >= lo && maxv <= hi;
        } else {
            uint64_t hi = bits >= 64 ? UINT64_MAX : (((uint64_t)1 << bits) - 1);

            fits = minv >= 0 && (uint64_t)maxv <= hi;
        }
        if (fits) {
            tag->underlying = ctype_new(p, ladder[i]);
            return tag->underlying;
        }
    }
    /* A header whose enumerator does not fit any C integer type: keep the
       widest, which is what a C compiler with a 64-bit enum does. */
    tag->underlying = ctype_new(p, CTY_ULONGLONG);
    return tag->underlying;
}

/* --------------------------------------------------- the typed ICE environment */

typedef struct TEnv { CParse *p; const TargetCfg *cfg; Arena *ar; } TEnv;

static bool t_enumerator(void *ctx, const char *name, size_t n, int64_t *val, bool *uns);

static bool t_type_layout(void *ctx, const CTok *toks, uint32_t n, uint32_t *size,
                          uint32_t *align) {
    TEnv *e = ctx;
    CUnit *u = e->p->u;
    CParse q;
    CType *t;
    CLayout l;

    if (n == 0)
        return false;
    cparse_init(&q, e->ar, e->p->in, toks, n, u);
    q.ice = NULL;
    t = cparse_type_name(&q);
    if (!t || !ctype_layout(e->cfg, t, &l, NULL))
        return false;
    if (size)
        *size = l.size;
    if (align)
        *align = l.align;
    return true;
}

static bool t_sizeof_expr(void *ctx, const CTok *toks, uint32_t n, uint64_t *out) {
    TEnv *e = ctx;
    uint64_t total = 0;
    uint32_t i = 0;
    bool any = false;

    (void)e;
    /* Only the forms this reader can size without a type model: one or more
       concatenated string literals (C99 6.4.5: the length is the sum plus one
       terminating NUL). */
    while (i < n) {
        if (toks[i].kind == CTK_STRING) {
            total += toks[i].slen;
            any = true;
            i++;
            continue;
        }
        if (ctok_is(&toks[i], "L") || ctok_is(&toks[i], "u8") || ctok_is(&toks[i], "u") ||
            ctok_is(&toks[i], "U")) {
            i++;
            continue;
        }
        return false;
    }
    if (!any)
        return false;
    *out = total + 1;
    return true;
}

static bool t_enumerator(void *ctx, const char *name, size_t n, int64_t *val, bool *uns) {
    TEnv *e = ctx;
    Sym s = intern(e->p->in, name, n);
    CDecl *d;

    for (d = e->p->u->decls; d; d = d->next)
        if (d->kind == CD_ENUM_CONST && d->name == s && d->enum_val_ok) {
            *val = d->enum_val;
            if (uns)
                *uns = false;
            return true;
        }
    return false;
}

void cdecl_ice_env(CICEEnv *env, CParse *p, const TargetCfg *cfg, Arena *ar) {
    TEnv *e = arena_alloc(ar, sizeof *e);

    e->p = p;
    e->cfg = cfg;
    e->ar = ar;
    env->ctx = e;
    env->enumerator = t_enumerator;
    env->type_layout = t_type_layout;
    env->sizeof_expr = t_sizeof_expr;
}
