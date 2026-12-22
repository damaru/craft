/* The C-to-Craft type mapping of cinclude (cdecl.h, M2f f08).

   The mapping is the table of spec/language.md §13.2 and §13.3:

     i8 ... u64          C int8_t ... uint64_t (from <stdint.h>)
     c_char ... c_ssize  exactly the C type the c_* type names
     usize, isize        C size_t, ptrdiff_t
     bool, void          C _Bool, void (void only as a pointee)
     ptr(T), ptr const T a C `T *`, `const T *`
     [N]T                a C `T a[N]` with N >= 1

   A C typedef name is kept as its own Craft type (§13.3 Q74), except the
   <stdint.h>/<stddef.h>/POSIX names, which have a Craft type of their own:
   `size_t` is `usize`, `int32_t` is `i32`, `ssize_t` is `c_ssize`.  A tagged
   type becomes `struct_X`, `union_X` or `enum_X`; the declaration that name
   denotes is supplied by the caller (cdecl_ice.c's sibling, cmap_decls.c),
   which is why this file takes a CMapEnv instead of creating declarations
   itself: it maps types, it does not declare them.

   A C type that has no Craft type at all is refused with a reason rather than
   approximated.  Two kinds of refusal:

     CMAP_OPAQUE          the type may be used behind `ptr`/`ptr const` and
                          nowhere else (Q74): an incomplete aggregate, a
                          bit-field aggregate, a flexible array member, an
                          aggregate with an unmappable member.
     CMAP_UNTRANSLATABLE  nothing in the language stands for it: `long
                          double`, `__int128`, a vector type (Q202), a C
                          function pointer, a flexible array member on its own.

   `vec` is set when the C type or a member of it is a vector type, because
   Q202 says a cinclude'd struct with a vector member is E402 in the caller —
   a different outcome from "opaque".  This file reports the distinction; the
   caller decides. */

#include "cdecl.h"

#include <string.h>

#include "prelude.h"
#include "sema.h"

typedef struct PrimName { CTyKind k; const char *name; } PrimName;

static const PrimName prim_names[] = {
    { CTY_VOID, "void" }, { CTY_BOOL, "bool" },
    { CTY_CHAR, "c_char" }, { CTY_SCHAR, "c_schar" }, { CTY_UCHAR, "c_uchar" },
    { CTY_SHORT, "c_short" }, { CTY_USHORT, "c_ushort" },
    { CTY_INT, "c_int" }, { CTY_UINT, "c_uint" },
    { CTY_LONG, "c_long" }, { CTY_ULONG, "c_ulong" },
    { CTY_LONGLONG, "c_longlong" }, { CTY_ULONGLONG, "c_ulonglong" },
    { CTY_FLOAT, "f32" }, { CTY_DOUBLE, "f64" },
    { CTY_ERROR, NULL }
};

typedef struct StdName { const char *c; const char *sc; } StdName;

/* The <stdint.h>, <stddef.h> and POSIX names that have a Craft type of their
   own.  `intptr_t` and `uintptr_t` are absent on purpose: they are not
   `isize`/`usize` (those two are exactly ptrdiff_t and size_t, Q69), so this
   reader has no type for them and says so rather than picking one. */
static const StdName std_names[] = {
    { "int8_t", "i8" }, { "int16_t", "i16" }, { "int32_t", "i32" }, { "int64_t", "i64" },
    { "uint8_t", "u8" }, { "uint16_t", "u16" }, { "uint32_t", "u32" }, { "uint64_t", "u64" },
    { "int_least8_t", "i8" }, { "int_least16_t", "i16" }, { "int_least32_t", "i32" },
    { "int_least64_t", "i64" },
    { "uint_least8_t", "u8" }, { "uint_least16_t", "u16" }, { "uint_least32_t", "u32" },
    { "uint_least64_t", "u64" },
    { "int_fast8_t", "i8" }, { "int_fast16_t", "i16" }, { "int_fast32_t", "i32" },
    { "int_fast64_t", "i64" },
    { "uint_fast8_t", "u8" }, { "uint_fast16_t", "u16" }, { "uint_fast32_t", "u32" },
    { "uint_fast64_t", "u64" },
    { "size_t", "usize" }, { "ptrdiff_t", "isize" }, { "ssize_t", "c_ssize" },
    { NULL, NULL }
};

const char *cmap_prim_name(CTyKind k) {
    for (uint32_t i = 0; prim_names[i].name; i++)
        if (prim_names[i].k == k)
            return prim_names[i].name;
    return NULL;
}

const char *cmap_stdint_name(const char *cname) {
    if (!cname)
        return NULL;
    for (uint32_t i = 0; std_names[i].c; i++)
        if (strcmp(std_names[i].c, cname) == 0)
            return std_names[i].sc;
    return NULL;
}

HirDef *cmap_prim(Sema *s, CTyKind k) {
    const char *n = cmap_prim_name(k);

    if (!n || !s)
        return NULL;
    return prelude_prim(s, intern(s->in, n, strlen(n)));
}

/* A HirTy naming a prelude primitive by its Craft name. */
static HirTy *prim_ty(Sema *s, const char *name) {
    HirTy *t;
    HirDef *d;

    if (!s || !name)
        return NULL;
    d = prelude_prim(s, intern(s->in, name, strlen(name)));
    if (!d)
        return NULL;
    t = hty_new(s, HT_NAME, (Pos){ 0, 0 });
    t->def = d;
    return t;
}

static CMapRes res(CMapKind k, HirTy *ty, const char *why) {
    CMapRes r;

    r.kind = k;
    r.ty = ty;
    r.why = why;
    r.vec = false;
    return r;
}

static CMapRes unmappable(const char *why) { return res(CMAP_UNTRANSLATABLE, NULL, why); }
static CMapRes opaque(const char *why) { return res(CMAP_OPAQUE, NULL, why); }

/* `ptr(T)` as §13.3's table writes it: an HT_NAME whose def is the builtin
   `ptr` type constructor (ty_ctor.c CT_PTR) and whose arguments are the
   pointee.  `ptr` is not a prelude HirDef -- it is a builtin constructor, not
   a primitive -- so prelude_prim(s, "ptr") is always NULL and it is made
   here. */
static HirTy *ptr_ty(Sema *s, HirTy *inner) {
    HirTy *t;
    HirDef *ctor;

    if (!s || !inner)
        return NULL;
    ctor = hdef_new(s, DK_CTOR, intern(s->in, "ptr", 3), (Pos){ 0, 0 }, NULL);
    ctor->flags |= DF_PRELUDE;
    t = hty_new(s, HT_NAME, (Pos){ 0, 0 });
    t->def = ctor;
    t->inner = inner;
    t->args.v = arena_alloc(s->arena, sizeof *t->args.v);
    t->args.v[0] = inner;
    t->args.n = 1;
    return t;
}

/* `const T` as HT_CONST (ty_ctor.c CT_CONST): the pointee of `const T *`. */
static HirTy *const_ty(Sema *s, HirTy *inner) {
    HirTy *t = hty_new(s, HT_CONST, (Pos){ 0, 0 });

    t->inner = inner;
    return t;
}

static CMapRes cmap_depth(Sema *s, const TargetCfg *cfg, CType *t, const CMapEnv *env,
                          int depth);
static CMapRes map_fn_type(Sema *s, const TargetCfg *cfg, CType *fn, const CMapEnv *env,
                           int depth);

/* A typedef's mapping: the <stdint.h> name first (Q69, §13.2), then a
   declaration the caller made for the typedef (§13.3 Q74 keeps the name).
   An aliased type that has no Craft type at all (Q202, or a type that did
   not parse) keeps its refusal before any name is handed out: a typedef
   cannot make an untranslatable type translatable, and a caller supplying a
   declaration for the name must not hide that.  Without a declaration the
   name is opaque. */
static CMapRes map_typedef(Sema *s, const TargetCfg *cfg, CType *t, const CMapEnv *env,
                           int depth) {
    HirDef *d;
    const char *std_name;
    CMapRes r;

    if (depth > 64)
        return unmappable("a typedef cycle");
    std_name = cmap_stdint_name(t->name && s ? intern_str(s->in, t->name, NULL) : NULL);
    if (std_name) {
        r = res(CMAP_TYPE, prim_ty(s, std_name), NULL);
        return r;
    }
    r = cmap_depth(s, cfg, t->of, env, depth + 1);
    if (r.kind == CMAP_UNTRANSLATABLE)
        return r;
    if (env && env->decl_for && (d = env->decl_for(env->ctx, t)) != NULL) {
        HirTy *ht = hty_new(s, HT_NAME, (Pos){ 0, 0 });

        ht->def = d;
        return res(CMAP_TYPE, ht, NULL);
    }
    /* No declaration from the caller: cdecl.h's CMapEnv says the mapping
       reports CMAP_OPAQUE, because Q74 keeps the C typedef name as its own
       Craft name and there is nothing to name yet. */
    return opaque("no declaration was made for this C typedef");
}

/* `depth` bounds the typedef chain and the pointer/array nesting; the public
   entry below starts it at 0. */
static CMapRes cmap_depth(Sema *s, const TargetCfg *cfg, CType *t, const CMapEnv *env, int depth) {
    const char *why = NULL;

    if (!t)
        return unmappable("no type");
    if (depth > 64)
        return unmappable("a type that nests too deeply");
    switch (t->kind) {
    case CTY_ERROR:
        return unmappable("a type that did not parse");
    case CTY_VOID:
    case CTY_BOOL:
    case CTY_CHAR: case CTY_SCHAR: case CTY_UCHAR:
    case CTY_SHORT: case CTY_USHORT: case CTY_INT: case CTY_UINT:
    case CTY_LONG: case CTY_ULONG: case CTY_LONGLONG: case CTY_ULONGLONG:
    case CTY_FLOAT: case CTY_DOUBLE:
        return res(CMAP_TYPE, prim_ty(s, cmap_prim_name(t->kind)), NULL);
    case CTY_LDOUBLE:
        return unmappable("a C long double has no Craft type (spec/language.md §13.3)");
    case CTY_INT128:
        return unmappable("a C __int128 has no Craft type (i128 is reserved, Q204)");
    case CTY_VECTOR: {
        CMapRes r = unmappable("a GCC/Clang vector type has no Craft mapping (Q202)");

        r.vec = true;
        return r;
    }
    case CTY_FUNC:
        return map_fn_type(s, cfg, t, env, depth);
    case CTY_PTR: {
        CType *fn_target = t->of ? ctype_resolve(t->of) : NULL;

        /* A C pointer to a function is Craft's function-pointer type
           `(params) -> result` (§4.6, §13.3), not `ptr(fn)`. */
        if (fn_target && fn_target->kind == CTY_FUNC)
            return map_fn_type(s, cfg, fn_target, env, depth);
        {
        CMapRes inner = cmap_depth(s, cfg, t->of, env, depth + 1);
        HirTy *pt;
        bool cst = t->of && t->of->q.c_const;

        if (inner.kind == CMAP_UNTRANSLATABLE)
            return inner;                     /* `long double *` is not a pointer */
        if (inner.kind == CMAP_OPAQUE) {
            /* A pointer to an opaque type: `ptr(T)` where T is the tag's or
               typedef's declaration.  Without one there is nothing to point
               at, so the pointer stays opaque rather than becoming a
               CMAP_TYPE with no type. */
            CMapRes o = opaque(inner.why);
            HirTy *pointee = inner.ty;
            HirDef *d = NULL;

            if (!pointee && env && env->decl_for) {
                d = env->decl_for(env->ctx, t->of);
                if (d) {
                    pointee = hty_new(s, HT_NAME, (Pos){ 0, 0 });
                    pointee->def = d;
                }
            }
            if (!pointee)
                return o;
            if (cst)
                pointee = const_ty(s, pointee);
            pt = ptr_ty(s, pointee);
            if (!pt)
                return o;
            o.ty = pt;
            o.kind = CMAP_TYPE;
            return o;
        }
        if (cst && inner.ty)
            inner.ty = const_ty(s, inner.ty);
        pt = ptr_ty(s, inner.ty);
        if (!pt)
            return unmappable("the `ptr` constructor is not in the prelude");
        {
            CMapRes r = res(CMAP_TYPE, pt, NULL);

            r.vec = inner.vec;
            return r;
        }
        }
    }
    case CTY_ARRAY: {
        CMapRes el;
        HirTy *arr;

        if (t->flex)
            return unmappable("a flexible array member has no size (Q68)");
        if (t->len_unknown)
            return unmappable("an array bound this reader cannot evaluate");
        if (t->nelem == 0)
            return unmappable("a zero-length C array is not C-ABI compatible (Q68)");
        el = cmap_depth(s, cfg, t->of, env, depth + 1);
        if (el.kind != CMAP_TYPE)
            return el;
        arr = hty_new(s, HT_ARRAY, (Pos){ 0, 0 });
        arr->inner = el.ty;
        arr->len = hexpr_new(s, HX_INT, (Pos){ 0, 0 });
        arr->len->lit.u.i.mag = t->nelem;
        arr->len->lit.u.i.base = 10;
        {
            CMapRes r = res(CMAP_TYPE, arr, NULL);

            r.vec = el.vec;
            return r;
        }
    }
    case CTY_STRUCT: case CTY_UNION: case CTY_ENUM: {
        CTag *tag = t->tag;
        HirDef *d = env && env->decl_for ? env->decl_for(env->ctx, t) : NULL;
        CMapRes r;

        if (tag && tag->has_vector) {
            r = unmappable("a C aggregate with a vector member is not translated (Q202)");
            r.vec = true;
            return r;
        }
        if (!tag || !tag->complete) {
            r = opaque("an incomplete C type (Q74)");
            r.ty = NULL;
            if (d) {
                r.ty = hty_new(s, HT_NAME, (Pos){ 0, 0 });
                r.ty->def = d;
            }
            return r;
        }
        if (tag->has_bitfield || tag->has_flex) {
            r = opaque(tag->has_bitfield
                       ? "an aggregate with a bit-field is opaque (Q74)"
                       : "an aggregate with a flexible array member is opaque (Q74)");
            if (d) {
                r.ty = hty_new(s, HT_NAME, (Pos){ 0, 0 });
                r.ty->def = d;
            }
            return r;
        }
        if (!d)
            return opaque("no declaration was made for this C aggregate");
        r = res(CMAP_TYPE, hty_new(s, HT_NAME, (Pos){ 0, 0 }), NULL);
        r.ty->def = d;
        /* A complete aggregate is transparent only when every member maps.
           The caller knows the members (it made the declaration); the check
           that needs them is cmap_decls.c's.  What this file can say is
           whether the members size at all. */
        if (cfg && !ctype_layout(cfg, t, &(CLayout){ 0, 0 }, &why)) {
            CMapRes o = opaque(why);

            o.ty = r.ty;
            return o;
        }
        return r;
    }
    case CTY_TYPEDEF:
        return map_typedef(s, cfg, t, env, depth);
    }
    return unmappable("a C type this reader does not model");
}

/* A C function type or pointer to one becomes the Craft function-pointer type
   `(params) -> result` (§4.6, §13.3).  A C function with no prototype or a
   variadic one has no Craft function type yet (Craft function types take
   fixed parameters only), so the translation refuses it rather than
   approximating the signature. */
static CMapRes map_fn_type(Sema *s, const TargetCfg *cfg, CType *fn, const CMapEnv *env,
                           int depth) {
    CType *r = fn ? ctype_resolve(fn) : NULL;
    CMapRes rr;
    HirTy *ht;

    if (!r || r->kind != CTY_FUNC)
        return unmappable("a C function type that did not parse");
    if (!r->has_proto)
        return unmappable("a prototype-less C function pointer has no Craft type");
    if (depth > 64)
        return unmappable("a type that nests too deeply");
    rr = cmap_depth(s, cfg, r->of, env, depth + 1);
    if (rr.kind != CMAP_TYPE)
        return rr.kind == CMAP_UNTRANSLATABLE ? rr
                                               : unmappable("a function result type that does not map");
    ht = hty_new(s, HT_FN, (Pos){ 0, 0 });
    ht->variadic = r->variadic;
    ht->inner = rr.ty;
    if (r->nparams) {
        ht->args.v = arena_alloc(s->arena, r->nparams * sizeof *ht->args.v);
        ht->args.n = r->nparams;
        for (uint32_t i = 0; i < r->nparams; i++) {
            CMapRes pr = cmap_depth(s, cfg, r->params[i].ty, env, depth + 1);

            if (pr.kind != CMAP_TYPE)
                return pr.kind == CMAP_UNTRANSLATABLE
                           ? pr
                           : unmappable("a function parameter type that does not map");
            ht->args.v[i] = pr.ty;
        }
    }
    return res(CMAP_TYPE, ht, NULL);
}

CMapRes cmap_ctype(Sema *s, const TargetCfg *cfg, CType *t, const CMapEnv *env) {
    return cmap_depth(s, cfg, t, env, 0);
}
