#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "sema/cdecl.h"
#include "sema/hir.h"
#include "sema/prelude.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "syntax/ast.h"

/* M2f f33: the C-to-Craft type mapping of spec/language.md §13.2/§13.3
   (cmap_types.c), with the size/alignment/completeness model of cdecl_types.c
   that it reads (§14.3), under both an LP64 and an ILP32 target.

   §13.2: C `int`, `long`, `char`... are the `c_*` types, each exactly the C
   type it names; C `size_t`/`ptrdiff_t` are `usize`/`isize` (Q69); POSIX
   `ssize_t` is `c_ssize`.
   §13.3 table: `int8_t`...`uint64_t` are `i8`...`u64`; `T *` is `ptr(T)`;
   `const T *` is `ptr const T` (`ptr(const(T))`); `usize`/`isize` lower to
   `size_t`/`ptrdiff_t`.
   Q74: a C typedef name stays its own Craft name; an incomplete aggregate, a
   bit-field aggregate and a flexible-array aggregate are opaque and may sit
   only behind `ptr`/`ptr const`; `<stdio.h>`'s FILE is opaque.
   Q202: a GCC/Clang vector type, or an aggregate with a vector member, has no
   Craft mapping and is refused (untranslated), never approximated. */

typedef struct Csb {
    Arena *ar;
    CUnit *u;
    CParse p;
    TargetCfg cfg;
} Csb;

static Csb csb_parse(Sema *s, const char *src) {
    Csb c;
    uint32_t n = 0;
    const CTok *t;
    CICEEnv env;

    memset(&c, 0, sizeof c);
    c.ar = arena_new();
    tcfg_host(&c.cfg);
    t = clex_run(c.ar, src, strlen(src), "t.h", &n);
    c.u = cunit_new(c.ar);
    cparse_init(&c.p, c.ar, s->in, t, n, c.u);
    cdecl_ice_env(&env, &c.p, &c.cfg, c.ar);
    c.p.ice = &env;
    cparse_run(&c.p);
    return c;
}

static void csb_free(Csb *c) { arena_free(c->ar); }

static CDecl *decl_of(const Csb *c, Sema *s, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));
    CDecl *d;

    for (d = c->u->decls; d; d = d->next)
        if (d->name == sym)
            return d;
    return NULL;
}

static CDecl *tag_of(const Csb *c, Sema *s, const char *name) {
    Sym sym = intern(s->in, name, strlen(name));
    CDecl *d;

    for (d = c->u->decls; d; d = d->next)
        if (d->kind == CD_TAG && d->name == sym)
            return d;
    return NULL;
}

/* -------------------------------------------------------- HirTy helpers */

static bool is_name(Sema *s, const HirTy *t, const char *n) {
    return t && t->kind == HT_NAME && t->def && t->args.n == 0 &&
           t->def->name && strcmp(intern_str(s->in, t->def->name, NULL), n) == 0;
}

/* A named prelude primitive: HT_NAME with no arguments whose declaration is a
   DK_PRIM in the prelude, i.e. `c_int`, `usize`, `f64`, `void`, ... */
static bool is_prim(Sema *s, const HirTy *t, const char *n) {
    return is_name(s, t, n) && t->def->kind == DK_PRIM &&
           (t->def->flags & DF_PRELUDE) != 0;
}

/* The head of `ptr(T)` / `ptr const T`, in either the parser's spelling (an
   HT_NAME carrying the NK_TY_PREFIX word `ptr`) or the mapper's (an HT_NAME
   whose def is the `ptr` constructor and whose `inner` is the pointee). */
static const HirTy *ptr_head(Sema *s, const HirTy *t) {
    if (!t || t->kind != HT_NAME)
        return NULL;
    if (t->def && t->def->name &&
        strcmp(intern_str(s->in, t->def->name, NULL), "ptr") == 0)
        return t;
    if (t->ast && t->ast->kind == NK_TY_PREFIX && t->ast->name &&
        strcmp(intern_str(s->in, t->ast->name, NULL), "ptr") == 0)
        return t;
    return NULL;
}

static const HirTy *ptr_pointee(const HirTy *h) {
    if (h->args.n >= 1)
        return h->args.v[0];
    return h->inner;
}

static bool is_const_ty(Sema *s, const HirTy *t) {
    if (!t)
        return false;
    if (t->kind == HT_CONST)
        return true;
    if (t->kind != HT_NAME)
        return false;
    if (t->def && t->def->name &&
        strcmp(intern_str(s->in, t->def->name, NULL), "const") == 0)
        return true;
    if (t->ast && t->ast->kind == NK_TY_PREFIX && t->ast->name &&
        strcmp(intern_str(s->in, t->ast->name, NULL), "const") == 0)
        return true;
    return false;
}

static const HirTy *const_inner(const HirTy *t) {
    if (t->kind == HT_CONST)
        return t->inner;
    if (t->args.n >= 1)
        return t->args.v[0];
    return t->inner;
}

static bool maps_ptr(Sema *s, const HirTy *t, const char *pointee) {
    const HirTy *h = ptr_head(s, t);

    return h && is_name(s, ptr_pointee(h), pointee);
}

static bool maps_const_ptr(Sema *s, const HirTy *t, const char *pointee) {
    const HirTy *h = ptr_head(s, t);
    const HirTy *a;

    if (!h)
        return false;
    a = ptr_pointee(h);
    return is_const_ty(s, a) && is_name(s, const_inner(a), pointee);
}

/* A CMapEnv that answers with a DK_FOREIGN_TYPE named after the tag or
   typedef, the way cmap_decls.c is expected to (cdecl.h, Q74). */
typedef struct EnvCtx {
    Sema *s;
} EnvCtx;

static HirDef *env_decl_for(void *ctx, CType *t) {
    EnvCtx *e = ctx;
    Sema *s = e->s;
    const char *nm = NULL;

    if (!t)
        return NULL;
    if ((t->kind == CTY_STRUCT || t->kind == CTY_UNION || t->kind == CTY_ENUM) &&
        t->tag && t->tag->name)
        nm = intern_str(s->in, t->tag->name, NULL);
    else if (t->kind == CTY_TYPEDEF && t->name)
        nm = intern_str(s->in, t->name, NULL);
    if (!nm)
        return NULL;
    return hdef_new(s, DK_FOREIGN_TYPE, intern(s->in, nm, strlen(nm)),
                    (Pos){ 0, 0 }, NULL);
}

static CMapEnv make_env(EnvCtx *ec, Sema *s) {
    CMapEnv env;

    memset(&env, 0, sizeof env);
    ec->s = s;
    env.ctx = ec;
    env.decl_for = env_decl_for;
    return env;
}

static CMapRes map(Csb *c, Sema *s, const char *name, const CMapEnv *env) {
    CDecl *d = decl_of(c, s, name);

    CHECK(d != NULL);
    if (!d || !d->ty) {
        CMapRes r;

        memset(&r, 0, sizeof r);
        r.kind = CMAP_UNTRANSLATABLE;
        return r;
    }
    return cmap_ctype(s, &c->cfg, d->ty, env);
}

/* ---------------------------------------------------------- name tables */

static void test_name_tables(void) {
    /* §13.2: the C-ABI integer types and their Craft spellings. */
    CHECK_EQ_STR(cmap_prim_name(CTY_VOID), "void");
    CHECK_EQ_STR(cmap_prim_name(CTY_BOOL), "bool");
    CHECK_EQ_STR(cmap_prim_name(CTY_CHAR), "c_char");
    CHECK_EQ_STR(cmap_prim_name(CTY_SCHAR), "c_schar");
    CHECK_EQ_STR(cmap_prim_name(CTY_UCHAR), "c_uchar");
    CHECK_EQ_STR(cmap_prim_name(CTY_SHORT), "c_short");
    CHECK_EQ_STR(cmap_prim_name(CTY_USHORT), "c_ushort");
    CHECK_EQ_STR(cmap_prim_name(CTY_INT), "c_int");
    CHECK_EQ_STR(cmap_prim_name(CTY_UINT), "c_uint");
    CHECK_EQ_STR(cmap_prim_name(CTY_LONG), "c_long");
    CHECK_EQ_STR(cmap_prim_name(CTY_ULONG), "c_ulong");
    CHECK_EQ_STR(cmap_prim_name(CTY_LONGLONG), "c_longlong");
    CHECK_EQ_STR(cmap_prim_name(CTY_ULONGLONG), "c_ulonglong");
    CHECK_EQ_STR(cmap_prim_name(CTY_FLOAT), "f32");
    CHECK_EQ_STR(cmap_prim_name(CTY_DOUBLE), "f64");
    /* No Craft primitive stands for these. */
    CHECK(cmap_prim_name(CTY_LDOUBLE) == NULL);
    CHECK(cmap_prim_name(CTY_INT128) == NULL);
    CHECK(cmap_prim_name(CTY_PTR) == NULL);
    CHECK(cmap_prim_name(CTY_ERROR) == NULL);

    /* §13.3 / §4.1 / Q69 / §13.2: the <stdint.h>, <stddef.h> and POSIX
       typedef names that have a Craft type of their own. */
    CHECK_EQ_STR(cmap_stdint_name("int8_t"), "i8");
    CHECK_EQ_STR(cmap_stdint_name("int16_t"), "i16");
    CHECK_EQ_STR(cmap_stdint_name("int32_t"), "i32");
    CHECK_EQ_STR(cmap_stdint_name("int64_t"), "i64");
    CHECK_EQ_STR(cmap_stdint_name("uint8_t"), "u8");
    CHECK_EQ_STR(cmap_stdint_name("uint16_t"), "u16");
    CHECK_EQ_STR(cmap_stdint_name("uint32_t"), "u32");
    CHECK_EQ_STR(cmap_stdint_name("uint64_t"), "u64");
    CHECK_EQ_STR(cmap_stdint_name("int_least16_t"), "i16");
    CHECK_EQ_STR(cmap_stdint_name("uint_fast32_t"), "u32");
    CHECK_EQ_STR(cmap_stdint_name("size_t"), "usize");
    CHECK_EQ_STR(cmap_stdint_name("ptrdiff_t"), "isize");
    CHECK_EQ_STR(cmap_stdint_name("ssize_t"), "c_ssize");
    /* Deliberately absent: intptr_t/uintptr_t are not isize/usize (Q69). */
    CHECK(cmap_stdint_name("intptr_t") == NULL);
    CHECK(cmap_stdint_name("uintptr_t") == NULL);
    CHECK(cmap_stdint_name("myint") == NULL);
    CHECK(cmap_stdint_name(NULL) == NULL);
}

static void test_cmap_prim(Sema *s) {
    HirDef *d = cmap_prim(s, CTY_INT);

    CHECK(d != NULL);
    if (d) {
        CHECK_EQ_INT(d->kind, DK_PRIM);
        CHECK((d->flags & DF_PRELUDE) != 0);
        CHECK_EQ_STR(intern_str(s->in, d->name, NULL), "c_int");
    }
    d = cmap_prim(s, CTY_ULONG);
    CHECK(d && d->kind == DK_PRIM &&
          strcmp(intern_str(s->in, d->name, NULL), "c_ulong") == 0);
    CHECK(cmap_prim(s, CTY_LDOUBLE) == NULL);
    CHECK(cmap_prim(s, CTY_ERROR) == NULL);
    CHECK(cmap_prim(NULL, CTY_INT) == NULL);
}

/* ------------------------------------------------------- basic mappings */

static void test_basic_mapping(Sema *s) {
    Csb c = csb_parse(s,
        "void v; int i; unsigned u; long l; unsigned long ul; "
        "long long ll; unsigned long long ull; short sh; unsigned short ush; "
        "char ch; signed char sch; unsigned char uch; float fl; double db; "
        "_Bool bo;");

    struct { const char *decl; CTyKind ck; const char *prim; } want[] = {
        { "v", CTY_VOID, "void" },       { "i", CTY_INT, "c_int" },
        { "u", CTY_UINT, "c_uint" },     { "l", CTY_LONG, "c_long" },
        { "ul", CTY_ULONG, "c_ulong" },  { "ll", CTY_LONGLONG, "c_longlong" },
        { "ull", CTY_ULONGLONG, "c_ulonglong" },
        { "sh", CTY_SHORT, "c_short" },  { "ush", CTY_USHORT, "c_ushort" },
        { "ch", CTY_CHAR, "c_char" },    { "sch", CTY_SCHAR, "c_schar" },
        { "uch", CTY_UCHAR, "c_uchar" }, { "fl", CTY_FLOAT, "f32" },
        { "db", CTY_DOUBLE, "f64" },     { "bo", CTY_BOOL, "bool" },
    };
    size_t k;

    for (k = 0; k < sizeof want / sizeof want[0]; k++) {
        CDecl *d = decl_of(&c, s, want[k].decl);
        CMapRes r;

        CHECK(d != NULL);
        if (!d || !d->ty)
            continue;
        CHECK_EQ_INT(d->ty->kind, want[k].ck);
        r = cmap_ctype(s, &c.cfg, d->ty, NULL);
        CHECK_EQ_INT(r.kind, CMAP_TYPE);
        CHECK(is_prim(s, r.ty, want[k].prim));
        CHECK(!r.vec);
    }
    csb_free(&c);
}

static void test_stdint_typedefs(Sema *s) {
    Csb c = csb_parse(s,
        "typedef unsigned long size_t; typedef long ptrdiff_t; "
        "typedef long ssize_t; typedef signed char int8_t; "
        "typedef unsigned char uint8_t; typedef short int16_t; "
        "typedef unsigned short uint16_t; typedef int int32_t; "
        "typedef unsigned int uint32_t; typedef long long int64_t; "
        "typedef unsigned long long uint64_t; "
        "size_t a_sz; ptrdiff_t a_pd; ssize_t a_ss; int8_t a_i8; "
        "uint8_t a_u8; int16_t a_i16; uint16_t a_u16; int32_t a_i32; "
        "uint32_t a_u32; int64_t a_i64; uint64_t a_u64;");

    struct { const char *decl; const char *prim; } want[] = {
        { "a_sz", "usize" },   /* §4.1, §13.2: size_t is usize */
        { "a_pd", "isize" },   /* ptrdiff_t is isize */
        { "a_ss", "c_ssize" }, /* POSIX ssize_t (§13.2) */
        { "a_i8", "i8" },      { "a_u8", "u8" },
        { "a_i16", "i16" },    { "a_u16", "u16" },
        { "a_i32", "i32" },    { "a_u32", "u32" },
        { "a_i64", "i64" },    { "a_u64", "u64" },
    };
    size_t k;

    for (k = 0; k < sizeof want / sizeof want[0]; k++) {
        CMapRes r = map(&c, s, want[k].decl, NULL);

        CHECK_EQ_INT(r.kind, CMAP_TYPE);
        CHECK(is_prim(s, r.ty, want[k].prim));
    }
    csb_free(&c);
}

/* Q74: a C typedef name T is translated to the Craft type name T; the
   declaration comes from the caller.  cdecl.h says a NULL decl_for makes the
   mapping report CMAP_OPAQUE (`myint` does not silently become `c_int`). */
static void test_typedef_names(Sema *s) {
    Csb c = csb_parse(s, "typedef int myint; myint m; typedef char *cstr;");
    EnvCtx ec;
    CMapEnv env = make_env(&ec, s);
    CMapRes r;

    r = map(&c, s, "m", &env);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(r.ty && r.ty->kind == HT_NAME && r.ty->def &&
          strcmp(intern_str(s->in, r.ty->def->name, NULL), "myint") == 0);

    r = map(&c, s, "m", NULL);
    CHECK(r.kind == CMAP_OPAQUE);
    csb_free(&c);
}

/* ----------------------------------------------------------- pointers */

static void test_pointers(Sema *s) {
    Csb c = csb_parse(s,
        "int *p; const int *cp; int * const pc; const void *cvp; char **pp;");
    EnvCtx ec;
    CMapEnv env = make_env(&ec, s);
    CMapRes r;

    (void)env;
    /* §13.3 type mapping table: `T *` is `ptr(T)`, `const T *` is
       `ptr const T`.  `ptr` is the built-in type constructor of ty_ctor.c,
       not a prelude HirDef; ptr_ty() builds the HT_NAME around it. */
    r = map(&c, s, "p", NULL);
    CHECK(r.kind == CMAP_TYPE);
    CHECK(maps_ptr(s, r.ty, "c_int"));

    r = map(&c, s, "cp", NULL);
    CHECK(r.kind == CMAP_TYPE);
    CHECK(maps_const_ptr(s, r.ty, "c_int"));

    r = map(&c, s, "cvp", NULL);
    CHECK(r.kind == CMAP_TYPE);
    CHECK(maps_const_ptr(s, r.ty, "void"));

    r = map(&c, s, "pp", NULL);
    CHECK(r.kind == CMAP_TYPE);
    CHECK(r.ty && maps_ptr(s, r.ty, "c_int") == false &&
          ptr_head(s, r.ty) != NULL && maps_ptr(s, ptr_pointee(ptr_head(s, r.ty)), "c_char"));

    /* Whatever happens, the result must never be CMAP_TYPE with no type. */
    r = map(&c, s, "p", NULL);
    CHECK(!(r.kind == CMAP_TYPE && r.ty == NULL));
    csb_free(&c);
}

/* --------------------------------------------------- opaque foreign types */

static void test_opaque_types(Sema *s) {
    Csb c = csb_parse(s,
        "struct Opaque; typedef struct _IO_FILE FILE; FILE *fp; FILE fbyval; "
        "struct Opaque *op; struct Opaque obyval; "
        "struct BF { unsigned a:3; }; struct BF *pbf; struct BF bf; "
        "struct FA { int n; char d[]; }; struct FA fa;");
    EnvCtx ec;
    CMapEnv env = make_env(&ec, s);
    CMapRes r;

    /* Incomplete C type (Q74): opaque, may be used only behind ptr/ptr const.
       Without a declaration in the caller there is nothing to point at, so
       even the pointer is only opaque. */
    r = map(&c, s, "fbyval", NULL);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    CHECK(r.ty == NULL);
    r = map(&c, s, "obyval", NULL);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    r = map(&c, s, "fp", NULL);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);

    /* With the caller's declaration (`FILE` is the opaque type; §13.3
       Q74), `FILE *` is `ptr(FILE)`. */
    r = map(&c, s, "fp", &env);
    CHECK(r.kind == CMAP_TYPE && r.ty != NULL);
    CHECK(maps_ptr(s, r.ty, "FILE"));

    /* A pointer to an opaque struct with a declaration is ptr(Opaque), and
       a CMAP_TYPE never carries a NULL type. */
    r = map(&c, s, "op", &env);
    CHECK(r.kind != CMAP_TYPE || r.ty != NULL);
    CHECK(r.kind == CMAP_TYPE && maps_ptr(s, r.ty, "Opaque"));

    /* Used by value an opaque type stays opaque, and carries the caller's
       declaration (it has no size and cannot be copied). */
    r = map(&c, s, "obyval", &env);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    CHECK(r.ty != NULL);
    if (r.ty)
        CHECK(is_name(s, r.ty, "Opaque"));

    /* A complete aggregate with a bit-field is opaque (Q74). */
    r = map(&c, s, "bf", &env);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    r = map(&c, s, "pbf", NULL);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);

    /* A complete aggregate with a flexible array member is opaque (Q74,
       Q68). */
    r = map(&c, s, "fa", &env);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    csb_free(&c);
}

/* ------------------------------------------------ transparent aggregates */

static void test_transparent_aggregates(Sema *s) {
    Csb c = csb_parse(s,
        "struct P { int x; int y; }; struct P p; "
        "union U { int a; float b; }; union U u; "
        "enum E { A, B }; enum E e; "
        "struct LD { long double d; }; struct LD ld;");
    EnvCtx ec;
    CMapEnv env = make_env(&ec, s);
    CMapRes r;
    CDecl *td;

    /* Without a declaration from the caller a complete aggregate is opaque,
       not silently defined. */
    r = map(&c, s, "p", NULL);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);

    /* With one, it is the caller's declaration: a transparent foreign
       aggregate (§13.3 Q74). */
    r = map(&c, s, "p", &env);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(r.ty && r.ty->kind == HT_NAME && r.ty->def &&
          strcmp(intern_str(s->in, r.ty->def->name, NULL), "P") == 0);
    CHECK(!r.vec);

    r = map(&c, s, "u", &env);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(r.ty && r.ty->kind == HT_NAME && r.ty->def &&
          strcmp(intern_str(s->in, r.ty->def->name, NULL), "U") == 0);

    /* A C enum maps to its compatible integer type (Q74); the reader needs
       the compatible integer type filled in by cdecl_types.c first. */
    td = tag_of(&c, s, "E");
    CHECK(td && td->tag);
    if (td && td->tag) {
        CType *u = ctype_enum_underlying(&c.p, &c.cfg, td->tag);

        CHECK(u != NULL);
        if (u)
            CHECK_EQ_INT(u->kind, CTY_INT);
        CHECK(td->tag->underlying == u);
        r = map(&c, s, "e", &env);
        CHECK_EQ_INT(r.kind, CMAP_TYPE);
        CHECK(r.ty && r.ty->kind == HT_NAME && r.ty->def &&
              strcmp(intern_str(s->in, r.ty->def->name, NULL), "E") == 0);
        r = map(&c, s, "e", NULL);
        CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    }

    /* A complete aggregate with a member that does not map (long double) is
       opaque (Q74). */
    r = map(&c, s, "ld", &env);
    CHECK_EQ_INT(r.kind, CMAP_OPAQUE);
    CHECK(r.ty != NULL);
    csb_free(&c);
}

/* ------------------------------------------------------------ Q202 vector */

static void test_vector_rejection(Sema *s) {
    Csb c = csb_parse(s,
        "typedef int v4si __attribute__((vector_size(16))); v4si v; v4si *pv; "
        "struct W { int x __attribute__((vector_size(16))); }; struct W w; "
        "struct W *pw; struct OK { int x; }; struct OK ok;");
    EnvCtx ec;
    CMapEnv env = make_env(&ec, s);
    CMapRes r;
    CDecl *td;

    /* Q202: a vector type has no Craft mapping; it is untranslatable and
       flagged vec so the caller can report E402, never approximated. */
    r = map(&c, s, "v", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.vec);
    CHECK(r.ty == NULL);
    CHECK(r.why != NULL && strstr(r.why, "Q202") != NULL);

    /* The typedef itself is the vector type too. */
    td = decl_of(&c, s, "v4si");
    CHECK(td && td->ty && td->ty->kind == CTY_TYPEDEF);
    if (td && td->ty) {
        r = cmap_ctype(s, &c.cfg, td->ty, NULL);
        CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
        CHECK(r.vec);
    }

    /* A vector behind a pointer is still untranslatable, and vec stays set
       so the caller does not downgrade it to opaque. */
    r = map(&c, s, "pv", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.vec);

    /* An aggregate with a vector member is untranslated with vec set (Q202),
       with or without a declaration from the caller. */
    r = map(&c, s, "w", &env);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.vec);
    CHECK(r.why != NULL && strstr(r.why, "Q202") != NULL);
    r = map(&c, s, "w", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.vec);
    r = map(&c, s, "pw", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.vec);

    /* Control: an aggregate without a vector member maps normally. */
    r = map(&c, s, "ok", &env);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(!r.vec);
    csb_free(&c);
}

/* --------------------------------------------------- untranslatable types */

static void test_untranslatable(Sema *s) {
    Csb c = csb_parse(s,
        "long double ld; __int128 i128; int (*fp)(void); int a0[0]; "
        "int af[4]; int aflex[]; int aunk[NNOT]; struct S { int x; }; "
        "long double *ldp;");
    CMapRes r;

    r = map(&c, s, "ld", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.why != NULL && strstr(r.why, "long double") != NULL);

    r = map(&c, s, "i128", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    CHECK(r.why != NULL && strstr(r.why, "__int128") != NULL);

    /* A C function pointer maps to the Craft function-pointer type. */
    r = map(&c, s, "fp", NULL);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(r.ty && r.ty->kind == HT_FN && r.ty->args.n == 0 && !r.ty->variadic);
    CHECK(r.ty && is_prim(s, r.ty->inner, "c_int"));

    /* A `long double *` is not a pointer: the pointee has no type at all. */
    r = map(&c, s, "ldp", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);

    /* A zero-length C array is not C-ABI compatible (Q68); a flexible or
       un-evaluable bound has no size. */
    r = map(&c, s, "a0", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    r = map(&c, s, "aflex", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    r = map(&c, s, "aunk", NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);

    /* `int[4]` maps to `[4]c_int`. */
    r = map(&c, s, "af", NULL);
    CHECK_EQ_INT(r.kind, CMAP_TYPE);
    CHECK(r.ty && r.ty->kind == HT_ARRAY);
    if (r.ty && r.ty->kind == HT_ARRAY) {
        CHECK(r.ty->len && r.ty->len->kind == HX_INT && r.ty->len->lit.u.i.mag == 4);
        CHECK(is_prim(s, r.ty->inner, "c_int"));
    }

    /* A typedef cannot make an untranslatable aliased type translatable, even
       when the caller supplies a declaration for the typedef's name: a
       `long double` typedef and a typedef of a type that did not parse keep
       their refusal (Q202, ISS-209 F9). */
    {
        Csb t = csb_parse(s, "typedef long double ld_t;");
        EnvCtx ec;
        CMapEnv env = make_env(&ec, s);
        CType *err = ctype_new(&t.p, CTY_TYPEDEF);
        CType *err_alias;

        r = map(&t, s, "ld_t", &env);
        CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
        err->name = intern(s->in, "broken_t", 8);
        err_alias = ctype_new(&t.p, CTY_ERROR);
        err->of = err_alias;
        r = cmap_ctype(s, &t.cfg, err, &env);
        CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
        CHECK(r.why != NULL && strstr(r.why, "did not parse") != NULL);
        csb_free(&t);
    }

    /* A type that nests too deeply or a typedef cycle is refused with a
       reason, and terminates (cdecl.h: typedef chains are bounded). */
    {
        CType *cyc = ctype_new(&c.p, CTY_TYPEDEF);

        cyc->of = cyc;
        CHECK(ctype_resolve(cyc) == NULL);
        r = cmap_ctype(s, &c.cfg, cyc, NULL);
        CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
        CHECK(r.ty == NULL);
        CHECK(r.why != NULL &&
              (strstr(r.why, "cycle") != NULL || strstr(r.why, "deeply") != NULL));
    }

    /* No type at all is not a type. */
    r = cmap_ctype(s, &c.cfg, NULL, NULL);
    CHECK_EQ_INT(r.kind, CMAP_UNTRANSLATABLE);
    csb_free(&c);
}

/* ------------------------------------------- §14.3 sizes, LP64 and ILP32 */

static void test_layout_lp64_ilp32(Sema *s) {
    const char *decls =
        "int i; long l; unsigned long ul; char ch; signed char sch; "
        "unsigned char uch; _Bool bo; float fl; void *ptr; "
        "struct P { char c; int i; }; struct Q { char c; long l; }; "
        "struct Opaque; struct Opaque *op; "
        "char a10[10]; int m[2][3]; int afl[]; void v; long double ld; __int128 i128; "
        "int (*fp)(void); int fn_decl(int); struct BF { unsigned a:3; }; struct BF bf; "
        "struct FA { int n; char d[]; }; struct FA fa; "
        "typedef int v4 __attribute__((vector_size(16))); v4 vv; "
        "char big[4294967296];";
    Csb c = csb_parse(s, decls);
    TargetCfg lp64, ilp32;
    uint32_t bits = 0;
    bool sgn = false;
    CLayout l;
    const char *why = NULL;
    CDecl *d;

    tcfg_host(&lp64);
    ilp32 = lp64;
    CHECK_EQ_INT(tcfg_set(&ilp32, "ptr-bits", "32"), 0);

    /* ctype_int: width and signedness of the C-ABI integer types follow the
       target (§13.2, §14.3). */
    d = decl_of(&c, s, "i");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 32);
    CHECK(sgn);
    d = decl_of(&c, s, "l");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 64);
    CHECK(sgn);
    CHECK(d && ctype_int(&ilp32, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 32);
    CHECK(sgn);
    d = decl_of(&c, s, "ul");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 64);
    CHECK(!sgn);
    CHECK(d && ctype_int(&ilp32, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 32);
    CHECK(!sgn);
    d = decl_of(&c, s, "ch");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 8);
    CHECK_EQ_INT(sgn, lp64.c_char_signed);
    d = decl_of(&c, s, "sch");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 8);
    CHECK(sgn);
    d = decl_of(&c, s, "uch");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 8);
    CHECK(!sgn);
    d = decl_of(&c, s, "bo");
    CHECK(d && ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK_EQ_INT(bits, 8);
    CHECK(!sgn);
    /* Not integer types. */
    d = decl_of(&c, s, "fl");
    CHECK(d && !ctype_int(&lp64, d->ty, &bits, &sgn));
    d = decl_of(&c, s, "ptr");
    CHECK(d && !ctype_int(&lp64, d->ty, &bits, &sgn));
    CHECK(!ctype_int(&lp64, NULL, &bits, &sgn));

    /* c_char signedness is the target's (`c_char_signed`, §14.3). */
    {
        TargetCfg cs = lp64;

        CHECK_EQ_INT(tcfg_set(&cs, "c-char-signed", "false"), 0);
        d = decl_of(&c, s, "ch");
        CHECK(d && ctype_int(&cs, d->ty, &bits, &sgn));
        CHECK(!sgn);
    }

    /* Struct layout follows the C rules for the target (§14.3): no field
       reordering, and `long`/pointer widths change with the ABI. */
    d = tag_of(&c, s, "P");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 8);
    CHECK_EQ_INT(l.align, 4);
    CHECK(d && ctype_layout(&ilp32, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 8);
    CHECK_EQ_INT(l.align, 4);

    d = tag_of(&c, s, "Q");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 16);
    CHECK_EQ_INT(l.align, 8);
    CHECK(d && ctype_layout(&ilp32, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 8);
    CHECK_EQ_INT(l.align, 4);

    d = decl_of(&c, s, "a10");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 10);
    CHECK_EQ_INT(l.align, 1);

    /* `int m[2][3]`: 24 bytes on both ABIs (the array-of-array ordering bug
       in test_cdecl_parse does not change the total). */
    d = decl_of(&c, s, "m");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 24);
    CHECK_EQ_INT(l.align, 4);

    d = decl_of(&c, s, "ptr");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 8);
    CHECK(d && ctype_layout(&ilp32, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 4);

    /* §14.3: `void` has size 0 and alignment 1, never C `sizeof(void)`. */
    d = decl_of(&c, s, "v");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 0);
    CHECK_EQ_INT(l.align, 1);

    /* Types the layout model does not size say why, never a number. */
    d = decl_of(&c, s, "ld");
    why = NULL;
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    CHECK(why != NULL && strstr(why, "long double") != NULL);
    d = decl_of(&c, s, "i128");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    d = decl_of(&c, s, "fp");
    CHECK(d && ctype_layout(&lp64, d->ty, &l, &why));   /* a pointer is sized */
    CHECK_EQ_INT(l.size, 8);
    d = decl_of(&c, s, "fn_decl");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC);
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    d = tag_of(&c, s, "Opaque");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    d = tag_of(&c, s, "BF");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    CHECK(why != NULL && strstr(why, "bit-field") != NULL);
    d = tag_of(&c, s, "FA");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    CHECK(why != NULL && strstr(why, "flexible") != NULL);
    d = decl_of(&c, s, "vv");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    CHECK(why != NULL && strstr(why, "Q202") != NULL);
    d = decl_of(&c, s, "big");
    CHECK(d && !ctype_layout(&lp64, d->ty, &l, &why));
    CHECK(why != NULL && strstr(why, "large") != NULL);

    /* ctype_complete: an incomplete aggregate and a flexible array are not
       complete; a pointer to an incomplete type is. */
    CHECK(d != NULL);
    {
        CDecl *opaque = tag_of(&c, s, "Opaque");
        CDecl *flex = tag_of(&c, s, "FA");
        CDecl *fa = decl_of(&c, s, "afl");
        CDecl *p = decl_of(&c, s, "i");
        CDecl *o = decl_of(&c, s, "op");

        CHECK(opaque && !ctype_complete(opaque->ty));
        /* A struct with a flexible array member is a complete type (C99
           6.7.2.1p3); it just has no size.  The flexible array itself is
           incomplete. */
        CHECK(flex && ctype_complete(flex->ty));
        CHECK(fa && fa->ty && fa->ty->kind == CTY_ARRAY && !ctype_complete(fa->ty));
        CHECK(p && ctype_complete(p->ty));
        CHECK(o && o->ty && o->ty->kind == CTY_PTR && ctype_complete(o->ty));
    }
    csb_free(&c);
}

static void test_enum_underlying_lp64_ilp32(Sema *s) {
    const char *decls =
        "enum E1 { A = 0, B = 100 }; "
        "enum E2 { C = 3000000000U }; "
        "enum E3 { D = 5000000000LL };";
    Csb c = csb_parse(s, decls);
    TargetCfg lp64, ilp32;
    CDecl *td;
    uint32_t bits = 0;
    bool sgn = false;

    tcfg_host(&lp64);
    ilp32 = lp64;
    CHECK_EQ_INT(tcfg_set(&ilp32, "ptr-bits", "32"), 0);

    /* A small enum is `int` (C99 6.7.2.2). */
    td = tag_of(&c, s, "E1");
    CHECK(td && td->tag && td->tag->underlying == NULL);
    if (td && td->tag) {
        CType *u = ctype_enum_underlying(&c.p, &lp64, td->tag);

        CHECK(u && u->kind == CTY_INT);
        /* ctype_int follows the underlying type. */
        CHECK(ctype_int(&lp64, td->ty, &bits, &sgn));
        CHECK_EQ_INT(bits, 32);
        CHECK(sgn);
    }

    /* 3000000000 does not fit `int`, fits `unsigned int`. */
    td = tag_of(&c, s, "E2");
    if (td && td->tag) {
        CType *u = ctype_enum_underlying(&c.p, &lp64, td->tag);

        CHECK(u && u->kind == CTY_UINT);
    }

    /* 5000000000 fits `long` on LP64 and needs `long long` on ILP32. */
    td = tag_of(&c, s, "E3");
    if (td && td->tag) {
        CType *u = ctype_enum_underlying(&c.p, &lp64, td->tag);

        CHECK(u && u->kind == CTY_LONG);
        td->tag->underlying = NULL;            /* re-evaluate for ILP32 */
        u = ctype_enum_underlying(&c.p, &ilp32, td->tag);
        CHECK(u && u->kind == CTY_LONGLONG);
    }
    csb_free(&c);
}

int main(void) {
    Sema *s = sema_new(NULL);

    test_name_tables();
    test_cmap_prim(s);
    test_basic_mapping(s);
    test_stdint_typedefs(s);
    test_typedef_names(s);
    test_pointers(s);
    test_opaque_types(s);
    test_transparent_aggregates(s);
    test_vector_rejection(s);
    test_untranslatable(s);
    test_layout_lp64_ilp32(s);
    test_enum_underlying_lp64_ilp32(s);

    sema_free(s);
    TEST_MAIN_END()
}
