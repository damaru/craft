#include "lower/ctype.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lower/cint.h"
#include "lower/enum_c.h"
#include "lower/mangle.h"
#include "sema/hir.h"
#include "sema/modules.h"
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

        cw_include(w, "sys/types.h", true);
        return s_dup(w, ci ? ci->ctype : "ptrdiff_t");
    }
    case P_F32: return s_dup(w, "float");
    case P_F64: return s_dup(w, "double");
    case P_BOOL:
        /* spec/language.md §4.1 spells `bool` as C's `bool` from
           <stdbool.h>, and §6.4 lists that header among the ones the
           generated code includes when it needs them. The header is in the
           freestanding C99 set (C99 4p6, Q172), so this keeps the promise the
           spec makes on both hosted and freestanding targets. The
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
           prepended. That is invisible while `pre` is a run of `*`, and it is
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
       alignment of one `uint8_t` (1, 1) whatever T is. The element type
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
   definition is emitted on first use (from_int). */
void emit_adt_instance(Cw *w, const Type *t, const char *tag);
void emit_prelude_adt(Cw *w, const Type *t, const char *tag);

/* Q74: a hand-written `extern "C" { type NAME; }` declares an opaque C
   struct tag with no typedef. It is emitted as `struct NAME;` and spelled
   `struct NAME`; cinclude declarations (DF_CINCLUDE) keep their C typedef
   name, and the compiler-provided C99 table (FILE) keeps the name its
   header declares. */
static bool hand_opaque(Cw *w, const Type *t) {
    const HirDef *d = t ? (const HirDef *)t->decl : NULL;

    if (!w || !d || d->kind != DK_FOREIGN_TYPE)
        return false;
    if (d->flags & DF_CINCLUDE)
        return false;
    if (d->unit && unit_is_compiler_provided(d->unit))
        return false;
    return true;
}

static char *opaque_name(Cw *w, const Type *t, const char *nm) {
    if (hand_opaque(w, t)) {
        char key[512];
        char *spelled = s_fmt(w, "struct %s", nm);

        snprintf(key, sizeof key, "cty:opaque:%s", nm);
        if (cw_once_shared(w, key))
            cw_printf(w, CW_TYPES_FWD, "struct %s;\n", nm);
        return spelled;
    }
    return s_dup(w, nm);
}

static const char *cinc_exact_cname(const Type *t) {
    const HirDef *d = t ? (const HirDef *)(const void *)t->decl : NULL;

    if (d && (d->flags & DF_CINCLUDE) != 0 && d->cname && d->cname[0])
        return d->cname;
    return NULL;
}

static char *adt_name(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h;
    const char *nm;
    Mangler *m;
    Sym s;
    const char *exact = cinc_exact_cname(t);

    if (exact)
        return s_dup(w, exact);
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
        return opaque_name(w, t, nm);   /* Q74: hand-written opaque is struct NAME */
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
   to a function pointer (language.md §7.6 Q123). A borrow of one -- the
   non-escaping stack closure `ref((A) -> R)` / `mut((A) -> R)` -- is the
   two-pointer C struct `{ fn_ptr, env_ptr }` of §9.5, so it is spelled as one
   named typedef rather than `R (**)(A)`: every use (a field, a parameter, an
   array element) then has the same layout, and that layout is the two words
   layout_type models as LK_CLOSURE. The owned `own`/`gc` forms are three
   words per §9.5 and are not spelled here yet. */
static char *closure_typedef(Cw *w, const Type *fn) {
    char *name = s_cat2(w, "sc_closure_", type_suffix(w, fn));

    if (cw_once_shared(w, name)) {
        Decl r = decl_of(w, fn->elem ? fn->elem : ty_prim(cw_tyctx(w), P_VOID));
        Buf p, q;
        Decl f;
        uint32_t i;

        if (r.base == NULL)
            return NULL;
        b_init(&p, w);
        b_puts(&p, "void *");
        for (i = 0; i < fn->n; i++) {
            const char *s = ctype_of(w, fn->kids[i]);

            b_puts(&p, ", ");
            b_puts(&p, s ? s : "void");
        }
        if (fn->aux & FN_VARIADIC)
            b_puts(&p, ", ...");
        b_init(&q, w);
        b_puts(&q, ")(");
        b_puts(&q, b_done(&p));
        b_putc(&q, ')');
        if (r.post && r.post[0])
            b_puts(&q, r.post);
        f.base = r.base;
        f.pre = s_cat2(w, r.pre ? r.pre : "", "(*");
        f.post = b_done(&q);
        cw_printf(w, CW_TYPES, "typedef struct { %s; void *env; } %s;\n",
                  assemble(w, f, "fn"), name);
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
        cw_include(w, "craft_str.h", false);
        return (Decl){ s_dup(w, "sc_str"), "", "" };
    case TY_PTR:
        d = decl_of(w, t->elem);
        return d.base ? ptr_apply(w, d) : none;
    case TY_CONST: {
        const char *star;

        d = decl_of(w, t->elem);
        if (d.base == NULL)
            return none;
        /* LH-H8: `const` qualifies the object the declarator names. When the
           element's declarator already carries a pointer (`pre`), that object
           is the pointer, so the qualifier belongs after its `*`:
           ptr(const(ptr(T))) is `T * const *`, not `const T **` — the latter
           is a pointer to pointer to const T, a different type that C would
           accept silently. With no `*` to attach to, the base specifier is
           the named object: ptr(const(T)) is `const T *`. (const(T) is E315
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
   tag by variant count. The two cannot agree in portable C, so no size/align
   check is registered for that form. With `: T` (Q200) the enum is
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

bool ctype_atomic_bits(Cw *w, const Type *t, unsigned *bits) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    const Type *p = t ? ty_prune(t) : NULL;
    const Type *arg;
    const LayoutTypeOps *ops;
    const LayoutModel *m;
    Sym nm;
    const char *s;
    Layout l;

    if (bits)
        *bits = 0;
    if (!w || !tc || !h || !h->name || !p || p->kind != TY_ADT || !p->decl ||
        p->n != 1 || !p->kids || !p->kids[0])
        return false;
    nm = h->name(h->self, p->decl);
    s = nm ? tyctx_sym_str(tc, nm) : NULL;
    if (!s || strcmp(s, "Atomic") != 0)
        return false;
    arg = ty_prune(p->kids[0]);
    ops = tc_layout_ops(tc);
    m = model_of(w);
    if (!ops || !m || !layout_type(m, ops, arg, cw_arena(w), &l))
        return false;
    switch (l.size) {
    case 1: if (bits) *bits = 8; return true;
    case 2: if (bits) *bits = 16; return true;
    case 4: if (bits) *bits = 32; return true;
    case 8: if (bits) *bits = 64; return true;
    default: return false;
    }
}

static bool layout_is_jmpbuf(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    Sym nm;
    const char *s;

    if (!h || !h->name || !t || t->kind != TY_ADT || !t->decl)
        return false;
    nm = h->name(h->self, t->decl);
    s = nm ? tyctx_sym_str(tc, nm) : NULL;
    return s && strcmp(s, "JmpBuf") == 0;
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
    if (layout_is_jmpbuf(w, t))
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
    cw_include(w, "craft_base.h", true);
    expr = s_fmt(w, "SC_ALIGNOF(%s)", cn);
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

/* ==========================================================================
 * lower SIR type layer (cty_*): D5, Q68, Q200, Q205.
 *
 * The spellings here are separate from the HIR emitter's ctype_of: arrays
 * are named struct wrappers, tuples use _0/_1 members, payload enums carry
 * `tag` and `union u`, ref(T) is const-qualified, and helper type names are
 * built through the mangler's H component.
 * ======================================================================== */

#include "lower/ctype_int.h"
#include "lower/emit_int.h"
#include "lower/names_int.h"
#include "sema/typer.h"

const char *name_unit_path_of(const struct HirDef *d, const Cw *w);

/* Strip the leading "sc_" when the result is used as a mangling argument. */
static const char *cty_no_prefix(const char *s) {
    if (s && strncmp(s, "sc_", 3) == 0)
        return s + 3;
    return s ? s : "";
}

static const char *cty_sym_text(const TyCtx *tc, Sym s) {
    if (!s)
        return "";
    if (tc)
        return tyctx_sym_str(tc, s);
    {
        const char *p = intern_str_any(s);

        return p ? p : "";
    }
}

static void cty_mg_args(Mangler *m, Cw *w, const Type *const *targs, uint32_t n,
                        const ConstTerm *const *cargs, uint32_t nc) {
    uint32_t i;

    if (n == 0 && nc == 0)
        return;
    mg_gen_begin(m);
    for (i = 0; i < n; i++) {
        const char *code = cty_type_code(w, targs[i]);

        mg_arg_type(m, code ? code : "P3err");
    }
    for (i = 0; i < nc; i++) {
        const ConstTerm *c = cargs[i];
        int64_t v = 0;
        bool uns = false;

        if (c) {
            if (c->k == CONST_VAL) {
                v = (int64_t)c->val;
                uns = false;
            } else if (c->k == CONST_NEUTRAL) {
                v = (int64_t)c->nf_hash;
            } else if (c->k == CONST_VAR) {
                v = (int64_t)c->val;
            } else {
                v = (int64_t)c->idx;
            }
        }
        mg_arg_const(m, v, uns);
    }
    mg_gen_end(m);
}

const char *cty_helper_name(Cw *w, const char *op, const Type *const *targs,
                            uint32_t n, const ConstTerm *const *cargs, uint32_t nc) {
    Mangler *m;
    const char *name;

    if (!w || !op)
        return NULL;
    m = mg_new(cw_arena(w));
    mg_helper(m, op);
    cty_mg_args(m, w, targs, n, cargs, nc);
    name = mg_finish(m);
    return name;
}

static char *cty_helper_code(Cw *w, const char *op, const Type *const *targs,
                             uint32_t n, const ConstTerm *const *cargs, uint32_t nc) {
    const char *full = cty_helper_name(w, op, targs, n, cargs, nc);

    return full ? (char *)cty_no_prefix(full) : s_dup(w, "H4err");
}

static bool cty_type_is_closure(const Type *t) {
    const Type *e;

    if (!t)
        return false;
    if (t->kind != TY_REF && t->kind != TY_MUT && t->kind != TY_OWN && t->kind != TY_GC)
        return false;
    e = t->elem ? ty_prune(t->elem) : NULL;
    return e && e->kind == TY_FN;
}

/* ---- trait-object C names and wrapper typedefs ---- */

static const char *cty_req_text(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    Sym s = (h && h->name && t && t->decl) ? h->name(h->self, t->decl) : 0;
    const char *nm = s ? cty_sym_text(tc, s) : NULL;

    return (nm && nm[0]) ? nm : "req";
}

/* Deterministic name component for the protocol a trait object erases:
   its defining unit path and declaration name, mangled. */
static const char *cty_dyn_req_base(Cw *w, const Type *t) {
    Mangler *m;
    const char *path;

    if (!w || !t)
        return "sc_req";
    m = mg_new(cw_arena(w));
    path = name_unit_path_of((const struct HirDef *)t->decl, w);
    if (path && *path)
        mg_unit_path(m, path);
    mg_comp(m, MK_TYPE, cty_req_text(w, t));
    return mg_finish(m);
}

/* A type argument code for an ADT: always a valid C identifier, including
 * hand-written opaque `extern "C"` types whose C spelling is `struct NAME`
 * (with a space) and therefore cannot appear inside a mangled helper name
 * (`[N]ptr VkImage`, `Result(ptr VkImage, E)`,...). */
static bool cty_ident_ok(const char *s) {
    if (!s || !*s)
        return false;
    if (!((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z') || s[0] == '_'))
        return false;
    for (size_t i = 1; s[i]; i++)
        if (!((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= 'a' && s[i] <= 'z') ||
              (s[i] >= '0' && s[i] <= '9') || s[i] == '_'))
            return false;
    return true;
}

static const char *cty_adt_code(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h = tc ? tyctx_host(tc) : NULL;
    Sym s;
    const char *nm, *path, *exact;
    Mangler *m;
    bool opaque;

    if (!w || !t || t->kind != TY_ADT)
        return s_dup(w, "P3err");
    exact = cinc_exact_cname(t);
    /* `struct NAME` / `union NAME` / `enum NAME` (from a cinclude'd tag
       without a typedef) is a valid C type spelling but not an identifier,
       so it cannot be embedded in a mangled helper name. Fall through to
       the name for those. */
    if (exact && cty_ident_ok(exact))
        return s_dup(w, exact);
    if (!h || !h->name)
        return s_dup(w, "P3err");
    s = h->name(h->self, t->decl);
    nm = s ? cty_sym_text(tc, s) : NULL;
    if (!nm || !nm[0])
        return s_dup(w, "P3err");
    opaque = h->flags && (h->flags(h->self, t->decl, NULL) & ADF_OPAQUE);
    m = mg_new(cw_arena(w));
    if (cw_hir_units(w))
        path = name_unit_path_of((const struct HirDef *)t->decl, w);
    else
        path = cw_unit_path(w);
    if (path && path[0])
        mg_unit_path(m, path);
    mg_comp(m, MK_TYPE, nm);
    if (!opaque)
        cty_mg_args(m, w, t->kids, t->n, t->cargs, t->nct);
    return cty_no_prefix(mg_finish(m));
}

const char *cty_type_code(Cw *w, const Type *t) {
    if (!w || !t)
        return s_dup(w, "P3err");
    switch (t->kind) {
    case TY_PRIM: {
        const char *pn = prim_name((PrimKind)t->prim);
        Buf b;

        b_init(&b, w);
        b_putc(&b, 'P');
        b_printf(&b, "%u", (unsigned)strlen(pn));
        b_puts(&b, pn);
        return b_done(&b);
    }
    case TY_STR:
        return s_dup(w, "P3str");
    case TY_ADT:
        return cty_adt_code(w, t);
    case TY_PTR: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_helper_code(w, "ptr", a, 1, NULL, 0);
    }
    case TY_CONST: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_helper_code(w, "const", a, 1, NULL, 0);
    }
    case TY_OWN: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_type_is_closure(t) ? cty_helper_code(w, "closure_own", a, 1, NULL, 0)
                                      : cty_helper_code(w, "own", a, 1, NULL, 0);
    }
    case TY_GC: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_type_is_closure(t) ? cty_helper_code(w, "closure_gc", a, 1, NULL, 0)
                                      : cty_helper_code(w, "gc", a, 1, NULL, 0);
    }
    case TY_REF: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_type_is_closure(t) ? cty_helper_code(w, "closure_ref", a, 1, NULL, 0)
                                      : cty_helper_code(w, "ref", a, 1, NULL, 0);
    }
    case TY_MUT: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_type_is_closure(t) ? cty_helper_code(w, "closure_mut", a, 1, NULL, 0)
                                      : cty_helper_code(w, "mut", a, 1, NULL, 0);
    }
    case TY_SLICE:
    case TY_SLICE_MUT: {
        const Type *a[1];

        a[0] = t->elem;
        return cty_helper_code(w, "slice", a, 1, NULL, 0);
    }
    case TY_ARRAY: {
        const Type *a[1];
        const ConstTerm *c[1];

        a[0] = t->elem;
        c[0] = t->len;
        return cty_helper_code(w, "array", a, 1, c, 1);
    }
    case TY_TUPLE:
        return cty_helper_code(w, "tuple", t->kids, t->n, NULL, 0);
    case TY_FN: {
        const Type **a;
        uint32_t i;
        char *r;

        a = arena_alloc(cw_arena(w), (size_t)(t->n + 1) * sizeof *a);
        for (i = 0; i < t->n; i++)
            a[i] = t->kids[i];
        a[t->n] = t->elem;
        r = cty_helper_code(w, "fn", a, t->n + 1, NULL, 0);
        return r;
    }
    case TY_VEC: {
        const Type *a[1];
        const ConstTerm *c[1];

        a[0] = t->elem;
        c[0] = t->len;
        return cty_helper_code(w, "vec", a, 1, c, 1);
    }
    case TY_MASK: {
        const ConstTerm *c[1];

        c[0] = t->len;
        return cty_helper_code(w, "mask", NULL, 0, c, 1);
    }
    case TY_DYN: {
        const char *rb = cty_dyn_req_base(w, t);
        const char *pc = (t->kids && t->n) ? cty_type_code(w, t->kids[0]) : "none";
        Buf b;

        b_init(&b, w);
        b_printf(&b, "H3dyn%u%u%s_%u%s", (unsigned)(t->aux & 3u),
                 (unsigned)strlen(rb), rb, (unsigned)strlen(pc), pc);
        return b_done(&b);
    }
    default:
        return s_dup(w, "P3err");
    }
}

static char *cty_adt_name(Cw *w, const Type *t) {
    TyCtx *tc = cw_tyctx(w);
    const TyHost *h;
    Sym s;
    const char *nm, *path;
    Mangler *m;

    if (!w || !t || t->kind != TY_ADT)
        return NULL;
    {
        const char *exact = cinc_exact_cname(t);

        if (exact)
            return s_dup(w, exact);
    }
    tc = cw_tyctx(w);
    h = tc ? tyctx_host(tc) : NULL;
    if (!h || !h->name)
        return NULL;
    s = h->name(h->self, t->decl);
    if (!s)
        return NULL;
    nm = cty_sym_text(tc, s);
    if (!nm || !nm[0])
        return NULL;
    if (h->flags && (h->flags(h->self, t->decl, NULL) & ADF_OPAQUE))
        return opaque_name(w, t, nm);
    if (cw_hir_units(w))
        path = name_unit_path_of((const struct HirDef *)t->decl, w);
    else
        path = cw_unit_path(w);
    m = mg_new(cw_arena(w));
    if (path && path[0])
        mg_unit_path(m, path);
    mg_comp(m, MK_TYPE, nm);
    cty_mg_args(m, w, t->kids, t->n, t->cargs, t->nct);
    return (char *)mg_finish(m);
}

const char *cty_adt_tag(Cw *w, const Type *t) {
    if (!w || !t || t->kind != TY_ADT)
        return NULL;
    return cty_adt_name(w, t);
}

/* Vtable struct tag for a trait object's protocol. Forward-declared on
   first use so the object typedef can name a pointer to it before
   lower/vtable.c defines the struct from the protocol's operations. */
const char *cty_vtable_name(Cw *w, const Type *t) {
    const char *base;
    char *name, *key;

    if (!w || !t || t->kind != TY_DYN)
        return NULL;
    base = cty_dyn_req_base(w, t);
    name = s_fmt(w, "sc_vt_%s", base);
    key = s_fmt(w, "ctyvtfwd:%s", base);
    if (cw_once_shared(w, key))
        cw_printf(w, CW_TYPES_FWD, "typedef struct %s %s;\n", name, name);
    return name;
}

/* The C struct typedef of one trait-object mode. All three modes have the
   two-field layout of spec/generics.md §5: data pointer then vtable pointer
   (dyn_ref's data is const, the other modes' is not). */
const char *cty_dyn_name(Cw *w, const Type *t) {
    const char *base, *vt;
    char *ref, *mut, *own, *key;
    DynKind k;

    if (!w || !t || t->kind != TY_DYN)
        return NULL;
    base = cty_dyn_req_base(w, t);
    vt = cty_vtable_name(w, t);
    if (!vt)
        return NULL;
    ref = s_fmt(w, "sc_dyn_ref_%s", base);
    mut = s_fmt(w, "sc_dyn_mut_%s", base);
    own = s_fmt(w, "sc_dyn_own_%s", base);
    key = s_fmt(w, "ctydynty:%s", base);
    if (cw_once_shared(w, key)) {
        cw_printf(w, CW_TYPES,
                  "typedef struct %s { const void *data; const %s *vt; } %s;\n"
                  "typedef struct %s { void *data; const %s *vt; } %s;\n"
                  "typedef struct %s { void *data; const %s *vt; } %s;\n",
                  ref, vt, ref, mut, vt, mut, own, vt, own);
    }
    k = (DynKind)(t->aux & 3u);
    switch (k) {
    case DYN_REF: return ref;
    case DYN_MUT: return mut;
    case DYN_OWN: return own;
    }
    return ref;
}

/* Static vtable constant for one (protocol, payload) pair. */
const char *cty_dyn_vtable_var(Cw *w, const Type *t, const Type *payload) {
    const char *base, *pc;

    if (!w || !t)
        return NULL;
    base = cty_dyn_req_base(w, t);
    pc = payload ? cty_type_code(w, payload) : "void";
    return s_fmt(w, "sc_vtbl_%s_%s", base, pc ? pc : "void");
}

/* Call thunk of one protocol operation for one (protocol, payload). */
const char *cty_dyn_thunk_name(Cw *w, const Type *t, const Type *payload,
                               uint32_t opi) {
    const char *base, *pc;

    if (!w || !t)
        return NULL;
    base = cty_dyn_req_base(w, t);
    pc = payload ? cty_type_code(w, payload) : "void";
    return s_fmt(w, "sc_dynth_%s_%s_%u", base, pc ? pc : "void",
                 (unsigned)opi);
}

/* Drop thunk of one (protocol, payload) vtable (generics.md §5). */
const char *cty_dyn_drop_thunk_name(Cw *w, const Type *t, const Type *payload) {
    const char *base, *pc;

    if (!w || !t)
        return NULL;
    base = cty_dyn_req_base(w, t);
    pc = payload ? cty_type_code(w, payload) : "void";
    return s_fmt(w, "sc_dynth_%s_%s_drop", base, pc ? pc : "void");
}

/* ---- new declarator machinery ---- */

static Decl cty_decl_of(Cw *w, const Type *t, bool complete);

static Decl cty_apply_const(Cw *w, Decl d) {
    const char *star;

    if (!d.base)
        return d;
    star = (d.pre != NULL) ? strchr(d.pre, '*') : NULL;
    if (star == NULL) {
        d.base = s_cat2(w, "const ", d.base);
    } else {
        d.pre = s_cat2(w, d.pre, " const ");
    }
    return d;
}

static Decl cty_fn_of(Cw *w, const Type *t) {
    Decl r = cty_decl_of(w, t->elem, true);
    Decl f;
    Buf p, q;
    uint32_t i;

    if (!r.base)
        return r;
    b_init(&p, w);
    if (t->n == 0)
        b_puts(&p, "void");
    for (i = 0; i < t->n; i++) {
        const char *s = cty_name(w, t->kids[i]);

        if (i != 0)
            b_puts(&p, ", ");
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

static Decl cty_decl_of(Cw *w, const Type *t, bool complete) {
    Decl none = { NULL, NULL, NULL };
    Decl d;

    if (!w || !t)
        return none;
    switch (t->kind) {
    case TY_PRIM:
        return (Decl){ prim_ctype(w, (PrimKind)t->prim), "", "" };
    case TY_STR:
        cty_agg_str(w);
        return (Decl){ s_dup(w, "sc_str"), "", "" };
    case TY_PTR:
        d = cty_decl_of(w, t->elem, false);
        return d.base ? ptr_apply(w, d) : none;
    case TY_CONST:
        d = cty_decl_of(w, t->elem, complete);
        return d.base ? cty_apply_const(w, d) : none;
    case TY_OWN:
    case TY_GC:
        if (cty_type_is_closure(t)) {
            const char *cn = cty_agg_closure(w, t);

            return cn ? (Decl){ (char *)cn, "", "" } : none;
        }
        d = cty_decl_of(w, t->elem, false);
        return d.base ? ptr_apply(w, d) : none;
    case TY_REF:
    case TY_MUT:
        if (cty_type_is_closure(t)) {
            const char *cn = cty_agg_closure(w, t);

            return cn ? (Decl){ (char *)cn, "", "" } : none;
        }
        d = cty_decl_of(w, t->elem, false);
        if (!d.base)
            return none;
        if (t->kind == TY_REF)
            d = cty_apply_const(w, d);
        return ptr_apply(w, d);
    case TY_ARRAY: {
        const char *nm = cty_agg_array(w, t);

        return nm ? (Decl){ (char *)nm, "", "" } : none;
    }
    case TY_SLICE:
    case TY_SLICE_MUT: {
        const char *nm = cty_agg_slice(w, t);

        return nm ? (Decl){ (char *)nm, "", "" } : none;
    }
    case TY_TUPLE: {
        const char *nm = cty_agg_tuple(w, t);

        return nm ? (Decl){ (char *)nm, "", "" } : none;
    }
    case TY_DYN: {
        const char *nm = cty_dyn_name(w, t);

        return nm ? (Decl){ (char *)nm, "", "" } : none;
    }
    case TY_FN:
        return cty_fn_of(w, t);
    case TY_ADT: {
        const char *tag = cty_adt_tag(w, t);

        if (!tag)
            return none;
        if (complete)
            (void)cty_order_ensure(w, t);
        else
            cty_agg_forward(w, t, tag);
        return (Decl){ (char *)tag, "", "" };
    }
    default:
        return none;
    }
}

const char *cty_name(Cw *w, const Type *t) {
    return assemble(w, cty_decl_of(w, t, true), "");
}

const char *cty_closure_fn_decl(Cw *w, const Type *fn, const char *name) {
    Decl r, f;
    Buf p, q;
    uint32_t i;

    if (!w || !fn)
        return NULL;
    fn = ty_prune(fn);
    if (!fn || fn->kind != TY_FN)
        return NULL;
    r = cty_decl_of(w, fn->elem, true);
    if (r.base == NULL)
        return NULL;
    b_init(&p, w);
    b_puts(&p, "void *");
    for (i = 0; i < fn->n; i++) {
        const char *s = cty_name(w, fn->kids[i]);

        b_puts(&p, ", ");
        b_puts(&p, s ? s : "void");
    }
    if (fn->aux & FN_VARIADIC)
        b_puts(&p, ", ...");
    b_init(&q, w);
    b_puts(&q, ")(");
    b_puts(&q, b_done(&p));
    b_putc(&q, ')');
    if (r.post && r.post[0])
        b_puts(&q, r.post);
    f.base = r.base;
    f.pre = s_cat2(w, r.pre ? r.pre : "", "(*");
    f.post = b_done(&q);
    return assemble(w, f, name);
}

const char *cty_decl(Cw *w, const Type *t, const char *name) {
    return assemble(w, cty_decl_of(w, t, true), name);
}

char *cty_decl_array_member(Cw *w, const Type *elem, uint64_t n, const char *name) {
    Decl d = cty_decl_of(w, elem, true);
    Buf x;

    if (!d.base)
        return NULL;
    if (n == 0)
        return s_fmt(w, "uint8_t %s[1]", name ? name : "");
    b_init(&x, w);
    b_puts(&x, d.base);
    if (d.pre && d.pre[0]) {
        b_putc(&x, ' ');
        b_puts(&x, d.pre);
    } else if (name && name[0]) {
        b_putc(&x, ' ');
    }
    b_puts(&x, name ? name : "");
    b_printf(&x, "[%llu]", (unsigned long long)n);
    if (d.post)
        b_puts(&x, d.post);
    return b_done(&x);
}

char *cty_decl_ptr(Cw *w, const Type *elem, const char *name) {
    Decl d = cty_decl_of(w, elem, false);

    if (!d.base)
        return NULL;
    return assemble(w, ptr_apply(w, d), name);
}

char *cty_decl_const_ptr(Cw *w, const Type *elem, const char *name) {
    Decl d = cty_decl_of(w, elem, false);

    if (!d.base)
        return NULL;
    d = cty_apply_const(w, d);
    return assemble(w, ptr_apply(w, d), name);
}

/* ---- public wrappers ---- */

void cty_define(Cw *w, const Type *t) {
    if (w && t)
        (void)cty_order_ensure(w, t);
}

bool cty_define_all(Cw *w, const Type *const *roots, size_t n) {
    if (!w)
        return false;
    return cty_order_roots(w, roots, n);
}

const char *cty_array_name(Cw *w, const Type *t) {
    return t && t->kind == TY_ARRAY ? cty_agg_array(w, t) : NULL;
}

const char *cty_slice_name(Cw *w, const Type *t) {
    return (t && (t->kind == TY_SLICE || t->kind == TY_SLICE_MUT))
               ? cty_agg_slice(w, t)
               : NULL;
}

const char *cty_tuple_name(Cw *w, const Type *t) {
    return t && t->kind == TY_TUPLE ? cty_agg_tuple(w, t) : NULL;
}

const char *cty_closure_name(Cw *w, const Type *t) {
    return cty_type_is_closure(t) ? cty_agg_closure(w, t) : NULL;
}

const char *emit_type_name(Emit *e, Type *t) {
    return (e && e->cw) ? cty_name(e->cw, t) : NULL;
}
