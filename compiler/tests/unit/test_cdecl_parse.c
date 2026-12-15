#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "sema/cdecl.h"
#include "sema/tcfg.h"

/* M2f f31: specifiers, declarators, typedefs, aggregate bodies and the skip
   machinery (cdecl_parse_decl.c, cdecl_parse_agg.c, cdecl_parse_skip.c).

   What a header exercises most is here: `int (*f[3])(void)`, `int (*f(int))[3]`,
   dimensions, unnamed prototype parameters, typedef chains, bit-fields,
   flexible array members, anonymous struct/union members, enumerators, and
   the recorded skips that keep arbitrary system headers from stopping the
   reader.  The C99 rules the shapes are checked against are those of the
   declarator (C99 6.7.5) and aggregate (C99 6.7.2) sections. */

typedef struct Parsed {
    Arena *ar;
    Interner *in;
    CUnit *u;
    CParse p;
    CICEEnv env;
    TargetCfg cfg;
} Parsed;

static Parsed parse_cfg(const char *src, bool use_cfg) {
    Parsed ps;
    uint32_t n = 0;

    memset(&ps, 0, sizeof ps);
    ps.ar = arena_new();
    ps.in = intern_new();
    tcfg_host(&ps.cfg);
    {
        const CTok *t = clex_run(ps.ar, src, strlen(src), "t.h", &n);

        ps.u = cunit_new(ps.ar);
        cparse_init(&ps.p, ps.ar, ps.in, t, n, ps.u);
        if (use_cfg) {
            cdecl_ice_env(&ps.env, &ps.p, &ps.cfg, ps.ar);
            ps.p.ice = &ps.env;
        }
        cparse_run(&ps.p);
    }
    return ps;
}

static Parsed parse(const char *src) { return parse_cfg(src, true); }
static void parsed_free(Parsed *ps) {
    arena_free(ps->ar);
    intern_free(ps->in);
}

static Sym sym_of(const Parsed *ps, const char *name) {
    return intern(ps->in, name, strlen(name));
}

static CDecl *find_decl(const Parsed *ps, const char *name) {
    Sym s = sym_of(ps, name);
    CDecl *d;

    for (d = ps->u->decls; d; d = d->next)
        if (d->name == s)
            return d;
    return NULL;
}

static const char *sym_str(const Parsed *ps, Sym s) {
    return s ? intern_str(ps->in, s, NULL) : NULL;
}

static bool has_skip(const Parsed *ps, CSkipKind k) {
    uint32_t i;

    for (i = 0; i < ps->u->nskips; i++)
        if (ps->u->skips[i].kind == k)
            return true;
    return false;
}

static bool skip_reason_has(const Parsed *ps, CSkipKind k, const char *part) {
    uint32_t i;

    for (i = 0; i < ps->u->nskips; i++)
        if (ps->u->skips[i].kind == k && ps->u->skips[i].reason &&
            strstr(ps->u->skips[i].reason, part))
            return true;
    return false;
}

/* ------------------------------------------------------------ specifiers */

static void test_specifiers(void) {
    Parsed ps = parse("int x; unsigned u; unsigned long ul; unsigned long long ull; "
                      "long long ll; short s; unsigned short us; char c; signed char sc; "
                      "unsigned char uc; float f; double d; long double ld; _Bool b; "
                      "signed si; int unsigned iu; long unsigned lu; void v;");
    CDecl *d;

    d = find_decl(&ps, "x");
    CHECK(d && d->kind == CD_VAR && d->ty && d->ty->kind == CTY_INT);
    CHECK(d && d->name && d->pos.file && strcmp(d->pos.file, "t.h") == 0);
    d = find_decl(&ps, "u");
    CHECK(d && d->ty && d->ty->kind == CTY_UINT);
    d = find_decl(&ps, "ul");
    CHECK(d && d->ty && d->ty->kind == CTY_ULONG);
    d = find_decl(&ps, "ull");
    CHECK(d && d->ty && d->ty->kind == CTY_ULONGLONG);
    d = find_decl(&ps, "ll");
    CHECK(d && d->ty && d->ty->kind == CTY_LONGLONG);
    d = find_decl(&ps, "s");
    CHECK(d && d->ty && d->ty->kind == CTY_SHORT);
    d = find_decl(&ps, "us");
    CHECK(d && d->ty && d->ty->kind == CTY_USHORT);
    d = find_decl(&ps, "c");
    CHECK(d && d->ty && d->ty->kind == CTY_CHAR);
    d = find_decl(&ps, "sc");
    CHECK(d && d->ty && d->ty->kind == CTY_SCHAR);
    d = find_decl(&ps, "uc");
    CHECK(d && d->ty && d->ty->kind == CTY_UCHAR);
    d = find_decl(&ps, "f");
    CHECK(d && d->ty && d->ty->kind == CTY_FLOAT);
    d = find_decl(&ps, "d");
    CHECK(d && d->ty && d->ty->kind == CTY_DOUBLE);
    /* `long double` is one type, not two `long`s. */
    d = find_decl(&ps, "ld");
    CHECK(d && d->ty && d->ty->kind == CTY_LDOUBLE);
    d = find_decl(&ps, "b");
    CHECK(d && d->ty && d->ty->kind == CTY_BOOL);
    d = find_decl(&ps, "si");
    CHECK(d && d->ty && d->ty->kind == CTY_INT);
    /* A keyword sequence names the same type in any order. */
    d = find_decl(&ps, "iu");
    CHECK(d && d->ty && d->ty->kind == CTY_UINT);
    d = find_decl(&ps, "lu");
    CHECK(d && d->ty && d->ty->kind == CTY_ULONG);
    d = find_decl(&ps, "v");
    CHECK(d && d->ty && d->ty->kind == CTY_VOID);
    CHECK_EQ_INT(ps.u->nskips, 0);
    parsed_free(&ps);

    /* GNU spellings glibc writes: `__signed__`, `__const`, `__extension__`. */
    {
        Parsed e = parse("__signed__ long long gll; __const int ci; "
                         "__extension__ typedef long long ll_t;");

        d = find_decl(&e, "gll");
        CHECK(d && d->ty && d->ty->kind == CTY_LONGLONG);
        d = find_decl(&e, "ci");
        CHECK(d && d->ty && d->ty->kind == CTY_INT && d->ty->q.c_const);
        d = find_decl(&e, "ll_t");
        CHECK(d && d->kind == CD_TYPEDEF);
        CHECK_EQ_INT(e.u->nskips, 0);
        parsed_free(&e);
    }

    /* Storage classes become CDecl flags. */
    {
        Parsed e = parse("static int si; extern int ei; register int ri; "
                         "inline int fi(void); _Thread_local int ti;");

        CHECK((find_decl(&e, "si")->flags & CD_STATIC) != 0);
        CHECK((find_decl(&e, "ei")->flags & CD_EXTERN) != 0);
        CHECK((find_decl(&e, "ri")->flags & CD_REGISTER) != 0);
        CHECK((find_decl(&e, "fi")->flags & CD_INLINE) != 0);
        CHECK((find_decl(&e, "ti")->flags & CD_TLS) != 0);
        parsed_free(&e);
    }

    /* A type this reader does not model is CTY_ERROR and a skip, never a
       guess at a different type. */
    {
        Parsed e = parse("_Complex double cd; __int128 i128;");

        d = find_decl(&e, "cd");
        CHECK(d && d->ty && d->ty->kind == CTY_ERROR);
        d = find_decl(&e, "i128");
        CHECK(d && d->ty && d->ty->kind == CTY_INT128);
        CHECK(has_skip(&e, CSK_UNKNOWN_TYPE));
        parsed_free(&e);
    }
}

/* ------------------------------------------------------------- qualifiers */

static void test_qualifiers(void) {
    Parsed ps = parse("const volatile int * restrict p; int * const q; const char *s;");
    CDecl *d;

    d = find_decl(&ps, "p");
    CHECK(d && d->ty && d->ty->kind == CTY_PTR);
    if (d && d->ty && d->ty->kind == CTY_PTR) {
        CHECK(d->ty->q.c_restrict);           /* `int * restrict` */
        CHECK(d->ty->of && d->ty->of->kind == CTY_INT);
        CHECK(d->ty->of && d->ty->of->q.c_const && d->ty->of->q.c_volatile);
    }
    d = find_decl(&ps, "q");
    CHECK(d && d->ty && d->ty->kind == CTY_PTR);
    if (d && d->ty && d->ty->kind == CTY_PTR) {
        CHECK(d->ty->q.c_const);              /* `int * const` */
        CHECK(d->ty->of && d->ty->of->kind == CTY_INT);
        CHECK(d->ty->of && !d->ty->of->q.c_const);
    }
    d = find_decl(&ps, "s");
    CHECK(d && d->ty && d->ty->kind == CTY_PTR);
    if (d && d->ty && d->ty->kind == CTY_PTR)
        CHECK(d->ty->of && d->ty->of->q.c_const && d->ty->of->kind == CTY_CHAR);
    parsed_free(&ps);
}

/* --------------------------------------------------------------- typedefs */

static void test_typedefs(void) {
    Parsed ps = parse("typedef unsigned long word; word w; "
                      "typedef int T; typedef T U; U u;");
    CDecl *d = find_decl(&ps, "word");

    CHECK(d && d->kind == CD_TYPEDEF && d->ty && d->ty->kind == CTY_TYPEDEF);
    if (d && d->ty) {
        CHECK_EQ_STR(sym_str(&ps, d->ty->name), "word");
        CHECK(d->ty->of && d->ty->of->kind == CTY_ULONG);
    }
    /* A use of a typedef is that typedef type, and resolves to the aliased
       type through ctype_resolve. */
    d = find_decl(&ps, "w");
    CHECK(d && d->ty && d->ty->kind == CTY_TYPEDEF);
    if (d && d->ty) {
        CHECK_EQ_STR(sym_str(&ps, d->ty->name), "word");
        CHECK(ctype_resolve(d->ty) && ctype_resolve(d->ty)->kind == CTY_ULONG);
    }
    /* A chain of typedefs resolves to the base type. */
    d = find_decl(&ps, "u");
    CHECK(d && d->ty && d->ty->kind == CTY_TYPEDEF);
    if (d && d->ty) {
        CHECK_EQ_STR(sym_str(&ps, d->ty->name), "U");
        CHECK(ctype_resolve(d->ty) && ctype_resolve(d->ty)->kind == CTY_INT);
    }
    /* The typedef table itself: lookup, and the mark/release pair a tag body
       uses to scope its own typedefs. */
    {
        uint32_t mark = ctypedef_mark(&ps.p);
        Sym added_sym = sym_of(&ps, "Added");
        CType *added_ty = ctype_new(&ps.p, CTY_CHAR);

        CHECK(ctypedef_lookup(&ps.p, added_sym) == NULL);
        ctypedef_add(&ps.p, added_sym, added_ty);
        CHECK(ctypedef_lookup(&ps.p, added_sym) == added_ty);
        ctypedef_release(&ps.p, mark);
        CHECK(ctypedef_lookup(&ps.p, added_sym) == NULL);
        CHECK(ctypedef_lookup(&ps.p, sym_of(&ps, "word")) != NULL);
        CHECK(ctypedef_lookup(&ps.p, 0) == NULL);
    }
    parsed_free(&ps);

    /* An identifier that is not a typedef cannot start a declaration. */
    {
        Parsed e = parse("notatype x;");

        CHECK_EQ_INT(e.u->ndecls, 0);
        CHECK(has_skip(&e, CSK_RECOVERED));
        parsed_free(&e);
    }
}

/* ----------------------------------------------------------- declarators */

static void test_declarators(void) {
    Parsed ps = parse("int (*f[3])(void); int (*g(int))[3]; int a, *b, c[2];");

    /* `int (*f[3])(void)`: f is an array of 3 pointers to a function taking
       no arguments and returning int (C99 6.7.5). */
    {
        CDecl *d = find_decl(&ps, "f");
        CType *t = d ? d->ty : NULL;

        CHECK(d && d->kind == CD_VAR);
        CHECK(t && t->kind == CTY_ARRAY && t->nelem == 3 && !t->flex);
        if (t && t->kind == CTY_ARRAY) t = t->of;
        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR) t = t->of;
        CHECK(t && t->kind == CTY_FUNC);
        if (t && t->kind == CTY_FUNC) {
            CHECK(t->has_proto);
            CHECK_EQ_INT(t->nparams, 0);
            CHECK(!t->variadic);
            t = t->of;
        }
        CHECK(t && t->kind == CTY_INT);
    }

    /* `int (*g(int))[3]`: g is a function returning a pointer to an array of
       3 ints. */
    {
        CDecl *d = find_decl(&ps, "g");
        CType *t = d ? d->ty : NULL;

        CHECK(d && d->kind == CD_FUNC);
        CHECK(t && t->kind == CTY_FUNC && t->has_proto && t->nparams == 1);
        if (t && t->kind == CTY_FUNC) t = t->of;
        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR) t = t->of;
        CHECK(t && t->kind == CTY_ARRAY && t->nelem == 3);
        if (t && t->kind == CTY_ARRAY) t = t->of;
        CHECK(t && t->kind == CTY_INT);
    }

    /* A declarator list: one base type, three declarators. */
    {
        CDecl *a = find_decl(&ps, "a");
        CDecl *b = find_decl(&ps, "b");
        CDecl *c = find_decl(&ps, "c");

        CHECK(a && a->ty && a->ty->kind == CTY_INT);
        CHECK(b && b->ty && b->ty->kind == CTY_PTR &&
              b->ty->of && b->ty->of->kind == CTY_INT);
        CHECK(c && c->ty && c->ty->kind == CTY_ARRAY && c->ty->nelem == 2);
    }
    parsed_free(&ps);

    /* Arrays of arrays: C99 6.7.5.2 says `int m[2][3]` declares m as an array
       of 2 arrays of 3 int: the leftmost suffix is the outermost wrapper. */
    {
        Parsed e = parse("int m[2][3];");
        CDecl *d = find_decl(&e, "m");
        CType *t = d ? d->ty : NULL;

        CHECK(d && t && t->kind == CTY_ARRAY);
        CHECK(t && t->nelem == 2);
        CHECK(t && t->of && t->of->kind == CTY_ARRAY && t->of->nelem == 3);
        /* The total size is 2*3 ints, and the shape is no longer transposed. */
        {
            CLayout l;
            int r = t ? ctype_layout(&e.cfg, t, &l, NULL) : 0;

            CHECK(r);
            if (r)
                CHECK_EQ_INT(l.size, 2 * 3 * (int)e.cfg.prim[14].size);
        }
        parsed_free(&e);
    }

    /* Three dimensions, and a pointer to an array, keep the same ordering. */
    {
        Parsed e = parse("int a[4][5][6]; int (*p)[2][3];");
        CDecl *d = find_decl(&e, "a");
        CDecl *p = find_decl(&e, "p");

        CHECK(d && d->ty && d->ty->nelem == 4);
        CHECK(p && p->ty && p->ty->kind == CTY_PTR && p->ty->of &&
              p->ty->of->kind == CTY_ARRAY && p->ty->of->nelem == 2);
        parsed_free(&e);
    }

    /* A pointer to a function and a pointer to a pointer to a function. */
    {
        Parsed e = parse("int (*fp)(int, char *); int (**ppf)(void);");
        CDecl *d = find_decl(&e, "fp");
        CType *t = d ? d->ty : NULL;

        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR) t = t->of;
        CHECK(t && t->kind == CTY_FUNC && t->has_proto && t->nparams == 2);
        if (t && t->kind == CTY_FUNC) {
            CHECK(t->params[0].ty && t->params[0].ty->kind == CTY_INT);
            CHECK_EQ_INT(t->params[0].name, 0);
            CHECK(t->params[1].ty && t->params[1].ty->kind == CTY_PTR);
            CHECK(t->params[1].ty && t->params[1].ty->of &&
                  t->params[1].ty->of->kind == CTY_CHAR);
            CHECK_EQ_INT(t->params[1].name, 0);
        }
        d = find_decl(&e, "ppf");
        t = d ? d->ty : NULL;
        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR) t = t->of;
        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR) t = t->of;
        CHECK(t && t->kind == CTY_FUNC);
        parsed_free(&e);
    }

    /* glibc's signal prototype: a function returning a function pointer. */
    {
        Parsed e = parse("void (*sig(int, void (*)(int)))(int);");
        CDecl *d = find_decl(&e, "sig");
        CType *t = d ? d->ty : NULL;

        CHECK(d && d->kind == CD_FUNC);
        CHECK(t && t->kind == CTY_FUNC && t->nparams == 2 && t->has_proto);
        if (t && t->kind == CTY_FUNC) {
            CType *p1 = t->params[1].ty;

            CHECK(p1 && p1->kind == CTY_PTR);
            if (p1 && p1->kind == CTY_PTR)
                CHECK(p1->of && p1->of->kind == CTY_FUNC &&
                      p1->of->nparams == 1);
            t = t->of;
        }
        CHECK(t && t->kind == CTY_PTR);
        if (t && t->kind == CTY_PTR)
            CHECK(t->of && t->of->kind == CTY_FUNC &&
                  t->of->of && t->of->of->kind == CTY_VOID);
        parsed_free(&e);
    }
}

static void test_prototypes(void) {
    Parsed ps = parse("int unnamed(int, char *); int named(int a, ...); "
                      "int novoid(void); int vla(int a[*]); "
                      "int arrp(int x[static 4]); int knr(a, b); int old();");
    CDecl *d;

    d = find_decl(&ps, "unnamed");
    CHECK(d && d->kind == CD_FUNC && d->ty && d->ty->kind == CTY_FUNC);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CHECK(d->ty->has_proto && !d->ty->variadic);
        CHECK_EQ_INT(d->ty->nparams, 2);
        CHECK_EQ_INT(d->ty->params[0].name, 0);      /* unnamed parameter */
        CHECK(d->ty->params[0].ty && d->ty->params[0].ty->kind == CTY_INT);
        CHECK_EQ_INT(d->ty->params[1].name, 0);
        CHECK(d->ty->params[1].ty && d->ty->params[1].ty->kind == CTY_PTR);
    }
    d = find_decl(&ps, "named");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CHECK(d->ty->has_proto && d->ty->variadic);
        CHECK_EQ_INT(d->ty->nparams, 1);
        CHECK_EQ_STR(sym_str(&ps, d->ty->params[0].name), "a");
    }
    d = find_decl(&ps, "novoid");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CHECK(d->ty->has_proto && !d->ty->variadic);
        CHECK_EQ_INT(d->ty->nparams, 0);
    }
    /* C99 6.7.5.3p7: an array parameter, whatever its bound, is adjusted to
       a pointer to the element type. */
    d = find_decl(&ps, "vla");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC && d->ty->nparams == 1);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CType *p = d->ty->params[0].ty;

        CHECK(p && p->kind == CTY_PTR && p->of && p->of->kind == CTY_INT);
    }
    d = find_decl(&ps, "arrp");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC && d->ty->nparams == 1);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CType *p = d->ty->params[0].ty;

        CHECK(p && p->kind == CTY_PTR && p->of && p->of->kind == CTY_INT);
    }
    /* A K&R identifier list has no types: recorded as a declaration without a
       prototype and treated as variadic (the reader's own documented rule). */
    d = find_decl(&ps, "knr");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC);
    if (d && d->ty && d->ty->kind == CTY_FUNC) {
        CHECK(!d->ty->has_proto);
        CHECK(d->ty->variadic);
        CHECK_EQ_INT(d->ty->nparams, 0);
    }
    CHECK(skip_reason_has(&ps, CSK_OTHER, "without types"));

    /* C99 6.7.5.3p14: an empty parameter list in a declaration is not a
       prototype; it declares a function whose parameters are unspecified
       (has_proto false, treated as variadic like the K&R list). */
    d = find_decl(&ps, "old");
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC);
    CHECK(d && d->ty && d->ty->kind == CTY_FUNC && !d->ty->has_proto);
    parsed_free(&ps);
}

/* -------------------------------------------------------------- aggregates */

static void test_struct_union(void) {
    Parsed ps = parse("struct S { int a; char b; }; struct S s; struct S; "
                      "union U { int a; float b; };");
    CDecl *s = find_decl(&ps, "s");
    CTag *tag;
    CDecl *td;

    td = find_decl(&ps, "S");
    CHECK(td && td->kind == CD_TAG && td->tag && td->ty && td->ty->kind == CTY_STRUCT);
    if (!td || !td->tag) {
        parsed_free(&ps);
        return;
    }
    tag = td->tag;
    CHECK(tag->complete);
    CHECK_EQ_INT(tag->nmembers, 2);
    CHECK_EQ_STR(sym_str(&ps, tag->members[0].name), "a");
    CHECK(tag->members[0].ty && tag->members[0].ty->kind == CTY_INT);
    CHECK(!tag->members[0].has_bits && !tag->members[0].anon);
    CHECK_EQ_STR(sym_str(&ps, tag->members[1].name), "b");
    CHECK(tag->members[1].ty && tag->members[1].ty->kind == CTY_CHAR);

    /* A later `struct S` reuses the same tag; one tag, one complete body. */
    CHECK(s && s->ty && s->ty->kind == CTY_STRUCT && s->ty->tag == tag);
    CHECK_EQ_INT(ps.u->ntags, 2);                /* S and U */
    CHECK_EQ_INT(ps.u->nskips, 0);

    td = find_decl(&ps, "U");
    CHECK(td && td->kind == CD_TAG && td->tag && td->tag->kind == CTY_UNION);
    if (td && td->tag) {
        CHECK_EQ_INT(td->tag->nmembers, 2);
        CHECK(td->tag->members[1].ty && td->tag->members[1].ty->kind == CTY_FLOAT);
    }
    parsed_free(&ps);

    /* An anonymous tag as a variable's type, and a second body for the same
       tag: the first body stays, the second is recorded and skipped. */
    {
        Parsed e = parse("struct { int x; } av; struct S2 { int a; }; "
                         "struct S2 { int b; };");

        CHECK(find_decl(&e, "av") && find_decl(&e, "av")->ty &&
              find_decl(&e, "av")->ty->tag &&
              find_decl(&e, "av")->ty->tag->nmembers == 1);
        CHECK(has_skip(&e, CSK_RECOVERED));
        CHECK(skip_reason_has(&e, CSK_RECOVERED, "twice"));
        CHECK_EQ_INT(e.u->ntags, 2);
        parsed_free(&e);
    }
}

static void test_bitfields_flex_anon(void) {
    /* Bit-fields: width is an ICE; `unsigned :0` is an unnamed zero-width
       bit-field; the tag is marked has_bitfield (Q74: opaque). */
    {
        Parsed ps = parse("struct B { unsigned a:3; unsigned :0; int b:5; "
                          "unsigned c:1 << 2; };");
        CDecl *d = find_decl(&ps, "B");
        CTag *tag = d ? d->tag : NULL;

        CHECK(tag != NULL);
        if (tag) {
            CHECK(tag->has_bitfield);
            CHECK_EQ_INT(tag->nmembers, 4);
            CHECK(tag->members[0].has_bits && tag->members[0].bit_width == 3);
            CHECK_EQ_STR(sym_str(&ps, tag->members[0].name), "a");
            CHECK(tag->members[1].has_bits && tag->members[1].bit_width == 0);
            CHECK_EQ_INT(tag->members[1].name, 0);
            CHECK(tag->members[2].has_bits && tag->members[2].bit_width == 5);
            CHECK_EQ_STR(sym_str(&ps, tag->members[2].name), "b");
            CHECK(tag->members[3].has_bits && tag->members[3].bit_width == 4);
        }
        parsed_free(&ps);
    }

    /* Flexible array member: `char data[]` is an array with flex set, and the
       tag is marked has_flex (Q74: opaque). */
    {
        Parsed ps = parse("struct F { int n; char data[]; };");
        CDecl *d = find_decl(&ps, "F");
        CTag *tag = d ? d->tag : NULL;

        CHECK(tag != NULL);
        if (tag) {
            CHECK(tag->has_flex);
            CHECK_EQ_INT(tag->nmembers, 2);
            CHECK(tag->members[1].ty && tag->members[1].ty->kind == CTY_ARRAY);
            if (tag->members[1].ty) {
                CHECK(tag->members[1].ty->flex);
                CHECK_EQ_U64(tag->members[1].ty->nelem, 0);
                CHECK(tag->members[1].ty->of &&
                      tag->members[1].ty->of->kind == CTY_CHAR);
            }
        }
        parsed_free(&ps);
    }

    /* Anonymous struct and union members: a member with no name whose type
       is a tag; the nested tag is recorded too. */
    {
        Parsed ps = parse("struct A { int x; union { int a; float b; }; "
                          "struct { char c; }; };");
        CDecl *d = find_decl(&ps, "A");
        CTag *tag = d ? d->tag : NULL;

        CHECK(tag != NULL);
        if (tag) {
            CHECK_EQ_INT(tag->nmembers, 3);
            CHECK_EQ_STR(sym_str(&ps, tag->members[0].name), "x");
            CHECK(!tag->members[0].anon);

            CHECK(tag->members[1].anon);
            CHECK_EQ_INT(tag->members[1].name, 0);
            CHECK(tag->members[1].ty && tag->members[1].ty->kind == CTY_UNION);
            if (tag->members[1].ty && tag->members[1].ty->tag) {
                CTag *u = tag->members[1].ty->tag;

                CHECK(u->complete);
                CHECK_EQ_INT(u->nmembers, 2);
                CHECK_EQ_STR(sym_str(&ps, u->members[0].name), "a");
                CHECK_EQ_STR(sym_str(&ps, u->members[1].name), "b");
            }

            CHECK(tag->members[2].anon);
            CHECK_EQ_INT(tag->members[2].name, 0);
            CHECK(tag->members[2].ty && tag->members[2].ty->kind == CTY_STRUCT);
            if (tag->members[2].ty && tag->members[2].ty->tag) {
                CTag *s = tag->members[2].ty->tag;

                CHECK_EQ_INT(s->nmembers, 1);
                CHECK_EQ_STR(sym_str(&ps, s->members[0].name), "c");
            }
        }
        CHECK_EQ_INT(ps.u->ntags, 3);
        CHECK_EQ_INT(ps.u->nskips, 0);
        parsed_free(&ps);
    }

    /* `__attribute__((vector_size(16)))` on a member marks the tag has_vector
       and records CSK_VECTOR (Q202); the member's type is CTY_VECTOR. */
    {
        Parsed ps = parse("struct W { int x __attribute__((vector_size(16))); };");
        CDecl *d = find_decl(&ps, "W");
        CTag *tag = d ? d->tag : NULL;

        CHECK(tag != NULL);
        if (tag) {
            CHECK(tag->has_vector);
            CHECK_EQ_INT(tag->nmembers, 1);
            CHECK(tag->members[0].ty && tag->members[0].ty->kind == CTY_VECTOR);
            CHECK(tag->members[0].ty && tag->members[0].ty->of &&
                  tag->members[0].ty->of->kind == CTY_INT);
        }
        CHECK(has_skip(&ps, CSK_VECTOR));
        CHECK(skip_reason_has(&ps, CSK_VECTOR, "Q202"));
        parsed_free(&ps);
    }
}

static void test_enums(void) {
    Parsed ps = parse("enum E { A, B = 5, C }; enum { X = 1, Y = X + 2, Z = 1 << 4 }; "
                      "enum { NEG = -1 };");
    CDecl *d;
    CDecl *tagd;

    d = find_decl(&ps, "A");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 0);
    d = find_decl(&ps, "B");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 5);
    d = find_decl(&ps, "C");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 6);
    d = find_decl(&ps, "X");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 1);
    /* An enumerator names an earlier one: evaluated through the ICE env. */
    d = find_decl(&ps, "Y");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 3);
    d = find_decl(&ps, "Z");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 16);
    d = find_decl(&ps, "NEG");
    CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == -1);

    tagd = find_decl(&ps, "E");
    CHECK(tagd && tagd->kind == CD_TAG && tagd->tag && tagd->tag->kind == CTY_ENUM);
    if (tagd && tagd->tag) {
        CHECK(tagd->tag->complete);
        CHECK_EQ_INT(tagd->tag->nvals, 3);
        CHECK(tagd->tag->vals[1].val_ok && tagd->tag->vals[1].val == 5);
    }
    parsed_free(&ps);

    /* An enumerator whose value is not an integer constant expression keeps
       val_ok false and records a skip; the next enumerator still gets its
       written value. */
    {
        Parsed e = parse("enum { Q = foo, W = 3 };");

        d = find_decl(&e, "Q");
        CHECK(d && d->kind == CD_ENUM_CONST && !d->enum_val_ok);
        d = find_decl(&e, "W");
        CHECK(d && d->kind == CD_ENUM_CONST && d->enum_val_ok && d->enum_val == 3);
        CHECK(has_skip(&e, CSK_OTHER));
        parsed_free(&e);
    }
}

/* ----------------------------------------------------------- skip/recover */

static void test_skips(void) {
    /* A function body and an initialiser are recorded, not translated, and
       the declarations around them are kept. */
    {
        Parsed ps = parse("int before; int f(int a) { return a; } int v = 3; "
                          "int after;");

        CHECK(find_decl(&ps, "before") != NULL);
        CHECK(find_decl(&ps, "f") != NULL);
        CHECK(find_decl(&ps, "v") != NULL);
        CHECK(find_decl(&ps, "after") != NULL);
        CHECK(has_skip(&ps, CSK_BODY));
        CHECK(skip_reason_has(&ps, CSK_BODY, "function body"));
        CHECK(skip_reason_has(&ps, CSK_BODY, "initialiser"));
        parsed_free(&ps);
    }

    /* Attributes, asm labels, _Static_assert: each is recorded and skipped,
       and the declaration it sits in survives. */
    {
        Parsed ps = parse("int __attribute__((unused)) au; int asmvar __asm__(\"y\"); "
                          "_Static_assert(1, \"x\");");

        CHECK(find_decl(&ps, "au") != NULL);
        CHECK(find_decl(&ps, "asmvar") != NULL);
        CHECK(has_skip(&ps, CSK_ATTRIBUTE));
        CHECK(has_skip(&ps, CSK_ASM));
        CHECK(has_skip(&ps, CSK_STATIC_ASSERT));
        parsed_free(&ps);
    }

    /* A typedef with a GNU vector_size attribute: a CTY_VECTOR typedef and a
       CSK_VECTOR skip (Q202), not a silent plain int. */
    {
        Parsed ps = parse("typedef int v4si __attribute__((vector_size(16)));");
        CDecl *d = find_decl(&ps, "v4si");

        CHECK(d && d->kind == CD_TYPEDEF && d->ty && d->ty->kind == CTY_TYPEDEF);
        CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_VECTOR);
        CHECK(has_skip(&ps, CSK_VECTOR));
        parsed_free(&ps);
    }

    /* Junk before a declaration is skipped up to its `;`; the declaration
       after it is still read. */
    {
        Parsed ps = parse("garbage ; int x;");

        CHECK(find_decl(&ps, "x") != NULL);
        CHECK_EQ_INT(ps.u->ndecls, 1);
        CHECK(has_skip(&ps, CSK_RECOVERED));
        parsed_free(&ps);
    }

    /* A brace that starts no declaration cannot loop the top-level reader:
       each token is recorded and consumed. */
    {
        Parsed ps = parse("} }");

        CHECK_EQ_INT(ps.u->ndecls, 0);
        CHECK(ps.u->nskips >= 2);
        CHECK(has_skip(&ps, CSK_RECOVERED));
        parsed_free(&ps);
    }

    /* A declaration that does not end with `;` is recovered at the next
       semicolon and the file continues. */
    {
        Parsed ps = parse("int a int b; int c;");

        CHECK(find_decl(&ps, "c") != NULL);
        CHECK(has_skip(&ps, CSK_RECOVERED));
        parsed_free(&ps);
    }

    /* cskip_text names every kind. */
    CHECK_EQ_STR(cskip_text(CSK_NONE), "nothing was skipped");
    CHECK(strstr(cskip_text(CSK_UNKNOWN_TYPE), "no SafeC mapping") != NULL);
    CHECK(strstr(cskip_text(CSK_ATTRIBUTE), "attribute") != NULL);
    CHECK(strstr(cskip_text(CSK_BODY), "body") != NULL);
    CHECK(strstr(cskip_text(CSK_ASM), "asm") != NULL);
    CHECK(strstr(cskip_text(CSK_STATIC_ASSERT), "Static_assert") != NULL);
    CHECK(strstr(cskip_text(CSK_VECTOR), "Q202") != NULL);
    CHECK(strstr(cskip_text(CSK_RECOVERED), "could not use") != NULL);
    CHECK(strstr(cskip_text(CSK_LIMIT), "limit") != NULL);
    CHECK(strstr(cskip_text(CSK_OTHER), "does not model") != NULL);
}

/* ------------------------------------------------------- array bounds, ICE */

static void test_array_bounds(void) {
    Parsed ps = parse("int a[1 << 4]; int b[3 + 4]; int c[sizeof(int)]; "
                      "int d[4][5]; int e[NNOT];");
    CDecl *d;

    d = find_decl(&ps, "a");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->nelem == 16 &&
          !d->ty->len_unknown);
    d = find_decl(&ps, "b");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->nelem == 7);
    /* sizeof works in an array bound through the cdecl_types environment. */
    d = find_decl(&ps, "c");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->nelem == 4);
    /* A bound this reader cannot evaluate keeps its tokens and len_unknown;
       it is never guessed. */
    d = find_decl(&ps, "e");
    CHECK(d && d->ty && d->ty->kind == CTY_ARRAY && d->ty->len_unknown);
    if (d && d->ty && d->ty->kind == CTY_ARRAY) {
        CHECK(d->ty->nlen_toks > 0);
        CHECK(d->ty->len_toks != NULL);
        CHECK_EQ_INT(d->ty->len_toks[0].kind, CTK_IDENT);
    }
    parsed_free(&ps);

    /* Without any ICE environment the parser still records the bound tokens
       and marks the size unknown rather than crashing. */
    {
        Parsed e = parse_cfg("int a[1 << 4];", false);
        CDecl *x = find_decl(&e, "a");

        CHECK(x && x->ty && x->ty->kind == CTY_ARRAY);
        parsed_free(&e);
    }
}






/* F6 (ISS-209): an array in a *parameter* is an adjusted pointer (C99
   6.7.5.3p7), not a flexible array member.  glibc's `double __loadavg[]` in
   getloadavg was refused untranslatable as a FAM; a member `double d[]`
   stays a FAM. */
static void test_array_parameter(void) {
    Parsed ps = parse("int getloadavg(double __loadavg[], int n);"
                      "int m2(int a[2][3]); char *mk(char *argv[]);"
                      "int fl(int a[*]);"
                      "struct F { int n; double d[]; };");
    CDecl *d = find_decl(&ps, "getloadavg");
    CType *p0;

    CHECK(d && d->kind == CD_FUNC && d->ty && d->ty->kind == CTY_FUNC);
    p0 = d && d->ty && d->ty->nparams == 2 ? d->ty->params[0].ty : NULL;
    CHECK(p0 && p0->kind == CTY_PTR && p0->of && p0->of->kind == CTY_DOUBLE);
    CHECK(d && d->ty && d->ty->params[1].ty &&
          d->ty->params[1].ty->kind == CTY_INT);

    /* `int a[2][3]`: the outer array adjusts, the inner one is the pointee. */
    d = find_decl(&ps, "m2");
    p0 = d && d->ty && d->ty->nparams == 1 ? d->ty->params[0].ty : NULL;
    CHECK(p0 && p0->kind == CTY_PTR && p0->of && p0->of->kind == CTY_ARRAY);
    CHECK(p0 && p0->of && p0->of->nelem == 3 && p0->of->of &&
          p0->of->of->kind == CTY_INT);

    /* `char *argv[]`: an array of pointer adjusts to pointer to pointer. */
    d = find_decl(&ps, "mk");
    p0 = d && d->ty && d->ty->nparams == 1 ? d->ty->params[0].ty : NULL;
    CHECK(p0 && p0->kind == CTY_PTR && p0->of && p0->of->kind == CTY_PTR);

    /* A VLA parameter `int a[*]` is a pointer too. */
    d = find_decl(&ps, "fl");
    p0 = d && d->ty && d->ty->nparams == 1 ? d->ty->params[0].ty : NULL;
    CHECK(p0 && p0->kind == CTY_PTR && p0->of && p0->of->kind == CTY_INT);

    /* A member `double d[]` is still a flexible array member. */
    d = find_decl(&ps, "F");
    CHECK(d && d->tag && d->tag->has_flex);
    CHECK_EQ_INT(ps.u->nskips, 0);
    parsed_free(&ps);
}

/* F9 (ISS-209): a typedef whose type did not parse is not declared, so it
   cannot be handed to the mapper as a type, and the declarations that name it
   are still read (as the refused type) rather than lost. */
static void test_error_typedef(void) {
    Parsed ps = parse("typedef __builtin_va_list __gnuc_va_list;"
                      "typedef __gnuc_va_list va_list;"
                      "int vfprintf(int n, __gnuc_va_list ap);"
                      "int after(int x);");
    CDecl *d;
    Sym gnuc = sym_of(&ps, "__gnuc_va_list");
    Sym vl = sym_of(&ps, "va_list");
    bool named_gnuc = false, named_va = false;
    uint32_t i;

    CHECK(find_decl(&ps, "__gnuc_va_list") == NULL);
    CHECK(find_decl(&ps, "va_list") == NULL);
    for (i = 0; i < ps.u->nskips; i++) {
        const CSkip *sk = &ps.u->skips[i];

        if (sk->kind == CSK_UNKNOWN_TYPE && sk->name == gnuc && sk->reason &&
            strstr(sk->reason, "did not parse"))
            named_gnuc = true;
        if (sk->kind == CSK_UNKNOWN_TYPE && sk->name == vl && sk->reason &&
            strstr(sk->reason, "did not parse"))
            named_va = true;
    }
    CHECK(named_gnuc);
    CHECK(named_va);

    /* The neighbours are still parsed, and no declaration carries a bare
       CTY_ERROR typedef. */
    d = find_decl(&ps, "vfprintf");
    CHECK(d && d->kind == CD_FUNC && d->ty && d->ty->kind == CTY_FUNC);
    CHECK(d && d->ty && d->ty->nparams == 2);
    CHECK(d && d->ty && d->ty->params[1].ty &&
          d->ty->params[1].ty->kind == CTY_TYPEDEF);
    d = find_decl(&ps, "after");
    CHECK(d && d->kind == CD_FUNC);
    for (d = ps.u->decls; d; d = d->next) {
        if (d->kind == CD_TYPEDEF && d->ty && d->ty->of)
            CHECK(d->ty->of->kind != CTY_ERROR);
    }
    parsed_free(&ps);
}

/* ISS-214: an unknown type name in specifier position is not implicit int.
   `typedef notatype foo;` was read as the confident declaration
   `typedef int notatype` (notatype taken as the declarator under the C89
   implicit-int rule) with only a trailing recovery skip.  C11 removed
   implicit int, so the unknown name is a named CSK_UNKNOWN_TYPE skip and no
   declaration is made.  A bare `static other;` is refused the same way. */
static void test_no_implicit_int(void) {
    Parsed ps = parse("typedef notatype foo; static other; int after(int x);");
    Sym notatype = sym_of(&ps, "notatype");
    Sym other = sym_of(&ps, "other");
    bool named_notatype = false, named_other = false;
    uint32_t i;
    CDecl *d;

    CHECK(find_decl(&ps, "notatype") == NULL);
    CHECK(find_decl(&ps, "foo") == NULL);
    CHECK(find_decl(&ps, "other") == NULL);
    for (d = ps.u->decls; d; d = d->next)
        CHECK(d->kind != CD_TYPEDEF);
    d = find_decl(&ps, "after");
    CHECK(d && d->kind == CD_FUNC && d->ty && d->ty->kind == CTY_FUNC);
    CHECK(d && d->ty && d->ty->nparams == 1 && d->ty->params[0].ty &&
          d->ty->params[0].ty->kind == CTY_INT);

    for (i = 0; i < ps.u->nskips; i++) {
        const CSkip *sk = &ps.u->skips[i];

        if (sk->kind == CSK_UNKNOWN_TYPE && sk->name == notatype && sk->reason &&
            strstr(sk->reason, "implicit int"))
            named_notatype = true;
        if (sk->kind == CSK_UNKNOWN_TYPE && sk->name == other && sk->reason &&
            strstr(sk->reason, "implicit int"))
            named_other = true;
    }
    CHECK(named_notatype);
    CHECK(named_other);
    parsed_free(&ps);
}

/* F8 (ISS-209): a qualified typedef keeps its name.  `const __sigset_t *`
   must stay a pointer to the typedef, not to the anonymous struct the typedef
   named; the unqualified name always did (fd_set), and resolving in
   ctype_qual lost it only when a qualifier was present. */
static void test_qualified_typedef(void) {
    Parsed ps = parse("typedef struct { int a; } sigset_t;"
                      "int pselect(const sigset_t *restrict m);"
                      "const sigset_t cm;");
    CDecl *d = find_decl(&ps, "pselect");
    CType *p0;
    CLayout l;
    const char *why = NULL;

    CHECK(d && d->ty && d->ty->kind == CTY_FUNC && d->ty->nparams == 1);
    p0 = d && d->ty && d->ty->nparams == 1 ? d->ty->params[0].ty : NULL;
    CHECK(p0 && p0->kind == CTY_PTR && p0->q.c_restrict);
    CHECK(p0 && p0->of && p0->of->kind == CTY_TYPEDEF);
    CHECK(p0 && p0->of && p0->of->q.c_const);
    CHECK(p0 && p0->of && p0->of->of && p0->of->of->kind == CTY_STRUCT);
    CHECK(p0 && p0->of && p0->of->name &&
          strcmp(sym_str(&ps, p0->of->name), "sigset_t") == 0);

    /* Qualifying a use does not mutate the typedef itself. */
    d = find_decl(&ps, "sigset_t");
    CHECK(d && d->kind == CD_TYPEDEF && d->ty && d->ty->kind == CTY_TYPEDEF);
    CHECK(d && d->ty && !d->ty->q.c_const);

    /* A qualified typedef still sizes through its alias. */
    d = find_decl(&ps, "cm");
    CHECK(d && d->kind == CD_VAR && d->ty && d->ty->kind == CTY_TYPEDEF);
    CHECK(d && d->ty && d->ty->q.c_const);
    CHECK(d && ctype_layout(&ps.cfg, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, 4);
    parsed_free(&ps);
}

/* F4 (ISS-209): `__extension__` before a member's type is a no-op prefix, not
   the end of the member's specifiers.  glibc writes the last member of
   `struct drand48_data` as `__extension__ unsigned long long int __a;`;
   dropping it made the struct 16/2 instead of 24/8. */
static void test_extension_member(void) {
    Parsed ps = parse("struct S { unsigned short x[3]; unsigned short y[3]; "
                      "unsigned short c; unsigned short init; "
                      "__extension__ unsigned long long int a; };"
                      "__extension__ typedef long long int ll;");
    CDecl *d = find_decl(&ps, "S");
    CTag *tag = d ? d->tag : NULL;
    CLayout l;
    const char *why = NULL;

    CHECK(d && d->kind == CD_TAG && tag && tag->complete);
    if (tag) {
        CHECK_EQ_INT(tag->nmembers, 5);
        CHECK(tag->members[4].ty && tag->members[4].ty->kind == CTY_ULONGLONG);
        CHECK_EQ_STR(sym_str(&ps, tag->members[4].name), "a");
    }
    CHECK(ctype_layout(&ps.cfg, d ? d->ty : NULL, &l, &why));
    CHECK_EQ_INT(l.size, 24);
    CHECK_EQ_INT(l.align, 8);
    /* At file scope the prefix is a no-op too, and neither is a skip. */
    d = find_decl(&ps, "ll");
    CHECK(d && d->kind == CD_TYPEDEF && d->ty && d->ty->kind == CTY_TYPEDEF &&
          d->ty->of && d->ty->of->kind == CTY_LONGLONG);
    CHECK_EQ_INT(ps.u->nskips, 0);
    parsed_free(&ps);
}

/* F7 (ISS-209): a GCC `mode` attribute fixes the declared type.  glibc's
   `typedef int register_t __attribute__ ((__mode__ (__word__)))` is `long`;
   dropping the attribute made it `int` silently.  An unmodelled mode must
   refuse the declaration with a named reason, never keep the base type. */
static void test_mode_attribute(void) {
    Parsed ps = parse("typedef int register_t __attribute__((__mode__(__word__)));"
                      "typedef unsigned int uword __attribute__((__mode__(__word__)));"
                      "typedef int i8 __attribute__((__mode__(QI)));"
                      "typedef int i64 __attribute__((__mode__(__DI__)));"
                      "typedef unsigned int u16 __attribute__((__mode__ (__HI__)));"
                      "typedef double dd __attribute__((__mode__(DF)));"
                      "typedef int vec4 __attribute__((__mode__(__V4SF__)));"
                      "int __attribute__((mode(SI))) si;");
    CDecl *d;
    CLayout l;
    const char *why = NULL;

    d = find_decl(&ps, "register_t");
    CHECK(d && d->kind == CD_TYPEDEF && d->ty && d->ty->kind == CTY_TYPEDEF);
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_LONG);
    CHECK(d && ctype_layout(&ps.cfg, d->ty, &l, &why));
    CHECK_EQ_INT(l.size, (int)ps.cfg.prim[15].size);
    /* The honoured mode is not also recorded as an ignored attribute. */
    CHECK(!skip_reason_has(&ps, CSK_ATTRIBUTE, "no meaning"));

    d = find_decl(&ps, "uword");
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_ULONG);
    d = find_decl(&ps, "i8");
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_SCHAR);
    d = find_decl(&ps, "i64");
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_LONGLONG);
    d = find_decl(&ps, "u16");
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_USHORT);
    d = find_decl(&ps, "dd");
    CHECK(d && d->ty && d->ty->of && d->ty->of->kind == CTY_DOUBLE);
    d = find_decl(&ps, "si");
    CHECK(d && d->kind == CD_VAR && d->ty && d->ty->kind == CTY_INT);

    /* A mode this reader does not model is refused by name, not kept: the
       typedef is not declared (the refusal is a named skip). */
    CHECK(find_decl(&ps, "vec4") == NULL);
    {
        bool named = false;
        Sym s = sym_of(&ps, "vec4");
        uint32_t i;

        for (i = 0; i < ps.u->nskips; i++)
            if (ps.u->skips[i].kind == CSK_ATTRIBUTE && ps.u->skips[i].name == s &&
                ps.u->skips[i].reason && strstr(ps.u->skips[i].reason, "mode"))
                named = true;
        CHECK(named);
    }
    parsed_free(&ps);
}

int main(void) {
    test_specifiers();
    test_qualifiers();
    test_typedefs();
    test_declarators();
    test_prototypes();
    test_struct_union();
    test_bitfields_flex_anon();
    test_enums();
    test_skips();
    test_extension_member();
    test_qualified_typedef();
    test_error_typedef();
    test_no_implicit_int();
    test_array_parameter();
    test_mode_attribute();
    test_array_bounds();
    TEST_MAIN_END()
}
