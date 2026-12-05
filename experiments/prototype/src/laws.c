/* laws.c - laws as USER obligations (M5, experiment E4).
 *
 * Domain of a law over T:
 *   bool                 2 values
 *   iN / uN, N <= 8      all values; `in lo..hi` gives the values lo..hi-1
 *   iN / uN, N > 8       candidates: 0, 1, -1 (max for unsigned), min, max, then 1000 values
 *                        from a fixed-seed hash (LAW_SEED). Not exhaustive; reported as such.
 *   [N]T                 N values of T
 *   struct               the product of its field domains
 * A domain with at most LAW_EXACT_MAX values is enumerated in full. A larger one is sampled:
 * LAW_SAMPLES cases, chosen by the fixed-seed hash of the case index. Same seed, same cases,
 * every run.
 *
 * The evaluator runs the law body over the prototype AST: integer, float and bool values, arrays
 * and structs as values, calls to the program's functions, const/var, assignment, if, while, for,
 * return. Integers are 64-bit with wrapping, and `as` converts to the target width as the compiled
 * program does (truncation or wrap; a float to integer conversion out of range traps, Q34). A run-
 * time trap of the law (division by zero, MIN / -1, a shift count out of range, an index out of
 * range, a float conversion out of range) is a counterexample, with its input. Anything else is an
 * evaluation error, reported as a failure of the obligation. */
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "laws.h"
#include "types.h"

#define LAW_SEED 0x5afec0deULL
#define LAW_SAMPLES 1000
#define LAW_WIDE 1005
#define LAW_EXACT_MAX (1ULL << 20)
#define DOM_CAP (1ULL << 40)
#define LAW_FUEL 200000
#define LAW_DEPTH 64
#define LAW_VARS 64
#define LAW_ARGS 8

typedef unsigned long long ull;

typedef enum LvK { LV_INT, LV_BOOL, LV_ARR, LV_REC, LV_FLT } LvK;

typedef struct LV {
    LvK k;
    long long i;
    double d;  /* LV_FLT: an f64 value; an f32 value is held rounded to float */
    int u; /* LV_INT of an unsigned type: i holds the bit pattern */
    int n;
    struct LV *el;
    const Node *sd; /* LV_REC: its I_STRUCT */
} LV;

typedef struct Var {
    const char *name;
    LV v;
} Var;

typedef struct LawCx {
    Arena *ar;
    const Node *prog;
} LawCx;

typedef struct Ctx {
    LawCx *cx;
    Arena *tmp;
    long long fuel;
    int err;
    int errline;
    int trap;  /* the error is a run-time trap of the lowered program (float to integer, Q34) */
    char msg[160];
    Var vars[LAW_VARS];
    int nvars;
    LV ret;
    int depth;
} Ctx;

typedef struct Dom {
    int ranged;
    long long lo, hi;
    int exact;
    int sampled;
    ull total;
    char err[120];
} Dom;

typedef struct Buf {
    char *p;
    size_t left;
} Buf;

static LV eval(Ctx *c, const Node *e);
static int exec(Ctx *c, const Node *s);

static void bput(Buf *b, const char *fmt, ...)
{
    va_list ap;
    int n;

    if (!b->left) return;
    va_start(ap, fmt);
    n = vsnprintf(b->p, b->left, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if ((size_t)n >= b->left) n = (int)b->left - 1;
    b->p += n;
    b->left -= (size_t)n;
}

static void fail(Ctx *c, int line, const char *msg)
{
    if (c->err) return;
    c->err = 1;
    c->errline = line;
    snprintf(c->msg, sizeof c->msg, "%s", msg);
}

static void fail_trap(Ctx *c, int line, const char *msg)
{
    if (c->err) return;
    fail(c, line, msg);
    c->trap = 1;
}

static int step(Ctx *c, int line)
{
    if (--c->fuel < 0) {
        fail(c, line, "evaluation budget exhausted (possible non-termination)");
        return 0;
    }
    return 1;
}

static ull splitmix(ull x)
{
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static void ctx_init(Ctx *c, LawCx *lc, Arena *tmp)
{
    c->cx = lc;
    c->tmp = tmp;
    c->fuel = LAW_FUEL;
    c->err = 0;
    c->errline = 0;
    c->trap = 0;
    c->nvars = 0;
    c->depth = 0;
}

/* ---------- values ---------- */

static LV lv_int(long long i)
{
    LV v;

    memset(&v, 0, sizeof v);
    v.k = LV_INT;
    v.i = i;
    return v;
}

static LV lv_flt(double d)
{
    LV v = lv_int(0);

    v.k = LV_FLT;
    v.d = d;
    return v;
}

static LV lv_bool(int b)
{
    LV v = lv_int(b != 0);

    v.k = LV_BOOL;
    return v;
}

/* Integers wrap at their declared width (spec 4.1, Q19). Unsigned 64-bit values are bit patterns. */
static long long wrap_int(const Type *t, long long v)
{
    int bits;
    ull m, u;

    if (!t || !ty_is_int(t)) return v;
    bits = ty_bits(t->k);
    if (bits >= 64) return v;
    m = (1ULL << bits) - 1;
    u = (ull)v & m;
    if (ty_is_signed(t) && ((u >> (bits - 1)) & 1)) u |= ~m;
    return (long long)u;
}

static int is_uns(const Type *t)
{
    return t && ty_is_int(t) && !ty_is_signed(t);
}

static long long int_min(const Type *t)
{
    int bits = t && ty_is_int(t) ? ty_bits(t->k) : 64;

    return bits >= 64 ? LLONG_MIN : -(1LL << (bits - 1));
}

static LV lv_of(const Type *t, long long i)
{
    LV v = lv_int(wrap_int(t, i));

    v.u = is_uns(t);
    return v;
}

static LV lv_alloc(Ctx *c, LvK k, int n)
{
    LV v = lv_int(0);

    v.k = k;
    v.n = n;
    v.el = n ? arena_alloc(c->tmp, sizeof(LV) * (size_t)n) : NULL;
    return v;
}

static LV lv_copy(Ctx *c, LV src)
{
    LV v = src;

    if (src.k == LV_ARR || src.k == LV_REC) {
        v = lv_alloc(c, src.k, src.n);
        v.sd = src.sd;
        for (int i = 0; i < src.n; i++) v.el[i] = lv_copy(c, src.el[i]);
    }
    return v;
}

static int truthy(LV v)
{
    return v.i != 0;
}

static int lv_equal(LV a, LV b)
{
    if (a.k != b.k) return 0;
    if (a.k == LV_INT || a.k == LV_BOOL) return a.i == b.i;
    if (a.n != b.n) return 0;
    for (int i = 0; i < a.n; i++)
        if (!lv_equal(a.el[i], b.el[i])) return 0;
    return 1;
}

static void lv_text(Buf *b, LV v)
{
    switch (v.k) {
    case LV_INT:
        if (v.u) bput(b, "%llu", (ull)v.i);
        else bput(b, "%lld", v.i);
        return;
    case LV_FLT:
        bput(b, "%.17g", v.d);
        return;
    case LV_BOOL:
        bput(b, "%s", v.i ? "true" : "false");
        return;
    case LV_ARR:
        bput(b, "[");
        for (int i = 0; i < v.n; i++) {
            if (i) bput(b, ", ");
            lv_text(b, v.el[i]);
        }
        bput(b, "]");
        return;
    case LV_REC:
        bput(b, "%s { ", v.sd->s);
        for (int i = 0; i < v.n; i++) {
            bput(b, "%s%s: ", i ? ", " : "", v.sd->list.v[i]->s);
            lv_text(b, v.el[i]);
        }
        bput(b, " }");
        return;
    }
}

/* ---------- program lookup and scopes ---------- */

static const Node *find_item(const Ctx *c, Kind k, const char *name)
{
    const Node *prog = c->cx->prog;

    for (int i = 0; i < prog->list.n; i++) {
        const Node *it = prog->list.v[i];

        if (it->kind == k && strcmp(it->s, name) == 0) return it;
    }
    return NULL;
}

static LV *lookup(Ctx *c, const char *name)
{
    for (int i = c->nvars - 1; i >= 0; i--)
        if (strcmp(c->vars[i].name, name) == 0) return &c->vars[i].v;
    return NULL;
}

static void bind(Ctx *c, const char *name, LV v)
{
    if (c->nvars == LAW_VARS) {
        fail(c, 0, "too many variables in a law");
        return;
    }
    c->vars[c->nvars].name = name;
    c->vars[c->nvars].v = v;
    c->nvars++;
}

static int field_index(const Node *sd, const char *nm)
{
    for (int i = 0; i < sd->list.n; i++)
        if (strcmp(sd->list.v[i]->s, nm) == 0) return i;
    return -1;
}

/* ---------- domains ---------- */

static int int_info(const char *nm, int *bits, int *sgn)
{
    if (nm[0] != 'i' && nm[0] != 'u') return 0;
    *sgn = nm[0] == 'i';
    *bits = atoi(nm + 1);
    return *bits == 8 || *bits == 16 || *bits == 32 || *bits == 64;
}

static void int_range(int bits, int sgn, long long *lo, long long *hi)
{
    if (sgn && bits == 64) {
        *lo = LLONG_MIN;
        *hi = LLONG_MAX;
    } else if (sgn) {
        *hi = (1LL << (bits - 1)) - 1;
        *lo = -*hi - 1;
    } else {
        *lo = 0;
        *hi = bits == 64 ? -1LL : (1LL << bits) - 1; /* -1: the bit pattern of UINT64_MAX */
    }
}

static ull mul_sat(ull a, ull b)
{
    if (a == 0 || b == 0) return 0;
    if (a > DOM_CAP / b) return DOM_CAP;
    return a * b;
}

static ull scalar_size(const Node *ty, const Dom *d, int *exact)
{
    int bits, sgn;

    if (d->ranged) {
        int bits, sgn;
        int uns = int_info(ty->s, &bits, &sgn) && !sgn;

        if (uns ? (ull)d->hi > (ull)d->lo : d->hi > d->lo) return (ull)d->hi - (ull)d->lo;
        return 0;
    }
    if (strcmp(ty->s, "bool") == 0) return 2;
    if (!int_info(ty->s, &bits, &sgn)) return 0;
    if (bits <= 16) return 1ULL << bits;
    *exact = 0;
    return LAW_WIDE;
}

static long long scalar_at(const Node *ty, const Dom *d, ull idx)
{
    long long lo, hi;
    int bits, sgn;

    if (d->ranged) return d->lo + (long long)idx;
    int_info(ty->s, &bits, &sgn);
    int_range(bits, sgn, &lo, &hi);
    if (bits <= 16) return lo + (long long)idx;
    if (idx == 0) return 0;
    if (idx == 1) return 1;
    if (idx == 2) return sgn ? -1 : hi;
    if (idx == 3) return lo;
    if (idx == 4) return hi;
    {
        ull r = splitmix(LAW_SEED ^ idx);

        if (bits == 64) return (long long)r;
        return lo + (long long)(r % ((ull)(hi - lo) + 1));
    }
}

static const Node *struct_of(const Ctx *c, const Node *ty)
{
    return ty->kind == T_NAME ? find_item(c, I_STRUCT, ty->s) : NULL;
}

/* Number of values of ty (0 when outside the M5 law domains). *exact drops to 0 when a
 * wide integer contributes candidates instead of all values. */
static ull ty_size(const Ctx *c, const Node *ty, const Dom *d, int *exact)
{
    const Node *sd;
    ull n = 1;

    if (ty->kind == T_ARRAY) {
        ull k = 0;

        if (ty->a->kind == E_NUM && lit_parse(ty->a->s, &k) != 0) k = 0;
        if (k > LAW_EXACT_MAX) return 0;
        Dom plain;
        ull es;

        if (!k) return 0;
        memset(&plain, 0, sizeof plain);
        plain.exact = 1;
        es = ty_size(c, ty->b, &plain, exact);
        if (!es) return 0;
        for (ull i = 0; i < k; i++) n = mul_sat(n, es);
        return n;
    }
    if (ty->kind != T_NAME) return 0;
    sd = struct_of(c, ty);
    if (sd) {
        for (int i = 0; i < sd->list.n; i++) {
            Dom plain;
            ull fs;

            memset(&plain, 0, sizeof plain);
            plain.exact = 1;
            fs = ty_size(c, sd->list.v[i]->a, &plain, exact);
            if (!fs) return 0;
            n = mul_sat(n, fs);
        }
        return n;
    }
    return scalar_size(ty, d, exact);
}

static LV dom_at(Ctx *c, const Node *ty, const Dom *d, ull idx)
{
    const Node *sd = struct_of(c, ty);
    Dom plain;
    int ex = 1;

    memset(&plain, 0, sizeof plain);
    plain.exact = 1;
    if (ty->kind == T_ARRAY) {
        ull kk = 0;
        int k;

        lit_parse(ty->a->s, &kk);
        k = (int)kk;
        LV v = lv_alloc(c, LV_ARR, k);

        for (int i = 0; i < k; i++) {
            ull es = ty_size(c, ty->b, &plain, &ex);

            v.el[i] = dom_at(c, ty->b, &plain, idx % es);
            idx /= es;
        }
        return v;
    }
    if (sd) {
        LV v = lv_alloc(c, LV_REC, sd->list.n);

        v.sd = sd;
        for (int i = 0; i < sd->list.n; i++) {
            ull fs = ty_size(c, sd->list.v[i]->a, &plain, &ex);

            v.el[i] = dom_at(c, sd->list.v[i]->a, &plain, idx % fs);
            idx /= fs;
        }
        return v;
    }
    if (strcmp(ty->s, "bool") == 0 && !d->ranged) return lv_bool((int)idx);
    {
        int bits, sgn;
        LV v = lv_int(scalar_at(ty, d, idx));

        if (int_info(ty->s, &bits, &sgn)) v.u = !sgn;
        return v;
    }
}

/* Sets up the domain of a law: its size, exactness and sampling mode. */
static void dom_setup(LawCx *lc, const Node *law, Dom *d)
{
    Arena tmp = {NULL};
    Ctx c;
    LV lo, hi;

    memset(d, 0, sizeof *d);
    d->exact = 1;
    ctx_init(&c, lc, &tmp);
    if (law->c) {
        d->ranged = 1;
        lo = eval(&c, law->c->b);
        hi = eval(&c, law->c->c);
        if (c.err) {
            snprintf(d->err, sizeof d->err, "bad domain range: %.80s", c.msg);
            arena_free(&tmp);
            return;
        }
        d->lo = lo.i;
        d->hi = hi.i;
    }
    d->total = ty_size(&c, law->a, d, &d->exact);
    if (!d->total)
        snprintf(d->err, sizeof d->err, "domain type is outside the M5 law domains");
    else if (d->total > LAW_EXACT_MAX)
        d->sampled = 1;
    arena_free(&tmp);
}

static int dom_cases(const Dom *d)
{
    return d->sampled ? LAW_SAMPLES : (int)d->total;
}

static void dom_text(const Dom *d, char *out, size_t cap)
{
    if (d->err[0])
        snprintf(out, cap, "%s", d->err);
    else if (d->sampled)
        snprintf(out, cap, "sampled: %d of %llu values, seed 0x%llx", LAW_SAMPLES, d->total,
                 (ull)LAW_SEED);
    else if (d->exact)
        snprintf(out, cap, "exhaustive: %llu cases", d->total);
    else
        snprintf(out, cap, "enumerated: %llu cases (wide integers take boundary and seeded values)",
                 d->total);
}

/* ---------- evaluation ---------- */

static LV *lval(Ctx *c, const Node *e)
{
    switch (e->kind) {
    case E_ID: {
        LV *v = lookup(c, e->s);

        if (!v) fail(c, e->line, "unknown name");
        return v;
    }
    case E_DOT: {
        LV *b = lval(c, e->a);
        int k;

        if (!b || c->err) return NULL;
        if (b->k != LV_REC) {
            fail(c, e->line, "field access on a non-struct");
            return NULL;
        }
        k = field_index(b->sd, e->s);
        if (k < 0) {
            fail(c, e->line, "unknown field");
            return NULL;
        }
        return &b->el[k];
    }
    case E_INDEX: {
        LV *b = lval(c, e->a);
        LV i;

        if (!b || c->err) return NULL;
        i = eval(c, e->b);
        if (c->err) return NULL;
        if (b->k != LV_ARR || i.i < 0 || i.i >= b->n) {
            fail_trap(c, e->line, "index out of range");
            return NULL;
        }
        return &b->el[i.i];
    }
    default:
        fail(c, e->line, "not assignable");
        return NULL;
    }
}

static double pow2d(int k)
{
    double d = 1.0;

    while (k-- > 0) d *= 2.0;
    return d;
}

/* The float-to-integer rule of the lowered program (spec 4.8, 14.2, Q34): NaN, or a value outside
   the target range, traps. The bounds are those of lower.c: signed n bits: d > -2^(n-1) - 1 and
   d < 2^(n-1); unsigned: d > -1 and d < 2^n. For 64 bits the lower bound is written as -2^63. */
static int f2i_in_range(double d, const Type *t)
{
    int bits = ty_bits(t->k);
    double hi = pow2d(is_uns(t) ? bits : bits - 1);

    if (d != d) return 0;
    if (is_uns(t)) return d > -1.0 && d < hi;
    if (bits == 64) return d >= -hi && d < hi;
    return d > -hi - 1.0 && d < hi;
}

/* E_CAST (spec 4.8): integer to float rounds to the target; float to integer traps as above. */
static LV cast_val(Ctx *c, const Node *e, LV v)
{
    LV r;

    if (e->ty && ty_is_float(e->ty)) {
        int f32 = e->ty->k == TY_F32;

        r = lv_int(0);
        r.k = LV_FLT;
        if (v.k == LV_FLT)
            r.d = f32 ? (double)(float)v.d : v.d;
        else if (is_uns(e->a->ty))
            r.d = f32 ? (double)(float)(ull)v.i : (double)(ull)v.i;
        else
            r.d = f32 ? (double)(float)v.i : (double)v.i;
        return r;
    }
    if (v.k == LV_FLT) {
        if (!e->ty || !ty_is_int(e->ty) || !f2i_in_range(v.d, e->ty)) {
            fail_trap(c, e->line, "float to integer conversion out of range or NaN");
            return lv_int(0);
        }
        return lv_of(e->ty, is_uns(e->ty) ? (long long)(ull)v.d : (long long)v.d);
    }
    if (v.k != LV_INT) return v;
    return lv_of(e->ty, v.i);
}

static LV eval_bin(Ctx *c, const Node *e)
{
    const char *op = e->s;
    LV a, b;
    long long x, y;

    if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
        int is_and = op[0] == '&';

        a = eval(c, e->a);
        if (c->err) return lv_int(0);
        if (is_and && !truthy(a)) return lv_bool(0);
        if (!is_and && truthy(a)) return lv_bool(1);
        b = eval(c, e->b);
        return lv_bool(truthy(b));
    }
    a = eval(c, e->a);
    if (c->err) return lv_int(0);
    b = eval(c, e->b);
    if (c->err) return lv_int(0);
    if (a.k == LV_FLT || b.k == LV_FLT) {
        fail(c, e->line, "floating-point operations are not supported by the law evaluator");
        return lv_int(0);
    }
    if (strcmp(op, "==") == 0) return lv_bool(lv_equal(a, b));
    if (strcmp(op, "!=") == 0) return lv_bool(!lv_equal(a, b));
    if (a.k == LV_ARR || a.k == LV_REC || b.k == LV_ARR || b.k == LV_REC) {
        fail(c, e->line, "operator needs integer operands");
        return lv_int(0);
    }
    x = a.i;
    y = b.i;
    if (strcmp(op, "+") == 0) return lv_of(e->ty, (long long)((ull)x + (ull)y));
    if (strcmp(op, "-") == 0) return lv_of(e->ty, (long long)((ull)x - (ull)y));
    if (strcmp(op, "*") == 0) return lv_of(e->ty, (long long)((ull)x * (ull)y));
    if (strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
        int dv = op[0] == '/';

        if (y == 0) {
            fail_trap(c, e->line, "division by zero");
            return lv_int(0);
        }
        if (is_uns(e->ty)) return lv_of(e->ty, dv ? (long long)((ull)x / (ull)y) : (long long)((ull)x % (ull)y));
        if (y == -1 && x == int_min(e->ty)) {
            fail_trap(c, e->line, dv ? "division overflow: MIN / -1 traps" : "remainder overflow: MIN % -1 traps");
            return lv_int(0);
        }
        return lv_of(e->ty, dv ? x / y : x % y);
    }
    if (strcmp(op, "&") == 0) return lv_of(e->ty, x & y);
    if (strcmp(op, "|") == 0) return lv_of(e->ty, x | y);
    if (strcmp(op, "^") == 0) return lv_of(e->ty, x ^ y);
    if (strcmp(op, "<<") == 0 || strcmp(op, ">>") == 0) {
        int bits = e->a->ty && ty_is_int(e->a->ty) ? ty_bits(e->a->ty->k) : 64;
        int bad = is_uns(e->b->ty) ? (ull)y >= (ull)bits : (y < 0 || y >= bits);

        if (bad) {
            fail_trap(c, e->line, "shift count is out of range for the operand width (Q35: the shift traps)");
            return lv_int(0);
        }
        if (op[0] == '<') return lv_of(e->ty, (long long)((ull)x << y));
        return lv_of(e->ty, is_uns(e->a->ty) ? (long long)((ull)x >> y) : x >> y);
    }
    if (strcmp(op, "<") == 0 || strcmp(op, "<=") == 0 || strcmp(op, ">") == 0 || strcmp(op, ">=") == 0) {
        int uns = is_uns(e->a->ty);
        int cm = uns ? (((ull)x > (ull)y) - ((ull)x < (ull)y)) : ((x > y) - (x < y));

        if (op[0] == '<') return lv_bool(op[1] ? cm <= 0 : cm < 0);
        return lv_bool(op[1] ? cm >= 0 : cm > 0);
    }
    fail(c, e->line, "unsupported operator");
    return lv_int(0);
}

static LV call(Ctx *c, const Node *e)
{
    const Node *fn;
    LV args[LAW_ARGS];
    LV out = lv_int(0);
    int base;

    if (!e->a || e->a->kind != E_ID) {
        fail(c, e->line, "only named functions can be called");
        return out;
    }
    fn = find_item(c, I_FN, e->a->s);
    if (!fn || !fn->b) {
        fail(c, e->line, "call of a function without a body");
        return out;
    }
    if (e->list.n != fn->list.n || e->list.n > LAW_ARGS) {
        fail(c, e->line, "wrong number of arguments");
        return out;
    }
    if (c->depth >= LAW_DEPTH) {
        fail(c, e->line, "call depth limit reached");
        return out;
    }
    for (int i = 0; i < e->list.n; i++) {
        args[i] = eval(c, e->list.v[i]);
        if (c->err) return out;
        args[i] = lv_copy(c, args[i]);
    }
    base = c->nvars;
    c->depth++;
    for (int i = 0; i < e->list.n; i++) bind(c, fn->list.v[i]->s, args[i]);
    if (exec(c, fn->b) == 1 && !c->err) out = c->ret;
    c->depth--;
    c->nvars = base;
    return out;
}

static LV eval(Ctx *c, const Node *e)
{
    LV v;

    if (c->err || !step(c, e->line)) return lv_int(0);
    switch (e->kind) {
    case E_NUM:
        {
            ull mag;
            char txt[64];
            size_t k = 0;

            if (lit_is_float(e->s)) {
                for (const char *p = e->s; *p && k + 1 < sizeof txt; p++)
                    if (*p != '_') txt[k++] = *p;
                txt[k] = '\0';
                return lv_flt(e->ty && e->ty->k == TY_F32 ? (double)(float)strtod(txt, NULL) : strtod(txt, NULL));
            }

            if (lit_parse(e->s, &mag) != 0) {
                fail(c, e->line, "integer literal cannot be evaluated");
                return lv_int(0);
            }
            return lv_of(e->ty, (long long)mag);
        }
    case E_BOOL:
        return lv_bool(e->s[0] == '1');
    case E_ID: {
        LV *p = lookup(c, e->s);

        if (!p) {
            fail(c, e->line, "unknown name");
            return lv_int(0);
        }
        return *p;
    }
    case E_UN:
        v = eval(c, e->a);
        if (c->err) return lv_int(0);
        if (v.k == LV_FLT) {
            fail(c, e->line, "floating-point operations are not supported by the law evaluator");
            return lv_int(0);
        }
        if (e->s[0] == '!') return lv_bool(!truthy(v));
        if (e->s[0] == '~') return lv_of(e->ty, ~v.i);
        return lv_of(e->ty, (long long)(0ULL - (ull)v.i));
    case E_BIN:
        return eval_bin(c, e);
    case E_INDEX: {
        LV b = eval(c, e->a);
        LV i = eval(c, e->b);

        if (c->err) return lv_int(0);
        if (b.k != LV_ARR || i.i < 0 || i.i >= b.n) {
            fail_trap(c, e->line, "index out of range");
            return lv_int(0);
        }
        return b.el[i.i];
    }
    case E_DOT: {
        LV b = eval(c, e->a);
        int k;

        if (c->err) return lv_int(0);
        if (b.k != LV_REC) {
            fail(c, e->line, "field access on a non-struct");
            return lv_int(0);
        }
        k = field_index(b.sd, e->s);
        if (k < 0) {
            fail(c, e->line, "unknown field");
            return lv_int(0);
        }
        return b.el[k];
    }
    case E_CALL:
        return call(c, e);
    case E_CAST:
        v = eval(c, e->a);
        if (c->err) return v;
        return cast_val(c, e, v);
    default:
        fail(c, e->line, "construct not supported by the law evaluator");
        return lv_int(0);
    }
}

/* Returns 1 when a return statement ran, 0 otherwise. */
static int exec(Ctx *c, const Node *s)
{
    if (c->err || !step(c, s->line)) return 0;
    switch (s->kind) {
    case S_BLOCK: {
        int base = c->nvars;
        int r = 0;

        for (int i = 0; i < s->list.n && !c->err; i++) {
            r = exec(c, s->list.v[i]);
            if (r) break;
        }
        c->nvars = base;
        return r;
    }
    case S_DECL: {
        LV v = eval(c, s->b);

        if (!c->err) bind(c, s->s, lv_copy(c, v));
        return 0;
    }
    case S_ASSIGN: {
        LV rhs = eval(c, s->b);
        LV *dst;

        if (c->err) return 0;
        dst = lval(c, s->a);
        if (c->err || !dst) return 0;
        if (strcmp(s->s, "=") == 0) *dst = lv_copy(c, rhs);
        else if (strcmp(s->s, "+=") == 0) dst->i = (long long)((ull)dst->i + (ull)rhs.i);
        else if (strcmp(s->s, "-=") == 0) dst->i = (long long)((ull)dst->i - (ull)rhs.i);
        else fail(c, s->line, "this compound assignment is not supported by the law evaluator");
        return 0;
    }
    case S_IF: {
        LV cnd = eval(c, s->a);

        if (c->err) return 0;
        if (truthy(cnd)) return exec(c, s->b);
        if (s->c) return exec(c, s->c);
        return 0;
    }
    case S_WHILE:
        for (;;) {
            LV cnd = eval(c, s->a);
            int r;

            if (c->err || !truthy(cnd)) return 0;
            r = exec(c, s->b);
            if (r || c->err) return r;
        }
    case S_FOR: {
        LV lo = eval(c, s->a);
        LV hi = eval(c, s->c);
        int base = c->nvars;

        if (c->err) return 0;
        for (long long i = lo.i; i < hi.i && !c->err; i++) {
            int r;

            c->nvars = base;
            bind(c, s->s, lv_int(i));
            r = exec(c, s->b);
            if (r) {
                c->nvars = base;
                return r;
            }
        }
        c->nvars = base;
        return 0;
    }
    case S_RETURN:
        c->ret = s->a ? lv_copy(c, eval(c, s->a)) : lv_int(0);
        return 1;
    case S_EXPR:
        eval(c, s->a);
        return 0;
    default:
        fail(c, s->line, "statement not supported by the law evaluator");
        return 0;
    }
}

/* ---------- expression text ---------- */

static void ty_text(Buf *b, const Node *ty);
static void expr_text(Buf *b, const Node *e);

/* Precedence of a binary operator (spec 7.1; higher binds tighter). */
static int bin_prec(const char *op)
{
    if (!strcmp(op, "||")) return 1;
    if (!strcmp(op, "&&")) return 2;
    if (!strcmp(op, "&") || !strcmp(op, "^") || !strcmp(op, "|")) return 4;
    if (!strcmp(op, "<<") || !strcmp(op, ">>")) return 5;
    if (!strcmp(op, "+") || !strcmp(op, "-")) return 6;
    if (!strcmp(op, "*") || !strcmp(op, "/") || !strcmp(op, "%")) return 7;
    return 3;
}

/* An operand of a prefix, cast or binary operator, in parentheses when the AST needs them. prec
 * is the operator's precedence; right marks the right operand of a left-associative operator. */
static void expr_sub(Buf *b, const Node *e, int prec, int right)
{
    int paren = e->kind == E_BIN && (bin_prec(e->s) < prec || (right && bin_prec(e->s) == prec));

    if (paren) bput(b, "(");
    expr_text(b, e);
    if (paren) bput(b, ")");
}

static void expr_text(Buf *b, const Node *e)
{
    if (!e) return;
    switch (e->kind) {
    case E_NUM: bput(b, "%s", e->s); return;
    case E_BOOL: bput(b, "%s", e->s[0] == '1' ? "true" : "false"); return;
    case E_ID: bput(b, "%s", e->s); return;
    case E_UN: bput(b, "%s", e->s); expr_sub(b, e->a, 8, 0); return;
    case E_CAST:
        expr_sub(b, e->a, 8, 0);
        bput(b, " as ");
        ty_text(b, e->b);
        return;
    case E_BIN:
        expr_sub(b, e->a, bin_prec(e->s), 0);
        bput(b, " %s ", e->s);
        expr_sub(b, e->b, bin_prec(e->s), 1);
        return;
    case E_DOT: expr_text(b, e->a); bput(b, ".%s", e->s); return;
    case E_INDEX:
        expr_text(b, e->a);
        bput(b, "[");
        expr_text(b, e->b);
        bput(b, "]");
        return;
    case E_CALL:
        expr_text(b, e->a);
        bput(b, "(");
        for (int i = 0; i < e->list.n; i++) {
            if (i) bput(b, ", ");
            expr_text(b, e->list.v[i]);
        }
        bput(b, ")");
        return;
    default:
        bput(b, "...");
        return;
    }
}

static void ty_text(Buf *b, const Node *ty)
{
    if (ty->kind == T_ARRAY) {
        bput(b, "[%s]", ty->a->s);
        ty_text(b, ty->b);
    } else if (ty->kind == T_NAME) {
        bput(b, "%s", ty->s);
    } else {
        bput(b, "?");
    }
}

/* ---------- predicate procedures ---------- */

static int law_discharge(void *cxv, Oblig *o)
{
    LawCx *lc = cxv;
    const Node *law = o->fact;
    Dom d;
    int cases;
    char dtext[120];

    dom_setup(lc, law, &d);
    if (d.err[0]) {
        snprintf(o->text, sizeof o->text, "%s", d.err);
        o->wit = -1;
        return 0;
    }
    cases = dom_cases(&d);
    for (int k = 0; k < cases; k++) {
        ull idx = d.sampled ? splitmix(LAW_SEED + (ull)k) % d.total : (ull)k;
        Arena tmp = {NULL};
        Ctx c;
        LV x, r;

        ctx_init(&c, lc, &tmp);
        x = dom_at(&c, law->a, &d, idx);
        bind(&c, "x", x);
        r = eval(&c, law->b);
        if (c.err) {
            Buf b = {o->text, sizeof o->text};

            if (c.trap) {
                bput(&b, "x = ");
                lv_text(&b, x);
                bput(&b, " (evaluation traps at line %d: %s)", c.errline, c.msg);
                o->wit = k;
            } else {
                bput(&b, "line %d: %s", c.errline, c.msg);
                o->wit = -1;
            }
            arena_free(&tmp);
            return 0;
        }
        if (r.k != LV_BOOL) {
            snprintf(o->text, sizeof o->text, "law body is not a bool");
            o->wit = -1;
            arena_free(&tmp);
            return 0;
        }
        if (!truthy(r)) {
            Buf b = {o->text, sizeof o->text};

            bput(&b, "x = ");
            lv_text(&b, x);
            o->wit = k;
            arena_free(&tmp);
            return 0;
        }
        arena_free(&tmp);
    }
    dom_text(&d, dtext, sizeof dtext);
    snprintf(o->text, sizeof o->text, "law '%s' TESTED, not proved: holds over %s; no counterexample",
             law->s, dtext);
    o->wit = 0;
    return 1;
}

static void law_report(void *cxv, const Oblig *o, Failure *f)
{
    LawCx *lc = cxv;
    const Node *law = o->fact;
    Dom d;
    char dtext[120], exb[256], tyb[64], obl[64];
    Buf b;

    dom_setup(lc, law, &d);
    dom_text(&d, dtext, sizeof dtext);
    snprintf(f->code, sizeof f->code, "L001");
    snprintf(f->title, sizeof f->title, o->wit < 0 ? "law '%s' could not be evaluated"
                                                   : "law '%s' does not hold", law->s);
    b.p = tyb;
    b.left = sizeof tyb;
    ty_text(&b, law->a);
    snprintf(f->obligation, sizeof f->obligation, "USER(%s, x over %s, p%d)", law->s, tyb, o->point);
    fail_add(f, o->wit < 0 ? "error" : "counterexample", o->text);
    b.p = exb;
    b.left = sizeof exb;
    expr_text(&b, law->b);
    fail_add(f, "expression", exb);
    fail_add(f, "domain", dtext);
    if (o->wit >= 0) {
        snprintf(obl, sizeof obl, "case %d of %d", o->wit + 1, dom_cases(&d));
        fail_add(f, "case", obl);
    }
}

void laws_register(Engine *e, Arena *ar, const Node *prog)
{
    LawCx *lc = arena_alloc(ar, sizeof *lc);
    PredOps ops = {"USER", lc, law_discharge, law_report};

    lc->ar = ar;
    lc->prog = prog;
    ops.cx = lc;
    oblig_set_ops(e, P_USER, &ops);
}

void laws_add(Engine *e, const Node *law, const char *file)
{
    Oblig o;

    memset(&o, 0, sizeof o);
    o.point = oblig_point(e);
    o.pred.kind = P_USER;
    o.pred.u.usr.name = law->s;
    o.span.file = file;
    o.span.line = law->line;
    o.origin = OR_LAW;
    o.fact = law;
    oblig_add(e, &o);
}
