#include "lower/ctype.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/cint.h"
#include "lower/enum_c.h"
#include "lower/mangle.h"
#include "sema/tcfg.h"
#include "sema/typer.h"

/* ---- arena string builder ---- */

typedef struct {
    Arena *a;
    char *p;
    size_t n, cap;
} Buf;

static void b_init(Buf *b, Cw *w) {
    b->a = cw_arena(w);
    b->p = NULL;
    b->n = b->cap = 0;
}

static void b_grow(Buf *b, size_t need) {
    size_t c;
    char *np;

    if (need <= b->cap)
        return;
    c = b->cap ? b->cap : 64;
    while (c < need)
        c *= 2;
    np = arena_alloc(b->a, c);
    if (b->n != 0)
        memcpy(np, b->p, b->n);
    b->p = np;
    b->cap = c;
}

static void b_puts(Buf *b, const char *s) {
    size_t n = strlen(s);

    b_grow(b, b->n + n + 1);
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

static void b_putc(Buf *b, char c) {
    b_grow(b, b->n + 2);
    b->p[b->n++] = c;
    b->p[b->n] = 0;
}

static void b_printf(Buf *b, const char *fmt, ...) {
    va_list ap, ap2;
    int n;

    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return;
    }
    b_grow(b, b->n + (size_t)n + 1);
    vsnprintf(b->p + b->n, b->cap - b->n, fmt, ap2);
    va_end(ap2);
    b->n += (size_t)n;
}

static char *b_done(Buf *b) {
    if (b->p == NULL) {
        b_grow(b, 1);
        b->p[0] = 0;
    }
    return b->p;
}

static char *s_dup(Cw *w, const char *s) {
    return arena_strndup(cw_arena(w), s, strlen(s));
}

static char *s_cat2(Cw *w, const char *a, const char *b) {
    Buf x;

    b_init(&x, w);
    if (a)
        b_puts(&x, a);
    if (b)
        b_puts(&x, b);
    return b_done(&x);
}

static char *s_fmt(Cw *w, const char *fmt, ...) {
    Buf x;
    va_list ap, ap2;
    int n;

    b_init(&x, w);
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n >= 0) {
        b_grow(&x, (size_t)n + 1);
        vsnprintf(x.p, x.cap, fmt, ap2);
        x.n = (size_t)n;
    }
    va_end(ap2);
    return b_done(&x);
}

/* ---- target model (same fallback cint.c uses) ---- */

static const LayoutModel *model_of(Cw *w) {
    static LayoutModel host;
    static bool ready;

    if (cw_model(w) != NULL)
        return cw_model(w);
    if (!ready) {
        TargetCfg t;

        tcfg_host(&t);
        layout_model_from(&t, &host);
        ready = true;
    }
    return &host;
}

/* ---- primitives ---- */

static char *cint_name(Cw *w, IntKind k) {
    const CInt *ci = cint_get(model_of(w), k);

    return s_dup(w, ci ? ci->ctype : "void");
}

static char *prim_ctype(Cw *w, PrimKind p) {
    switch (p) {
    case P_I8: return cint_name(w, IK_I8);
    case P_I16: return cint_name(w, IK_I16);
    case P_I32: return cint_name(w, IK_I32);
    case P_I64: return cint_name(w, IK_I64);
    case P_U8: return cint_name(w, IK_U8);
    case P_U16: return cint_name(w, IK_U16);
    case P_U32: return cint_name(w, IK_U32);
    case P_U64: return cint_name(w, IK_U64);
    case P_ISIZE: return cint_name(w, IK_ISIZE);
    case P_USIZE: return cint_name(w, IK_USIZE);
    case P_C_CHAR: return cint_name(w, IK_C_CHAR);
    case P_C_SCHAR: return cint_name(w, IK_C_SCHAR);
    case P_C_UCHAR: return cint_name(w, IK_C_UCHAR);
    case P_C_SHORT: return cint_name(w, IK_C_SHORT);
    case P_C_USHORT: return cint_name(w, IK_C_USHORT);
    case P_C_INT: return cint_name(w, IK_C_INT);
    case P_C_UINT: return cint_name(w, IK_C_UINT);
    case P_C_LONG: return cint_name(w, IK_C_LONG);
    case P_C_ULONG: return cint_name(w, IK_C_ULONG);
    case P_C_LLONG: return cint_name(w, IK_C_LLONG);
    case P_C_ULLONG: return cint_name(w, IK_C_ULLONG);
    case P_C_SSIZE: {
        const CInt *ci = cint_get(model_of(w), IK_C_SSIZE);

        return s_dup(w, ci ? ci->ctype : "ptrdiff_t");
    }
    case P_F32: return s_dup(w, "float");
    case P_F64: return s_dup(w, "double");
    case P_BOOL:
        /* spec/language.md §4.1 spells `bool` as C's `bool` from
           <stdbool.h>, and §6.4 lists that header among the ones the
           generated code includes when it needs them.  The header is in the
           freestanding C99 set (C99 4p6, Q172), so this keeps the promise the
           spec makes on both hosted and freestanding targets.  The
           alternative -- spelling the type `_Bool` with 0/1 literals -- would
           have to spell the primitive differently from the binding the
           language documents, so the header is the narrow fix. */
        cw_include(w, "stdbool.h", true);
        return s_dup(w, "bool");
    case P_CHAR: return s_dup(w, "uint32_t");   /* spec/language.md §4.1: char is uint32_t */
    case P_VOID: return s_dup(w, "void");
    default: return s_dup(w, "void");
    }
}

/* ---- declarators ---- */

typedef struct {
    const char *base, *pre, *post;
} Decl;

static Decl decl_of(Cw *w, const Type *t);
static char *type_suffix(Cw *w, const Type *t);
static char *assemble(Cw *w, Decl d, const char *name);

static Decl ptr_apply(Cw *w, Decl d) {
    Decl r;

    r.base = d.base;
    if (d.post && d.post[0]) {
        if (d.pre && d.pre[0] == '(') {
            Buf x;

            b_init(&x, w);
            b_putc(&x, '(');
            b_putc(&x, '*');
            b_puts(&x, d.pre + 1);
            r.pre = b_done(&x);
            r.post = d.post;
        } else {
            r.pre = s_cat2(w, d.pre ? d.pre : "", "(*");
            r.post = s_cat2(w, ")", d.post);
        }
    } else {
        /* Everything to the left of the name is a prefix of it, so a new
           pointer level goes immediately before the name — appended, not
           prepended.  That is invisible while `pre` is a run of `*`, and it is
           what keeps a qualifier attached to the level it belongs to:
           ptr(const(ptr(T))) is `T * const *`, not `T ** const`. */
        r.pre = s_cat2(w, d.pre ? d.pre : "", "*");
        r.post = d.post ? d.post : "";
    }
    return r;
}

static Decl array_of(Cw *w, Decl d, uint64_t n) {
    Buf x;

    /* Q68 / §4.3: `[0]T` has no elements but is not zero-sized — C99 has no
       zero-length array either, and the layout model gives it the size and
       alignment of one `uint8_t` (1, 1) whatever T is.  The element type
       therefore takes no part in the declaration; indexing a `[0]T` is E50x
       upstream, so nothing can reach the dropped element. */
    if (n == 0)
        return (Decl){ s_dup(w, "uint8_t"), "", s_dup(w, "[1]") };

    b_init(&x, w);
    b_printf(&x, "[%" PRIu64 "]", n);
    if (d.post && d.post[0])
        b_puts(&x, d.post);
    d.post = b_done(&x);
    return d;
}

static Decl fn_of(Cw *w, const Type *t) {
    Decl r = decl_of(w, t->elem);
    Decl f;
    Buf p, q;
    uint32_t i;

    b_init(&p, w);
    if (t->n == 0)
        b_puts(&p, "void");
    for (i = 0; i < t->n; i++) {
        const char *s;

        if (i != 0)
            b_puts(&p, ", ");
        s = ctype_of(w, t->kids[i]);
        b_puts(&p, s ? s : "void");
    }
    if (t->aux & FN_VARIADIC) {
        if (t->n != 0)
            b_puts(&p, ", ");
        b_puts(&p, "...");
    }

    b_init(&q, w);
    b_puts(&q, ")(");
    b_puts(&q, b_done(&p));
    b_putc(&q, ')');
    if (r.post && r.post[0])
        b_puts(&q, r.post);

    f.base = r.base;
    f.pre = s_cat2(w, r.pre ? r.pre : "", "(*");
    f.post = b_done(&q);
    return f;
}

static char *tuple_base(Cw *w, const Type *t) {
    Buf b;
    uint32_t i;

    b_init(&b, w);
    b_puts(&b, "struct {");
    for (i = 0; i < t->n; i++) {
        char name[16];

        snprintf(name, sizeof name, "f%u", i);
        b_putc(&b, ' ');
        b_puts(&b, ctype_of_decl(w, t->kids[i], name));
        b_putc(&b, ';');
    }
    b_puts(&b, " }");
    return b_done(&b);
}

/* emit_type.c: an instantiated generic aggregate (`Option(E)`) is a distinct
   C type per type-argument list, so its tag carries the arguments and the
   definition is emitted on first use (ISS-207 from_int). */
void emit_adt_instance(Cw *w, const Type *t, const char *tag);
void emit_prelude_adt(Cw *w, const Type *t, const char *tag);

static char *adt_name(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h;
    const char *nm;
    Mangler *m;
    Sym s;

    if (tc == NULL)
        return NULL;
    h = tyctx_host(tc);
    if (h == NULL || h->name == NULL)
        return NULL;
    s = h->name(h->self, t->decl);
    if (s == 0)
        return NULL;
    nm = tyctx_sym_str(tc, s);
    if (nm == NULL || nm[0] == 0)
        return NULL;
    if (h->flags && (h->flags(h->self, t->decl, NULL) & ADF_OPAQUE))
        return s_dup(w, nm);       /* a foreign type keeps the C name; the header declares it */
    m = mg_new(cw_arena(w));
    if (cw_unit_path(w) != NULL)
        mg_unit_path(m, cw_unit_path(w));
    mg_comp(m, MK_TYPE, nm);
    {
        char *base = (char *)mg_finish(m);
        char *out = base;
        bool inst = t->n > 0 && t->nct == 0;
        uint32_t i;

        /* A declaration's own type carries its type parameters as arguments;
           that is not an instantiation, so it keeps the declaration's name.
           A const-generic instantiation is left alone too: its arguments do
           not enter the tag yet, and emitting one definition under a shared
           name would pick the first. */
        for (i = 0; inst && i < t->n; i++) {
            const Type *a = ty_prune(t->kids[i]);

            if (a == NULL || a->kind == TY_PARAM)
                inst = false;
        }
        if (inst) {
            Buf x;

            b_init(&x, w);
            b_puts(&x, base);
            for (i = 0; i < t->n; i++) {
                b_putc(&x, '_');
                b_puts(&x, type_suffix(w, t->kids[i]));
            }
            out = b_done(&x);
            emit_adt_instance(w, t, out);
        } else {
            emit_prelude_adt(w, t, out);
        }
        return out;
    }
}

const char *ctype_adt_tag(Cw *w, const Type *t) {
    if (w == NULL || t == NULL || t->kind != TY_ADT)
        return NULL;
    return adt_name(w, t);
}

/* A constructor applied to a function type is a closure type, never a pointer
   to a function pointer (language.md §7.6 Q123).  A borrow of one -- the
   non-escaping stack closure `ref((A) -> R)` / `mut((A) -> R)` -- is the
   two-pointer C struct `{ fn_ptr, env_ptr }` of §9.5, so it is spelled as one
   named typedef rather than `R (**)(A)`: every use (a field, a parameter, an
   array element) then has the same layout, and that layout is the two words
   layout_type models as LK_CLOSURE.  The owned `own`/`gc` forms are three
   words per §9.5 and are not spelled here yet. */
static char *closure_typedef(Cw *w, const Type *fn) {
    char *name = s_cat2(w, "sc_closure_", type_suffix(w, fn));

    if (cw_once_shared(w, name)) {
        const char *field = ctype_of_decl(w, fn, "fn");

        if (field == NULL)
            return NULL;
        cw_printf(w, CW_TYPES, "typedef struct { %s; void *env; } %s;\n",
                  field, name);
    }
    return name;
}

static char *slice_typedef(Cw *w, const Type *elem) {
    char *suffix = type_suffix(w, elem);
    char *name = s_cat2(w, "sc_slice_", suffix);

    if (cw_once_shared(w, name)) {
        Decl d = decl_of(w, elem);

        cw_include(w, "stddef.h", true);
        if (d.base != NULL) {
            const char *ptr = assemble(w, ptr_apply(w, d), "ptr");

            cw_printf(w, CW_TYPES, "typedef struct { %s; size_t len; } %s;\n",
                      ptr, name);
        }
    }
    return name;
}

/* ---- named tuple typedef (n10a) ---- */

static char *tuple_name(Cw *w, const Type *t) {
    Buf b;
    uint32_t i;

    b_init(&b, w);
    b_printf(&b, "sc_tuple_%u", t->n);
    for (i = 0; i < t->n; i++) {
        b_putc(&b, '_');
        b_puts(&b, type_suffix(w, t->kids[i]));
    }
    return b_done(&b);
}

const char *ctype_tuple_typedef(Cw *w, const Type *t) {
    Buf body;
    char *name;
    uint32_t i;

    if (w == NULL || t == NULL || t->kind != TY_TUPLE)
        return NULL;
    name = tuple_name(w, t);
    b_init(&body, w);
    b_puts(&body, "typedef struct {");
    for (i = 0; i < t->n; i++) {
        char field[16];
        const char *d;

        snprintf(field, sizeof field, "f%u", i);
        d = ctype_of_decl(w, t->kids[i], field);
        if (d == NULL)
            return NULL;
        b_putc(&body, ' ');
        b_puts(&body, d);
        b_putc(&body, ';');
    }
    b_puts(&body, " } ");
    b_puts(&body, name);
    b_puts(&body, ";\n");
    if (cw_once_shared(w, name))
        cw_printf(w, CW_TYPES, "%s", b_done(&body));
    return name;
}

static Decl decl_of(Cw *w, const Type *t) {
    Decl none = { NULL, NULL, NULL };
    Decl d;

    if (t == NULL)
        return none;
    switch (t->kind) {
    case TY_PRIM:
        return (Decl){ prim_ctype(w, (PrimKind)t->prim), "", "" };
    case TY_STR:
        cw_include(w, "safec_str.h", false);
        return (Decl){ s_dup(w, "sc_str"), "", "" };
    case TY_PTR:
        d = decl_of(w, t->elem);
        return d.base ? ptr_apply(w, d) : none;
    case TY_CONST: {
        const char *star;

        d = decl_of(w, t->elem);
        if (d.base == NULL)
            return none;
        /* LH-H8: `const` qualifies the object the declarator names.  When the
           element's declarator already carries a pointer (`pre`), that object
           is the pointer, so the qualifier belongs after its `*`:
           ptr(const(ptr(T))) is `T * const *`, not `const T **` — the latter
           is a pointer to pointer to const T, a different type that C would
           accept silently.  With no `*` to attach to, the base specifier is
           the named object: ptr(const(T)) is `const T *`.  (const(T) is E315
           anywhere else, so these two are the only shapes that reach here;
           the paren form `(*` covers a const function-pointer element.) */
        star = (d.pre != NULL) ? strchr(d.pre, '*') : NULL;
        if (star == NULL) {
            d.base = s_cat2(w, "const ", d.base);
        } else {
            /* The element has a pointer in its declarator, so the object being
               qualified is that pointer, and the qualifier belongs at the end
               of the declarator prefix (immediately before the name) where a
               later pointer level is appended after it. */
            d.pre = s_cat2(w, d.pre, " const ");
        }
        return d;
    }
    case TY_OWN:
    case TY_GC:
        if (cw_once(w, "ctype:own"))
            cw_printf(w, CW_TYPES,
                      "/* own/gc lower to plain T *; the native slice does not enforce ownership. */\n");
        d = decl_of(w, t->elem);
        return d.base ? ptr_apply(w, d) : none;
    case TY_REF:
    case TY_MUT: {
        const Type *e = t->elem ? ty_prune(t->elem) : NULL;

        /* A borrow of a function type is a closure, not a pointer to a
           function pointer (language.md §7.6 Q123, §9.5). */
        if (e && e->kind == TY_FN) {
            char *cn = closure_typedef(w, e);

            return cn ? (Decl){ cn, "", "" } : none;
        }
        d = decl_of(w, t->elem);
        return d.base ? ptr_apply(w, d) : none;
    }
    case TY_ARRAY: {
        uint64_t n = (t->len && t->len->k == CONST_VAL) ? t->len->val : 0;

        d = decl_of(w, t->elem);
        return d.base ? array_of(w, d, n) : none;
    }
    case TY_FN:
        return fn_of(w, t);
    case TY_TUPLE:
        return (Decl){ tuple_base(w, t), "", "" };
    case TY_ADT: {
        char *nm = adt_name(w, t);

        return nm ? (Decl){ nm, "", "" } : none;
    }
    case TY_SLICE:
    case TY_SLICE_MUT:
        return (Decl){ slice_typedef(w, t->elem), "", "" };
    default:
        return none;                        /* vec/mask/dyn/param: caller reports E600-slice */
    }
}

static char *assemble(Cw *w, Decl d, const char *name) {
    Buf b;
    const char *nm = name ? name : "";

    if (d.base == NULL)
        return NULL;
    b_init(&b, w);
    b_puts(&b, d.base);
    if ((d.pre && d.pre[0]) || nm[0]) {
        b_putc(&b, ' ');
        if (d.pre)
            b_puts(&b, d.pre);
        b_puts(&b, nm);
        if (d.post)
            b_puts(&b, d.post);
    } else if (d.post && d.post[0]) {
        b_putc(&b, ' ');
        b_puts(&b, d.post);
    }
    /* A qualifier is emitted with the space it needs before the name
       ("const "), which is a trailing space when there is no name: a type name
       never keeps one. */
    if (nm[0] == 0 && b.n > 0 && b.p[b.n - 1] == ' ')
        b.p[--b.n] = 0;
    return b_done(&b);
}

const char *ctype_of(Cw *w, const Type *t) {
    return assemble(w, decl_of(w, t), "");
}

const char *ctype_of_decl(Cw *w, const Type *t, const char *name) {
    return assemble(w, decl_of(w, t), name);
}

/* ---- stable suffix for the per-element slice typedef ---- */

static char *type_suffix(Cw *w, const Type *t) {
    if (t == NULL)
        return s_dup(w, "x");
    switch (t->kind) {
    case TY_PRIM:
        return s_dup(w, prim_name((PrimKind)t->prim));
    case TY_STR:
        return s_dup(w, "str");
    case TY_PTR:
        return s_cat2(w, "ptr_", type_suffix(w, t->elem));
    case TY_CONST:
        return s_cat2(w, "const_", type_suffix(w, t->elem));
    case TY_OWN:
        return s_cat2(w, "own_", type_suffix(w, t->elem));
    case TY_GC:
        return s_cat2(w, "gc_", type_suffix(w, t->elem));
    case TY_REF:
        return s_cat2(w, "ref_", type_suffix(w, t->elem));
    case TY_MUT:
        return s_cat2(w, "mut_", type_suffix(w, t->elem));
    case TY_ARRAY: {
        uint64_t n = (t->len && t->len->k == CONST_VAL) ? t->len->val : 0;

        return s_fmt(w, "arr%" PRIu64 "_%s", n, type_suffix(w, t->elem));
    }
    case TY_SLICE:
    case TY_SLICE_MUT:
        return s_cat2(w, "slice_", type_suffix(w, t->elem));
    case TY_TUPLE: {
        Buf b;
        uint32_t i;

        b_init(&b, w);
        b_printf(&b, "tuple%u", t->n);
        for (i = 0; i < t->n; i++) {
            b_putc(&b, '_');
            b_puts(&b, type_suffix(w, t->kids[i]));
        }
        return b_done(&b);
    }
    case TY_FN: {
        Buf b;
        uint32_t i;

        b_init(&b, w);
        b_printf(&b, "fn%u", t->n);
        if (t->aux & FN_VARIADIC)
            b_putc(&b, 'v');
        for (i = 0; i < t->n; i++) {
            b_putc(&b, '_');
            b_puts(&b, type_suffix(w, t->kids[i]));
        }
        b_puts(&b, "_ret_");
        b_puts(&b, type_suffix(w, t->elem));
        return b_done(&b);
    }
    case TY_ADT: {
        char *nm = adt_name(w, t);

        return nm ? nm : s_fmt(w, "adt%u", t->id);
    }
    default:
        return s_fmt(w, "k%u", t->kind);
    }
}

/* ---- layout assertions ---- */

static unsigned adt_flags(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;

    return (h && h->flags) ? h->flags(h->self, t->decl, NULL) : 0;
}
/* A payloadless enum without `: T` is emitted as a real C `enum`, whose
   width is the C implementation's int width, while layout_enum models the
   tag by variant count.  The two cannot agree in portable C, so no size/align
   check is registered for that form.  With `: T` (Q200, ISS-207) the enum is
   `typedef T' E;` and its layout is T's, so it is checked like any other
   aggregate; a payload enum is a struct and is checked. */
static bool bare_enum(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    uint32_t nv, v;

    if (t->kind != TY_ADT || !(adt_flags(w, t) & ADF_ENUM))
        return false;
    if (h == NULL || h->nvariants == NULL || h->variant_nfields == NULL)
        return false;
    nv = h->nvariants(h->self, t->decl);
    for (v = 0; v < nv; v++)
        if (h->variant_nfields(h->self, t, v) != 0)
            return false;
    return true;
}

static bool enum_has_under(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;

    return enum_under_prim_type(h, t) != P_VOID;
}

static void check_offset(Cw *w, const char *cn, const char *field, uint64_t off) {
    char *expr = s_fmt(w, "offsetof(%s, %s)", cn, field);
    char *what = s_fmt(w, "%s.%s offset", cn, field);

    cw_layout_chk(w, LC_OFFSET, expr, off, what);
}

void ctype_layout_checks(Cw *w, const Type *t, const char *cname_for_checks) {
    const LayoutModel *m = model_of(w);
    TyCtx *tc = cw_tyctx(w);
    const LayoutTypeOps *ops;
    const char *cn;
    Layout l;
    char *expr, *what;
    uint32_t i;

    if (w == NULL || t == NULL || m == NULL || tc == NULL)
        return;
    ops = tc_layout_ops(tc);
    if (!layout_type(m, ops, t, cw_arena(w), &l))
        return;
    cn = cname_for_checks ? cname_for_checks : ctype_of(w, t);
    if (cn == NULL)
        return;
    if (bare_enum(w, t) && !enum_has_under(w, t))
        return;

    expr = s_fmt(w, "sizeof(%s)", cn);
    what = s_fmt(w, "%s size", cn);
    cw_layout_chk(w, LC_SIZE, expr, l.size, what);
    expr = s_fmt(w, "_Alignof(%s)", cn);
    what = s_fmt(w, "%s align", cn);
    cw_layout_chk(w, LC_ALIGN, expr, l.align, what);

    if (t->kind == TY_TUPLE) {
        cw_include(w, "stddef.h", true);
        for (i = 0; i < l.n; i++) {
            char field[16];

            snprintf(field, sizeof field, "f%u", i);
            check_offset(w, cn, field, l.off ? l.off[i] : 0);
        }
    } else if (t->kind == TY_ADT && (adt_flags(w, t) & (ADF_STRUCT | ADF_UNION))) {
        const TyHost *h = tyctx_host(tc);
        uint32_t n = (h && h->nfields) ? h->nfields(h->self, t) : 0;

        cw_include(w, "stddef.h", true);
        for (i = 0; i < n; i++) {
            const char *field = NULL;
            Sym s;

            if (h && h->field_name) {
                s = h->field_name(h->self, t->decl, i);
                field = s ? tyctx_sym_str(tc, s) : NULL;
            }
            if (field == NULL || field[0] == 0)
                continue;
            check_offset(w, cn, field, l.off ? l.off[i] : 0);
        }
    }
}

void ctype_bind(Cw *w, TyCtx *tc, const char *unit_canon) {
    cw_set_tyctx(w, tc);
    cw_set_unit_path(w, unit_canon);
}
