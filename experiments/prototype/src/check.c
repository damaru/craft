#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "types.h"

#define MAX_DEPTH 32

typedef struct Sym {
    const char *name;
    const Type *ty;
    int mut;
    int line;
    int has_cv;         /* immutable locals: the value of the initializer, fixed at the declaration */
    unsigned long long cv;
    TyKind cvk;
} Sym;

typedef struct Ck {
    Arena *ar;
    const char *file;
    FILE *err;
    const Node *prog;
    const Org *org;
    int nerr;
    int quiet;
    Sym *syms;
    int nsym, capsym;
    int *marks;
    int nmark, capmark;
    const Type *ret;
    int blk_unsafe;
    int loops;          /* enclosing loops of the statement being checked (break and continue) */
} Ck;

struct Pat {
    int neg;
    unsigned long long mag;
};

static const Type *expr(Ck *ck, const Node *e, const Type *hint);
static const Type *resolve(Ck *ck, const Node *t);
static void block(Ck *ck, const Node *b);
static void stmt(Ck *ck, const Node *s);
static void stmt_impl(Ck *ck, const Node *s);
static const Type *arrlit_expr(Ck *ck, const Node *e, const Type *hint);

/* The checker annotates the tree it reads (Node.ty); lowering reads the annotations. */
static void set_ty(const Node *n, const Type *t)
{
    ((Node *)n)->ty = t;
}

static void err_at(Ck *ck, int line, const char *fmt, ...)
{
    va_list ap;

    if (ck->quiet)
        return;
    ck->nerr++;
    if (ck->org)
        fprintf(ck->err, "%s:%d: type error: ", ck->org->cfile, ck->org->cline);
    else
        fprintf(ck->err, "%s:%d: type error: ", ck->file, line);
    va_start(ap, fmt);
    vfprintf(ck->err, fmt, ap);
    va_end(ap);
    if (ck->org)
        fprintf(ck->err, " (in code spliced from the quote at %s:%d)", ck->org->qfile,
                ck->org->qline);
    fputc('\n', ck->err);
}

static void tname(const Type *t, char *b, size_t n)
{
    ty_str(t, b, n);
}

static const Type *err_ty(void)
{
    return ty_prim(TY_ERR);
}

static int is_err(const Type *t)
{
    return t->k == TY_ERR;
}

static const Node *find_item(Ck *ck, const char *name)
{
    for (int i = 0; i < ck->prog->list.n; i++) {
        const Node *it = ck->prog->list.v[i];

        if (strcmp(it->s, name) == 0)
            return it;
    }
    return NULL;
}

static const Node *find_item_kind(Ck *ck, const char *name, Kind k)
{
    const Node *it = find_item(ck, name);

    return it && it->kind == k ? it : NULL;
}

static const Node *find_field(const Node *st, const char *name)
{
    for (int i = 0; i < st->list.n; i++)
        if (strcmp(st->list.v[i]->s, name) == 0)
            return st->list.v[i];
    return NULL;
}

/* ---- scopes ------------------------------------------------------------- */

static void push_scope(Ck *ck)
{
    if (ck->nmark == ck->capmark) {
        ck->capmark = ck->capmark ? ck->capmark * 2 : 16;
        ck->marks = realloc(ck->marks, sizeof *ck->marks * (size_t)ck->capmark);
        if (!ck->marks)
            die("out of memory");
    }
    ck->marks[ck->nmark++] = ck->nsym;
}

static void pop_scope(Ck *ck)
{
    ck->nsym = ck->marks[--ck->nmark];
}

static Sym *find_local(Ck *ck, const char *name)
{
    for (int i = ck->nsym - 1; i >= 0; i--)
        if (strcmp(ck->syms[i].name, name) == 0)
            return &ck->syms[i];
    return NULL;
}

static void declare(Ck *ck, const char *name, const Type *t, int mut, int line)
{
    Sym *s;
    int from = ck->nmark ? ck->marks[ck->nmark - 1] : 0;

    for (int i = from; i < ck->nsym; i++)
        if (strcmp(ck->syms[i].name, name) == 0) {
            err_at(ck, line, "redeclaration of '%s'", name);
            break;
        }
    if (ck->nsym == ck->capsym) {
        ck->capsym = ck->capsym ? ck->capsym * 2 : 32;
        ck->syms = realloc(ck->syms, sizeof *ck->syms * (size_t)ck->capsym);
        if (!ck->syms)
            die("out of memory");
    }
    s = &ck->syms[ck->nsym++];
    s->name = name;
    s->ty = t;
    s->mut = mut;
    s->line = line;
    s->has_cv = 0;
}

/* ---- types from syntax -------------------------------------------------- */

/* A compile-time integer: its bits and its type (TY_ERR for an untyped literal). Arithmetic
   wraps at the width of the typed operand (spec 4.1), as at run time. */
typedef struct CVal {
    unsigned long long u;
    TyKind k;
} CVal;

static int int_kind(TyKind k)
{
    return k >= TY_I8 && k <= TY_U64;
}

static unsigned long long kmask(TyKind k)
{
    return int_kind(k) && ty_bits(k) < 64 ? (1ULL << ty_bits(k)) - 1 : ~0ULL;
}

/* A shift count is out of range (Q35): negative, or not below the width of the left operand. */
static int shift_bad(const CVal *c, int bits)
{
    int neg = c->k >= TY_I8 && c->k <= TY_I64 && ((c->u >> (ty_bits(c->k) - 1)) & 1);

    return neg || c->u >= (unsigned long long)bits;
}

/* a >> n for a constant: arithmetic on a signed kind (spec 7.1). */
static unsigned long long shr_const(CVal a, unsigned long long n)
{
    unsigned long long x = a.u;

    if (a.k >= TY_I8 && a.k <= TY_I64 && ((x >> (ty_bits(a.k) - 1)) & 1))
        x |= ~kmask(a.k);
    return (unsigned long long)((long long)x >> n) & kmask(a.k);
}

static int arith_bitop(const char *s)
{
    return s[1] == '\0' && strchr("+-*&|^", s[0]) != NULL;
}

static int ck_const(Ck *ck, const Node *e, CVal *o, int depth)
{
    CVal a, b;
    const Node *d;
    Sym *ls;
    const Type *dt;

    if (depth > MAX_DEPTH)
        return 0;
    switch (e->kind) {
    case E_NUM:
        if (lit_is_float(e->s) || lit_parse(e->s, &o->u) != 0)
            return 0;
        o->k = TY_ERR;
        return 1;
    case E_UN:
        if ((strcmp(e->s, "-") != 0 && strcmp(e->s, "~") != 0) || !ck_const(ck, e->a, &a, depth + 1))
            return 0;
        o->k = a.k;
        o->u = (e->s[0] == '-' ? 0ULL - a.u : ~a.u) & kmask(a.k);
        return 1;
    case E_ID:
        ls = find_local(ck, e->s);
        if (ls) {
            if (ls->mut || !ls->has_cv)
                return 0;
            a.u = ls->cv;
            a.k = ls->cvk;
            o->k = int_kind(ls->ty->k) ? ls->ty->k : a.k;
            o->u = a.u & kmask(o->k);
            return 1;
        }
        d = find_item_kind(ck, e->s, I_CONST);
        if (!d || !ck_const(ck, d->b, &a, depth + 1))
            return 0;
        dt = d->a && d->a->kind == T_NAME ? ty_prim_name(d->a->s) : NULL;
        o->k = dt && int_kind(dt->k) ? dt->k : a.k;
        o->u = a.u & kmask(o->k);
        return 1;
    case E_BIN:
        if (!arith_bitop(e->s) && strcmp(e->s, "<<") != 0 && strcmp(e->s, ">>") != 0)
            return 0;
        if (!ck_const(ck, e->a, &a, depth + 1) || !ck_const(ck, e->b, &b, depth + 1))
            return 0;
        if (e->s[0] == '<' || e->s[0] == '>') {
            if (shift_bad(&b, a.k == TY_ERR ? 64 : ty_bits(a.k)))
                return 0;
            o->k = a.k;
            o->u = (e->s[0] == '<' ? a.u << b.u : shr_const(a, b.u)) & kmask(o->k);
            return 1;
        }
        o->k = a.k != TY_ERR ? a.k : b.k;
        o->u = (e->s[0] == '+' ? a.u + b.u : e->s[0] == '-' ? a.u - b.u : e->s[0] == '*' ? a.u * b.u
               : e->s[0] == '&' ? a.u & b.u : e->s[0] == '|' ? a.u | b.u : a.u ^ b.u) & kmask(o->k);
        return 1;
    default:
        return 0;
    }
}

/* A non-negative constant as an unsigned value (array lengths, indices). */
static int const_int(Ck *ck, const Node *e, unsigned long long *v, int depth)
{
    CVal c;

    if (!ck_const(ck, e, &c, depth))
        return 0;
    if (c.k == TY_ERR ? (c.u >> 63) != 0 : int_kind(c.k) && (c.u >> (ty_bits(c.k) - 1)) != 0 && c.k <= TY_I64)
        return 0;
    *v = c.u;
    return 1;
}

static const Type *resolve_impl(Ck *ck, const Node *t)
{
    const Type *el, *p;
    unsigned long long n;
    const Node *d;

    switch (t->kind) {
    case T_NAME:
        p = ty_prim_name(t->s);
        if (p)
            return p;
        d = find_item_kind(ck, t->s, I_STRUCT);
        if (d)
            return ty_struct(ck->ar, d);
        err_at(ck, t->line, "unknown type '%s'", t->s);
        return err_ty();
    case T_SLICE:
        return ty_ctor(ck->ar, TY_SLICE, resolve(ck, t->a), NULL);
    case T_ARRAY:
        el = resolve(ck, t->b);
        if (!const_int(ck, t->a, &n, 0)) {
            CVal lc;

            if (ck_const(ck, t->a, &lc, 0))
                err_at(ck, t->line, "array length is negative or out of range");
            else
                err_at(ck, t->line, "array length is not a constant");
            return err_ty();
        }
        return ty_array(ck->ar, el, n);
    case T_CTOR:
        if (strcmp(t->s, "own") == 0)
            return ty_ctor(ck->ar, TY_OWN, resolve(ck, t->a), NULL);
        if (strcmp(t->s, "ptr") == 0)
            return ty_ctor(ck->ar, TY_PTR, resolve(ck, t->a), NULL);
        if (strcmp(t->s, "ref") == 0)
            return ty_ctor(ck->ar, TY_REF, resolve(ck, t->a), t->b ? t->b->s : NULL);
        if (strcmp(t->s, "mut") == 0)
            return ty_ctor(ck->ar, TY_MUT, resolve(ck, t->a), t->b ? t->b->s : NULL);
        if (strcmp(t->s, "slice") == 0)
            return ty_ctor(ck->ar, TY_SLICE, resolve(ck, t->a), t->b ? t->b->s : NULL);
        err_at(ck, t->line, "unsupported type constructor '%s' in this checker", t->s);
        return err_ty();
    default:
        err_at(ck, t->line, "malformed type");
        return err_ty();
    }
}

static const Type *resolve(Ck *ck, const Node *t)
{
    const Type *r = resolve_impl(ck, t);

    set_ty(t, r);
    return r;
}

/* Resolves a type without reporting: used where the declaration was already checked. */
static const Type *resolve_quiet(Ck *ck, const Node *t)
{
    const Type *r;

    ck->quiet++;
    r = resolve(ck, t);
    ck->quiet--;
    return r;
}

static const Type *fn_type(Ck *ck, const Node *f)
{
    int np = 0, i = 0;
    const Type **ps;

    for (int k = 0; k < f->list.n; k++)
        if (f->list.v[k]->a->kind != T_LIFETIME)
            np++;
    ps = arena_alloc(ck->ar, sizeof *ps * (size_t)(np ? np : 1));
    for (int k = 0; k < f->list.n; k++)
        if (f->list.v[k]->a->kind != T_LIFETIME)
            ps[i++] = resolve(ck, f->list.v[k]->a);
    return ty_fn(ck->ar, f, ps, np, resolve(ck, f->a), f->flag || f->kind == I_EXTERN);
}

static const Type *fn_type_quiet(Ck *ck, const Node *f)
{
    const Type *r;

    ck->quiet++;
    r = fn_type(ck, f);
    ck->quiet--;
    return r;
}

/* ---- literals and places ------------------------------------------------ */

static int is_lit(const Node *e)
{
    return e->kind == E_NUM || (e->kind == E_UN && strcmp(e->s, "-") == 0 && is_lit(e->a));
}

static int is_place(const Node *e)
{
    return e->kind == E_ID || e->kind == E_DOT || e->kind == E_INDEX ||
           (e->kind == E_UN && strcmp(e->s, "*") == 0);
}

/* A string literal: its escapes must be among those of spec 5 (\n \t \r \0 \\ \" \xHH). */
static const Type *str_expr(Ck *ck, const Node *e)
{
    size_t n;

    if (str_decode(e->s, NULL, &n) != 0)
        err_at(ck, e->line, "unknown or malformed escape in string literal");
    return ty_prim(TY_STR);
}

static const Type *lit_expr(Ck *ck, const Node *e, const Type *hint, int neg)
{
    unsigned long long mag;
    TyKind k;
    char b[160];

    if (lit_is_float(e->s))
        return ty_prim(hint && hint->k == TY_F64 ? TY_F64 : TY_F32);
    if (lit_parse(e->s, &mag) != 0) {
        err_at(ck, e->line, "bad integer literal '%s'", e->s);
        return err_ty();
    }
    k = hint && ty_is_int(hint) ? hint->k : TY_I32;
    if (!ty_fits(k, neg, mag)) {
        char tb[160];

        tname(ty_prim(k), tb, sizeof tb);
        snprintf(b, sizeof b, "%s%s", neg ? "-" : "", e->s);
        err_at(ck, e->line, "literal %s does not fit %s", b, tb);
        return err_ty();
    }
    return ty_prim(k);
}

/* ---- places and borrows ------------------------------------------------- */

static const Type *autoderef(Ck *ck, const Type *t, int line)
{
    if (t->k == TY_PTR) {
        if (!ck->blk_unsafe)
            err_at(ck, line, "access through raw pointer outside an unsafe block");
        return t->elem;
    }
    if (t->k == TY_OWN || t->k == TY_REF || t->k == TY_MUT)
        return t->elem;
    return t;
}

static const Type *base_type(Ck *ck, const Node *e)
{
    const Type *t;

    ck->quiet++;
    t = expr(ck, e, NULL);
    ck->quiet--;
    return t;
}

/* 1 when place p may be assigned or borrowed exclusively; why names the blocker. */
static int writable(Ck *ck, const Node *p, char *why, size_t n)
{
    const Type *bt;
    Sym *s;

    switch (p->kind) {
    case E_ID:
        s = find_local(ck, p->s);
        if (!s) {
            snprintf(why, n, "'%s' is not a variable", p->s);
            return 0;
        }
        if (s->mut)
            return 1;
        snprintf(why, n, "const binding '%s'", p->s);
        return 0;
    case E_DOT:
    case E_INDEX:
        bt = base_type(ck, p->a);
        if (bt->k == TY_PTR || bt->k == TY_OWN || bt->k == TY_MUT)
            return 1;
        if (bt->k == TY_REF) {
            snprintf(why, n, "a field or element reached through a shared borrow");
            return 0;
        }
        if (bt->k == TY_SLICE) {
            snprintf(why, n, "a slice element (slices are read-only)");
            return 0;
        }
        return writable(ck, p->a, why, n);
    case E_UN:
        bt = base_type(ck, p->a);
        if (bt->k == TY_PTR || bt->k == TY_OWN || bt->k == TY_MUT)
            return 1;
        snprintf(why, n, "a dereference of a shared borrow");
        return 0;
    default:
        snprintf(why, n, "a non-place expression");
        return 0;
    }
}

static const Type *borrow_expr(Ck *ck, const Node *e, TyKind k)
{
    const Node *p = e->a;
    const Type *t;
    char why[128];

    if (!is_place(p)) {
        err_at(ck, e->line, "operand of '%s' must be a place", e->s);
        return err_ty();
    }
    t = expr(ck, p, NULL);
    if (is_err(t))
        return t;
    if (k == TY_MUT) {
        if (t->k == TY_REF) {
            err_at(ck, e->line, "exclusive borrow through a shared borrow");
            return err_ty();
        }
        if (t->k != TY_OWN && t->k != TY_MUT && !writable(ck, p, why, sizeof why)) {
            err_at(ck, e->line, "cannot borrow exclusively: %s", why);
            return err_ty();
        }
    }
    if (t->k == TY_OWN || t->k == TY_MUT || t->k == TY_REF)
        return ty_ctor(ck->ar, k, t->elem, NULL);
    return ty_ctor(ck->ar, k, t, NULL);
}

/* ---- expressions -------------------------------------------------------- */

static const Type *id_expr(Ck *ck, const Node *e)
{
    Sym *s = find_local(ck, e->s);
    const Node *d;

    if (s)
        return s->ty;
    d = find_item(ck, e->s);
    if (d) {
        if (d->kind == I_CONST)
            return resolve_quiet(ck, d->a);
        if (d->kind == I_FN && d->ct) {
            err_at(ck, e->line, "compile-time function '%s' used as a value", e->s);
            return err_ty();
        }
        if (d->kind == I_FN || d->kind == I_EXTERN)
            return fn_type_quiet(ck, d);
        err_at(ck, e->line, "type '%s' used as a value", e->s);
        return err_ty();
    }
    if (strcmp(e->s, "alloc_own") == 0 || strcmp(e->s, "free") == 0 || strcmp(e->s, "raw_ptr") == 0)
        err_at(ck, e->line, "builtin '%s' must be called", e->s);
    else
        err_at(ck, e->line, "unknown name '%s'", e->s);
    return err_ty();
}

static const Type *un_expr(Ck *ck, const Node *e, const Type *hint)
{
    const Type *t;
    char b[160];

    switch (e->s[0]) {
    case '-':
        t = e->a->kind == E_NUM ? lit_expr(ck, e->a, hint, 1) : expr(ck, e->a, hint);
        if (e->a->kind == E_NUM)
            set_ty(e->a, t);
        if (is_err(t) || ty_is_signed(t) || ty_is_float(t))
            return t;
        tname(t, b, sizeof b);
        err_at(ck, e->line, "cannot negate value of type %s", b);
        return err_ty();
    case '!':
        t = expr(ck, e->a, ty_prim(TY_BOOL));
        if (!is_err(t) && t->k != TY_BOOL) {
            tname(t, b, sizeof b);
            err_at(ck, e->line, "operand of '!' must be bool, got %s", b);
            return ty_prim(TY_BOOL);
        }
        return t;
    case '~':
        t = expr(ck, e->a, hint);
        if (is_err(t) || ty_is_int(t))
            return t;
        tname(t, b, sizeof b);
        err_at(ck, e->line, "operator '~' does not apply to %s", b);
        return err_ty();
    case '*':
        t = expr(ck, e->a, NULL);
        if (is_err(t))
            return t;
        if (t->k == TY_PTR) {
            if (!ck->blk_unsafe)
                err_at(ck, e->line, "dereference of raw pointer outside an unsafe block");
            return t->elem;
        }
        if (t->k == TY_OWN || t->k == TY_REF || t->k == TY_MUT)
            return t->elem;
        tname(t, b, sizeof b);
        err_at(ck, e->line, "cannot dereference value of type %s", b);
        return err_ty();
    case '&':
        return borrow_expr(ck, e, TY_REF);
    case '^':
        return borrow_expr(ck, e, TY_MUT);
    default:
        err_at(ck, e->line, "unknown unary operator '%s'", e->s);
        return err_ty();
    }
}

/* Operands with a literal side take their type from the other side. */
static void operands(Ck *ck, const Node *e, const Type *hint, const Type **l, const Type **r)
{
    if (is_lit(e->a) && !is_lit(e->b)) {
        *r = expr(ck, e->b, hint);
        *l = expr(ck, e->a, *r);
    } else {
        *l = expr(ck, e->a, hint);
        *r = expr(ck, e->b, *l);
    }
}

static int is_cmp(const char *op)
{
    return !strcmp(op, "==") || !strcmp(op, "!=") || !strcmp(op, "<") ||
           !strcmp(op, "<=") || !strcmp(op, ">") || !strcmp(op, ">=");
}

static const Type *cmp_expr(Ck *ck, const Node *e, const Type *l, const Type *r)
{
    char b1[160], b2[160];
    int eq = !strcmp(e->s, "==") || !strcmp(e->s, "!=");
    const Type *bool_t = ty_prim(TY_BOOL);

    if (is_err(l) || is_err(r))
        return bool_t;
    if (eq && (l->k == TY_PTR || l->k == TY_NULL || r->k == TY_PTR || r->k == TY_NULL)) {
        if (ty_assignable(l, r) || ty_assignable(r, l))
            return bool_t;
    }
    tname(l, b1, sizeof b1);
    tname(r, b2, sizeof b2);
    if (!ty_eq(l, r)) {
        err_at(ck, e->line, "cannot compare %s with %s", b1, b2);
        return bool_t;
    }
    if (eq && (ty_is_numeric(l) || l->k == TY_BOOL))
        return bool_t;
    if (!eq && ty_is_numeric(l))
        return bool_t;
    err_at(ck, e->line, "operator '%s' does not apply to %s", e->s, b1);
    return bool_t;
}

/* A divisor that is a constant zero is rejected at compile time (spec 7.1). */
static int zero_div(Ck *ck, const Node *d)
{
    CVal c;

    return ck_const(ck, d, &c, 0) && (c.u & kmask(c.k)) == 0;
}

/* MIN / -1 and MIN % -1 for a signed type, with both operands constant (spec 7.1). */
static int min_div_neg1(Ck *ck, const Node *e, const Type *t)
{
    CVal a, b;
    unsigned long long m = kmask(t->k);

    if (!ty_is_signed(t) || !ck_const(ck, e->a, &a, 0) || !ck_const(ck, e->b, &b, 0))
        return 0;
    return (a.u & m) == (m >> 1) + 1 && (b.u & m) == m;
}

static const Type *arith_expr(Ck *ck, const Node *e, const Type *hint)
{
    const Type *l, *r;
    char b1[160], b2[160];

    operands(ck, e, hint, &l, &r);
    if (is_err(l) || is_err(r))
        return err_ty();
    if (l->k == TY_PTR && (e->s[0] == '+' || e->s[0] == '-') && ty_is_int(r)) {
        if (!ck->blk_unsafe)
            err_at(ck, e->line, "pointer arithmetic on a raw pointer requires an unsafe block");
        return l;
    }
    tname(l, b1, sizeof b1);
    tname(r, b2, sizeof b2);
    if (!ty_eq(l, r)) {
        err_at(ck, e->line, "operands of '%s' have different types: %s and %s", e->s, b1, b2);
        return err_ty();
    }
    if (!ty_is_numeric(l) || (e->s[0] == '%' && !ty_is_int(l))) {
        err_at(ck, e->line, "operator '%s' does not apply to %s", e->s, b1);
        return err_ty();
    }
    if ((e->s[0] == '/' || e->s[0] == '%') && zero_div(ck, e->b))
        err_at(ck, e->line, "%s by a constant zero", e->s[0] == '/' ? "division" : "remainder");
    else if ((e->s[0] == '/' || e->s[0] == '%') && min_div_neg1(ck, e, l))
        err_at(ck, e->line, "%s overflows %s (constant operands)", e->s[0] == '/' ? "MIN / -1" : "MIN % -1", b1);
    return l;
}

/* & ^ | need two operands of one integer type; << and >> take an integer left operand and an
   integer count (spec 7.1, Q35). A constant count that is out of range is a compile error. */
static const Type *bits_expr(Ck *ck, const Node *e, const Type *hint)
{
    int sh = e->s[0] == '<' || e->s[0] == '>';
    const Type *l, *r;
    char b1[160], b2[160];
    CVal c;

    if (sh) {
        l = expr(ck, e->a, hint);
        r = expr(ck, e->b, NULL);
    } else {
        operands(ck, e, hint, &l, &r);
    }
    if (is_err(l) || is_err(r))
        return err_ty();
    tname(l, b1, sizeof b1);
    tname(r, b2, sizeof b2);
    if (sh) {
        if (!ty_is_int(l)) {
            err_at(ck, e->line, "operator '%s' does not apply to %s", e->s, b1);
            return err_ty();
        }
        if (!ty_is_int(r)) {
            err_at(ck, e->line, "shift count of '%s' must be an integer, got %s", e->s, b2);
            return err_ty();
        }
        if (ck_const(ck, e->b, &c, 0) && shift_bad(&c, ty_bits(l->k)))
            err_at(ck, e->line, "shift count is out of range for a %d-bit operand (a constant shift traps)",
                   ty_bits(l->k));
        return l;
    }
    if (!ty_eq(l, r)) {
        err_at(ck, e->line, "operands of '%s' have different types: %s and %s", e->s, b1, b2);
        return err_ty();
    }
    if (!ty_is_int(l)) {
        err_at(ck, e->line, "operator '%s' does not apply to %s", e->s, b1);
        return err_ty();
    }
    return l;
}

static const Type *bin_expr(Ck *ck, const Node *e, const Type *hint)
{
    const Type *l, *r, *bool_t = ty_prim(TY_BOOL);
    char b[160];

    if (!strcmp(e->s, "&&") || !strcmp(e->s, "||")) {
        l = expr(ck, e->a, bool_t);
        r = expr(ck, e->b, bool_t);
        if (!is_err(l) && l->k != TY_BOOL) {
            tname(l, b, sizeof b);
            err_at(ck, e->a->line, "operand of '%s' must be bool, got %s", e->s, b);
        }
        if (!is_err(r) && r->k != TY_BOOL) {
            tname(r, b, sizeof b);
            err_at(ck, e->b->line, "operand of '%s' must be bool, got %s", e->s, b);
        }
        return bool_t;
    }
    if (is_cmp(e->s)) {
        operands(ck, e, NULL, &l, &r);
        return cmp_expr(ck, e, l, r);
    }
    if (!strcmp(e->s, "&") || !strcmp(e->s, "|") || !strcmp(e->s, "^") || !strcmp(e->s, "<<") || !strcmp(e->s, ">>"))
        return bits_expr(ck, e, hint);
    return arith_expr(ck, e, hint);
}

static const Type *cast_expr(Ck *ck, const Node *e)
{
    const Type *from = expr(ck, e->a, NULL);
    const Type *to = resolve(ck, e->b);
    char b1[160], b2[160];
    int ok;

    if (is_err(from) || is_err(to))
        return to;
    ok = (ty_is_numeric(from) && ty_is_numeric(to)) ||
         (from->k == TY_PTR && to->k == TY_PTR) ||
         (from->k == TY_NULL && to->k == TY_PTR) ||
         (from->k == TY_ARRAY && to->k == TY_SLICE && ty_eq(from->elem, to->elem)) ||
         ty_eq(from, to);
    if (!ok) {
        tname(from, b1, sizeof b1);
        tname(to, b2, sizeof b2);
        err_at(ck, e->line, "cannot cast %s to %s", b1, b2);
        return err_ty();
    }
    if (from->k == TY_ARRAY && from->n == 0 && to->k == TY_SLICE) {
        err_at(ck, e->line, "a zero-length array cannot become a slice: it has no storage (spec Q35)");
        return err_ty();
    }
    return to;
}

static const Type *dot_expr(Ck *ck, const Node *e)
{
    const Type *t = expr(ck, e->a, NULL);
    const Node *f;
    char b[160];

    if (is_err(t))
        return t;
    t = autoderef(ck, t, e->line);
    if (t->k == TY_STRUCT) {
        f = find_field(t->decl, e->s);
        if (!f) {
            err_at(ck, e->line, "struct %s has no field '%s'", t->decl->s, e->s);
            return err_ty();
        }
        return resolve_quiet(ck, f->a);
    }
    if ((t->k == TY_SLICE || t->k == TY_ARRAY) && strcmp(e->s, "len") == 0)
        return ty_prim(TY_U64);
    tname(t, b, sizeof b);
    err_at(ck, e->line, "type %s has no field '%s'", b, e->s);
    return err_ty();
}

static void check_index_int(Ck *ck, const Node *idx, const Type *it)
{
    char b[160];

    if (!is_err(it) && !ty_is_int(it)) {
        tname(it, b, sizeof b);
        err_at(ck, idx->line, "index must be an integer, got %s", b);
    }
}

static const Type *index_expr(Ck *ck, const Node *e)
{
    const Type *bt = expr(ck, e->a, NULL);
    const Type *it;
    unsigned long long v;
    char b[160];

    if (bt->k == TY_ARRAY && bt->n == 0)
        err_at(ck, e->line, "index into a zero-length array");

    if (is_err(bt))
        return bt;
    bt = autoderef(ck, bt, e->line);
    if (bt->k != TY_ARRAY && bt->k != TY_SLICE) {
        tname(bt, b, sizeof b);
        err_at(ck, e->line, "cannot index value of type %s", b);
        return err_ty();
    }
    it = expr(ck, e->b, NULL);
    check_index_int(ck, e->b, it);
    if (bt->k == TY_ARRAY && const_int(ck, e->b, &v, 0) && v >= bt->n)
        err_at(ck, e->line, "index %llu is out of range for array of length %llu", v, bt->n);
    return bt->elem;
}

static const Type *slice_expr(Ck *ck, const Node *e)
{
    const Type *bt = expr(ck, e->a, NULL);
    const Type *it;
    unsigned long long hi;
    int incl;
    char b[160];

    if (is_err(bt))
        return bt;
    bt = autoderef(ck, bt, e->line);
    if (bt->k != TY_ARRAY && bt->k != TY_SLICE) {
        tname(bt, b, sizeof b);
        err_at(ck, e->line, "cannot take a range of value of type %s", b);
        return err_ty();
    }
    if (bt->k == TY_ARRAY && bt->n == 0) {
        err_at(ck, e->line, "a range over a zero-length array: a zero-length array has no storage (spec Q35)");
        return err_ty();
    }
    if (e->b) {
        it = expr(ck, e->b, NULL);
        check_index_int(ck, e->b, it);
    }
    if (e->c) {
        it = expr(ck, e->c, NULL);
        check_index_int(ck, e->c, it);
        incl = !strcmp(e->s, "..=");
        if (bt->k == TY_ARRAY && const_int(ck, e->c, &hi, 0) && (incl ? hi >= bt->n : hi > bt->n))
            err_at(ck, e->line, "range end %llu is out of range for array of length %llu", hi, bt->n);
    }
    return ty_ctor(ck->ar, TY_SLICE, bt->elem, NULL);
}

static int is_builtin(const char *s)
{
    return !strcmp(s, "alloc_own") || !strcmp(s, "free") || !strcmp(s, "raw_ptr");
}

/* An error with a code (spec 15.2), in the shape of the obligation engine's failures. */
static void err_code(Ck *ck, const char *code, int line, const char *msg)
{
    if (ck->quiet)
        return;
    ck->nerr++;
    fprintf(ck->err, "error[%s]: %s\n  --> %s:%d:1\n", code, msg, ck->file, line);
}

/* spec 10.2, Q36: a move-only value is own(T), or an array or struct that holds one. */
static int move_only(Ck *ck, const Type *t, int depth)
{
    if (!t || depth > MAX_DEPTH)
        return 0;
    if (t->k == TY_OWN)
        return 1;
    if (t->k == TY_ARRAY)
        return move_only(ck, t->elem, depth + 1);
    if (t->k == TY_STRUCT) {
        for (int i = 0; i < t->decl->list.n; i++)
            if (move_only(ck, resolve_quiet(ck, t->decl->list.v[i]->a), depth + 1))
                return 1;
    }
    return 0;
}

/* The field of struct sd that holds an own(T) and so must be given in a literal (Q38), or NULL. */
static const Node *own_field_of(Ck *ck, const Node *sd)
{
    for (int i = 0; i < sd->list.n; i++)
        if (move_only(ck, resolve_quiet(ck, sd->list.v[i]->a), 0))
            return sd->list.v[i];
    return NULL;
}

/* The initializer given for field name in literal lit, or NULL. */
static const Node *lit_init(const Node *lit, const char *name)
{
    for (int i = 0; i < lit->list.n; i++)
        if (strcmp(lit->list.v[i]->s, name) == 0)
            return lit->list.v[i];
    return NULL;
}

/* spec 10.2, Q36 and Q37: a field is never moved out of a struct, and a place reached through a
   ref or mut borrow is never moved out. Called wherever a value is used as a whole. */
static void move_out_check(Ck *ck, const Node *e, const Type *t)
{
    const Node *n;
    int brw = 0;

    if (is_err(t) || !move_only(ck, t, 0))
        return;
    if (e->kind == E_INDEX) {
        err_code(ck, "E002", e->line, "cannot move out of an indexed place (spec 10.3, Q42); use the array "
                 "as a whole");
        return;
    }
    if (e->kind == E_UN && e->s[0] == '*') {
        err_code(ck, "E002", e->line, "cannot move out of a place reached through *p (spec 10.3, Q42)");
        return;
    }
    if (e->kind != E_DOT)
        return;
    for (n = e->a; n; n = n->a) {
        if (n->ty && (n->ty->k == TY_REF || n->ty->k == TY_MUT))
            brw = 1;
        if (n->kind != E_DOT && n->kind != E_INDEX)
            break;
    }
    if (brw)
        err_code(ck, "E002", e->line, "cannot move out of a place reached through a ref or mut borrow "
                 "(spec 10.2, Q37)");
    else
        err_code(ck, "E002", e->line, "cannot move a field out of a struct (spec 10.2, Q36); use the "
                 "struct as a whole");
}

/* spec 4.3a, Q38: Name { field: expr, ... }. A field not given is zero-initialized, except an
   own(T) field, which must be given. */
static const Type *struct_lit_expr(Ck *ck, const Node *e)
{
    const Node *sd = find_item_kind(ck, e->s, I_STRUCT);
    const Type *t;
    Node tn;

    if (!sd) {
        err_at(ck, e->line, "unknown struct '%s'", e->s);
        for (int i = 0; i < e->list.n; i++)
            expr(ck, e->list.v[i]->a, NULL);
        return err_ty();
    }
    memset(&tn, 0, sizeof tn);
    tn.kind = T_NAME;
    tn.s = e->s;
    tn.line = e->line;
    t = resolve(ck, &tn);
    for (int i = 0; i < e->list.n; i++) {
        const Node *fi = e->list.v[i];
        const Node *f = find_field(sd, fi->s);
        const Type *ft, *at;

        for (int j = 0; j < i; j++)
            if (strcmp(e->list.v[j]->s, fi->s) == 0)
                err_at(ck, fi->line, "field '%s' is given twice in a literal of %s", fi->s, e->s);
        if (!f) {
            err_at(ck, fi->line, "struct %s has no field '%s'", e->s, fi->s);
            expr(ck, fi->a, NULL);
            continue;
        }
        ft = resolve_quiet(ck, f->a);
        at = expr(ck, fi->a, ft);
        if (is_err(at) || is_err(ft))
            continue;
        move_out_check(ck, fi->a, at);
        if (!ty_assignable(at, ft)) {
            char b1[160], b2[160];

            tname(ft, b1, sizeof b1);
            tname(at, b2, sizeof b2);
            err_at(ck, fi->line, "field '%s' of %s: cannot initialize %s with %s", fi->s, e->s, b1, b2);
        }
    }
    for (int i = 0; i < sd->list.n; i++) {
        const Node *f = sd->list.v[i];
        char b[160];

        if (lit_init(e, f->s) || !move_only(ck, resolve_quiet(ck, f->a), 0))
            continue;
        tname(resolve_quiet(ck, f->a), b, sizeof b);
        err_at(ck, e->line, "struct literal of %s omits field '%s' of type %s: an own(T) field must be "
               "given (spec Q38)", e->s, f->s, b);
    }
    return t;
}

static const Type *builtin_call(Ck *ck, const Node *e)
{
    const char *nm = e->a->s;
    const Node *arg;
    const Type *t;
    char b[160];

    if (e->list.n != 1) {
        err_at(ck, e->line, "'%s' expects 1 argument, got %d", nm, e->list.n);
        return err_ty();
    }
    arg = e->list.v[0];
    if (strcmp(nm, "alloc_own") == 0) {
        Node tn;
        const Node *miss;

        if (arg->kind == E_SLIT) {
            t = expr(ck, arg, NULL);
            if (is_err(t))
                return t;
            return ty_ctor(ck->ar, TY_OWN, t, NULL);
        }
        if (arg->kind != E_ID) {
            err_at(ck, arg->line, "'alloc_own' expects a type name or a struct literal");
            return err_ty();
        }
        memset(&tn, 0, sizeof tn);
        tn.kind = T_NAME;
        tn.s = arg->s;
        tn.line = arg->line;
        t = resolve(ck, &tn);
        if (is_err(t))
            return t;
        if (t->k == TY_VOID) {
            err_at(ck, arg->line, "cannot allocate void");
            return err_ty();
        }
        miss = t->k == TY_STRUCT ? own_field_of(ck, t->decl) : NULL;
        if (miss) {
            err_at(ck, arg->line, "alloc_own(%s) omits own(T) field '%s' (spec Q38): write alloc_own(%s { %s: ... })",
                   arg->s, miss->s, arg->s, miss->s);
            return err_ty();
        }
        return ty_ctor(ck->ar, TY_OWN, t, NULL);
    }
    t = expr(ck, arg, NULL);
    if (is_err(t))
        return t;
    if (strcmp(nm, "free") == 0) {
        if (t->k != TY_OWN) {
            tname(t, b, sizeof b);
            err_at(ck, arg->line, "'free' expects an own(T) value, got %s", b);
        }
        return ty_prim(TY_VOID);
    }
    if (t->k != TY_SLICE && t->k != TY_ARRAY) {
        tname(t, b, sizeof b);
        err_at(ck, arg->line, "'raw_ptr' expects a slice or array, got %s", b);
        return err_ty();
    }
    if (t->k == TY_ARRAY && t->n == 0) {
        err_at(ck, arg->line, "'raw_ptr' of a zero-length array: a zero-length array has no storage (spec Q35)");
        return err_ty();
    }
    return ty_ctor(ck->ar, TY_PTR, t->elem, NULL);
}

static const Type *call_expr(Ck *ck, const Node *e)
{
    const Node *c = e->a;
    const char *fname = c->kind == E_ID ? c->s : "<value>";
    const Type *ft;
    char b[160];
    int i;

    if (c->kind == E_ID && !find_local(ck, c->s) && !find_item(ck, c->s) && is_builtin(c->s))
        return builtin_call(ck, e);
    ft = expr(ck, c, NULL);
    if (is_err(ft)) {
        for (i = 0; i < e->list.n; i++)
            expr(ck, e->list.v[i], NULL);
        return ft;
    }
    if (ft->k != TY_FN) {
        tname(ft, b, sizeof b);
        err_at(ck, e->line, "called value of type %s is not a function", b);
        return err_ty();
    }
    if (ft->unsafe && !ck->blk_unsafe)
        err_at(ck, e->line, "call to unsafe function '%s' outside an unsafe block", fname);
    {
        /* spec 13.3: a variadic foreign function takes at least its fixed arguments; the rest are
           passed as C variadic arguments, which must be scalars or pointers (C default promotions). */
        int variadic = ft->decl && ft->decl->variadic;

        if ((!variadic && e->list.n != ft->np) || (variadic && e->list.n < ft->np)) {
            err_at(ck, e->line, "'%s' expects %s%d argument(s), got %d", fname,
                   variadic ? "at least " : "", ft->np, e->list.n);
            for (i = 0; i < e->list.n; i++)
                expr(ck, e->list.v[i], NULL);
            return ft->elem;
        }
        for (i = ft->np; variadic && i < e->list.n; i++) {
            const Type *vt = expr(ck, e->list.v[i], NULL);

            if (is_err(vt))
                continue;
            switch (vt->k) {
            case TY_I8: case TY_I16: case TY_I32: case TY_I64:
            case TY_U8: case TY_U16: case TY_U32: case TY_U64:
            case TY_F32: case TY_F64: case TY_BOOL:
            case TY_PTR: case TY_OWN: case TY_REF: case TY_MUT:
                if (vt->k == TY_I32 || vt->k == TY_U32 || vt->k == TY_I64 || vt->k == TY_U64 ||
                    vt->k == TY_F64 || vt->k == TY_PTR || vt->k == TY_OWN || vt->k == TY_REF ||
                    vt->k == TY_MUT)
                    break;
                tname(vt, b, sizeof b);
                err_at(ck, e->list.v[i]->line,
                       "variadic argument %d of '%s': type %s is not passed to a C variadic function "
                       "(use i32, u32, i64, u64, f64 or a pointer, with an explicit as)",
                       i + 1, fname, b);
                break;
            default:
                tname(vt, b, sizeof b);
                err_at(ck, e->list.v[i]->line,
                       "variadic argument %d of '%s': type %s is not passed to a C variadic function",
                       i + 1, fname, b);
            }
        }
    }
    for (i = 0; i < ft->np; i++) {
        const Node *arg = e->list.v[i];
        const Type *at = expr(ck, arg, ft->ps[i]);
        char b1[160], b2[160];

        move_out_check(ck, arg, at);
        if (ty_assignable(at, ft->ps[i]))
            continue;
        tname(ft->ps[i], b1, sizeof b1);
        tname(at, b2, sizeof b2);
        if (arg->kind == E_UN && arg->s[0] == '&' && ft->ps[i]->k == TY_MUT)
            err_at(ck, arg->line, "argument %d of '%s': exclusive borrow %s expected, found shared borrow &",
                   i + 1, fname, b1);
        else
            err_at(ck, arg->line, "argument %d of '%s': expected %s, got %s", i + 1, fname, b1, b2);
    }
    return ft->elem;
}

static const Type *expr_impl(Ck *ck, const Node *e, const Type *hint)
{
    switch (e->kind) {
    case E_NUM:
        return lit_expr(ck, e, hint, 0);
    case E_BOOL:
        return ty_prim(TY_BOOL);
    case E_STR:
        return str_expr(ck, e);
    case E_NULL:
        return ty_prim(TY_NULL);
    case E_ID:
        return id_expr(ck, e);
    case E_UN:
        return un_expr(ck, e, hint);
    case E_BIN:
        return bin_expr(ck, e, hint);
    case E_CAST:
        return cast_expr(ck, e);
    case E_DOT:
        return dot_expr(ck, e);
    case E_INDEX:
        return index_expr(ck, e);
    case E_SLICE:
        return slice_expr(ck, e);
    case E_CALL:
        return call_expr(ck, e);
    case E_ARRLIT:
        return arrlit_expr(ck, e, hint);
    case E_SLIT:
        return struct_lit_expr(ck, e);
    default:
        err_at(ck, e->line, "unsupported expression");
        return err_ty();
    }
}

/* ---- statements --------------------------------------------------------- */

static const Type *expr(Ck *ck, const Node *e, const Type *hint)
{
    const Org *save = ck->org;
    const Type *t;

    if (e->org)
        ck->org = e->org;
    t = expr_impl(ck, e, hint);
    ck->org = save;
    set_ty(e, t);
    return t;
}

static void cond(Ck *ck, const Node *e)
{
    const Type *t = expr(ck, e, ty_prim(TY_BOOL));
    char b[160];

    if (!is_err(t) && t->k != TY_BOOL) {
        tname(t, b, sizeof b);
        err_at(ck, e->line, "condition must be bool, got %s", b);
    }
}

static void decl_stmt(Ck *ck, const Node *s)
{
    const Type *dt = s->a ? resolve(ck, s->a) : NULL;
    char bn[160];

    if (!s->b) {
        if (!dt) {
            err_at(ck, s->line, "'%s' needs a type or an initializer (spec 6.1)", s->s);
            dt = err_ty();
        } else if (!is_err(dt) && move_only(ck, dt, 0)) {
            tname(dt, bn, sizeof bn);
            err_at(ck, s->line, "'%s' of type %s is declared without an initializer: an own(T) must be given "
                   "an initial value (spec Q44)", s->s, bn);
        } else if (!is_err(dt)) {
            err_at(ck, s->line, "'%s' is declared without an initializer: not supported by the prototype "
                   "(spec 6.1)", s->s);
        }
        declare(ck, s->s, dt, s->flag, s->line);
        return;
    }
    const Type *it = expr(ck, s->b, dt);
    const Type *t = dt;
    CVal cv;
    int hc = !s->flag && s->b && ck_const(ck, s->b, &cv, 0);
    char b1[160], b2[160];

    move_out_check(ck, s->b, it);
    if (dt) {
        if (!ty_assignable(it, dt)) {
            tname(dt, b1, sizeof b1);
            tname(it, b2, sizeof b2);
            err_at(ck, s->line, "cannot initialize '%s' of type %s with %s", s->s, b1, b2);
        }
    } else if (it->k == TY_NULL) {
        err_at(ck, s->line, "cannot infer the type of '%s' from null", s->s);
        t = err_ty();
    } else {
        t = it;
    }
    if (t->k == TY_VOID) {
        err_at(ck, s->line, "'%s' cannot have type void", s->s);
        t = err_ty();
    }
    set_ty(s, t);
    declare(ck, s->s, t, s->flag, s->line);
    if (hc) {
        /* an immutable binding's value (spec 6.1) is fixed here, in the scope of its initializer,
           so a later shadowing name cannot change the proof (review R5-08) */
        Sym *ls = find_local(ck, s->s);

        if (ls) {
            ls->has_cv = 1;
            ls->cv = cv.u;
            ls->cvk = cv.k;
        }
    }
}

static void assign_stmt(Ck *ck, const Node *s)
{
    const Node *l = s->a;
    const Type *lt, *rt;
    char why[128], b1[160], b2[160];
    int bitop = s->s[0] == '&' || s->s[0] == '|' || s->s[0] == '^';
    int shift = s->s[0] == '<' || s->s[0] == '>';

    if (!is_place(l)) {
        err_at(ck, s->line, "left side of '%s' is not a place", s->s);
        expr(ck, s->b, NULL);
        return;
    }
    lt = expr(ck, l, NULL);
    rt = expr(ck, s->b, shift ? NULL : lt);
    move_out_check(ck, s->b, rt);
    if (is_err(lt) || is_err(rt))
        return;
    if (!writable(ck, l, why, sizeof why)) {
        err_at(ck, s->line, "cannot assign to %s", why);
        return;
    }
    tname(lt, b1, sizeof b1);
    tname(rt, b2, sizeof b2);
    if (strcmp(s->s, "=") == 0) {
        if (!ty_assignable(rt, lt))
            err_at(ck, s->line, "cannot assign %s to %s", b2, b1);
        return;
    }
    if ((s->s[0] == '/' || s->s[0] == '%') && zero_div(ck, s->b))
        err_at(ck, s->line, "%s by a constant zero", s->s[0] == '/' ? "division" : "remainder");
    if (bitop || shift) {
        CVal c;

        if (!ty_is_int(lt)) {
            err_at(ck, s->line, "operator '%s' does not apply to %s", s->s, b1);
        } else if (shift) {
            if (!ty_is_int(rt))
                err_at(ck, s->line, "shift count of '%s' must be an integer, got %s", s->s, b2);
            else if (ck_const(ck, s->b, &c, 0) && shift_bad(&c, ty_bits(lt->k)))
                err_at(ck, s->line, "shift count is out of range for a %d-bit operand (a constant shift traps)",
                       ty_bits(lt->k));
        } else if (!ty_eq(lt, rt)) {
            err_at(ck, s->line, "operands of '%s' have different types: %s and %s", s->s, b1, b2);
        }
        return;
    }
    if (ty_is_numeric(lt) && ty_eq(lt, rt))
        return;
    if (lt->k == TY_PTR && ty_is_int(rt) && (s->s[0] == '+' || s->s[0] == '-')) {
        if (!ck->blk_unsafe)
            err_at(ck, s->line, "pointer arithmetic on a raw pointer requires an unsafe block");
        return;
    }
    err_at(ck, s->line, "operator '%s' does not apply to %s and %s", s->s, b1, b2);
}

static void return_stmt(Ck *ck, const Node *s)
{
    const Type *t;
    char b1[160], b2[160];

    if (!s->a) {
        if (ck->ret->k != TY_VOID && !is_err(ck->ret)) {
            tname(ck->ret, b1, sizeof b1);
            err_at(ck, s->line, "return without a value in function returning %s", b1);
        }
        return;
    }
    t = expr(ck, s->a, ck->ret);
    move_out_check(ck, s->a, t);
    if (ck->ret->k == TY_VOID) {
        if (s->flag == 1)
            err_at(ck, s->line, "the function body ends in an expression, but the function returns void: "
                   "end it with ';' (spec 8.2)");
        else
            err_at(ck, s->line, "return with a value in a void function");
        return;
    }
    if (!ty_assignable(t, ck->ret)) {
        tname(ck->ret, b1, sizeof b1);
        tname(t, b2, sizeof b2);
        err_at(ck, s->line, "return type mismatch: expected %s, got %s", b1, b2);
    }
}

static void match_stmt(Ck *ck, const Node *s)
{
    const Type *st = expr(ck, s->a, NULL);
    struct Pat *pat = arena_alloc(ck->ar, sizeof *pat * (size_t)(s->list.n ? s->list.n : 1));
    int npat = 0, has_def = 0;
    char b[160];

    if (!is_err(st) && !ty_is_int(st)) {
        tname(st, b, sizeof b);
        err_at(ck, s->line, "match scrutinee must be an integer, got %s", b);
    }
    for (int i = 0; i < s->list.n; i++) {
        const Node *arm = s->list.v[i];

        if (strcmp(arm->s, "default") == 0) {
            if (has_def)
                err_at(ck, arm->line, "duplicate default arm");
            has_def = 1;
        } else {
            int neg = arm->s[0] == '-';
            const char *num = neg ? arm->s + 1 : arm->s;
            unsigned long long mag;

            if (lit_parse(num, &mag) != 0) {
                err_at(ck, arm->line, "match pattern '%s' is not an integer literal", arm->s);
            } else {
                if (!is_err(st) && ty_is_int(st) && !ty_fits(st->k, neg, mag)) {
                    tname(st, b, sizeof b);
                    err_at(ck, arm->line, "pattern %s does not fit %s", arm->s, b);
                }
                for (int j = 0; j < npat; j++)
                    if (pat[j].neg == neg && pat[j].mag == mag) {
                        err_at(ck, arm->line, "duplicate match arm %s", arm->s);
                        break;
                    }
                pat[npat].neg = neg;
                pat[npat].mag = mag;
                npat++;
            }
        }
        block(ck, arm->a);
    }
    if (!has_def)
        err_at(ck, s->line, "match has no default arm");
}

static void for_stmt(Ck *ck, const Node *s)
{
    const Type *lt = expr(ck, s->a, NULL);
    const Type *ht = expr(ck, s->c, lt);
    char b1[160], b2[160];

    if (!is_err(lt) && !ty_is_int(lt)) {
        tname(lt, b1, sizeof b1);
        err_at(ck, s->line, "range bounds must be integers, got %s", b1);
    } else if (!is_err(lt) && !is_err(ht) && !ty_eq(lt, ht)) {
        tname(lt, b1, sizeof b1);
        tname(ht, b2, sizeof b2);
        err_at(ck, s->line, "range bounds have different types: %s and %s", b1, b2);
    }
    set_ty(s, lt);
    push_scope(ck);
    declare(ck, s->s, lt, 0, s->line);
    ck->loops++;
    block(ck, s->b);
    ck->loops--;
    pop_scope(ck);
}

static const Type *arrlit_expr(Ck *ck, const Node *e, const Type *hint)
{
    const Type *at, *et, *t;
    char b1[160], b2[160];

    if (e->b) {
        at = resolve(ck, e->b);
        if (is_err(at)) {
            for (int i = 0; i < e->list.n; i++)
                expr(ck, e->list.v[i], NULL);
            return at;
        }
        if (at->k != TY_ARRAY) {
            err_at(ck, e->line, "array literal needs an array type");
            return err_ty();
        }
        if (e->list.n > 0 && (unsigned long long)e->list.n > at->n)
            err_at(ck, e->line, "array literal has %d elements, but the type has %llu", e->list.n, at->n);
        if (move_only(ck, at->elem, 0) && (unsigned long long)e->list.n < at->n) {
            tname(at->elem, b1, sizeof b1);
            err_at(ck, e->line, "array literal omits element %d of type %s: an own(T) element must be given "
                   "(spec Q44)", e->list.n, b1);
        }
        for (int i = 0; i < e->list.n; i++) {
            t = expr(ck, e->list.v[i], at->elem);
            if (!is_err(t) && !ty_assignable(t, at->elem)) {
                tname(at->elem, b1, sizeof b1);
                tname(t, b2, sizeof b2);
                err_at(ck, e->list.v[i]->line, "array element: expected %s, got %s", b1, b2);
            }
        }
        return at;
    }
    if (!e->flag) {
        err_at(ck, e->line, "array literal needs a type: write [N]T{...}");
        return err_ty();
    }
    if (e->list.n == 0) {
        err_at(ck, e->line, "empty list has no element type");
        return err_ty();
    }
    et = expr(ck, e->list.v[0], hint && hint->k == TY_ARRAY ? hint->elem : NULL);
    for (int i = 1; i < e->list.n; i++) {
        t = expr(ck, e->list.v[i], et);
        if (!is_err(et) && !is_err(t) && !ty_assignable(t, et)) {
            tname(et, b1, sizeof b1);
            tname(t, b2, sizeof b2);
            err_at(ck, e->list.v[i]->line, "list element: expected %s, got %s", b1, b2);
        }
    }
    if (is_err(et))
        return err_ty();
    return ty_array(ck->ar, et, (unsigned long long)e->list.n);
}

static void stmt(Ck *ck, const Node *s)
{
    const Org *save = ck->org;

    if (s->org)
        ck->org = s->org;
    stmt_impl(ck, s);
    ck->org = save;
}

static void stmt_impl(Ck *ck, const Node *s)
{
    switch (s->kind) {
    case S_BLOCK:
        block(ck, s);
        break;
    case S_DECL:
        decl_stmt(ck, s);
        break;
    case S_ASSIGN:
        assign_stmt(ck, s);
        break;
    case S_RETURN:
        return_stmt(ck, s);
        break;
    case S_EXPR:
        expr(ck, s->a, NULL);
        break;
    case S_IF:
        cond(ck, s->a);
        block(ck, s->b);
        if (s->c)
            block(ck, s->c);
        break;
    case S_WHILE:
        cond(ck, s->a);
        ck->loops++;
        block(ck, s->b);
        ck->loops--;
        break;
    case S_MATCH:
        match_stmt(ck, s);
        break;
    case S_UNSAFE:
        ck->blk_unsafe++;
        block(ck, s->a);
        ck->blk_unsafe--;
        break;
    case S_FOR:
        for_stmt(ck, s);
        break;
    case S_BREAK:
    case S_CONTINUE:
        if (!ck->loops)
            err_at(ck, s->line, "'%s' outside a loop", s->kind == S_BREAK ? "break" : "continue");
        break;
    default:
        err_at(ck, s->line, "unsupported statement");
        break;
    }
}

static void block(Ck *ck, const Node *b)
{
    push_scope(ck);
    for (int i = 0; i < b->list.n; i++)
        stmt(ck, b->list.v[i]);
    pop_scope(ck);
}

/* ---- items -------------------------------------------------------------- */

static void check_dups(Ck *ck)
{
    for (int i = 0; i < ck->prog->list.n; i++) {
        const Node *it = ck->prog->list.v[i];

        for (int j = 0; j < i; j++)
            if (strcmp(ck->prog->list.v[j]->s, it->s) == 0) {
                err_at(ck, it->line, "duplicate definition of '%s'", it->s);
                break;
            }
    }
}

static void check_void_free(Ck *ck, const Type *t, int line, const char *what)
{
    if (t->k == TY_VOID)
        err_at(ck, line, "%s cannot have type void", what);
}

/* Does a field of type t hold target by value, directly or through other structs? */
static int by_value_has(Ck *ck, const Node *t, const Node *target, int depth)
{
    const Node *sd;

    if (!t || depth > MAX_DEPTH) return 0;
    if (t->kind == T_ARRAY) return by_value_has(ck, t->b, target, depth + 1);
    if (t->kind != T_NAME) return 0;
    sd = find_item_kind(ck, t->s, I_STRUCT);
    if (!sd) return 0;
    if (sd == target) return 1;
    for (int i = 0; i < sd->list.n; i++)
        if (by_value_has(ck, sd->list.v[i]->a, target, depth + 1)) return 1;
    return 0;
}

static void check_struct(Ck *ck, const Node *st)
{
    for (int i = 0; i < st->list.n; i++) {
        const Node *f = st->list.v[i];

        if (by_value_has(ck, f->a, st, 0)) {
            err_at(ck, f->line, "struct %s contains itself by value", st->s);
            break;
        }
        for (int j = 0; j < i; j++)
            if (strcmp(st->list.v[j]->s, f->s) == 0) {
                err_at(ck, f->line, "duplicate field '%s' in struct %s", f->s, st->s);
                break;
            }
        check_void_free(ck, resolve(ck, f->a), f->line, "field");
    }
}

/* Resolves a function's signature with errors reported. */
static void check_sig(Ck *ck, const Node *f)
{
    for (int i = 0; i < f->list.n; i++) {
        const Node *p = f->list.v[i];

        if (p->a->kind == T_LIFETIME)
            continue;
        for (int j = 0; j < i; j++)
            if (strcmp(f->list.v[j]->s, p->s) == 0) {
                err_at(ck, p->line, "duplicate parameter '%s'", p->s);
                break;
            }
        check_void_free(ck, resolve(ck, p->a), p->line, "parameter");
    }
    resolve(ck, f->a);
}

static void check_fn(Ck *ck, const Node *f)
{
    push_scope(ck);
    ck->ret = resolve_quiet(ck, f->a);
    ck->blk_unsafe = 0;
    ck->loops = 0;
    for (int i = 0; i < f->list.n; i++) {
        const Node *p = f->list.v[i];

        if (p->a->kind != T_LIFETIME)
            declare(ck, p->s, resolve_quiet(ck, p->a), 1, p->line);
    }
    block(ck, f->b);
    pop_scope(ck);
    ck->nsym = 0;
    ck->nmark = 0;
}

/* A law body is a bool expression over x of the domain type (spec 4.1, decision 5). */
static void check_law(Ck *ck, Node *l)
{
    const Type *t = resolve(ck, l->a);
    const Type *bt;
    int before = ck->nerr;

    push_scope(ck);
    declare(ck, "x", t, 0, l->line);
    if (l->c) {
        expr(ck, l->c->b, t);
        expr(ck, l->c->c, t);
    }
    bt = expr(ck, l->b, NULL);
    if (!is_err(bt) && bt->k != TY_BOOL)
        err_at(ck, l->line, "law '%s' must be a bool expression", l->s);
    pop_scope(ck);
    ck->nsym = 0;
    ck->nmark = 0;
    l->flag = ck->nerr > before;
}

/* spec 3.2, Q46: compile-time functions have no floating-point values. Checked on the syntax, so an
   uncalled compile-time function is rejected too. */
static void ct_float_walk(Ck *ck, const Node *n)
{
    if (!n)
        return;
    if ((n->kind == T_NAME && (strcmp(n->s, "f32") == 0 || strcmp(n->s, "f64") == 0)) ||
        (n->kind == E_NUM && lit_is_float(n->s))) {
        err_at(ck, n->line, "floating-point values are not supported in compile-time code");
        return;
    }
    ct_float_walk(ck, n->a);
    ct_float_walk(ck, n->b);
    ct_float_walk(ck, n->c);
    for (int i = 0; i < n->list.n; i++)
        ct_float_walk(ck, n->list.v[i]);
}

static void check_const(Ck *ck, const Node *c)
{
    const Type *t = resolve_quiet(ck, c->a);
    const Type *it = expr(ck, c->b, t);
    char b1[160], b2[160];

    if (!ty_assignable(it, t)) {
        tname(t, b1, sizeof b1);
        tname(it, b2, sizeof b2);
        err_at(ck, c->line, "cannot initialize '%s' of type %s with %s", c->s, b1, b2);
    }
}

static void check_main(Ck *ck)
{
    const Node *m = find_item(ck, "main");
    const Type *ft, *p1, *p0;

    if (!m) {
        err_at(ck, 1, "no 'main' function");
        return;
    }
    if (m->kind != I_FN) {
        err_at(ck, m->line, "'main' must be a function");
        return;
    }
    if (m->flag)
        err_at(ck, m->line, "'main' must not be unsafe");
    ft = fn_type_quiet(ck, m);
    if (ft->np == 0 && ft->elem->k == TY_VOID)
        return;
    if (ft->np == 2) {
        p0 = ft->ps[0];
        p1 = ft->ps[1];
        if (p0->k == TY_I32 && p1->k == TY_SLICE && p1->elem->k == TY_PTR &&
            p1->elem->elem->k == TY_U8 && ft->elem->k == TY_I32)
            return;
    }
    err_at(ck, m->line, "'main' must be 'fn main() -> void' or "
           "'fn main(argc: i32, argv: slice(_, ptr u8)) -> i32'");
}

int check_program(const Node *prog, const char *file, Arena *ar, FILE *err)
{
    Ck ck;

    memset(&ck, 0, sizeof ck);
    ck.ar = ar;
    ck.file = file;
    ck.err = err;
    ck.prog = prog;
    if (ast_gate(prog, file, err))
        return 1;
    check_dups(&ck);
    for (int i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        ck.file = it->file ? it->file : file;
        if (it->kind == I_STRUCT)
            check_struct(&ck, it);
        else if ((it->kind == I_FN && !it->ct) || it->kind == I_EXTERN)
            check_sig(&ck, it);
        else if (it->kind == I_CONST)
            resolve(&ck, it->a);
    }
    for (int i = 0; i < prog->list.n; i++) {
        Node *it = prog->list.v[i];

        ck.file = it->file ? it->file : file;
        if (it->kind == I_CONST)
            check_const(&ck, it);
        else if (it->kind == I_FN && !it->ct && it->b)
            check_fn(&ck, it);
        else if (it->kind == I_FN && it->ct)
            ct_float_walk(&ck, it);
        else if (it->kind == I_LAW)
            check_law(&ck, it);
    }
    ck.file = file;
    check_main(&ck);
    free(ck.syms);
    free(ck.marks);
    return ck.nerr;
}
