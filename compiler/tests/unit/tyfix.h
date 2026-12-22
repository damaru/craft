#ifndef SC_TEST_TYFIX_H
#define SC_TEST_TYFIX_H

/* M3b B38: unit-test fixture for the typer.  Builds a TyCtx with a fake
   TyHost, a stub WellKnown and the common types M3 (and later M4, M5, M9)
   unit tests need.  Declarations are identified by their address; the host
   answers flags, fields, variants and discriminants from a small descriptor
   list owned by the fixture.  Payload and field types written as TY_PARAM are
   substituted from the ADT's type arguments, so Option/Result work generically.
   Header-only: every entry point is `static inline`, and the fixture owns and
   frees all of its storage. */

#include <stdint.h>
#include <string.h>

#include "sema/infer.h"
#include "sema/traits.h"
#include "sema/tyintern.h"
#include "sema/types.h"
#include "sema/typer.h"

enum { TYFIX_MAX_FIELDS = 8, TYFIX_MAX_VARIANTS = 8, TYFIX_MAX_PARAMS = 4 };

typedef struct TyFixVariant {
    Sym name;
    uint32_t nfields;
    const Type *fields[TYFIX_MAX_FIELDS];
    bool has_disc;
    uint64_t disc;
} TyFixVariant;

typedef struct TyFixDecl {
    Sym name;
    uint32_t flags;                        /* ADF_* */
    uint32_t nparams;
    Sym params[TYFIX_MAX_PARAMS];
    uint32_t nfields;                      /* struct, union */
    Sym field_names[TYFIX_MAX_FIELDS];
    const Type *fields[TYFIX_MAX_FIELDS];
    uint32_t nvariants;                    /* enum */
    TyFixVariant variants[TYFIX_MAX_VARIANTS];
    const Type *underlying;                /* enum `: T` or NULL */
    uint32_t pragmas;                      /* LP_PACKED | LP_ALIGN, for layout */
    uint64_t align;                        /* pragma(align) value or 0 */
    struct TyFixDecl *next;
} TyFixDecl;

typedef struct TyFix {
    Arena *arena;
    Interner *names;
    SrcMap *map;
    Diags *diags;
    TyCtx *tc;
    Infer *infer;
    TyHost host;
    TyFixDecl *decls;
    WellKnown wk;
    Pos at;

    const Type *prim[P_COUNT];
    const Type *str;
    const Type *ptr_i32;
    const Type *ptr_const_i32;
    const Type *slice_i32;
    const Type *slice_mut_i32;
    const Type *array_i32_4;
    const Type *tuple_i32_str;
    const Type *point;                     /* struct Point { x: i32, y: i32 } */
    const Type *color;                     /* enum Color { Red, Green, Blue } */
    const Type *opt_i32;                   /* Option(i32) */
    const Type *result_i32_str;            /* Result(i32, str) */

    TyFixDecl *point_decl;
    TyFixDecl *color_decl;
    TyFixDecl *opt_decl;
    TyFixDecl *res_decl;
} TyFix;

/* ---- declarations ---- */

static inline TyFixDecl *tyfix_decl(TyFix *f, const char *name, uint32_t flags) {
    TyFixDecl *d = arena_alloc(f->arena, sizeof *d);

    d->name = intern(f->names, name, strlen(name));
    d->flags = flags;
    d->next = f->decls;
    f->decls = d;
    return d;
}

static inline TyFixVariant *tyfix_variant(TyFix *f, TyFixDecl *d, const char *name) {
    TyFixVariant *v = &d->variants[d->nvariants++];

    v->name = intern(f->names, name, strlen(name));
    return v;
}

static inline void tyfix_param(TyFix *f, TyFixDecl *d, uint32_t idx, const char *name) {
    if (idx < TYFIX_MAX_PARAMS) {
        d->params[idx] = intern(f->names, name, strlen(name));
        if (idx >= d->nparams)
            d->nparams = idx + 1;
    }
}

static inline const Type *tyfix_tparam(TyFix *f, TyFixDecl *d, uint32_t idx) {
    return ty_param(f->tc, d, idx);
}

static inline void tyfix_field(TyFix *f, TyFixDecl *d, const char *name, const Type *t) {
    uint32_t i = d->nfields++;

    d->field_names[i] = intern(f->names, name, strlen(name));
    d->fields[i] = t;
}

static inline void tyfix_variant_field(TyFix *f, TyFixVariant *v, const Type *t) {
    (void)f;
    v->fields[v->nfields++] = t;
}

static inline void tyfix_disc(TyFixVariant *v, uint64_t bits) {
    v->has_disc = true;
    v->disc = bits;
}

static inline void tyfix_underlying(TyFixDecl *d, const Type *t) {
    d->underlying = t;
}

static inline const Type *tyfix_adt(TyFix *f, TyFixDecl *d, const Type *const *args,
                                    uint32_t n) {
    return ty_adt(f->tc, d, args, n, NULL, 0, NULL, 0);
}

static inline const Type *tyfix_prim(TyFix *f, PrimKind k) {
    return f->prim[k];
}

/* Resolves a builtin type name ("i32", "f64", "void", "str", ...); NULL when
   the name is unknown. */
static inline const Type *tyfix_builtin(TyFix *f, const char *name) {
    PrimKind k;

    if (strcmp(name, "str") == 0)
        return f->str;
    if (prim_by_name(name, strlen(name), &k))
        return f->prim[k];
    return NULL;
}

/* ---- fake TyHost ---- */

static inline TyFixDecl *tyfix_find(TyFix *f, const void *decl) {
    TyFixDecl *d;

    for (d = f->decls; d; d = d->next)
        if (d == decl)
            return d;
    return NULL;
}

static inline const Type *tyfix_subst(const Type *t, const Type *adt) {
    if (t && t->kind == TY_PARAM && adt && adt->kids && t->idx < adt->n)
        return adt->kids[t->idx];
    return t;
}

static inline uint32_t tyfix_host_flags(void *self, const void *decl, const void *from_unit) {
    TyFixDecl *d = tyfix_find(self, decl);

    (void)from_unit;
    return d ? d->flags : 0;
}

static inline Sym tyfix_host_name(void *self, const void *decl) {
    TyFixDecl *d = tyfix_find(self, decl);

    return d ? d->name : 0;
}

static inline uint32_t tyfix_host_nfields(void *self, const Type *adt) {
    TyFixDecl *d = tyfix_find(self, adt ? adt->decl : NULL);

    return d ? d->nfields : 0;
}

static inline const Type *tyfix_host_field(void *self, const Type *adt, uint32_t i) {
    TyFixDecl *d = tyfix_find(self, adt ? adt->decl : NULL);

    if (!d || i >= d->nfields)
        return NULL;
    return tyfix_subst(d->fields[i], adt);
}

static inline Sym tyfix_host_field_name(void *self, const void *decl, uint32_t i) {
    TyFixDecl *d = tyfix_find(self, decl);

    if (!d || i >= d->nfields)
        return 0;
    return d->field_names[i];
}

static inline uint32_t tyfix_host_nvariants(void *self, const void *decl) {
    TyFixDecl *d = tyfix_find(self, decl);

    return d ? d->nvariants : 0;
}

static inline Sym tyfix_host_variant_name(void *self, const void *decl, uint32_t v) {
    TyFixDecl *d = tyfix_find(self, decl);

    if (!d || v >= d->nvariants)
        return 0;
    return d->variants[v].name;
}

static inline uint32_t tyfix_host_variant_nfields(void *self, const Type *adt, uint32_t v) {
    TyFixDecl *d = tyfix_find(self, adt ? adt->decl : NULL);

    if (!d || v >= d->nvariants)
        return 0;
    return d->variants[v].nfields;
}

static inline const Type *tyfix_host_variant_field(void *self, const Type *adt, uint32_t v,
                                                   uint32_t i) {
    TyFixDecl *d = tyfix_find(self, adt ? adt->decl : NULL);

    if (!d || v >= d->nvariants || i >= d->variants[v].nfields)
        return NULL;
    return tyfix_subst(d->variants[v].fields[i], adt);
}

static inline const Type *tyfix_host_enum_underlying(void *self, const void *decl) {
    TyFixDecl *d = tyfix_find(self, decl);

    return d ? d->underlying : NULL;
}

static inline bool tyfix_host_variant_disc(void *self, const void *decl, uint32_t v,
                                           uint64_t *bits) {
    TyFixDecl *d = tyfix_find(self, decl);

    if (!d || v >= d->nvariants || !d->variants[v].has_disc)
        return false;
    *bits = d->variants[v].disc;
    return true;
}

static inline Sym tyfix_host_param_name(void *self, const void *decl, uint32_t idx) {
    TyFixDecl *d = tyfix_find(self, decl);

    if (!d || idx >= d->nparams)
        return 0;
    return d->params[idx];
}
static inline uint32_t tyfix_host_pragmas(void *self, const void *decl) {
    TyFixDecl *d = tyfix_find(self, decl);

    return d ? d->pragmas : 0;
}

static inline uint64_t tyfix_host_align(void *self, const void *decl) {
    TyFixDecl *d = tyfix_find(self, decl);

    return d ? d->align : 0;
}


/* ---- fixture lifecycle ---- */

static inline void tyfix_new(TyFix *f) {
    static const char *const reqs[] = {
        "Copy", "Zeroable", "Integer", "Drop", "ErrFrom", "PartialEq", "PartialOrd",
        "Index", "IndexRef", "IndexMut", "IndexSet", "AsSlice", "AsSliceMut", "AsStr",
        "Deref", "DerefMut", "Iterator", "IntoIter",
    };
    const Type *args[2];
    TyFixVariant *v;
    TyFixDecl *d;
    uint32_t i;

    memset(f, 0, sizeof *f);
    f->arena = arena_new();
    f->names = intern_new();
    f->map = srcmap_new();
    f->diags = diags_new(f->map);
    srcmap_add(f->map, "t.craft", "", 0);
    f->tc = tyctx_new(f->arena, f->names);
    f->at = (Pos){0, 0};

    f->host.self = f;
    f->host.flags = tyfix_host_flags;
    f->host.name = tyfix_host_name;
    f->host.nfields = tyfix_host_nfields;
    f->host.field = tyfix_host_field;
    f->host.field_name = tyfix_host_field_name;
    f->host.nvariants = tyfix_host_nvariants;
    f->host.variant_name = tyfix_host_variant_name;
    f->host.variant_nfields = tyfix_host_variant_nfields;
    f->host.variant_field = tyfix_host_variant_field;
    f->host.enum_underlying = tyfix_host_enum_underlying;
    f->host.variant_disc = tyfix_host_variant_disc;
    f->host.param_name = tyfix_host_param_name;
    f->host.pragmas = tyfix_host_pragmas;
    f->host.align = tyfix_host_align;
    tyctx_set_host(f->tc, &f->host);

    for (i = 0; i < (uint32_t)P_COUNT; i++)
        f->prim[i] = ty_prim(f->tc, (PrimKind)i);

    f->str = ty_str(f->tc, region_elided(f->tc));
    f->ptr_i32 = ty_ptr(f->tc, f->prim[P_I32]);
    f->ptr_const_i32 = ty_ptr(f->tc, ty_const(f->tc, f->prim[P_I32]));
    f->slice_i32 = ty_slice(f->tc, region_elided(f->tc), f->prim[P_I32], false);
    f->slice_mut_i32 = ty_slice(f->tc, region_elided(f->tc), f->prim[P_I32], true);
    f->array_i32_4 = ty_array(f->tc, f->prim[P_I32], cterm_val(f->tc, 4));
    {
        const Type *elems[2];

        elems[0] = f->prim[P_I32];
        elems[1] = f->str;
        f->tuple_i32_str = ty_tuple(f->tc, elems, 2);
    }

    f->point_decl = d = tyfix_decl(f, "Point", ADF_STRUCT);
    tyfix_field(f, d, "x", f->prim[P_I32]);
    tyfix_field(f, d, "y", f->prim[P_I32]);
    f->point = tyfix_adt(f, d, NULL, 0);

    f->color_decl = d = tyfix_decl(f, "Color", ADF_ENUM);
    v = tyfix_variant(f, d, "Red");
    tyfix_disc(v, 0);
    v = tyfix_variant(f, d, "Green");
    tyfix_disc(v, 1);
    v = tyfix_variant(f, d, "Blue");
    tyfix_disc(v, 2);
    f->color = tyfix_adt(f, d, NULL, 0);

    f->opt_decl = d = tyfix_decl(f, "Option", ADF_ENUM);
    tyfix_param(f, d, 0, "T");
    v = tyfix_variant(f, d, "Some");
    tyfix_variant_field(f, v, tyfix_tparam(f, d, 0));
    tyfix_variant(f, d, "None");
    args[0] = f->prim[P_I32];
    f->opt_i32 = ty_adt(f->tc, d, args, 1, NULL, 0, NULL, 0);

    f->res_decl = d = tyfix_decl(f, "Result", ADF_ENUM);
    tyfix_param(f, d, 0, "T");
    tyfix_param(f, d, 1, "E");
    v = tyfix_variant(f, d, "Ok");
    tyfix_variant_field(f, v, tyfix_tparam(f, d, 0));
    v = tyfix_variant(f, d, "Err");
    tyfix_variant_field(f, v, tyfix_tparam(f, d, 1));
    args[0] = f->prim[P_I32];
    args[1] = f->str;
    f->result_i32_str = ty_adt(f->tc, d, args, 2, NULL, 0, NULL, 0);

    f->wk.option = f->opt_decl;
    f->wk.result = f->res_decl;
    f->wk.s_ok = intern(f->names, "Ok", 2);
    f->wk.s_err = intern(f->names, "Err", 3);
    f->wk.s_some = intern(f->names, "Some", 4);
    f->wk.s_none = intern(f->names, "None", 4);
    {
        const void **slots[] = {
            &f->wk.req_copy, &f->wk.req_zeroable, &f->wk.req_integer, &f->wk.req_drop,
            &f->wk.req_errfrom, &f->wk.req_partial_eq, &f->wk.req_partial_ord,
            &f->wk.req_index, &f->wk.req_index_ref, &f->wk.req_index_mut,
            &f->wk.req_index_set, &f->wk.req_as_slice, &f->wk.req_as_slice_mut,
            &f->wk.req_as_str, &f->wk.req_deref, &f->wk.req_deref_mut,
            &f->wk.req_iterator, &f->wk.req_into_iter,
        };

        for (i = 0; i < (uint32_t)(sizeof slots / sizeof slots[0]); i++) {
            TyFixDecl *r = tyfix_decl(f, reqs[i], ADF_OPAQUE);

            *slots[i] = r;
        }
    }
}

static inline void tyfix_free(TyFix *f) {
    infer_free(f->infer);
    diags_free(f->diags);
    tyintern_free(tyctx_intern(f->tc));
    intern_free(f->names);
    arena_free(f->arena);
    srcmap_free(f->map);
    memset(f, 0, sizeof *f);
}

#endif
