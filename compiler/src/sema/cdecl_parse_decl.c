/* Specifiers, declarators and typedefs for the C declaration reader
   (cdecl.h, M2f f03).

   This is the part of the reader a header exercises most: `unsigned long`,
   `struct X *`, `int (*)(void *, size_t)`, `typedef ... ln_t;` and the GNU
   spellings (`__attribute__`, `__extension__`, `__signed__`, `__ASMNAME`)
   that glibc writes instead of the C99 forms.

   Deliberately not here: struct, union and enum bodies (cdecl_parse_agg.c),
   attributes and error recovery (cdecl_parse_skip.c), the value of an
   integer constant expression (cdecl_ice.c), and size or alignment
   (cdecl_types.c).  An array bound this file cannot evaluate keeps its
   tokens and is marked len_unknown instead of becoming a guess. */

#include "cdecl.h"

#include <string.h>

static void to_comma_or_semicolon(CParse *p);

/* ---------------------------------------------------------------- cursor */

const CTok *cparse_peek(CParse *p, uint32_t k) {
    uint32_t i = p->i + k;

    return i < p->n ? &p->t[i] : &p->t[p->n];
}

bool cparse_at(CParse *p, const char *s) { return ctok_is(cparse_peek(p, 0), s); }

void cparse_advance(CParse *p) {
    if (p->i < p->n)
        p->i++;
}

bool cparse_accept(CParse *p, const char *s) {
    if (!cparse_at(p, s))
        return false;
    cparse_advance(p);
    return true;
}

bool cparse_expect(CParse *p, const char *s) { return cparse_accept(p, s); }

CPos cpos(CParse *p) {
    const CTok *t = cparse_peek(p, 0);
    CPos c;

    c.file = t->file;
    c.line = t->line;
    c.col = t->col;
    return c;
}

Sym cparse_sym(CParse *p, const CTok *t) {
    return t && t->p ? intern(p->in, t->p, t->n) : 0;
}

/* ------------------------------------------------------------ unit, parse */

CUnit *cunit_new(Arena *ar) {
    CUnit *u = arena_alloc(ar, sizeof *u);

    memset(u, 0, sizeof *u);
    u->ar = ar;
    return u;
}

void cparse_init(CParse *p, Arena *ar, Interner *in, const CTok *t, uint32_t n, CUnit *u) {
    memset(p, 0, sizeof *p);
    p->ar = ar;
    p->in = in;
    p->t = t;
    p->n = n;
    p->u = u;
    p->maxdepth = CPARSE_MAX_DEPTH;
}

CDecl *cdecl_add(CParse *p, CDeclKind kind, CPos pos) {
    CDecl *d = arena_alloc(p->ar, sizeof *d);

    memset(d, 0, sizeof *d);
    d->kind = kind;
    d->pos = pos;
    if (!p->u->decls)
        p->u->decls = d;
    else
        p->u->tail->next = d;
    p->u->tail = d;
    p->u->ndecls++;
    return d;
}

/* ---------------------------------------------------------- type builders */

CType *ctype_new(CParse *p, CTyKind k) {
    CType *t = arena_alloc(p->ar, sizeof *t);

    memset(t, 0, sizeof *t);
    t->kind = k;
    t->pos = cpos(p);
    return t;
}

CType *ctype_ptr(CParse *p, CType *of, CQual q) {
    CType *t = ctype_new(p, CTY_PTR);

    t->of = of;
    t->q = q;
    return t;
}

CType *ctype_array(CParse *p, CType *of, uint64_t n, bool flex) {
    CType *t = ctype_new(p, CTY_ARRAY);

    t->of = of;
    t->nelem = n;
    t->flex = flex;
    return t;
}

CType *ctype_func(CParse *p, CType *ret) {
    CType *t = ctype_new(p, CTY_FUNC);

    t->of = ret;
    return t;
}

CType *ctype_qual(CParse *p, CType *t, CQual q) {
    CType *c;

    if (!t || (!q.c_const && !q.c_volatile && !q.c_restrict))
        return t;
    /* The qualifiers go on a copy of this node, never on a resolved alias:
       `const __sigset_t *` must keep the typedef's name (and its identity as
       the anonymous struct the typedef named), as the unqualified `fd_set`
       does.  ctype_resolve and the layout both ignore a typedef node's
       qualifiers, which never change a size. */
    c = arena_alloc(p->ar, sizeof *c);
    *c = *t;
    c->q.c_const = c->q.c_const || q.c_const;
    c->q.c_volatile = c->q.c_volatile || q.c_volatile;
    c->q.c_restrict = c->q.c_restrict || q.c_restrict;
    return c;
}

/* True when a type this reader could not parse is all that is known of `t`:
   an error type, or a typedef whose alias is one. */
static bool ctype_is_error(CType *t) {
    CType *r = ctype_resolve(t);

    return !r || r->kind == CTY_ERROR;
}

/* --------------------------------------------------------- typedef names */

CType *ctypedef_lookup(CParse *p, Sym name) {
    CUnit *u = p->u;

    if (!name)
        return NULL;
    for (uint32_t i = u->ntypedefs; i > 0; i--)
        if (u->typedef_names[i - 1] == name)
            return u->typedef_types[i - 1];
    return NULL;
}

void ctypedef_add(CParse *p, Sym name, CType *ty) {
    CUnit *u = p->u;

    if (!name)
        return;
    if (u->ntypedefs == u->captypedefs) {
        uint32_t cap = u->captypedefs ? u->captypedefs * 2 : 64;
        Sym *n = arena_alloc(p->ar, cap * sizeof *n);
        CType **t = arena_alloc(p->ar, cap * sizeof *t);

        if (u->ntypedefs) {
            memcpy(n, u->typedef_names, u->ntypedefs * sizeof *n);
            memcpy(t, u->typedef_types, u->ntypedefs * sizeof *t);
        }
        u->typedef_names = n;
        u->typedef_types = t;
        u->captypedefs = cap;
    }
    u->typedef_names[u->ntypedefs] = name;
    u->typedef_types[u->ntypedefs] = ty;
    u->ntypedefs++;
}

uint32_t ctypedef_mark(CParse *p) { return p->u->ntypedefs; }
void ctypedef_release(CParse *p, uint32_t mark) { p->u->ntypedefs = mark; }

/* ------------------------------------------------------ specifier keywords */

static const char *const keyword_types[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed",
    "unsigned", "bool", "_Bool", "_Complex", "_Imaginary", "__int128",
    "__int128_t", "__uint128_t", "__signed", "__signed__", "const", "__const",
    "__const__", "volatile", "__volatile", "__volatile__", "restrict",
    "__restrict", "__restrict__", "struct", "union", "enum", "typeof",
    "__typeof", "__typeof__", "typeof_unqual", "_Atomic", "_Float16",
    "_Float32", "_Float64", "_Float128", "__float128", "half", "__fp16",
    "_Decimal32", "_Decimal64", "_Decimal128", "__builtin_va_list",
    "__auto_type", "__extension__", NULL
};

static const char *const storage_class[] = {
    "typedef", "extern", "static", "auto", "register", "_Thread_local",
    "__thread", "inline", "__inline", "__inline__", "_Noreturn", NULL
};

static bool in_list(const char *const *v, const CTok *t) {
    for (uint32_t i = 0; v[i]; i++)
        if (ctok_is(t, v[i]))
            return true;
    return false;
}

/* True for a name that denotes a type: a keyword, a typedef, or the GNU
   spellings around them.  Attributes are skipped, not types. */
bool cparse_is_type_start(CParse *p) {
    const CTok *t = cparse_peek(p, 0);

    if (t->kind != CTK_IDENT && t->kind != CTK_KEYWORD)
        return false;
    if (in_list(keyword_types, t))
        return true;
    return ctypedef_lookup(p, cparse_sym(p, t)) != NULL;
}

/* ------------------------------------------------------------- specifiers */

typedef struct SpecCnt {
    int nvoid, nchar, nshort, nint, nlong, nfloat, ndouble, nsigned, nunsigned,
        nbool, nint128;
    bool bad;                /* a basic type this reader does not model */
    CType *named;            /* struct/union/enum or a typedef name */
    CQual q;
} SpecCnt;

static bool quals(CParse *p, CQual *q) {
    bool any = false;

    for (;;) {
        if (cparse_accept(p, "const") || cparse_accept(p, "__const") ||
            cparse_accept(p, "__const__")) {
            q->c_const = true;
            any = true;
            continue;
        }
        if (cparse_accept(p, "volatile") || cparse_accept(p, "__volatile") ||
            cparse_accept(p, "__volatile__")) {
            q->c_volatile = true;
            any = true;
            continue;
        }
        if (cparse_accept(p, "restrict") || cparse_accept(p, "__restrict") ||
            cparse_accept(p, "__restrict__")) {
            q->c_restrict = true;
            any = true;
            continue;
        }
        if (cparse_accept(p, "_Atomic")) {
            /* `_Atomic` as a qualifier; `_Atomic(T)` is handled as a
               specifier.  Atomicity has no SafeC type, so it is dropped. */
            if (!cparse_at(p, "("))
                any = true;
            continue;
        }
        return any;
    }
}

/* The type a specifier keyword sequence denotes.  `unsigned long long int`
   and `long unsigned` are the same type; a sequence that names two different
   basic types is CSK_UNKNOWN_TYPE, not a guess. */
static CType *make_basic(CParse *p, SpecCnt *c) {
    CTyKind k;

    if (c->bad)
        return NULL;
    if (c->nvoid) {
        if (c->nchar || c->nshort || c->nint || c->nlong || c->nfloat || c->ndouble ||
            c->nsigned || c->nunsigned || c->nbool)
            return NULL;
        k = CTY_VOID;
    } else if (c->nbool) {
        k = CTY_BOOL;
    } else if (c->nint128) {
        k = CTY_INT128;
    } else if (c->nchar) {
        k = c->nunsigned ? CTY_UCHAR : c->nsigned ? CTY_SCHAR : CTY_CHAR;
    } else if (c->nshort) {
        k = c->nunsigned ? CTY_USHORT : CTY_SHORT;
    } else if (c->nfloat) {
        k = CTY_FLOAT;
    } else if (c->ndouble) {
        k = (c->nlong || c->ndouble > 1) ? CTY_LDOUBLE : CTY_DOUBLE;
    } else if (c->nlong >= 2) {
        k = c->nunsigned ? CTY_ULONGLONG : CTY_LONGLONG;
    } else if (c->nlong == 1) {
        k = c->nunsigned ? CTY_ULONG : CTY_LONG;
    } else {
        /* `int`, `unsigned`, `signed`; a specifier sequence with no type
           keyword at all is refused in cparse_specs, not read as int. */
        k = c->nunsigned ? CTY_UINT : CTY_INT;
    }
    return ctype_new(p, k);
}

/* A tag specifier: `struct`, `union` or `enum`, the attributes C23 allows
   between the keyword and the tag, the optional tag name and body. */
static CType *tag_spec(CParse *p, CTyKind kind) {
    CPos pos = cpos(p);
    Sym name = 0;
    CTag *tag;
    CType *t;

    {
        uint32_t a = cparse_attributes(p);

        if (a & ATTR_MODE)
            cskip_add(p->u, CSK_ATTRIBUTE, 0,
                      "a mode attribute on a tag is not modelled", pos);
    }
    if (cparse_peek(p, 0)->kind == CTK_IDENT) {
        name = cparse_sym(p, cparse_peek(p, 0));
        cparse_advance(p);
    }
    tag = cparse_tag(p, kind, name, pos);
    if (cparse_at(p, "{"))
        cparse_tag_body(p, tag);
    t = ctype_new(p, kind);
    t->tag = tag;
    t->pos = pos;
    return t;
}

bool cparse_specs(CParse *p, CType **base, uint32_t *flags, bool *is_typedef) {
    SpecCnt c;
    bool any = false;
    uint32_t f = 0;
    bool td = false;
    CPos start = cpos(p);
    const CTok *mode_tok = NULL;

    memset(&c, 0, sizeof c);
    if (flags)
        *flags = 0;
    if (is_typedef)
        *is_typedef = false;

    for (;;) {
        const CTok *t = cparse_peek(p, 0);

        if (t->kind == CTK_EOF)
            break;
        if (ctok_is(t, "__extension__") || ctok_is(t, "__extension")) {
            /* The GNU `__extension__` prefix is a no-op spelled like
               whitespace: glibc writes `__extension__ long long int __a;` as
               a struct member.  Skipped without counting as a specifier, so
               a bare `__extension__ ;` is still not a declaration. */
            cparse_advance(p);
            continue;
        }
        if (in_list(storage_class, t)) {
            if (ctok_is(t, "typedef"))
                td = true;
            else if (ctok_is(t, "static"))
                f |= CD_STATIC;
            else if (ctok_is(t, "extern"))
                f |= CD_EXTERN;
            else if (ctok_is(t, "register"))
                f |= CD_REGISTER;
            else if (ctok_is(t, "_Thread_local") || ctok_is(t, "__thread"))
                f |= CD_TLS;
            else if (!ctok_is(t, "__extension__"))
                f |= CD_INLINE;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (ctok_is(t, "__attribute__") || ctok_is(t, "__attribute") ||
            ctok_is(t, "__declspec") || ctok_is(t, "_Alignas")) {
            uint32_t a = cparse_attributes(p);

            if (a & ATTR_MODE) {
                mode_tok = p->attr_mode;
                any = true;
            }
            continue;
        }
        if (ctok_is(t, "__restrict") || ctok_is(t, "__restrict__") ||
            ctok_is(t, "restrict") || ctok_is(t, "const") || ctok_is(t, "__const") ||
            ctok_is(t, "__const__") || ctok_is(t, "volatile") ||
            ctok_is(t, "__volatile") || ctok_is(t, "__volatile__") ||
            ctok_is(t, "_Atomic")) {
            if (ctok_is(t, "_Atomic") && ctok_is(cparse_peek(p, 1), "(")) {
                CType *inner;

                cparse_advance(p);
                cparse_advance(p);
                inner = cparse_type_name(p);
                cparse_expect(p, ")");
                if (inner && !c.named)
                    c.named = inner;
                else if (inner && c.named)
                    c.bad = true;
                any = true;
                continue;
            }
            quals(p, &c.q);
            any = true;
            continue;
        }
        if (ctok_is(t, "struct") || ctok_is(t, "union") || ctok_is(t, "enum")) {
            CTyKind k = ctok_is(t, "struct") ? CTY_STRUCT
                       : ctok_is(t, "union") ? CTY_UNION : CTY_ENUM;

            cparse_advance(p);
            if (c.named || c.nvoid || c.nchar || c.nshort || c.nint || c.nlong ||
                c.nfloat || c.ndouble || c.nsigned || c.nunsigned || c.nbool) {
                c.bad = true;      /* `int struct S` */
                cparse_recover(p);
                break;
            }
            c.named = tag_spec(p, k);
            any = true;
            continue;
        }
        if (ctok_is(t, "typeof") || ctok_is(t, "__typeof") ||
            ctok_is(t, "__typeof__") || ctok_is(t, "__typeof_unqual__")) {
            /* The type of an expression or a type-name.  A header uses it
               for `typeof(x) y`; this reader does not model it and records
               the declaration as unknown rather than guessing. */
            cparse_advance(p);
            if (cparse_at(p, "(")) {
                uint32_t depth = 0;

                do {
                    if (cparse_at(p, "("))
                        depth++;
                    else if (cparse_at(p, ")"))
                        depth--;
                    cparse_advance(p);
                } while (depth && cparse_peek(p, 0)->kind != CTK_EOF);
            }
            c.bad = true;
            any = true;
            cskip_add(p->u, CSK_UNKNOWN_TYPE, 0, "a typeof type has no SafeC mapping", cpos(p));
            continue;
        }
        if (ctok_is(t, "_Complex") || ctok_is(t, "_Imaginary") ||
            ctok_is(t, "_Float16") || ctok_is(t, "_Float32") ||
            ctok_is(t, "_Float64") || ctok_is(t, "_Float128") ||
            ctok_is(t, "__float128") || ctok_is(t, "half") ||
            ctok_is(t, "__fp16") || ctok_is(t, "_Decimal32") ||
            ctok_is(t, "_Decimal64") || ctok_is(t, "_Decimal128") ||
            ctok_is(t, "__builtin_va_list") || ctok_is(t, "__auto_type")) {
            c.bad = true;
            any = true;
            cparse_advance(p);
            cskip_add(p->u, CSK_UNKNOWN_TYPE, cparse_sym(p, t),
                      "this C type has no SafeC mapping", cpos(p));
            continue;
        }
        if (ctok_is(t, "void")) { c.nvoid++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "char")) { c.nchar++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "short")) { c.nshort++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "int")) { c.nint++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "long")) {
            /* `long double` is one type, not two longs */
            if (ctok_is(cparse_peek(p, 1), "double")) {
                c.nlong++;
                cparse_advance(p);
                continue;
            }
            c.nlong++;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (ctok_is(t, "float")) { c.nfloat++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "double")) { c.ndouble++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "signed") || ctok_is(t, "__signed") || ctok_is(t, "__signed__")) {
            c.nsigned++;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (ctok_is(t, "unsigned")) { c.nunsigned++; cparse_advance(p); any = true; continue; }
        if (ctok_is(t, "bool") || ctok_is(t, "_Bool")) {
            c.nbool++;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (ctok_is(t, "__int128") || ctok_is(t, "__int128_t")) {
            c.nint128 = 1;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (ctok_is(t, "__uint128_t")) {
            c.nint128 = 1;
            c.nunsigned++;
            cparse_advance(p);
            any = true;
            continue;
        }
        if (t->kind == CTK_IDENT) {
            Sym s = cparse_sym(p, t);
            CType *td_ty = ctypedef_lookup(p, s);

            if (td_ty) {
                if (c.named || c.nvoid || c.nchar || c.nshort || c.nint || c.nlong ||
                    c.nfloat || c.ndouble || c.nsigned || c.nunsigned || c.nbool) {
                    /* `unsigned T` and `T U` are not declarations this
                       reader models. */
                    c.bad = true;
                    cparse_advance(p);
                    continue;
                }
                c.named = td_ty;
                cparse_advance(p);
                any = true;
                continue;
            }
            break;         /* not a specifier: the declarator starts here */
        }
        break;
    }

    if (!any) {
        *base = NULL;
        return false;
    }
    if (c.bad) {
        *base = ctype_new(p, CTY_ERROR);
        (*base)->q = c.q;
    } else if (c.named) {
        *base = ctype_qual(p, c.named, c.q);
    } else if (!c.nvoid && !c.nchar && !c.nshort && !c.nint && !c.nlong &&
               !c.nfloat && !c.ndouble && !c.nsigned && !c.nunsigned && !c.nbool &&
               !c.nint128) {
        /* Only storage classes, qualifiers or attributes were read, so there
           is no type specifier at all.  C11 removed implicit int: an unknown
           identifier here is a name the reader does not know as a type, not
           an `int` declarator.  Record it by name (F9) and let the caller
           recover; guessing `int` here is how `typedef notatype foo;` became
           the confident declaration `typedef int notatype`. */
        const CTok *t = cparse_peek(p, 0);

        if (t->kind == CTK_IDENT)
            cskip_add(p->u, CSK_UNKNOWN_TYPE, cparse_sym(p, t),
                      "no type specifier: this name is not a declared type and "
                      "implicit int is not inferred", cpos(p));
        *base = NULL;
        return false;
    } else {
        CType *b = make_basic(p, &c);

        if (!b) {
            cskip_add(p->u, CSK_UNKNOWN_TYPE, 0,
                      "this specifier sequence names no single C type", cpos(p));
            b = ctype_new(p, CTY_ERROR);
        }
        b->q = c.q;
        *base = b;
    }
    if (!c.bad && mode_tok) {
        const char *why = NULL;
        CType *mt = cparse_mode_type(p, *base, mode_tok, &why);

        *base = mt ? mt : cparse_mode_fail(p, 0, start, why);
    }
    if (flags)
        *flags = f;
    if (is_typedef)
        *is_typedef = td;
    return true;
}

/* ------------------------------------------------------------ declarators */

static CType *suffixes(CParse *p, CType *base, bool *ok);

static bool is_paren_declarator(CParse *p) {
    const CTok *n = cparse_peek(p, 1);

    if (ctok_is(n, "*") || ctok_is(n, "(") || ctok_is(n, "[") || ctok_is(n, ")"))
        return true;
    if (ctok_is(n, "__attribute__") || ctok_is(n, "__attribute"))
        return true;
    if (n->kind != CTK_IDENT)
        return false;
    return ctypedef_lookup(p, cparse_sym(p, n)) == NULL;
}

static CType *fn_suffix(CParse *p, CType *ret, bool *ok) {
    CType *fn = ctype_func(p, ret);
    uint32_t cap = 0, n = 0;
    CParam *v = NULL;

    cparse_expect(p, "(");
    if (cparse_accept(p, ")")) {
        /* C99 6.7.5.3p14: an empty parameter list in a declarator is not a
           prototype; the parameters are unspecified.  The reader treats it
           like the K&R identifier-list form: no prototype, variadic. */
        fn->has_proto = false;
        fn->variadic = true;
        cskip_add(p->u, CSK_OTHER, 0,
                  "a parameter list without types is treated as variadic", cpos(p));
        return fn;
    }
    if (!cparse_is_type_start(p) && !cparse_at(p, "...")) {
        /* A K&R identifier list (`int f(a, b)`) or the GNU `()` form.  The
           parameters have no types here; the declaration is a prototype of
           unspecified arguments, which the mapping treats as `...`. */
        uint32_t depth = 1;

        while (depth && cparse_peek(p, 0)->kind != CTK_EOF) {
            if (cparse_at(p, "("))
                depth++;
            else if (cparse_at(p, ")"))
                depth--;
            if (depth)
                cparse_advance(p);
        }
        cparse_expect(p, ")");
        fn->has_proto = false;
        fn->variadic = true;
        cskip_add(p->u, CSK_OTHER, 0,
                  "a parameter list without types is treated as variadic", cpos(p));
        return fn;
    }
    for (;;) {
        CType *b = NULL;
        uint32_t f = 0;
        bool td = false;
        CDeclr dr;

        if (cparse_accept(p, "...")) {
            fn->variadic = true;
            break;
        }
        if (!cparse_specs(p, &b, &f, &td) || !b) {
            cskip_add(p->u, CSK_RECOVERED, 0, "a parameter has no type", cpos(p));
            while (!cparse_at(p, ",") && !cparse_at(p, ")") &&
                   cparse_peek(p, 0)->kind != CTK_EOF)
                cparse_advance(p);
        } else if (b->kind == CTY_VOID && !cparse_at(p, "*") &&
                   (cparse_at(p, ")") || cparse_at(p, ","))) {
            /* `(void)`: no parameters */
            uint32_t u = cparse_attributes(p);

            if (u & ATTR_MODE)
                cskip_add(p->u, CSK_ATTRIBUTE, 0,
                          "a mode attribute on `void` is not modelled", cpos(p));
        } else {
            memset(&dr, 0, sizeof dr);
            dr.ty = b;
            if (!cparse_declarator(p, b, &dr, true))
                *ok = false;
            /* C99 6.7.5.3p7: "A declaration of a parameter as 'array of
               type' shall be adjusted to 'qualified pointer to type'."  So
               `double __loadavg[]` in a parameter is `double *`, not a
               flexible array member with no size (Q68), and `int x[4]` or
               `int x[*]` is likewise a pointer. */
            if (dr.ty && dr.ty->kind == CTY_ARRAY) {
                CQual none = { 0, 0, 0 };
                CType *pt = ctype_ptr(p, dr.ty->of, none);

                pt->pos = dr.ty->pos;
                dr.ty = pt;
            }
            if (n == cap) {
                uint32_t ncap = cap ? cap * 2 : 8;
                CParam *nv = arena_alloc(p->ar, ncap * sizeof *nv);

                if (n)
                    memcpy(nv, v, n * sizeof *nv);
                v = nv;
                cap = ncap;
            }
            v[n].ty = dr.ty;
            v[n].name = dr.name;
            v[n].pos = dr.pos;
            n++;
        }
        {
            uint32_t a = cparse_attributes(p);

            if (a & ATTR_MODE) {
                const char *why = NULL;
                CType *mt = n ? cparse_mode_type(p, v[n - 1].ty, p->attr_mode, &why) : NULL;

                if (n)
                    v[n - 1].ty = mt ? mt
                                     : cparse_mode_fail(p, v[n - 1].name, v[n - 1].pos, why);
                else
                    cskip_add(p->u, CSK_ATTRIBUTE, 0,
                              "a mode attribute on a parameter with no type is not modelled",
                              cpos(p));
            }
        }
        if (cparse_accept(p, ","))
            continue;
        break;
    }
    cparse_expect(p, ")");
    fn->params = v;
    fn->nparams = n;
    fn->has_proto = true;
    return fn;
}

/* One array dimension, parsed but not yet wrapped: the leftmost suffix of a
   declarator is the outermost array type (C99 6.7.5.2), so suffixes() applies
   the dimensions in reverse once every suffix is known. */
typedef struct CDim {
    uint64_t nelem;
    bool flex, len_unknown;
    const CTok *len_toks;
    uint32_t nlen_toks;
} CDim;

typedef struct CSuffix {
    bool is_array;
    CDim dim;
    CType *fn;                   /* a function suffix, its result set on apply */
} CSuffix;

static void array_dim(CParse *p, CDim *d) {
    uint32_t depth = 1;
    const CTok *start;
    uint32_t nstart;

    memset(d, 0, sizeof *d);
    cparse_expect(p, "[");
    while (cparse_accept(p, "static") || cparse_accept(p, "const") ||
           cparse_accept(p, "volatile") || cparse_accept(p, "restrict"))
        ;
    if (cparse_accept(p, "*")) {
        /* a variable length array parameter: `int a[*]` */
        cparse_expect(p, "]");
        d->len_unknown = true;
        return;
    }
    if (cparse_accept(p, "]")) {
        d->flex = true;                         /* `T f[]` */
        return;
    }
    start = cparse_peek(p, 0);
    nstart = 0;
    while (depth && cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, "["))
            depth++;
        else if (cparse_at(p, "]")) {
            if (--depth == 0)
                break;
        }
        cparse_advance(p);
        nstart++;
    }
    cparse_expect(p, "]");
    d->len_toks = start;
    d->nlen_toks = nstart;
    {
        CICEEnv tmp;
        const CICEEnv *env = p->ice;
        int64_t v = 0;
        bool uns = false;

        if (!env) {
            cparse_ice_env(p, &tmp);
            env = &tmp;
        }
        if (cice_eval(start, nstart, env, &v, &uns) == CICE_OK && v >= 0)
            d->nelem = (uint64_t)v;
        else
            d->len_unknown = true;
    }
}

static CType *suffixes(CParse *p, CType *base, bool *ok) {
    CSuffix *v = NULL;
    uint32_t n = 0, cap = 0;

    for (;;) {
        if (n == cap) {
            uint32_t ncap = cap ? cap * 2 : 8;
            CSuffix *nv = arena_alloc(p->ar, ncap * sizeof *nv);

            if (n)
                memcpy(nv, v, n * sizeof *nv);
            v = nv;
            cap = ncap;
        }
        if (cparse_at(p, "[")) {
            memset(&v[n], 0, sizeof v[n]);
            v[n].is_array = true;
            array_dim(p, &v[n].dim);
            n++;
            continue;
        }
        if (cparse_at(p, "(")) {
            memset(&v[n], 0, sizeof v[n]);
            v[n].is_array = false;
            v[n].fn = fn_suffix(p, NULL, ok);
            n++;
            continue;
        }
        break;
    }
    /* C99 6.7.5.2: `int a[2][3]` is an array of 2 arrays of 3 int; the first
       suffix written is the outermost wrapper, so apply them right to left. */
    while (n > 0) {
        CSuffix *s = &v[--n];
        CType *t;

        if (s->is_array) {
            t = ctype_new(p, CTY_ARRAY);
            t->of = base;
            t->nelem = s->dim.nelem;
            t->flex = s->dim.flex;
            t->len_unknown = s->dim.len_unknown;
            t->len_toks = s->dim.len_toks;
            t->nlen_toks = s->dim.nlen_toks;
        } else {
            t = s->fn;
            t->of = base;
        }
        base = t;
    }
    return base;
}

static CType *decl(CParse *p, CType *ty, CDeclr *out, bool abstract_ok, bool *ok) {
    CQual q;
    uint32_t attr;

    memset(&q, 0, sizeof q);
    if (p->depth++ > (int)p->maxdepth) {
        p->depth--;
        *ok = false;
        p->u->truncated = true;
        cskip_add(p->u, CSK_LIMIT, 0, "the declarator nests too deeply", cpos(p));
        return ty;
    }
    for (;;) {
        if (cparse_at(p, "*")) {
            cparse_advance(p);
            memset(&q, 0, sizeof q);
            quals(p, &q);
            ty = ctype_ptr(p, ty, q);
            continue;
        }
        if (cparse_at(p, "__attribute__") || cparse_at(p, "__attribute")) {
            attr = cparse_attributes(p);

            if ((attr & ATTR_MODE) && ty) {
                const char *why = NULL;
                CType *mt = cparse_mode_type(p, ty, p->attr_mode, &why);

                ty = mt ? mt : cparse_mode_fail(p, 0, cpos(p), why);
            }
            if ((attr & ATTR_VECTOR) && ty) {
                CType *v = ctype_new(p, CTY_VECTOR);

                v->of = ty;
                ty = v;
                cskip_add(p->u, CSK_VECTOR, 0,
                          "a __attribute__((vector_size)) type has no SafeC mapping (Q202)",
                          cpos(p));
            }
            continue;
        }
        break;
    }
    if (cparse_at(p, "(") && is_paren_declarator(p)) {
        uint32_t inner = p->i + 1;
        uint32_t rest;
        CDeclr dummy;
        bool okd = true;

        p->i = inner;
        memset(&dummy, 0, sizeof dummy);
        (void)decl(p, NULL, &dummy, true, &okd);
        if (!cparse_expect(p, ")")) {
            *ok = false;
            p->depth--;
            return ty;
        }
        ty = suffixes(p, ty, ok);
        rest = p->i;
        p->i = inner;
        ty = decl(p, ty, out, abstract_ok, ok);
        p->i = rest;
        p->depth--;
        return ty;
    }
    if (cparse_peek(p, 0)->kind == CTK_IDENT &&
        !ctok_is(cparse_peek(p, 0), "__asm__") && !ctok_is(cparse_peek(p, 0), "asm")) {
        out->name = cparse_sym(p, cparse_peek(p, 0));
        out->named = true;
        out->pos = cpos(p);
        cparse_advance(p);
    } else if (!abstract_ok) {
        *ok = false;
    }
    ty = suffixes(p, ty, ok);
    p->depth--;
    return ty;
}

bool cparse_declarator(CParse *p, CType *base, CDeclr *out, bool abstract_ok) {
    bool ok = true;

    memset(out, 0, sizeof *out);
    out->ty = decl(p, base, out, abstract_ok, &ok);
    out->pos = cpos(p);
    return ok;
}

CType *cparse_type_name(CParse *p) {
    CType *base = NULL;
    uint32_t f = 0;
    bool td = false;
    CDeclr dr;

    if (!cparse_specs(p, &base, &f, &td))
        return NULL;
    if (!cparse_declarator(p, base, &dr, true))
        return base;
    return dr.ty;
}

/* --------------------------------------------------------- ICE environment */

typedef struct PEnv { CParse *p; } PEnv;

static bool p_enumerator(void *ctx, const char *name, size_t n, int64_t *val, bool *uns) {
    PEnv *e = ctx;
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

static bool p_type_layout(void *ctx, const CTok *toks, uint32_t n,
                          uint32_t *size, uint32_t *align) {
    (void)ctx;
    (void)toks;
    (void)n;
    (void)size;
    (void)align;
    return false;      /* cdecl_types.c supplies the real one */
}

static bool p_sizeof_expr(void *ctx, const CTok *toks, uint32_t n, uint64_t *out) {
    (void)ctx;
    (void)toks;
    (void)n;
    (void)out;
    return false;
}

void cparse_ice_env(CParse *p, CICEEnv *env) {
    PEnv *one = arena_alloc(p->ar, sizeof *one);

    one->p = p;
    env->ctx = one;
    env->enumerator = p_enumerator;
    env->type_layout = p_type_layout;
    env->sizeof_expr = p_sizeof_expr;
}

/* ---------------------------------------------------- external declarations */

static bool at_attribute(CParse *p) {
    return cparse_at(p, "__attribute__") || cparse_at(p, "__attribute") ||
           cparse_at(p, "__declspec") || cparse_at(p, "_Alignas") ||
           cparse_at(p, "__extension__");
}

static void asm_label(CParse *p) {
    if (cparse_at(p, "__asm__") || cparse_at(p, "__asm") || cparse_at(p, "asm")) {
        cparse_advance(p);
        cskip_add(p->u, CSK_ASM, 0, "an asm label is not translated", cpos(p));
        if (cparse_at(p, "(")) {
            uint32_t depth = 0;

            do {
                if (cparse_at(p, "("))
                    depth++;
                else if (cparse_at(p, ")"))
                    depth--;
                cparse_advance(p);
            } while (depth && cparse_peek(p, 0)->kind != CTK_EOF);
        }
    }
}

/* The `;` that ends a declaration at this nesting level; recovery when it is
   missing (cdecl_parse_skip.c has the general form). */
static void to_semicolon(CParse *p) {
    uint32_t depth = 0;

    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, "(") || cparse_at(p, "[") || cparse_at(p, "{"))
            depth++;
        else if (cparse_at(p, ")") || cparse_at(p, "]") || cparse_at(p, "}")) {
            if (depth == 0)
                return;
            depth--;
        } else if (cparse_at(p, ";") && depth == 0) {
            cparse_advance(p);
            return;
        }
        cparse_advance(p);
    }
}

/* An initialiser or a function body: recorded, then skipped. */
static void skip_braces_or_init(CParse *p, CSkipKind kind, const char *reason) {
    CPos pos = cpos(p);

    if (cparse_at(p, "{"))
        cparse_skip_balanced(p);
    else
        to_comma_or_semicolon(p);
    cskip_add(p->u, kind, 0, reason, pos);
}

static void to_comma_or_semicolon(CParse *p) {
    uint32_t depth = 0;

    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        if (cparse_at(p, "(") || cparse_at(p, "[") || cparse_at(p, "{"))
            depth++;
        else if (cparse_at(p, ")") || cparse_at(p, "]") || cparse_at(p, "}")) {
            if (depth == 0)
                return;
            depth--;
        } else if (depth == 0 && (cparse_at(p, ",") || cparse_at(p, ";")))
            return;
        cparse_advance(p);
    }
}

CDecl *cparse_extern(CParse *p) {
    CType *base = NULL;
    uint32_t flags = 0;
    bool is_typedef = false;
    CDecl *first = NULL;

    while (at_attribute(p) || cparse_at(p, ";")) {
        uint32_t a;

        if (cparse_at(p, ";")) {
            cparse_advance(p);
            return NULL;
        }
        a = cparse_attributes(p);
        if (a & ATTR_MODE)
            cskip_add(p->u, CSK_ATTRIBUTE, 0,
                      "a mode attribute before the declaration specifiers is not modelled",
                      cpos(p));
    }
    if (cparse_at(p, "_Static_assert") || cparse_at(p, "static_assert")) {
        cparse_static_assert(p);
        return NULL;
    }
    if (cparse_at(p, "extern") && ctok_is(cparse_peek(p, 1), "\"C\"")) {
        /* `extern "C" { ... }` is C++; a header that writes it is skipped as
           a whole rather than mis-read. */
        cskip_add(p->u, CSK_RECOVERED, 0, "an extern \"C\" block is not C", cpos(p));
        to_semicolon(p);
        return NULL;
    }
    if (!cparse_specs(p, &base, &flags, &is_typedef) || !base) {
        cskip_add(p->u, CSK_RECOVERED, 0, "no declaration specifiers", cpos(p));
        to_semicolon(p);
        return NULL;
    }
    if (cparse_at(p, ";")) {
        /* `struct S;`, `struct S { ... };`, `enum E { ... };` */
        CPos pos = cpos(p);

        cparse_advance(p);
        if (base->tag && (base->kind == CTY_STRUCT || base->kind == CTY_UNION ||
                          base->kind == CTY_ENUM)) {
            CDecl *d = cdecl_add(p, CD_TAG, pos);

            d->tag = base->tag;
            d->name = base->tag->name;
            d->ty = base;
            return d;
        }
        return NULL;
    }
    for (;;) {
        CDeclr dr;
        CDecl *d;
        uint64_t vflags = 0;
        const CTok *mode = NULL;

        while (at_attribute(p)) {
            uint32_t a = cparse_attributes(p);

            if (a & ATTR_MODE)
                mode = p->attr_mode;
            vflags |= a;
        }
        memset(&dr, 0, sizeof dr);
        dr.ty = base;
        if (!cparse_declarator(p, base, &dr, false)) {
            cskip_add(p->u, CSK_RECOVERED, 0, "a declarator did not parse", cpos(p));
            to_comma_or_semicolon(p);
            if (cparse_accept(p, ","))
                continue;
            break;
        }
        while (at_attribute(p) || cparse_at(p, "__asm__") || cparse_at(p, "asm")) {
            if (at_attribute(p)) {
                uint32_t a = cparse_attributes(p);

                if (a & ATTR_MODE)
                    mode = p->attr_mode;
                vflags |= a;
            } else
                asm_label(p);
        }
        if (mode) {
            const char *why = NULL;
            CType *mt = cparse_mode_type(p, dr.ty, mode, &why);

            dr.ty = mt ? mt : cparse_mode_fail(p, dr.name, dr.pos, why);
        }
        if (vflags & ATTR_VECTOR) {
            CType *v = ctype_new(p, CTY_VECTOR);

            v->of = dr.ty;
            dr.ty = v;
            cskip_add(p->u, CSK_VECTOR, dr.name,
                      "a __attribute__((vector_size)) type has no SafeC mapping (Q202)",
                      dr.pos);
        }
        if (is_typedef) {
            CType *alias = ctype_new(p, CTY_TYPEDEF);

            alias->name = dr.name;
            alias->of = dr.ty;
            alias->pos = dr.pos;
            ctypedef_add(p, dr.name, alias);
            if (ctype_is_error(dr.ty)) {
                /* An unparseable type does not become a declared typedef: a
                   confident `typedef <error> name` would then map as a type
                   and poison every declaration that names it.  The alias
                   stays in the typedef table so those later declarations are
                   still read as this refused type, and the refusal is one
                   skip named after the typedef. */
                cskip_add(p->u, CSK_UNKNOWN_TYPE, dr.name,
                          "a typedef whose type did not parse is not declared", dr.pos);
                d = NULL;
            } else {
                d = cdecl_add(p, CD_TYPEDEF, dr.pos);
                d->name = dr.name;
                d->ty = alias;
                d->flags = flags;
            }
        } else if (dr.ty && dr.ty->kind == CTY_FUNC) {
            d = cdecl_add(p, CD_FUNC, dr.pos);
            d->name = dr.name;
            d->ty = dr.ty;
            d->flags = flags;
        } else {
            d = cdecl_add(p, CD_VAR, dr.pos);
            d->name = dr.name;
            d->ty = dr.ty;
            d->flags = flags;
        }
        if (!first)
            first = d;
        if (cparse_at(p, "{")) {
            skip_braces_or_init(p, CSK_BODY, "a function body is not translated");
            return first;
        }
        if (cparse_at(p, "=")) {
            cparse_advance(p);
            skip_braces_or_init(p, CSK_BODY, "an initialiser is not translated");
        }
        if (cparse_accept(p, ","))
            continue;
        break;
    }
    if (!cparse_accept(p, ";")) {
        cskip_add(p->u, CSK_RECOVERED, 0, "a declaration did not end with `;`", cpos(p));
        to_semicolon(p);
    }
    return first;
}

void cparse_run(CParse *p) {
    uint32_t steps = 0;

    while (cparse_peek(p, 0)->kind != CTK_EOF) {
        uint32_t before = p->i;

        (void)cparse_extern(p);
        if (p->i == before) {
            /* Nothing consumed: the cursor is on a token no production
               starts.  Record it and move on, so the loop always ends. */
            const CTok *t = cparse_peek(p, 0);

            cskip_add(p->u, CSK_RECOVERED, cparse_sym(p, t),
                      "this token does not start a declaration", cpos(p));
            cparse_advance(p);
        }
        if (++steps > 200000u) {
            p->u->truncated = true;
            cskip_add(p->u, CSK_LIMIT, 0, "the header is too large for this reader", cpos(p));
            return;
        }
    }
}
