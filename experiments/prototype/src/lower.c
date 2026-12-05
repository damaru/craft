/* C99 lowering of a type-checked SafeC program (M3; spec Q32, spike-cat.md).
 * Reads the Node.ty annotations that the checker leaves on the tree. */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lower.h"
#include "types.h"

typedef struct Sb {
    char *p;
    size_t n, cap;
} Sb;

/* A slice (key: element C type) or an array (key: element C type, n: length). */
typedef struct Ent {
    const char *key;
    unsigned long long n;
    const char *name;
    int done;
} Ent;

/* An owner local or parameter in a scope: its C name and type; its drop flag is safec_lv_NAME. */
typedef struct OwnRef {
    const char *nm;
    const Type *t;
} OwnRef;

typedef struct Scope {
    OwnRef *v;
    int n, cap;
} Scope;

/* An enclosing loop: break and continue are gotos to labels the loop emits when used (a C break
   inside a match's switch would leave only the switch). nsc is the scope depth at the loop. */
typedef struct LoopCtx {
    struct LoopCtx *up;
    int nsc, id, brk, cont;
} LoopCtx;

typedef struct Lw {
    Arena *ar;
    const Node *prog;
    const char *file;
    FILE *err;
    int nerr;
    Sb defs, fwd, slc, help, agg, protos, funcs, dproto, dbody;
    const Node **dr;
    int ndr, capdr;
    Scope *sc;
    int nsc, capsc;
    Ent *sl;
    int nsl, capsl;
    Ent *arr;
    int narr, caparr;
    Ent *at;
    int nat, capat;
    const Node **st;
    int nst, capst;
    int nloop;
    LoopCtx *loop;
} Lw;

static const char *const c_reserved[] = {
    "auto", "break", "case", "char", "const", "continue", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if", "inline",
    "int", "long", "register", "restrict", "return", "short", "signed",
    "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned",
    "void", "volatile", "while", "bool", "true", "false", "NULL", "errno",
    "stdin", "stdout", "stderr", "exit", "abort", "calloc", "fprintf", "fputs",
    "strerror", "size_t",
};

static const char HELP_BASE[] =
    "static inline void safec_oob(void)\n"
    "{\n"
    "    fputs(\"safec: index out of range\\n\", stderr);\n"
    "    exit(2);\n"
    "}\n\n"
    "static inline void safec_trap(const char *what)\n"
    "{\n"
    "    fprintf(stderr, \"safec: trap: %s\\n\", what);\n"
    "    exit(2);\n"
    "}\n\n"
    "static inline uint64_t safec_incl(uint64_t h)\n"
    "{\n"
    "    if (h == ~(uint64_t)0)\n"
    "        safec_oob();\n"
    "    return h + 1;\n"
    "}\n\n"
    "static inline void *safec_alloc(size_t n, size_t sz)\n"
    "{\n"
    "    void *p = calloc(n, sz);\n\n"
    "    if (!p) {\n"
    "        fputs(\"safec: out of memory\\n\", stderr);\n"
    "        abort();\n"
    "    }\n"
    "    return p;\n"
    "}\n\n"
    "static inline void *safec_alloc_copy(const void *src, size_t sz)\n"
    "{\n"
    "    unsigned char *d = safec_alloc(1, sz);\n"
    "    const unsigned char *s = src;\n\n"
    "    for (size_t i = 0; i < sz; i++)\n"
    "        d[i] = s[i];\n"
    "    return d;\n"
    "}\n\n";

/* C99 standard headers (spec/language.md section 13.3). A header is included only when
   the output uses a name it declares; no POSIX headers are ever included. */
static const char *const HEADER_STDINT = "stdint.h";
static const char *const HEADER_STDIO = "stdio.h";
static const char *const HEADER_ERRNO = "errno.h";
/* C99 standard library functions and the one header that declares each (spec 13.3, Q33).
   A foreign declaration whose name is listed here gets no prototype: the header declares it. */
static const struct {
    const char *name;
    const char *header;
    const char *ptr_ctype;   /* C type of the first pointer parameter, or NULL when the SafeC type matches */
} c99_std[] = {
    {"printf", "stdio.h", "const char *"}, {"fprintf", "stdio.h", NULL}, {"sprintf", "stdio.h", NULL},
    {"snprintf", "stdio.h", NULL}, {"puts", "stdio.h", "const char *"}, {"fputs", "stdio.h", "const char *"},
    {"putchar", "stdio.h", NULL}, {"fputc", "stdio.h", NULL}, {"getchar", "stdio.h", NULL},
    {"fgets", "stdio.h", NULL}, {"fopen", "stdio.h", "const char *"}, {"fclose", "stdio.h", NULL},
    {"fread", "stdio.h", NULL}, {"fwrite", "stdio.h", NULL}, {"fflush", "stdio.h", NULL},
    {"fgetc", "stdio.h", NULL},
    {"scanf", "stdio.h", "const char *"},
    {"malloc", "stdlib.h", NULL}, {"calloc", "stdlib.h", NULL}, {"realloc", "stdlib.h", NULL},
    {"free", "stdlib.h", NULL}, {"abort", "stdlib.h", NULL}, {"exit", "stdlib.h", NULL},
    {"atoi", "stdlib.h", "const char *"}, {"abs", "stdlib.h", NULL},
    {"memcpy", "string.h", NULL}, {"memmove", "string.h", NULL}, {"memset", "string.h", NULL},
    {"memcmp", "string.h", NULL}, {"strlen", "string.h", "const char *"},
    {"strcmp", "string.h", "const char *"}, {"strncmp", "string.h", "const char *"},
    {"strcpy", "string.h", NULL}, {"strerror", "string.h", NULL}, {"strchr", "string.h", "const char *"},
    {NULL, NULL, NULL}
};

/* The C99 header that declares a standard function, or NULL when the name is not one. */
static const char *c99_header(const char *name)
{
    int i;

    for (i = 0; c99_std[i].name; i++)
        if (strcmp(c99_std[i].name, name) == 0)
            return c99_std[i].header;
    return NULL;
}

static int body_has(const Sb *b, const char *needle)
{
    return b->p != NULL && strstr(b->p, needle) != NULL;
}
static const char *const HEADER_STDBOOL = "stdbool.h";

static const char *ctype(Lw *lw, const Type *t, int ln);
static void need_type(Lw *lw, const Type *t, int ln);
static void need_struct(Lw *lw, const Node *st);
static const char *ex(Lw *lw, const Node *e);
static void stmt(Lw *lw, Sb *o, const Node *s, int ind);
static void body(Lw *lw, Sb *o, const Node *blk, int ind);

/* ---- text buffers ------------------------------------------------------- */

static void sb_put(Sb *b, const char *s, size_t k)
{
    if (b->cap - b->n < k + 1) {
        size_t cap = b->cap ? b->cap : 256;
        char *p;

        while (cap - b->n < k + 1)
            cap *= 2;
        p = realloc(b->p, cap);
        if (!p)
            die("out of memory");
        b->p = p;
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, k);
    b->n += k;
    b->p[b->n] = '\0';
}

static void sb_str(Sb *b, const char *s)
{
    sb_put(b, s, strlen(s));
}

static void sb_vf(Sb *b, const char *fmt, va_list ap)
{
    va_list cp;
    int k;
    char *buf;

    va_copy(cp, ap);
    k = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (k < 0)
        die("format error");
    buf = malloc((size_t)k + 1);
    if (!buf)
        die("out of memory");
    vsnprintf(buf, (size_t)k + 1, fmt, ap);
    sb_put(b, buf, (size_t)k);
    free(buf);
}

static void sb_f(Sb *b, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    sb_vf(b, fmt, ap);
    va_end(ap);
}

static void sb_cat(Sb *dst, const Sb *src)
{
    if (src->p)
        sb_put(dst, src->p, src->n);
}

/* Formats into arena memory that lives as long as the lowering. */
static const char *mkf(Lw *lw, const char *fmt, ...)
{
    Sb b = {NULL, 0, 0};
    va_list ap;
    const char *s;

    va_start(ap, fmt);
    sb_vf(&b, fmt, ap);
    va_end(ap);
    s = arena_strndup(lw->ar, b.p ? b.p : "", b.n);
    free(b.p);
    return s;
}

static void lerr(Lw *lw, int ln, const char *msg)
{
    fprintf(lw->err, "%s:%d: lowering error: %s\n", lw->file, ln, msg);
    lw->nerr++;
}

/* Writes one indented line of C. */
static void line(Sb *o, int ind, const char *fmt, ...)
{
    va_list ap;
    int i;

    for (i = 0; i < ind; i++)
        sb_str(o, "    ");
    va_start(ap, fmt);
    sb_vf(o, fmt, ap);
    va_end(ap);
    sb_str(o, "\n");
}

/* ---- names and types ---------------------------------------------------- */

static const char *cname(Lw *lw, const char *s)
{
    size_t i;

    for (i = 0; i < sizeof c_reserved / sizeof c_reserved[0]; i++)
        if (strcmp(c_reserved[i], s) == 0)
            return mkf(lw, "%s_", s);
    return s;
}

/* A C identifier fragment from a C type name: "uint8_t *" becomes "uint8_t_p". */
static const char *san(Lw *lw, const char *s)
{
    char *o = arena_alloc(lw->ar, 2 * strlen(s) + 1);
    size_t k = 0;

    for (; *s; s++) {
        if (*s == '*') {
            o[k++] = '_';
            o[k++] = 'p';
        } else if (isalnum((unsigned char)*s) || *s == '_') {
            o[k++] = *s;
        }
    }
    o[k] = '\0';
    return o;
}

static const Type *tyn(Lw *lw, const Node *n)
{
    if (n->ty)
        return n->ty;
    lerr(lw, n->line, "internal: node without a type annotation");
    return ty_prim(TY_I32);
}

static int is_ptrish(const Type *t)
{
    return t->k == TY_PTR || t->k == TY_OWN || t->k == TY_REF || t->k == TY_MUT;
}

/* Field access and indexing reach through one pointer or borrow (spec 7.2). */
static const Type *reach(const Type *t, int *arrow)
{
    *arrow = is_ptrish(t);
    return *arrow ? t->elem : t;
}

static Ent *ent_find(Ent *v, int n, const char *key)
{
    int i;

    for (i = 0; i < n; i++)
        if (strcmp(v[i].key, key) == 0)
            return &v[i];
    return NULL;
}

static void ent_push(Ent **v, int *n, int *cap, const char *key, unsigned long long k,
                     const char *name)
{
    Ent *e;

    if (*n == *cap) {
        Ent *p;

        *cap = *cap ? *cap * 2 : 8;
        p = realloc(*v, (size_t)*cap * sizeof **v);
        if (!p)
            die("out of memory");
        *v = p;
    }
    e = &(*v)[(*n)++];
    e->key = key;
    e->n = k;
    e->name = name;
    e->done = 0;
}

static const char *slice_of(Lw *lw, const char *el)
{
    Ent *e = ent_find(lw->sl, lw->nsl, el);
    const char *nm;

    if (e)
        return e->name;
    nm = mkf(lw, "slice_%s", san(lw, el));
    ent_push(&lw->sl, &lw->nsl, &lw->capsl, el, 0, nm);
    sb_f(&lw->fwd, "typedef struct %s %s;\n", nm, nm);
    sb_f(&lw->slc, "struct %s {\n    %s *ptr;\n    uint64_t len;\n};\n\n", nm, el);
    return nm;
}

static const char *arr_of(Lw *lw, const Type *t, int ln)
{
    const char *el = ctype(lw, t->elem, ln);
    const char *nm;
    int i;

    for (i = 0; i < lw->narr; i++)
        if (lw->arr[i].n == t->n && strcmp(lw->arr[i].key, el) == 0)
            return lw->arr[i].name;
    nm = mkf(lw, "arr_%s_%llu", san(lw, el), t->n);
    ent_push(&lw->arr, &lw->narr, &lw->caparr, el, t->n, nm);
    sb_f(&lw->fwd, "typedef struct %s %s;\n", nm, nm);
    return nm;
}

static const char *ctype(Lw *lw, const Type *t, int ln)
{
    switch (t->k) {
    case TY_I8: return "int8_t";
    case TY_I16: return "int16_t";
    case TY_I32: return "int32_t";
    case TY_I64: return "int64_t";
    case TY_U8: return "uint8_t";
    case TY_U16: return "uint16_t";
    case TY_U32: return "uint32_t";
    case TY_U64: return "uint64_t";
    case TY_BOOL: return "bool";
    case TY_VOID: return "void";
    case TY_F32: return "float";
    case TY_F64: return "double";
    case TY_STR: return slice_of(lw, "uint8_t");
    case TY_PTR:
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
        if (t->elem->k == TY_VOID)
            return "void *";
        return mkf(lw, "%s *", ctype(lw, t->elem, ln));
    case TY_SLICE: return slice_of(lw, ctype(lw, t->elem, ln));
    case TY_ARRAY: return arr_of(lw, t, ln);
    case TY_STRUCT: return cname(lw, t->decl->s);
    default: break;
    }
    lerr(lw, ln, "type cannot be lowered to C");
    return "int32_t";
}

/* Makes sure the body of an aggregate that is embedded by value is emitted before its user. */
static void need_type(Lw *lw, const Type *t, int ln)
{
    const char *nm;
    Ent *e;
    int i;

    if (t->k == TY_STRUCT) {
        need_struct(lw, t->decl);
        return;
    }
    if (t->k != TY_ARRAY)
        return;
    nm = arr_of(lw, t, ln);
    for (i = 0; i < lw->narr; i++)
        if (strcmp(lw->arr[i].name, nm) == 0)
            break;
    e = &lw->arr[i];
    if (e->done)
        return;
    e->done = 1;
    need_type(lw, t->elem, ln);
    if (t->n == 0)
        sb_f(&lw->agg, "struct %s {\n    uint64_t n;\n};\n\n", nm);
    else
        sb_f(&lw->agg, "struct %s {\n    %s a[%llu];\n};\n\n", nm, ctype(lw, t->elem, ln), t->n);
}

static void need_struct(Lw *lw, const Node *st)
{
    int i;

    for (i = 0; i < lw->nst; i++)
        if (lw->st[i] == st)
            return;
    if (lw->nst == lw->capst) {
        const Node **p;

        lw->capst = lw->capst ? lw->capst * 2 : 8;
        p = realloc(lw->st, (size_t)lw->capst * sizeof *p);
        if (!p)
            die("out of memory");
        lw->st = p;
    }
    lw->st[lw->nst++] = st;
    for (i = 0; i < st->list.n; i++) {
        const Node *fl = st->list.v[i];

        if (!fl->a->ty) {
            lerr(lw, fl->line, "internal: field without a type annotation");
            continue;
        }
        need_type(lw, fl->a->ty, fl->line);
    }
    sb_f(&lw->agg, "struct %s {\n", cname(lw, st->s));
    for (i = 0; i < st->list.n; i++) {
        const Node *fl = st->list.v[i];

        if (fl->a->ty)
            sb_f(&lw->agg, "    %s %s;\n", ctype(lw, fl->a->ty, fl->line), cname(lw, fl->s));
    }
    sb_str(&lw->agg, "};\n\n");
}

/* The helpers that check an index or a range against a length. */
static void need_at(Lw *lw, const char *el)
{
    const char *s;
    const char *sl;

    if (ent_find(lw->at, lw->nat, el))
        return;
    ent_push(&lw->at, &lw->nat, &lw->capat, el, 0, el);
    s = san(lw, el);
    sl = slice_of(lw, el);
    sb_f(&lw->help,
         "static inline %s *safec_at_%s(%s *p, uint64_t n, uint64_t i)\n"
         "{\n"
         "    if (i >= n)\n"
         "        safec_oob();\n"
         "    return p + i;\n"
         "}\n\n",
         el, s, el);
    sb_f(&lw->help,
         "static inline %s safec_rng_%s(%s *p, uint64_t n, uint64_t lo, uint64_t hi)\n"
         "{\n"
         "    %s r;\n\n"
         "    if (lo > hi || hi > n)\n"
         "        safec_oob();\n"
         "    r.ptr = p + lo;\n"
         "    r.len = hi - lo;\n"
         "    return r;\n"
         "}\n\n",
         sl, s, el, sl);
}

/* ---- expressions -------------------------------------------------------- */

/* ---- owners: release, scope-end drop, moves (spec 10.3, Q41 to Q43) ---------------- */

static int move_only_lw(const Type *t, int depth)
{
    if (!t || depth > 16) return 0;
    if (t->k == TY_OWN) return 1;
    if (t->k == TY_ARRAY) return move_only_lw(t->elem, depth + 1);
    if (t->k == TY_STRUCT && t->decl) {
        for (int i = 0; i < t->decl->list.n; i++) {
            const Node *f = t->decl->list.v[i];

            if (f->kind == I_FIELD && f->a && move_only_lw(f->a->ty, depth + 1)) return 1;
        }
    }
    return 0;
}

static const char *flag_of(Lw *lw, const char *cn)
{
    return mkf(lw, "safec_lv_%s", cn);
}

static void scope_push(Lw *lw)
{
    if (lw->nsc == lw->capsc) {
        Scope *p;

        lw->capsc = lw->capsc ? 2 * lw->capsc : 8;
        p = realloc(lw->sc, sizeof *p * (size_t)lw->capsc);
        if (!p) die("out of memory");
        lw->sc = p;
    }
    lw->sc[lw->nsc].v = NULL;
    lw->sc[lw->nsc].n = 0;
    lw->sc[lw->nsc].cap = 0;
    lw->nsc++;
}

static void own_add(Lw *lw, const char *cn, const Type *t)
{
    Scope *s;

    if (lw->nsc == 0) return;
    s = &lw->sc[lw->nsc - 1];
    if (s->n == s->cap) {
        OwnRef *p;

        s->cap = s->cap ? 2 * s->cap : 4;
        p = realloc(s->v, sizeof *p * (size_t)s->cap);
        if (!p) die("out of memory");
        s->v = p;
    }
    s->v[s->n].nm = cn;
    s->v[s->n].t = t;
    s->n++;
}

static void drop_val(Lw *lw, Sb *o, int ind, const char *lv, const Type *t);

/* Generates safec_drop_S (the fields of *p, in reverse declaration order) and safec_release_S
   (drop, then free) for a struct S that holds an own(T) (spec 10.3, Q41). */
static void need_drop(Lw *lw, const Node *st)
{
    Sb b = {NULL, 0, 0};
    const char *nm;

    for (int i = 0; i < lw->ndr; i++)
        if (lw->dr[i] == st) return;
    if (lw->ndr == lw->capdr) {
        const Node **p;

        lw->capdr = lw->capdr ? 2 * lw->capdr : 8;
        p = realloc((void *)lw->dr, sizeof *p * (size_t)lw->capdr);
        if (!p) die("out of memory");
        lw->dr = p;
    }
    lw->dr[lw->ndr++] = st;
    nm = cname(lw, st->s);
    sb_f(&lw->dproto, "static inline void safec_drop_%s(%s *p);\n"
                      "static inline void safec_release_%s(%s *p);\n", nm, nm, nm, nm);
    sb_f(&b, "static inline void safec_drop_%s(%s *p)\n{\n", nm, nm);
    for (int i = st->list.n - 1; i >= 0; i--) {
        const Node *fl = st->list.v[i];

        if (fl->kind == I_FIELD && fl->a && move_only_lw(fl->a->ty, 0))
            drop_val(lw, &b, 1, mkf(lw, "p->%s", cname(lw, fl->s)), fl->a->ty);
    }
    sb_str(&b, "}\n\n");
    sb_f(&b, "static inline void safec_release_%s(%s *p)\n{\n    safec_drop_%s(p);\n    free(p);\n}\n\n",
         nm, nm, nm);
    sb_cat(&lw->dbody, &b);
    free(b.p);
}

/* The statements that release the value at lvalue lv of type t, if t holds an own(T). */
static void drop_val(Lw *lw, Sb *o, int ind, const char *lv, const Type *t)
{
    if (!move_only_lw(t, 0)) return;
    switch (t->k) {
    case TY_OWN:
        if (t->elem->k == TY_STRUCT && move_only_lw(t->elem, 0)) {
            need_drop(lw, t->elem->decl);
            line(o, ind, "safec_release_%s(%s);", cname(lw, t->elem->decl->s), lv);
        } else if (t->elem->k == TY_STRUCT) {
            line(o, ind, "free(%s);", lv);
        } else {
            drop_val(lw, o, ind, mkf(lw, "(*%s)", lv), t->elem);
            line(o, ind, "free(%s);", lv);
        }
        return;
    case TY_STRUCT:
        need_drop(lw, t->decl);
        line(o, ind, "safec_drop_%s(&(%s));", cname(lw, t->decl->s), lv);
        return;
    case TY_ARRAY: {
        int k = lw->nloop++;

        need_type(lw, t, 0);
        line(o, ind, "{");
        line(o, ind + 1, "uint64_t safec_ix%d = %lluULL;", k, t->n);
        line(o, ind + 1, "while (safec_ix%d-- > 0) {", k);
        drop_val(lw, o, ind + 2, mkf(lw, "(%s).a[safec_ix%d]", lv, k), t->elem);
        line(o, ind + 1, "}");
        line(o, ind, "}");
        return;
    }
    default:
        return;
    }
}

static void scope_drop(Lw *lw, Sb *o, int ind, const Scope *s)
{
    for (int i = s->n - 1; i >= 0; i--) {
        line(o, ind, "if (%s) {", flag_of(lw, s->v[i].nm));
        drop_val(lw, o, ind + 1, s->v[i].nm, s->v[i].t);
        line(o, ind, "}");
    }
}

/* Ends the innermost scope: its live owners are dropped in reverse declaration order, unless the
   scope ends in a return (which has dropped them already, so the drops would be dead code). */
static void scope_end(Lw *lw, Sb *o, int ind, int ends_ret)
{
    Scope *s;

    if (lw->nsc == 0) return;
    s = &lw->sc[lw->nsc - 1];
    if (!ends_ret) scope_drop(lw, o, ind, s);
    free(s->v);
    s->v = NULL;
    s->n = 0;
    s->cap = 0;
    lw->nsc--;
}

/* Before a return: the live owners of every open scope, innermost first. */
static void scope_all(Lw *lw, Sb *o, int ind)
{
    for (int k = lw->nsc - 1; k >= 0; k--)
        scope_drop(lw, o, ind, &lw->sc[k]);
}

static int scopes_own(const Lw *lw)
{
    for (int k = 0; k < lw->nsc; k++)
        if (lw->sc[k].n > 0) return 1;
    return 0;
}

/* break or continue: the live owners of the scopes inside the loop are dropped, then the jump. */
static void loop_jump(Lw *lw, Sb *o, int ind, int is_break)
{
    LoopCtx *lc = lw->loop;

    for (int k = lw->nsc - 1; k >= lc->nsc; k--)
        scope_drop(lw, o, ind, &lw->sc[k]);
    if (is_break) lc->brk = 1;
    else lc->cont = 1;
    line(o, ind, "goto safec_%s%d;", is_break ? "brk" : "cont", lc->id);
}

/* A place that is not moved: an owner name is read as is (its flag is kept). */
static const char *place_ex(Lw *lw, const Node *e)
{
    return e->kind == E_ID ? cname(lw, e->s) : ex(lw, e);
}

/* A value in a move position (spec 10.2): an owner name clears its drop flag. */
static const char *mv_ex(Lw *lw, const Node *e)
{
    if (e->kind == E_ID && move_only_lw(tyn(lw, e), 0))
        return mkf(lw, "(%s = 0, %s)", flag_of(lw, cname(lw, e->s)), cname(lw, e->s));
    return ex(lw, e);
}

/* free(p): releases p (and its own fields, Q41) and clears the drop flag of a named owner. */
static const char *free_of(Lw *lw, const Node *a)
{
    const Type *t = tyn(lw, a);
    const char *x = place_ex(lw, a);
    const char *rel;

    if (t->k != TY_OWN) return "0";
    if (t->elem->k == TY_STRUCT && move_only_lw(t->elem, 0)) {
        need_drop(lw, t->elem->decl);
        rel = mkf(lw, "safec_release_%s(%s)", cname(lw, t->elem->decl->s), x);
    } else if (move_only_lw(t->elem, 0)) {
        lerr(lw, a->line, "free of an own(T) whose T holds own(T) cannot be lowered yet");
        return "0";
    } else {
        rel = mkf(lw, "free(%s)", x);
    }
    if (a->kind == E_ID)
        return mkf(lw, "(%s = 0, %s, %s = NULL)", flag_of(lw, cname(lw, a->s)), rel, cname(lw, a->s));
    return rel;
}

/* spec 10.3: a place is live when no pointer is on its path, so assigning to it drops the old
   value (Q43). A place reached through a raw pointer is not dropped. */
static int place_live(Lw *lw, const Node *e)
{
    switch (e->kind) {
    case E_ID: return 1;
    case E_DOT: return tyn(lw, e->a)->k != TY_PTR && place_live(lw, e->a);
    case E_INDEX: return tyn(lw, e->a)->k != TY_PTR && place_live(lw, e->a);
    case E_UN: return e->s[0] == '*' && tyn(lw, e->a)->k != TY_PTR;
    default: return 0;
    }
}

/* Strips digit separators so that lit_parse and C see plain digits. */
static const char *clean(Lw *lw, const char *s)
{
    char *o = arena_alloc(lw->ar, strlen(s) + 1);
    size_t k = 0;

    for (; *s; s++)
        if (*s != '_')
            o[k++] = *s;
    o[k] = '\0';
    return o;
}

static const char *num(Lw *lw, const Node *e)
{
    const char *s = clean(lw, e->s);
    const Type *t = e->ty;
    unsigned long long mag;

    if (lit_is_float(s))
        return mkf(lw, "((%s)%s)", t && t->k == TY_F32 ? "float" : "double", s);
    if (lit_parse(s, &mag) != 0) {
        lerr(lw, e->line, "integer literal cannot be lowered");
        return "0";
    }
    if (t && ty_is_int(t))
        return mkf(lw, "((%s)%lluULL)", ctype(lw, t, e->line), mag);
    return mkf(lw, "%lluULL", mag);
}

static const char *mem(Lw *lw, const char *bx, int arrow, const char *f)
{
    if (arrow)
        return mkf(lw, "(%s)->%s", bx, f);
    return mkf(lw, "(%s).%s", bx, f);
}

/* Integer + - * and unary minus wrap (spec 4.1, Q19): computed in an unsigned type of at least 32
   bits, then converted back to the declared type, so no signed overflow and no int promotion. */
static const char *wide_of(const Type *t)
{
    return t->k == TY_I64 || t->k == TY_U64 ? "uint64_t" : "uint32_t";
}

static int arith_op(const char *s)
{
    return s[0] == '+' || s[0] == '-' || s[0] == '*' || s[0] == '/' || s[0] == '%';
}

static int bit_op(const char *s)
{
    return (s[0] == '&' || s[0] == '|' || s[0] == '^') && s[1] == '\0';
}

static const char *wrap_arith(Lw *lw, const Type *t, const char *l, char op, const char *r, int ln)
{
    const char *w = wide_of(t);

    return mkf(lw, "((%s)((%s)(%s) %c (%s)(%s)))", ctype(lw, t, ln), w, l, op, w, r);
}

static const char *wrap_neg(Lw *lw, const Type *t, const char *x, int ln)
{
    const char *w = wide_of(t);

    return mkf(lw, "((%s)((%s)0 - (%s)(%s)))", ctype(lw, t, ln), w, w, x);
}

/* Shifts (spec 7.1, Q35): the count is checked against the width of the left operand, then the
   shift is done on an unsigned type (no signed overflow) and converted back. `>>` on a signed
   value is arithmetic (implementation-defined in C99, not undefined). One helper per pair of
   types, emitted on first use; returns its name. */
static const char *need_shift(Lw *lw, const Type *t, const Type *ct, int ln, char op)
{
    const char *c = ctype(lw, t, ln), *cc = ctype(lw, ct, ln);
    const char *nm = op == '<' ? "shl" : "shr";
    const char *key = mkf(lw, "%s:%s:%s", nm, c, cc);
    const char *fn = mkf(lw, "safec_%s_%s_%s", nm, c, cc);

    if (ent_find(lw->at, lw->nat, key))
        return fn;
    ent_push(&lw->at, &lw->nat, &lw->capat, key, 0, key);
    sb_f(&lw->help, "static inline %s %s(%s a, %s n)\n{\n", c, fn, c, cc);
    if (ty_is_signed(ct))
        sb_f(&lw->help, "    if (n < 0 || n >= %d)\n", ty_bits(t->k));
    else
        sb_f(&lw->help, "    if (n >= %d)\n", ty_bits(t->k));
    sb_f(&lw->help, "        safec_trap(\"shift count out of range for %s\");\n", op == '<' ? "<<" : ">>");
    if (op == '<')
        sb_f(&lw->help, "    return (%s)((%s)a << n);\n}\n\n", c, wide_of(t));
    else
        sb_f(&lw->help, "    return (%s)(a >> n);\n}\n\n", c);
    return fn;
}

/* Division and remainder (spec 7.1): a zero divisor traps, and so does MIN / -1 and MIN % -1 for
   signed types. One pair of helpers per integer type, emitted on first use. */
static void need_div(Lw *lw, const Type *t, int ln)
{
    const char *c = ctype(lw, t, ln);
    const char *key = mkf(lw, "div:%s", c);

    if (ent_find(lw->at, lw->nat, key))
        return;
    ent_push(&lw->at, &lw->nat, &lw->capat, key, 0, key);
    for (int k = 0; k < 2; k++) {
        const char *nm = k ? "rem" : "div";
        const char *op = k ? "%" : "/";
        const char *word = k ? "remainder" : "division";

        sb_f(&lw->help,
             "static inline %s safec_%s_%s(%s a, %s b)\n{\n    if (b == 0)\n        safec_trap(\"%s by zero\");\n",
             c, nm, c, c, c, word);
        if (ty_is_signed(t))
            sb_f(&lw->help, "    if (b == -1 && a == INT%d_MIN)\n        safec_trap(\"%s overflow (MIN %s -1)\");\n",
                 ty_bits(t->k), word, op);
        sb_f(&lw->help, "    return a %s b;\n}\n\n", op);
    }
}

/* Float to integer (spec 4.8, Q34): truncation toward zero; NaN or a value outside the target
   range traps. The bounds are exclusive doubles, exact for every target width. */
static void need_f2i(Lw *lw, const Type *t, int ln)
{
    const char *c = ctype(lw, t, ln);
    const char *key = mkf(lw, "f2i:%s", c);
    int bits = ty_bits(t->k);
    char lo[64], hi[64];

    if (ent_find(lw->at, lw->nat, key))
        return;
    ent_push(&lw->at, &lw->nat, &lw->capat, key, 0, key);
    if (ty_is_signed(t)) {
        if (bits == 64) snprintf(lo, sizeof lo, "v >= -9223372036854775808.0");
        else snprintf(lo, sizeof lo, "v > -%llu.0", (1ULL << (bits - 1)) + 1);
        snprintf(hi, sizeof hi, "v < %llu.0", 1ULL << (bits - 1));
    } else {
        snprintf(lo, sizeof lo, "v > -1.0");
        if (bits == 64) snprintf(hi, sizeof hi, "v < 18446744073709551616.0");
        else snprintf(hi, sizeof hi, "v < %llu.0", 1ULL << bits);
    }
    sb_f(&lw->help,
         "static inline %s safec_f2i_%s(double v)\n{\n    if (!(%s && %s))\n"
         "        safec_trap(\"float to integer conversion out of range or NaN\");\n"
         "    return (%s)v;\n}\n\n", c, c, lo, hi, c);
}

static const char *int_op(Lw *lw, const Type *t, const char *l, char op, const char *r, int ln)
{
    if (op == '/' || op == '%') {
        need_div(lw, t, ln);
        return mkf(lw, "safec_%s_%s(%s, %s)", op == '/' ? "div" : "rem", ctype(lw, t, ln), l, r);
    }
    return wrap_arith(lw, t, l, op, r, ln);
}

static const char *unary(Lw *lw, const Node *e)
{
    const char *x = place_ex(lw, e->a);
    char op = e->s[0];

    if (op == '&' || op == '^') {
        if (is_ptrish(tyn(lw, e->a)))
            return mkf(lw, "(%s)", x);
        return mkf(lw, "(&(%s))", x);
    }
    if (op == '*')
        return mkf(lw, "(*(%s))", x);
    if (op == '-' && ty_is_int(tyn(lw, e)))
        return wrap_neg(lw, tyn(lw, e), x, e->line);
    if (op == '~' && ty_is_int(tyn(lw, e)))
        return mkf(lw, "((%s)(~(%s)(%s)))", ctype(lw, tyn(lw, e), e->line), wide_of(tyn(lw, e)), x);
    return mkf(lw, "(%c(%s))", op, x);
}

static const char *cast(Lw *lw, const Node *e)
{
    const Type *to = tyn(lw, e);
    const Type *from = tyn(lw, e->a);
    const char *x = ex(lw, e->a);

    if (to->k == TY_SLICE && from->k == TY_ARRAY) {
        need_type(lw, from, e->line);
        return mkf(lw, "((%s){ (%s).a, %lluULL })", ctype(lw, to, e->line), x, from->n);
    }
    if (ty_is_float(from) && ty_is_int(to)) {
        need_f2i(lw, to, e->line);
        return mkf(lw, "safec_f2i_%s(%s)", ctype(lw, to, e->line), x);
    }
    return mkf(lw, "((%s)(%s))", ctype(lw, to, e->line), x);
}

static const char *dot(Lw *lw, const Node *e)
{
    int arrow;
    const Type *bt = reach(tyn(lw, e->a), &arrow);
    const char *bx = place_ex(lw, e->a);

    if (strcmp(e->s, "len") == 0 && bt->k == TY_ARRAY)
        return mkf(lw, "((uint64_t)%lluULL)", bt->n);
    if (strcmp(e->s, "len") == 0 && bt->k == TY_SLICE)
        return mem(lw, bx, arrow, "len");
    return mem(lw, bx, arrow, cname(lw, e->s));
}

static const char *index_of(Lw *lw, const Node *e)
{
    const Type *bt0 = tyn(lw, e->a);
    int arrow;
    const Type *bt = reach(bt0, &arrow);
    const char *bx = place_ex(lw, e->a);
    const char *ix = ex(lw, e->b);
    const char *el;

    if (bt0->k == TY_PTR && bt->k != TY_ARRAY && bt->k != TY_SLICE)
        return mkf(lw, "(%s[%s])", bx, ix);
    if (bt->k == TY_SLICE) {
        el = ctype(lw, bt->elem, e->line);
        need_at(lw, el);
        return mkf(lw, "(*safec_at_%s(%s, %s, (uint64_t)(%s)))", san(lw, el),
                   mem(lw, bx, arrow, "ptr"), mem(lw, bx, arrow, "len"), ix);
    }
    if (bt->k == TY_ARRAY) {
        need_type(lw, bt, e->line);
        el = ctype(lw, bt->elem, e->line);
        need_at(lw, el);
        return mkf(lw, "(*safec_at_%s(%s, %lluULL, (uint64_t)(%s)))", san(lw, el),
                   mem(lw, bx, arrow, "a"), bt->n, ix);
    }
    lerr(lw, e->line, "indexing a value that is not an array or a slice");
    return "0";
}

static const char *range_of(Lw *lw, const Node *e)
{
    int arrow;
    const Type *bt = reach(tyn(lw, e->a), &arrow);
    const char *bx = place_ex(lw, e->a);
    const char *el, *pt, *nt, *lo, *hi;
    int incl = strcmp(e->s, "..=") == 0;

    if (bt->k == TY_SLICE) {
        pt = mem(lw, bx, arrow, "ptr");
        nt = mem(lw, bx, arrow, "len");
    } else if (bt->k == TY_ARRAY) {
        need_type(lw, bt, e->line);
        pt = mem(lw, bx, arrow, "a");
        nt = mkf(lw, "%lluULL", bt->n);
    } else {
        lerr(lw, e->line, "range of a value that is not an array or a slice");
        return "0";
    }
    el = ctype(lw, bt->elem, e->line);
    need_at(lw, el);
    lo = e->b ? mkf(lw, "(uint64_t)(%s)", ex(lw, e->b)) : "0ULL";
    if (e->c)
        hi = mkf(lw, incl ? "safec_incl((uint64_t)(%s))" : "((uint64_t)(%s))", ex(lw, e->c));
    else
        hi = nt;
    return mkf(lw, "safec_rng_%s(%s, %s, %s, %s)", san(lw, el), pt, nt, lo, hi);
}

static const char *raw_ptr_of(Lw *lw, const Node *a)
{
    int arrow;
    const Type *t = reach(tyn(lw, a), &arrow);
    const char *x = place_ex(lw, a);

    if (t->k == TY_ARRAY)
        return mkf(lw, "(%s)", mem(lw, x, arrow, "a"));
    if (t->k == TY_SLICE)
        return mkf(lw, "(%s)", mem(lw, x, arrow, "ptr"));
    return mkf(lw, "(%s)", x);
}

static const Node *find_extern(Lw *lw, const char *name)
{
    int i;

    for (i = 0; i < lw->prog->list.n; i++) {
        const Node *it = lw->prog->list.v[i];

        if (it->kind == I_EXTERN && strcmp(it->s, name) == 0)
            return it;
    }
    return NULL;
}


static const char *call_of(Lw *lw, const Node *e)
{
    const Node *cal = e->a;
    const char *nm;
    const Node *ext;
    int i;
    Sb b = {NULL, 0, 0};
    const char *r;

    if (cal->kind != E_ID) {
        lerr(lw, e->line, "calling a function value cannot be lowered");
        return "0";
    }
    nm = cal->s;
    if (strcmp(nm, "raw_ptr") == 0)
        return raw_ptr_of(lw, e->list.v[0]);
    if (strcmp(nm, "alloc_own") == 0) {
        const Type *t = tyn(lw, e);

        need_type(lw, t->elem, e->line);
        if (e->list.v[0]->kind == E_SLIT)
            return mkf(lw, "((%s)safec_alloc_copy(&%s, sizeof(%s)))", ctype(lw, t, e->line),
                       ex(lw, e->list.v[0]), ctype(lw, t->elem, e->line));
        return mkf(lw, "((%s)safec_alloc(1, sizeof(%s)))", ctype(lw, t, e->line),
                   ctype(lw, t->elem, e->line));
    }
    if (strcmp(nm, "free") == 0)
        return free_of(lw, e->list.v[0]);

    ext = find_extern(lw, nm);
    for (i = 0; i < e->list.n; i++) {
        const Node *arg = e->list.v[i];
        const char *x = mv_ex(lw, arg);

        if (i)
            sb_str(&b, ", ");
        /* spec/language.md 13.3: a foreign argument is cast only when its C type differs from the
           parameter's C type, as declared by the SafeC signature. */
        if (ext && i < ext->list.n && ext->list.v[i]->a->ty && tyn(lw, arg)->k != TY_NULL) {
            const char *pc = ctype(lw, ext->list.v[i]->a->ty, e->line);
            const char *ac = ctype(lw, tyn(lw, arg), e->line);

            /* A C99 standard function declared by its header takes the header's own parameter
               type: `printf` takes `const char *`, not the SafeC `ptr u8`. */
            {
                int k;

                /* the header's own parameter type for a standard function's first pointer argument */
                for (k = 0; c99_std[k].name; k++)
                    if (strcmp(c99_std[k].name, nm) == 0 && c99_std[k].ptr_ctype && i == 0 &&
                        is_ptrish(tyn(lw, arg)))
                        pc = c99_std[k].ptr_ctype;
            }
            if (is_ptrish(tyn(lw, arg)) && strcmp(pc, ac) != 0)
                x = mkf(lw, "((%s)%s)", pc, x);
        }
        sb_str(&b, x);
    }
    r = mkf(lw, "%s(%s)", ext ? nm : cname(lw, nm), b.p ? b.p : "");
    free(b.p);
    return r;
}

/* spec 4.3a: a struct literal is a C99 compound literal; the fields not given are zero. */
static const char *slit_of(Lw *lw, const Node *e)
{
    const Type *t = tyn(lw, e);
    Sb b = {NULL, 0, 0};
    const char *r;

    need_type(lw, t, e->line);
    for (int i = 0; i < e->list.n; i++) {
        const Node *fi = e->list.v[i];

        if (tyn(lw, fi->a)->k == TY_ARRAY) {
            lerr(lw, fi->line, "an array field in a struct literal cannot be lowered yet");
            free(b.p);
            return "0";
        }
        sb_f(&b, ".%s = %s, ", cname(lw, fi->s), mv_ex(lw, fi->a));
    }
    r = mkf(lw, "((%s){ %s })", ctype(lw, t, e->line), b.p ? b.p : "0");
    free(b.p);
    return r;
}

/* A checked array literal: a compound literal of the lowered array struct. */
static const char *arrlit_of(Lw *lw, const Node *e)
{
    const Type *t = tyn(lw, e);
    Sb b = {NULL, 0, 0};
    const char *r;

    need_type(lw, t, e->line);
    for (int i = 0; i < e->list.n; i++) {
        if (i)
            sb_str(&b, ", ");
        sb_str(&b, mv_ex(lw, e->list.v[i]));
    }
    r = t->n == 0 ? mkf(lw, "((%s){ 0 })", ctype(lw, t, e->line))
                  : mkf(lw, "((%s){ { %s } })", ctype(lw, t, e->line), b.p ? b.p : "0");
    free(b.p);
    return r;
}

/* A string literal: its escapes are decoded (spec 5); the C literal is written byte by byte. */
static const char *str_lit(Lw *lw, const Node *e)
{
    size_t n = 0;
    const char *r;
    unsigned char *buf = arena_alloc(lw->ar, strlen(e->s) + 1);
    Sb b = {NULL, 0, 0};

    if (str_decode(e->s, buf, &n) != 0) {
        lerr(lw, e->line, "string literal cannot be lowered");
        return "0";
    }
    for (size_t i = 0; i < n; i++) {
        unsigned char c = buf[i];

        if (c == '"' || c == '\\') sb_f(&b, "\\%c", c);
        else if (c >= 0x20 && c < 0x7f && c != '?') sb_f(&b, "%c", c);
        else sb_f(&b, "\\%03o", c);
    }
    r = mkf(lw, "((%s){ (uint8_t *)\"%s\", %lluULL })", ctype(lw, tyn(lw, e), e->line),
            b.p ? b.p : "", (unsigned long long)n);
    free(b.p);
    return r;
}

static const char *ex(Lw *lw, const Node *e)
{
    switch (e->kind) {
    case E_NUM: return num(lw, e);
    case E_BOOL: return e->s[0] == '1' ? "true" : "false";
    case E_NULL: return "NULL";
    case E_STR:
        return str_lit(lw, e);
    case E_ID: return cname(lw, e->s);
    case E_UN: return unary(lw, e);
    case E_BIN: {
        const char *l = ex(lw, e->a);
        const char *r = ex(lw, e->b);

        if (arith_op(e->s) && ty_is_int(tyn(lw, e)))
            return int_op(lw, tyn(lw, e), l, e->s[0], r, e->line);
        if (bit_op(e->s) && ty_is_int(tyn(lw, e)))
            return wrap_arith(lw, tyn(lw, e), l, e->s[0], r, e->line);
        if ((!strcmp(e->s, "<<") || !strcmp(e->s, ">>")) && ty_is_int(tyn(lw, e)))
            return mkf(lw, "%s(%s, %s)", need_shift(lw, tyn(lw, e), tyn(lw, e->b), e->line, e->s[0]), l, r);
        return mkf(lw, "(%s %s %s)", l, e->s, r);
    }
    case E_CAST: return cast(lw, e);
    case E_DOT: return dot(lw, e);
    case E_INDEX: return index_of(lw, e);
    case E_SLICE: return range_of(lw, e);
    case E_CALL: return call_of(lw, e);
    case E_ARRLIT: return arrlit_of(lw, e);
    case E_SLIT: return slit_of(lw, e);
    default: break;
    }
    lerr(lw, e->line, "expression cannot be lowered");
    return "0";
}

/* A match arm pattern: an integer literal, optionally negative, in a switch label. */
static const char *case_label(Lw *lw, const Node *arm)
{
    const char *s = clean(lw, arm->s);
    int neg = s[0] == '-';
    unsigned long long mag;

    if (lit_parse(neg ? s + 1 : s, &mag) != 0) {
        lerr(lw, arm->line, "match pattern cannot be lowered");
        return "0";
    }
    if (neg && mag == 9223372036854775808ULL) return "(-9223372036854775807LL - 1)";
    return neg ? mkf(lw, "(-%lluLL)", mag) : mkf(lw, "%lluULL", mag);
}

/* ---- statements --------------------------------------------------------- */

static void body(Lw *lw, Sb *o, const Node *blk, int ind)
{
    int i;

    if (!blk)
        return;
    scope_push(lw);
    for (i = 0; i < blk->list.n; i++)
        stmt(lw, o, blk->list.v[i], ind);
    scope_end(lw, o, ind, blk->list.n > 0 && blk->list.v[blk->list.n - 1]->kind == S_RETURN);
}

/* Assignment to an owner place (spec 10.2, Q43): the new value is taken first, then the old value
   of a live place is dropped, then the place takes the new value. An owner name that was moved is
   initialized by the assignment (its flag is 0). */
static void assign_owner(Lw *lw, Sb *o, const Node *s, int ind)
{
    const Type *t = tyn(lw, s->a);
    const char *tmp = mkf(lw, "safec_nv%d", lw->nloop++);
    const char *lv;

    need_type(lw, t, s->line);
    line(o, ind, "{");
    line(o, ind + 1, "%s %s = %s;", ctype(lw, t, s->line), tmp, mv_ex(lw, s->b));
    if (s->a->kind == E_ID) {
        lv = cname(lw, s->a->s);
        line(o, ind + 1, "if (%s) {", flag_of(lw, lv));
        drop_val(lw, o, ind + 2, lv, t);
        line(o, ind + 1, "}");
        line(o, ind + 1, "%s = %s;", lv, tmp);
        line(o, ind + 1, "%s = 1;", flag_of(lw, lv));
    } else {
        lv = ex(lw, s->a);
        if (place_live(lw, s->a))
            drop_val(lw, o, ind + 1, lv, t);
        line(o, ind + 1, "%s = %s;", lv, tmp);
    }
    line(o, ind, "}");
}

/* while and for-in-range. The labels are emitted only when a break or continue used them: `cont`
   ends the body (a for loop's step runs next), `brk` follows the loop. */
static void loop_stmt(Lw *lw, Sb *o, const Node *s, int ind)
{
    LoopCtx lc = {lw->loop, lw->nsc, lw->nloop++, 0, 0};
    int in = ind;

    lw->loop = &lc;
    if (s->kind == S_WHILE) {
        line(o, ind, "while (%s) {", ex(lw, s->a));
    } else {
        const Type *t = tyn(lw, s);
        const char *hi = mkf(lw, "safec_hi%d", lw->nloop++);
        const char *v = cname(lw, s->s);

        line(o, ind, "{");
        line(o, ind + 1, "%s %s = %s;", ctype(lw, t, s->line), hi, ex(lw, s->c));
        line(o, ind + 1, "for (%s %s = %s; %s < %s; %s++) {", ctype(lw, t, s->line), v,
             ex(lw, s->a), v, hi, v);
        in = ind + 1;
    }
    body(lw, o, s->b, in + 1);
    if (lc.cont)
        line(o, in + 1, "safec_cont%d: ;", lc.id);
    line(o, in, "}");
    if (s->kind == S_FOR) {
        if (lc.brk)
            line(o, ind + 1, "safec_brk%d: ;", lc.id);
        line(o, ind, "}");
    } else if (lc.brk) {
        line(o, ind, "safec_brk%d: ;", lc.id);
    }
    lw->loop = lc.up;
}

static void stmt(Lw *lw, Sb *o, const Node *s, int ind)
{
    switch (s->kind) {
    case S_DECL: {
        const Type *t = tyn(lw, s);
        const char *nm = cname(lw, s->s);
        const char *init;

        need_type(lw, t, s->line);
        init = mv_ex(lw, s->b);
        line(o, ind, "%s %s = %s;", ctype(lw, t, s->line), nm, init);
        line(o, ind, "(void)%s;", nm);
        if (move_only_lw(t, 0)) {
            line(o, ind, "unsigned char %s = 1;", flag_of(lw, nm));
            own_add(lw, nm, t);
        }
        return;
    }
    case S_RETURN:
        if (!s->a) {
            scope_all(lw, o, ind);
            line(o, ind, "return;");
        } else if (scopes_own(lw)) {
            const Type *t = tyn(lw, s->a);
            const char *tmp = mkf(lw, "safec_rv%d", lw->nloop++);

            need_type(lw, t, s->line);
            line(o, ind, "{");
            line(o, ind + 1, "%s %s = %s;", ctype(lw, t, s->line), tmp, mv_ex(lw, s->a));
            scope_all(lw, o, ind + 1);
            line(o, ind + 1, "return %s;", tmp);
            line(o, ind, "}");
        } else {
            line(o, ind, "return %s;", mv_ex(lw, s->a));
        }
        return;
    case S_WHILE:
        loop_stmt(lw, o, s, ind);
        return;
    case S_BREAK:
    case S_CONTINUE:
        loop_jump(lw, o, ind, s->kind == S_BREAK);
        return;
    case S_IF:
        line(o, ind, "if (%s) {", ex(lw, s->a));
        body(lw, o, s->b, ind + 1);
        if (s->c) {
            line(o, ind, "} else {");
            body(lw, o, s->c, ind + 1);
        }
        line(o, ind, "}");
        return;
    case S_MATCH: {
        int i;

        line(o, ind, "switch (%s) {", ex(lw, s->a));
        for (i = 0; i < s->list.n; i++) {
            const Node *arm = s->list.v[i];

            if (strcmp(arm->s, "default") == 0)
                line(o, ind, "default: {");
            else
                line(o, ind, "case %s: {", case_label(lw, arm));
            body(lw, o, arm->a, ind + 1);
            line(o, ind + 1, "break;");
            line(o, ind, "}");
        }
        line(o, ind, "}");
        return;
    }
    case S_ASSIGN: {
        const char *l;
        const char *r;

        if (s->s[0] == '=' && move_only_lw(tyn(lw, s->a), 0)) {
            assign_owner(lw, o, s, ind);
            return;
        }
        l = ex(lw, s->a);
        r = ex(lw, s->b);

        if (s->s[1] == '=' && arith_op(s->s) && ty_is_int(tyn(lw, s->a))) {
            const Type *t = tyn(lw, s->a);
            const char *p = mkf(lw, "safec_p%d", lw->nloop++);

            line(o, ind, "{");
            line(o, ind + 1, "%s *%s = &(%s);", ctype(lw, t, s->line), p, l);
            line(o, ind + 1, "*%s = %s;", p, int_op(lw, t, mkf(lw, "*%s", p), s->s[0], r, s->line));
            line(o, ind, "}");
            return;
        }
        if ((s->s[0] == '<' || s->s[0] == '>') && ty_is_int(tyn(lw, s->a))) {
            const Type *t = tyn(lw, s->a);
            const char *p = mkf(lw, "safec_p%d", lw->nloop++);

            line(o, ind, "{");
            line(o, ind + 1, "%s *%s = &(%s);", ctype(lw, t, s->line), p, l);
            line(o, ind + 1, "*%s = %s(*%s, %s);", p,
                 need_shift(lw, t, tyn(lw, s->b), s->line, s->s[0]), p, r);
            line(o, ind, "}");
            return;
        }
        line(o, ind, "%s %s %s;", l, s->s, r);
        return;
    }
    case S_EXPR:
        line(o, ind, "(void)(%s);", ex(lw, s->a));
        return;
    case S_BLOCK:
        line(o, ind, "{");
        body(lw, o, s, ind + 1);
        line(o, ind, "}");
        return;
    case S_FOR: {
        loop_stmt(lw, o, s, ind);
        return;
    }
    case S_UNSAFE:
        line(o, ind, "{");
        body(lw, o, s->a, ind + 1);
        line(o, ind, "}");
        return;
    default: break;
    }
    lerr(lw, s->line, "statement cannot be lowered");
}

/* ---- items -------------------------------------------------------------- */

/* The C signature of a function or of a foreign declaration, without the terminator. */
static const char *sigf(Lw *lw, const Node *f, const char *cn, int mainf)
{
    Sb b = {NULL, 0, 0};
    const char *r;
    int i, k = 0;

    if (mainf)
        return f->list.n == 0 ? "int main(void)" : "int main(int c_argc, char **c_argv)";
    if (!f->a->ty) {
        lerr(lw, f->line, "internal: missing return type");
        return "int32_t";
    }
    need_type(lw, f->a->ty, f->line);
    sb_f(&b, "%s %s(", ctype(lw, f->a->ty, f->line), cn);
    for (i = 0; i < f->list.n; i++) {
        const Node *p = f->list.v[i];

        if (p->a->kind == T_LIFETIME)
            continue;
        if (k++)
            sb_str(&b, ", ");
        if (!p->a->ty) {
            lerr(lw, p->line, "internal: missing parameter type");
            continue;
        }
        need_type(lw, p->a->ty, p->line);
        sb_f(&b, "%s %s", ctype(lw, p->a->ty, p->line), cname(lw, p->s));
    }
    if (!k)
        sb_str(&b, "void");
    if (f->variadic)
        sb_str(&b, ", ...");
    sb_str(&b, ")");
    r = mkf(lw, "%s", b.p);
    free(b.p);
    return r;
}

static void fn_def(Lw *lw, const Node *f)
{
    int mainf = strcmp(f->s, "main") == 0;
    const char *sg = sigf(lw, f, mainf ? "main" : cname(lw, f->s), mainf);
    Sb *o = &lw->funcs;
    int i, n = f->b->list.n;
    const Node *last = n ? f->b->list.v[n - 1] : NULL;
    const Type *rt = f->a->ty;

    sb_f(o, "%s {\n", sg);
    if (mainf && f->list.n == 2) {
        const Node *pa0 = f->list.v[0];
        const Node *pa1 = f->list.v[1];
        const Type *st = pa1->a->ty;

        line(o, 1, "%s %s = c_argc;", ctype(lw, pa0->a->ty, pa0->line), cname(lw, pa0->s));
        line(o, 1, "%s %s = { (%s *)c_argv, (uint64_t)c_argc };", ctype(lw, st, pa1->line),
             cname(lw, pa1->s), ctype(lw, st->elem, pa1->line));
    }
    scope_push(lw);
    for (i = 0; i < f->list.n; i++) {
        const Node *p = f->list.v[i];

        if (p->a->kind != T_LIFETIME) {
            line(o, 1, "(void)%s;", cname(lw, p->s));
            if (move_only_lw(p->a->ty, 0)) {
                line(o, 1, "unsigned char %s = 1;", flag_of(lw, cname(lw, p->s)));
                own_add(lw, cname(lw, p->s), p->a->ty);
            }
        }
    }
    body(lw, o, f->b, 1);
    scope_end(lw, o, 1, last && last->kind == S_RETURN);
    if (rt && rt->k == TY_VOID) {
        if (mainf)
            line(o, 1, "return 0;");
    } else if (!last || last->kind != S_RETURN) {
        line(o, 1, "exit(2);");
    }
    sb_str(o, "}\n\n");
}

static void add_struct_fwd(Lw *lw, const Node *it)
{
    const char *nm = cname(lw, it->s);

    sb_f(&lw->fwd, "typedef struct %s %s;\n", nm, nm);
}

static void lw_free(Lw *lw)
{
    free(lw->defs.p);
    free(lw->fwd.p);
    free(lw->slc.p);
    free(lw->help.p);
    free(lw->agg.p);
    free(lw->protos.p);
    free(lw->funcs.p);
    free(lw->dproto.p);
    free(lw->dbody.p);
    free(lw->dr);
    for (int k = 0; k < lw->nsc; k++)
        free(lw->sc[k].v);
    free(lw->sc);
    free(lw->sl);
    free(lw->arr);
    free(lw->at);
    free(lw->st);
}

char *lower_program(const Node *prog, const char *file, Arena *ar, FILE *err)
{
    Lw lw;
    Sb out = {NULL, 0, 0};
    int i;

    memset(&lw, 0, sizeof lw);
    lw.ar = ar;
    lw.prog = prog;
    lw.file = file;
    lw.err = err;
    sb_str(&lw.help, HELP_BASE);

    for (i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == I_STRUCT)
            add_struct_fwd(&lw, it);
    }
    for (i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == I_CONST)
            sb_f(&lw.defs, "#define %s (%s)\n", cname(&lw, it->s), ex(&lw, it->b));
    }
    for (i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == I_STRUCT) {
            need_struct(&lw, it);
        } else if (it->kind == I_EXTERN) {
            /* A C99 standard name is declared by its header, not by a prototype (spec 13.3). */
            if (c99_header(it->s))
                continue;
            sb_f(&lw.protos, "%s;\n", sigf(&lw, it, it->s, 0));
        } else if (it->kind == I_FN && !it->ct) {
            int mainf = strcmp(it->s, "main") == 0;

            sb_f(&lw.protos, "%s;\n", sigf(&lw, it, mainf ? "main" : cname(&lw, it->s), mainf));
        }
    }
    for (i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == I_FN && !it->ct)
            fn_def(&lw, it);
    }
    if (lw.nerr) {
        lw_free(&lw);
        return NULL;
    }

    {
        /* Choose the C99 headers the body uses (spec/language.md 13.3): scan the generated text, so
           no POSIX header is ever included, and a header appears only when a name it declares
           is used. */
        Sb body = {0};
        int stdio_done;
        sb_cat(&body, &lw.defs);
        sb_cat(&body, &lw.fwd);
        sb_cat(&body, &lw.slc);
        sb_cat(&body, &lw.agg);
        sb_cat(&body, &lw.help);
        sb_cat(&body, &lw.protos);
        sb_cat(&body, &lw.dproto);
        sb_cat(&body, &lw.dbody);
        sb_cat(&body, &lw.funcs);
        sb_f(&out, "/* generated by safec from %s; do not edit */\n", file);
        if (body_has(&body, "int8_t") || body_has(&body, "int16_t") || body_has(&body, "int32_t") ||
            body_has(&body, "int64_t") || body_has(&body, "uint8_t") || body_has(&body, "uint16_t") ||
            body_has(&body, "uint32_t") || body_has(&body, "uint64_t"))
            sb_f(&out, "#include <%s>\n", HEADER_STDINT);
        if (body_has(&body, "bool"))
            sb_f(&out, "#include <%s>\n", HEADER_STDBOOL);
        stdio_done = body_has(&body, "stdout") || body_has(&body, "stderr") || body_has(&body, "fputs(") ||
                     body_has(&body, "fprintf(") || body_has(&body, "printf(");
        if (stdio_done)
            sb_f(&out, "#include <%s>\n", HEADER_STDIO);
        /* Headers for C99 standard functions the program calls: each name's own header. */
        {
            int ci;

            for (ci = 0; c99_std[ci].name; ci++) {
                if (body_has(&body, c99_std[ci].name)) {
                    int dup = 0, cj;

                    for (cj = 0; cj < ci; cj++)
                        if (strcmp(c99_std[cj].header, c99_std[ci].header) == 0 && body_has(&body, c99_std[cj].name))
                            dup = 1;
                    if (!dup && !(stdio_done && strcmp(c99_std[ci].header, HEADER_STDIO) == 0))
                        sb_f(&out, "#include <%s>\n", c99_std[ci].header);
                }
            }
        }
        if (body_has(&body, "errno"))
            sb_f(&out, "#include <%s>\n", HEADER_ERRNO);
        free(body.p);
    }
    sb_str(&out, "\n");
    sb_cat(&out, &lw.defs);
    sb_str(&out, "\n");
    sb_cat(&out, &lw.fwd);
    sb_str(&out, "\n");
    sb_cat(&out, &lw.slc);
    sb_cat(&out, &lw.agg);
    sb_cat(&out, &lw.help);
    sb_cat(&out, &lw.protos);
    sb_str(&out, "\n");
    sb_cat(&out, &lw.dproto);
    sb_str(&out, "\n");
    sb_cat(&out, &lw.dbody);
    sb_cat(&out, &lw.funcs);
    lw_free(&lw);
    return out.p;
}
