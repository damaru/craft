#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "types.h"

static Type prim_tab[TY_NULL + 1];

static const struct {
    const char *name;
    TyKind k;
} prim_names[] = {
    {"i8", TY_I8}, {"i16", TY_I16}, {"i32", TY_I32}, {"i64", TY_I64},
    {"u8", TY_U8}, {"u16", TY_U16}, {"u32", TY_U32}, {"u64", TY_U64},
    {"f32", TY_F32}, {"f64", TY_F64}, {"bool", TY_BOOL}, {"void", TY_VOID},
    {"str", TY_STR}, {NULL, TY_ERR}
};

const Type *ty_prim(TyKind k)
{
    prim_tab[k].k = k;
    return &prim_tab[k];
}

const Type *ty_prim_name(const char *s)
{
    for (int i = 0; prim_names[i].name; i++)
        if (strcmp(prim_names[i].name, s) == 0)
            return ty_prim(prim_names[i].k);
    return NULL;
}

static Type *ty_new(Arena *ar, TyKind k)
{
    Type *t = arena_alloc(ar, sizeof *t);

    memset(t, 0, sizeof *t);
    t->k = k;
    return t;
}

const Type *ty_ctor(Arena *ar, TyKind k, const Type *elem, const char *life)
{
    Type *t = ty_new(ar, k);

    t->elem = elem;
    t->life = life;
    return t;
}

const Type *ty_array(Arena *ar, const Type *elem, unsigned long long n)
{
    Type *t = ty_new(ar, TY_ARRAY);

    t->elem = elem;
    t->n = n;
    return t;
}

const Type *ty_struct(Arena *ar, const Node *decl)
{
    Type *t = ty_new(ar, TY_STRUCT);

    t->decl = decl;
    return t;
}

const Type *ty_fn(Arena *ar, const Node *decl, const Type **ps, int np,
                  const Type *ret, int unsafe)
{
    Type *t = ty_new(ar, TY_FN);

    t->decl = decl;
    t->ps = ps;
    t->np = np;
    t->elem = ret;
    t->unsafe = unsafe;
    return t;
}

int ty_eq(const Type *a, const Type *b)
{
    if (a == b)
        return 1;
    if (a->k == TY_ERR || b->k == TY_ERR)
        return 1;
    if (a->k != b->k)
        return 0;
    switch (a->k) {
    case TY_PTR:
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
        return ty_eq(a->elem, b->elem);
    case TY_ARRAY:
        return a->n == b->n && ty_eq(a->elem, b->elem);
    case TY_STRUCT:
        return a->decl == b->decl;
    case TY_FN:
        if (a->np != b->np || a->unsafe != b->unsafe || !ty_eq(a->elem, b->elem))
            return 0;
        for (int i = 0; i < a->np; i++)
            if (!ty_eq(a->ps[i], b->ps[i]))
                return 0;
        return 1;
    default:
        return 1;
    }
}

int ty_assignable(const Type *from, const Type *to)
{
    if (ty_eq(from, to))
        return 1;
    return from->k == TY_NULL && to->k == TY_PTR;
}

int ty_is_int(const Type *t)
{
    return t->k >= TY_I8 && t->k <= TY_U64;
}

int ty_is_signed(const Type *t)
{
    return t->k >= TY_I8 && t->k <= TY_I64;
}

int ty_is_float(const Type *t)
{
    return t->k == TY_F32 || t->k == TY_F64;
}

int ty_is_numeric(const Type *t)
{
    return ty_is_int(t) || ty_is_float(t);
}

int ty_bits(TyKind k)
{
    switch (k) {
    case TY_I8: case TY_U8: return 8;
    case TY_I16: case TY_U16: return 16;
    case TY_I32: case TY_U32: return 32;
    case TY_I64: case TY_U64: return 64;
    default: return 0;
    }
}

int ty_fits(TyKind k, int neg, unsigned long long mag)
{
    int bits = ty_bits(k);
    unsigned long long lim;

    if (!bits)
        return 0;
    if (k >= TY_I8 && k <= TY_I64) {
        lim = (1ULL << (bits - 1)) - 1;
        return neg ? mag <= lim + 1 : mag <= lim;
    }
    if (neg)
        return 0;
    if (bits == 64)
        return 1;
    return mag <= (1ULL << bits) - 1;
}

static void app(char *b, size_t n, const char *s)
{
    size_t l = strlen(b);

    if (l < n - 1)
        strncat(b, s, n - 1 - l);
}

void ty_str(const Type *t, char *b, size_t n)
{
    static const char *nm[] = {
        "<error>", "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64",
        "f32", "f64", "bool", "void", "str", "null"
    };
    char sub[256];
    char num[32];

    b[0] = '\0';
    switch (t->k) {
    case TY_PTR:
    case TY_OWN:
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
        ty_str(t->elem, sub, sizeof sub);
        app(b, n, t->k == TY_PTR ? "ptr(" : t->k == TY_OWN ? "own(" :
            t->k == TY_REF ? "ref(" : t->k == TY_MUT ? "mut(" : "slice(");
        if (t->life) {
            app(b, n, t->life);
            app(b, n, ", ");
        }
        app(b, n, sub);
        app(b, n, ")");
        return;
    case TY_ARRAY:
        ty_str(t->elem, sub, sizeof sub);
        snprintf(num, sizeof num, "%llu", t->n);
        app(b, n, "array(");
        app(b, n, sub);
        app(b, n, ", ");
        app(b, n, num);
        app(b, n, ")");
        return;
    case TY_STRUCT:
        app(b, n, t->decl->s);
        return;
    case TY_FN:
        app(b, n, "fn(");
        for (int i = 0; i < t->np; i++) {
            if (i)
                app(b, n, ", ");
            ty_str(t->ps[i], sub, sizeof sub);
            app(b, n, sub);
        }
        app(b, n, ") -> ");
        ty_str(t->elem, sub, sizeof sub);
        app(b, n, sub);
        return;
    default:
        app(b, n, nm[t->k]);
        return;
    }
}

int lit_is_float(const char *s)
{
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        return 0;
    return strpbrk(s, ".eE") != NULL;
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Decodes a string literal with its quotes (spec 5): \n \t \r \0 \\ \" \' and \xHH. Returns 0, or -1
   for an unknown or malformed escape. out may be NULL, to validate only; *n gets the byte count. */
int str_decode(const char *lit, unsigned char *out, size_t *n)
{
    size_t k = 0;
    const char *p = lit + 1;

    for (; *p && *p != '"'; p++) {
        int v = (unsigned char)*p;

        if (v == '\\') {
            p++;
            switch (*p) {
            case 'n': v = '\n'; break;
            case 't': v = '\t'; break;
            case 'r': v = '\r'; break;
            case '0': v = 0; break;
            case '\\': v = '\\'; break;
            case '"': v = '"'; break;
            case '\'': v = '\''; break;
            case 'x': {
                int h = hexval(p[1]), l = h >= 0 ? hexval(p[2]) : -1;

                if (l < 0) return -1;
                v = h * 16 + l;
                p += 2;
                break;
            }
            default:
                return -1;
            }
        }
        if (out) out[k] = (unsigned char)v;
        k++;
    }
    *n = k;
    return 0;
}

int lit_parse(const char *s, unsigned long long *mag)
{
    const char *p = s;
    unsigned long long v = 0;
    int base = 10;

    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        base = 16;
        p += 2;
    } else if (p[0] == '0' && (p[1] == 'o' || p[1] == 'O')) {
        base = 8;
        p += 2;
    } else if (p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) {
        base = 2;
        p += 2;
    }
    if (!*p)
        return -1;
    for (; *p; p++) {
        int d;

        if (*p == '_')
            continue;
        if (isdigit((unsigned char)*p))
            d = *p - '0';
        else if (base == 16 && isxdigit((unsigned char)*p))
            d = tolower((unsigned char)*p) - 'a' + 10;
        else
            return -1;
        if (d >= base)
            return -1;
        if (v > (ULLONG_MAX - (unsigned)d) / (unsigned)base)
            return -1;
        v = v * (unsigned)base + (unsigned)d;
    }
    *mag = v;
    return 0;
}
