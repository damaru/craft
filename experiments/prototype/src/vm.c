/* Tree-walking interpreter for compile-time code (M4; decisions 1 to 3 of prototype-plan.md).
 * Runs `comptime fn name` bodies, const initializers and when conditions. Values are i64, u64,
 * bool, str and token. Every statement and expression evaluation costs one fuel step.
 * Quotes are instantiated when they are evaluated; $x splices are resolved then. */
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "vm.h"

#define MAX_FRAMES 200

typedef struct Var {
    const char *name;
    Value v;
    int mut;
} Var;

typedef struct Frame {
    const Node *fn;
    int line;
    Value ret;
    int base;
} Frame;

typedef struct CVal {
    const Node *item;
    Value v;
    int state;
} CVal;

struct Vm {
    Arena *ar;
    FILE *err;
    jmp_buf *jb;
    unsigned long long fuel;
    unsigned long long steps;
    Node **reg;
    int nreg, capreg;
    Var *vars;
    int nvars, capvars;
    Frame fr[MAX_FRAMES];
    int nfr;
    CVal *cv;
    int ncv, capcv;
    const char *root_fn;
    const char *root_file;
    int root_line;
};

static Value eval(Vm *vm, const Node *e);
static Value eval_typed(Vm *vm, const Node *e, const Node *tn);
static Value coerce(Vm *vm, const Node *tn, Value v, const Node *at);
static int exec(Vm *vm, const Node *s);
static int exec_block(Vm *vm, const Node *b);

/* exec and exec_block return 0 (fell through), 1 (return ran), or a pending break or continue. */
enum { EX_BREAK = 2, EX_CONTINUE = 3 };
static Value eval_quote(Vm *vm, const Node *q, Cat want);
static Node *inst_any(Vm *vm, const Node *n);
static void inst_list(Vm *vm, const NodeList *src, NodeList *dst);

#define failn(vm, n, ...) vm_error((vm), (n)->file, (n)->line, __VA_ARGS__)

/* ---- categories --------------------------------------------------------- */

const char *vm_cat_name(Cat c)
{
    switch (c) {
    case CAT_EXPR: return "expr";
    case CAT_STMT: return "stmt";
    case CAT_DECL: return "decl";
    case CAT_TYPE: return "type";
    case CAT_IDENT: return "ident";
    default: return "token";
    }
}

int cat_of_name(const char *s, Cat *out)
{
    static const struct {
        const char *n;
        Cat c;
    } tab[] = {
        {"expr", CAT_EXPR}, {"stmt", CAT_STMT}, {"decl", CAT_DECL},
        {"type", CAT_TYPE}, {"ident", CAT_IDENT}, {"token", CAT_ANY},
    };

    for (size_t i = 0; i < sizeof tab / sizeof tab[0]; i++)
        if (strcmp(tab[i].n, s) == 0) {
            *out = tab[i].c;
            return 1;
        }
    return 0;
}

/* A token of category have may be used where want is required. An expr is a stmt;
 * an ident is an expr. */
int cat_accepts(Cat want, Cat have)
{
    switch (want) {
    case CAT_ANY: return 1;
    case CAT_EXPR: return have == CAT_EXPR || have == CAT_IDENT;
    case CAT_STMT: return have == CAT_STMT || have == CAT_DECL || have == CAT_EXPR || have == CAT_IDENT;
    case CAT_DECL: return have == CAT_DECL;
    case CAT_IDENT: return have == CAT_IDENT;
    case CAT_TYPE: return have == CAT_TYPE;
    }
    return 0;
}

/* ---- values ------------------------------------------------------------- */

static Value mkval(VKind k)
{
    Value v;

    memset(&v, 0, sizeof v);
    v.k = k;
    return v;
}

static Value vint(long long x)
{
    Value v = mkval(V_I64);

    v.as.i = x;
    return v;
}

static Value vuint(unsigned long long x)
{
    Value v = mkval(V_U64);

    v.as.u = x;
    return v;
}

static Value vbool(int b)
{
    Value v = mkval(V_BOOL);

    v.as.b = b != 0;
    return v;
}

static Value vstr(const char *p, size_t n)
{
    Value v = mkval(V_STR);

    v.as.s.p = p;
    v.as.s.n = n;
    return v;
}

static Value vtok(const Node *root, Cat cat, const char *file, int line)
{
    Value v = mkval(V_TOKEN);

    v.as.t.root = root;
    v.as.t.cat = cat;
    v.as.t.qfile = file;
    v.as.t.qline = line;
    return v;
}

static const char *vdesc(Value v)
{
    static char buf[4][16];
    static int bi;
    char *b = buf[bi++ & 3];

    if (v.w && (v.k == V_I64 || v.k == V_U64)) {
        snprintf(b, sizeof buf[0], "%c%d", v.k == V_I64 ? 'i' : 'u', v.w);
        return b;
    }
    switch (v.k) {
    case V_VOID: return "void";
    case V_I64: return "i64";
    case V_U64: return "u64";
    case V_BOOL: return "bool";
    case V_STR: return "str";
    case V_TOKEN: return "token";
    }
    return "?";
}

static Node *mkn(Vm *vm, Kind k, const Node *at)
{
    Node *n = node_new(vm->ar, k, at->line);

    n->file = at->file;
    return n;
}

/* ---- errors, fuel and the call path ------------------------------------ */

void vm_error(Vm *vm, const char *file, int line, const char *fmt, ...)
{
    va_list ap;
    int i;

    fprintf(vm->err, "%s:%d: error: ", file, line);
    va_start(ap, fmt);
    vfprintf(vm->err, fmt, ap);
    va_end(ap);
    fputc('\n', vm->err);
    for (i = vm->nfr - 1; i >= 0; i--)
        fprintf(vm->err, "  in @%s (%s:%d)\n", vm->fr[i].fn->s, vm->fr[i].fn->file, vm->fr[i].line);
    if (vm->root_fn)
        fprintf(vm->err, "  from %s (%s:%d)\n", vm->root_fn, vm->root_file, vm->root_line);
    longjmp(*vm->jb, 1);
}

static void tick(Vm *vm, const Node *n)
{
    char where[96];

    if (vm->nfr)
        vm->fr[vm->nfr - 1].line = n->line;
    if (++vm->steps <= vm->fuel)
        return;
    if (vm->nfr)
        snprintf(where, sizeof where, "@%s", vm->fr[vm->nfr - 1].fn->s);
    else
        snprintf(where, sizeof where, "the top level");
    vm_error(vm, n->file, n->line,
             "compile-time fuel exhausted in %s: %llu steps used, budget is %llu "
             "(raise it with --fuel)",
             where, vm->steps, vm->fuel);
}

unsigned long long vm_steps(const Vm *vm)
{
    return vm->steps;
}

/* ---- lifecycle and registry -------------------------------------------- */

Vm *vm_new(Arena *ar, FILE *err, unsigned long long fuel, jmp_buf *jb)
{
    Vm *vm = calloc(1, sizeof *vm);

    if (!vm)
        die("out of memory");
    vm->ar = ar;
    vm->err = err;
    vm->jb = jb;
    vm->fuel = fuel;
    return vm;
}

void vm_free(Vm *vm)
{
    free(vm->reg);
    free(vm->vars);
    free(vm->cv);
    free(vm);
}

void vm_register(Vm *vm, Node *item)
{
    if (vm->nreg == vm->capreg) {
        vm->capreg = vm->capreg ? 2 * vm->capreg : 16;
        vm->reg = realloc(vm->reg, sizeof *vm->reg * (size_t)vm->capreg);
        if (!vm->reg)
            die("out of memory");
    }
    vm->reg[vm->nreg++] = item;
}

void vm_set_root(Vm *vm, const char *fn, const char *file, int line)
{
    vm->root_fn = fn;
    vm->root_file = file;
    vm->root_line = line;
}

static const Node *find_item(const Vm *vm, const char *name, Kind k)
{
    for (int i = 0; i < vm->nreg; i++) {
        const Node *it = vm->reg[i];

        if (it->kind == k && strcmp(it->s, name) == 0)
            return it;
    }
    return NULL;
}

static void declare(Vm *vm, const char *name, Value v, int mut)
{
    Var *x;

    if (vm->nvars == vm->capvars) {
        vm->capvars = vm->capvars ? 2 * vm->capvars : 32;
        vm->vars = realloc(vm->vars, sizeof *vm->vars * (size_t)vm->capvars);
        if (!vm->vars)
            die("out of memory");
    }
    x = &vm->vars[vm->nvars++];
    x->name = name;
    x->v = v;
    x->mut = mut;
}

/* Finds a local of the running function; the top level has none. */
static Var *find_var(const Vm *vm, const char *name)
{
    int lo = vm->nfr ? vm->fr[vm->nfr - 1].base : 0;

    for (int i = vm->nvars - 1; i >= lo; i--)
        if (strcmp(vm->vars[i].name, name) == 0)
            return &vm->vars[i];
    return NULL;
}

/* ---- types of values --------------------------------------------------- */

/* Width and signedness of an integer type name; 0 for other names. */
static int int_bits(const char *t, int *sg)
{
    static const struct {
        const char *n;
        int bits, sg;
    } tab[] = {
        {"i8", 8, 1}, {"i16", 16, 1}, {"i32", 32, 1}, {"i64", 64, 1},
        {"u8", 8, 0}, {"u16", 16, 0}, {"u32", 32, 0}, {"u64", 64, 0},
    };

    for (size_t i = 0; i < sizeof tab / sizeof tab[0]; i++)
        if (strcmp(tab[i].n, t) == 0) {
            *sg = tab[i].sg;
            return tab[i].bits;
        }
    return 0;
}

static int is_int(const Value *v)
{
    return v->k == V_I64 || v->k == V_U64;
}

static unsigned long long trunc_bits(unsigned long long x, int bits)
{
    return bits == 64 ? x : x & ((1ULL << bits) - 1);
}

static long long sext_bits(unsigned long long x, int bits)
{
    unsigned long long m;

    if (bits == 64)
        return (long long)x;
    m = 1ULL << (bits - 1);
    x &= (1ULL << bits) - 1;
    return (long long)((x ^ m) - m);
}

/* An integer of width w: a typed value wraps at w (spec 4.1, Q19); 0 is untyped (64-bit). */
static Value typed(Value v, int w)
{
    v.w = w;
    return v;
}

static Value narrow(Value v, int w)
{
    unsigned long long m, x;

    if (!w || w >= 64 || (v.k != V_I64 && v.k != V_U64))
        return typed(v, w);
    m = (1ULL << w) - 1;
    x = (v.k == V_U64 ? v.as.u : (unsigned long long)v.as.i) & m;
    if (v.k == V_U64)
        return typed(vuint(x), w);
    if ((x >> (w - 1)) & 1)
        x |= ~m;
    return typed(vint((long long)x), w);
}

static long long int_min_w(int bw)
{
    return bw >= 64 ? LLONG_MIN : -(1LL << (bw - 1));
}

/* Converts v to the declared type tn. Integers must fit; there is no implicit conversion. */
static Value coerce(Vm *vm, const Node *tn, Value v, const Node *at)
{
    int sg = 0, bits;
    Cat cat;

    if (!tn)
        return v;
    if (tn->kind != T_NAME)
        failn(vm, at, "this type is not supported in compile-time code");
    if (strcmp(tn->s, "void") == 0) {
        if (v.k != V_VOID)
            failn(vm, at, "expected void, got %s", vdesc(v));
        return v;
    }
    bits = int_bits(tn->s, &sg);
    if (bits) {
        if (!is_int(&v))
            failn(vm, at, "expected %s, got %s", tn->s, vdesc(v));
        /* spec Q19, 4.1: integer arithmetic wraps modulo 2^bits, as it does at run time; a literal
           that does not fit is rejected by the checker (check.c), so only computed values get here */
        {
            unsigned long long m = bits == 64 ? ~0ULL : (1ULL << bits) - 1, u;

            u = (v.k == V_U64 ? v.as.u : (unsigned long long)v.as.i) & m;
            if (sg && bits < 64 && (u >> (bits - 1)) & 1)
                return typed(vint((long long)(u | ~m)), bits);
            return typed(sg ? vint((long long)u) : vuint(u), bits);
        }
    }
    if (strcmp(tn->s, "bool") == 0) {
        if (v.k != V_BOOL)
            failn(vm, at, "expected bool, got %s", vdesc(v));
        return v;
    }
    if (strcmp(tn->s, "str") == 0) {
        if (v.k != V_STR)
            failn(vm, at, "expected str, got %s", vdesc(v));
        return v;
    }
    if (cat_of_name(tn->s, &cat)) {
        if (v.k != V_TOKEN) {
            if (cat == CAT_ANY || cat == CAT_EXPR)
                return v;
            failn(vm, at, "expected %s, got %s", tn->s, vdesc(v));
        }
        if (!cat_accepts(cat, v.as.t.cat))
            failn(vm, at, "expected a %s token, got a %s token", vm_cat_name(cat),
                  vm_cat_name(v.as.t.cat));
        return v;
    }
    failn(vm, at, "type '%s' is not supported in compile-time code", tn->s);
}

static Cat want_of(const Node *tn)
{
    Cat c;

    if (tn && tn->kind == T_NAME && cat_of_name(tn->s, &c))
        return c;
    return CAT_ANY;
}

/* A string literal's text, quotes included, with its escapes decoded. */
static Value str_lit(Vm *vm, const Node *e)
{
    const char *s = e->s;
    size_t n = strlen(s);
    char *o = arena_alloc(vm->ar, n + 1);
    size_t k = 0;

    for (size_t i = 1; i + 1 < n; i++) {
        char c = s[i];

        if (c == '\\' && i + 2 < n) {
            char d = s[++i];

            switch (d) {
            case 'n': o[k++] = '\n'; break;
            case 't': o[k++] = '\t'; break;
            case 'r': o[k++] = '\r'; break;
            case '0': o[k++] = '\0'; break;
            case 'x':
                if (i + 2 < n - 1 && isxdigit((unsigned char)s[i + 1]) &&
                    isxdigit((unsigned char)s[i + 2])) {
                    char hx[3] = {s[i + 1], s[i + 2], 0};

                    o[k++] = (char)strtol(hx, NULL, 16);
                    i += 2;
                    break;
                }
                failn(vm, e, "bad \\x escape in string literal");
            default: o[k++] = d; break;
            }
        } else {
            o[k++] = c;
        }
    }
    o[k] = '\0';
    return vstr(o, k);
}

/* Writes a str value back as a SafeC literal. Bytes that have no escape are refused. */
static char *str_text(Vm *vm, Value v, const Node *at)
{
    char *o = arena_alloc(vm->ar, 4 * v.as.s.n + 3);
    size_t k = 0;

    o[k++] = '"';
    for (size_t i = 0; i < v.as.s.n; i++) {
        unsigned char c = (unsigned char)v.as.s.p[i];

        if (c == '"' || c == '\\') {
            o[k++] = '\\';
            o[k++] = (char)c;
        } else if (c == '\n') {
            o[k++] = '\\';
            o[k++] = 'n';
        } else if (c == '\t') {
            o[k++] = '\\';
            o[k++] = 't';
        } else if (c == '\r') {
            o[k++] = '\\';
            o[k++] = 'r';
        } else if (c >= 0x20 && c < 0x7f) {
            o[k++] = (char)c;
        } else {
            failn(vm, at, "a str value with byte 0x%02X cannot be written as a literal", c);
        }
    }
    o[k++] = '"';
    o[k] = '\0';
    return o;
}

Node *vm_value_node(Vm *vm, Value v, const Node *at)
{
    Node *n;
    char buf[32];

    switch (v.k) {
    case V_I64:
        if (v.as.i < 0) {
            Node *lit = mkn(vm, E_NUM, at);

            snprintf(buf, sizeof buf, "%llu", 0ULL - (unsigned long long)v.as.i);
            lit->s = arena_strndup(vm->ar, buf, strlen(buf));
            n = mkn(vm, E_UN, at);
            n->s = "-";
            n->a = lit;
            return n;
        }
        /* fall through */
    case V_U64:
        n = mkn(vm, E_NUM, at);
        snprintf(buf, sizeof buf, "%llu", v.k == V_U64 ? v.as.u : (unsigned long long)v.as.i);
        n->s = arena_strndup(vm->ar, buf, strlen(buf));
        return n;
    case V_BOOL:
        n = mkn(vm, E_BOOL, at);
        n->s = v.as.b ? "1" : "0";
        return n;
    case V_STR:
        n = mkn(vm, E_STR, at);
        n->s = str_text(vm, v, at);
        return n;
    default:
        return NULL;
    }
}

/* ---- constants and variables ------------------------------------------- */

static Value const_value(Vm *vm, const Node *c)
{
    int i;

    for (i = 0; i < vm->ncv && vm->cv[i].item != c; i++)
        ;
    if (i == vm->ncv) {
        if (vm->ncv == vm->capcv) {
            vm->capcv = vm->capcv ? 2 * vm->capcv : 16;
            vm->cv = realloc(vm->cv, sizeof *vm->cv * (size_t)vm->capcv);
            if (!vm->cv)
                die("out of memory");
        }
        vm->cv[i].item = c;
        vm->cv[i].state = 0;
        vm->ncv++;
    }
    if (vm->cv[i].state == 2)
        return vm->cv[i].v;
    if (vm->cv[i].state == 1)
        failn(vm, c, "constant '%s' depends on itself", c->s);
    vm->cv[i].state = 1;
    {
        /* eval_typed may recurse into const_value, which can realloc vm->cv:
           compute the value first and index the table only after the call. */
        Value v = coerce(vm, c->a, eval_typed(vm, c->b, c->a), c);
        vm->cv[i].v = v;
    }
    vm->cv[i].state = 2;
    return vm->cv[i].v;
}

static int lookup(Vm *vm, const char *name, Value *out)
{
    Var *x = find_var(vm, name);
    const Node *c;

    if (x) {
        *out = x->v;
        return 1;
    }
    c = find_item(vm, name, I_CONST);
    if (c) {
        *out = const_value(vm, c);
        return 1;
    }
    return 0;
}

/* ---- operators ---------------------------------------------------------- */

static unsigned long long to_u(Vm *vm, const Node *n, Value v)
{
    if (v.k == V_U64)
        return v.as.u;
    if (v.as.i < 0)
        failn(vm, n, "negative value in unsigned compile-time arithmetic");
    return (unsigned long long)v.as.i;
}

static Value int_raw(Vm *vm, const Node *n, const char *op, Value l, Value r)
{
    int u = l.k == V_U64 || r.k == V_U64;
    int c;

    if (u) {
        unsigned long long a = to_u(vm, n, l), b = to_u(vm, n, r);

        c = a < b ? -1 : a > b;
        if (!strcmp(op, "==")) return vbool(c == 0);
        if (!strcmp(op, "!=")) return vbool(c != 0);
        if (!strcmp(op, "<")) return vbool(c < 0);
        if (!strcmp(op, "<=")) return vbool(c <= 0);
        if (!strcmp(op, ">")) return vbool(c > 0);
        if (!strcmp(op, ">=")) return vbool(c >= 0);
        if (!strcmp(op, "+")) return vuint(a + b);
        if (!strcmp(op, "-")) return vuint(a - b);
        if (!strcmp(op, "*")) return vuint(a * b);
        if (!strcmp(op, "/") || !strcmp(op, "%")) {
            if (b == 0)
                failn(vm, n, "division by zero in compile-time code");
            return vuint(op[0] == '/' ? a / b : a % b);
        }
    } else {
        long long a = l.as.i, b = r.as.i;
        unsigned long long ua = (unsigned long long)a, ub = (unsigned long long)b;

        c = a < b ? -1 : a > b;
        if (!strcmp(op, "==")) return vbool(c == 0);
        if (!strcmp(op, "!=")) return vbool(c != 0);
        if (!strcmp(op, "<")) return vbool(c < 0);
        if (!strcmp(op, "<=")) return vbool(c <= 0);
        if (!strcmp(op, ">")) return vbool(c > 0);
        if (!strcmp(op, ">=")) return vbool(c >= 0);
        if (!strcmp(op, "+")) return vint((long long)(ua + ub));
        if (!strcmp(op, "-")) return vint((long long)(ua - ub));
        if (!strcmp(op, "*")) return vint((long long)(ua * ub));
        if (!strcmp(op, "/") || !strcmp(op, "%")) {
            if (b == 0)
                failn(vm, n, "division by zero in compile-time code");
            if (b == -1)
                return vint(op[0] == '/' ? (long long)(0ULL - ua) : 0);
            return vint(op[0] == '/' ? a / b : a % b);
        }
    }
    failn(vm, n, "operator '%s' does not apply to integers", op);
}

/* The bits of an integer value, at 64 bits. */
static unsigned long long raw_bits(Value v)
{
    return v.k == V_U64 ? v.as.u : (unsigned long long)v.as.i;
}

/* Shifts (spec 7.1, Q35): the caller has checked the count. The left operand keeps its
   signedness and the result wraps to its width; `>>` on a signed value is arithmetic. */
static Value shift_op(const char *op, Value l, Value r, int w)
{
    unsigned long long c = r.k == V_I64 ? (unsigned long long)r.as.i : r.as.u;
    Value v;

    if (op[0] == '>')
        v = l.k == V_U64 ? vuint(l.as.u >> c) : vint(l.as.i >> c);
    else
        v = l.k == V_U64 ? vuint(l.as.u << c) : vint((long long)((unsigned long long)l.as.i << c));
    return w ? narrow(v, w) : v;
}

/* Integer operators at the operands' width (spec 4.1, 7.1, Q19, Q35): the result wraps to that
   width, MIN / -1 and MIN % -1 are errors as they are traps at run time, and a shift count must be
   below the width of the left operand. */
static Value int_op(Vm *vm, const Node *n, const char *op, Value l, Value r)
{
    int shift = !strcmp(op, "<<") || !strcmp(op, ">>");
    int bitw = op[0] == '&' || op[0] == '|' || op[0] == '^';
    int w = shift ? l.w : (l.w ? l.w : r.w), bw = w ? w : 64;
    int sg = l.k == V_I64 && r.k == V_I64;
    Value v;

    if (shift && (r.k == V_I64 ? r.as.i < 0 || r.as.i >= bw : r.as.u >= (unsigned long long)bw))
        failn(vm, n, "shift count is out of range for a %d-bit operand", bw);
    if (shift)
        return shift_op(op, l, r, w);
    if (bitw) {
        unsigned long long a = raw_bits(l), b = raw_bits(r);

        v = l.k == V_U64 || r.k == V_U64 ? vuint(op[0] == '&' ? a & b : op[0] == '|' ? a | b : a ^ b)
                                         : vint((long long)(op[0] == '&' ? a & b : op[0] == '|' ? a | b : a ^ b));
        return w ? narrow(v, w) : v;
    }
    if (sg && (!strcmp(op, "/") || !strcmp(op, "%")) && r.as.i == -1 && l.as.i == int_min_w(bw))
        failn(vm, n, "%s overflow (MIN %s -1) in compile-time code", op[0] == '/' ? "division" : "remainder", op);
    v = int_raw(vm, n, op, l, r);
    return w && v.k != V_BOOL ? narrow(v, w) : v;
}

static Value binop(Vm *vm, const Node *n, const char *op, Value l, Value r)
{
    if (is_int(&l) && is_int(&r))
        return int_op(vm, n, op, l, r);
    if (l.k == V_BOOL && r.k == V_BOOL) {
        if (!strcmp(op, "==")) return vbool(l.as.b == r.as.b);
        if (!strcmp(op, "!=")) return vbool(l.as.b != r.as.b);
    } else if (l.k == V_STR && r.k == V_STR) {
        if (!strcmp(op, "+")) {
            size_t k = l.as.s.n + r.as.s.n;
            char *o = arena_alloc(vm->ar, k + 1);

            memcpy(o, l.as.s.p, l.as.s.n);
            memcpy(o + l.as.s.n, r.as.s.p, r.as.s.n);
            o[k] = '\0';
            return vstr(o, k);
        }
        if (!strcmp(op, "==") || !strcmp(op, "!=")) {
            int eq = l.as.s.n == r.as.s.n && memcmp(l.as.s.p, r.as.s.p, l.as.s.n) == 0;

            return vbool(op[0] == '=' ? eq : !eq);
        }
    }
    failn(vm, n, "operator '%s' does not apply to %s and %s", op, vdesc(l), vdesc(r));
}

/* ---- expressions -------------------------------------------------------- */

static Value num_value(Vm *vm, const Node *e)
{
    unsigned long long mag;

    if (lit_is_float(e->s))
        failn(vm, e, "floating-point values are not supported in compile-time code");
    if (lit_parse(e->s, &mag) != 0)
        failn(vm, e, "bad integer literal '%s'", e->s);
    return mag > (unsigned long long)LLONG_MAX ? vuint(mag) : vint((long long)mag);
}

static Value id_value(Vm *vm, const Node *e)
{
    Value v;

    if (lookup(vm, e->s, &v))
        return v;
    if (find_item(vm, e->s, I_FN))
        failn(vm, e, "compile-time function '%s' used as a value", e->s);
    failn(vm, e, "'%s' is not a compile-time value (runtime variables are not visible here)", e->s);
}

static Value unary_value(Vm *vm, const Node *e)
{
    Value v = eval(vm, e->a);

    if (e->s[0] == '!') {
        if (v.k != V_BOOL)
            failn(vm, e, "operand of '!' must be bool, got %s", vdesc(v));
        return vbool(!v.as.b);
    }
    if (e->s[0] == '~') {
        if (!is_int(&v))
            failn(vm, e, "operator '~' does not apply to %s", vdesc(v));
        return narrow(v.k == V_U64 ? vuint(~raw_bits(v)) : vint((long long)~raw_bits(v)), v.w);
    }
    if (v.k != V_I64)
        failn(vm, e, "cannot negate a %s in compile-time code", vdesc(v));
    return narrow(vint((long long)(0ULL - (unsigned long long)v.as.i)), v.w);
}

static Value bin_value(Vm *vm, const Node *e)
{
    Value l, r;

    if (!strcmp(e->s, "&&") || !strcmp(e->s, "||")) {
        int and = e->s[0] == '&';

        l = eval(vm, e->a);
        if (l.k != V_BOOL)
            failn(vm, e, "operand of '%s' must be bool, got %s", e->s, vdesc(l));
        if (and ? !l.as.b : l.as.b)
            return l;
        r = eval(vm, e->b);
        if (r.k != V_BOOL)
            failn(vm, e, "operand of '%s' must be bool, got %s", e->s, vdesc(r));
        return r;
    }
    l = eval(vm, e->a);
    r = eval(vm, e->b);
    return binop(vm, e, e->s, l, r);
}

static Value cast_value(Vm *vm, const Node *e)
{
    Value v = eval(vm, e->a);
    int sg = 0, bits;
    unsigned long long raw;

    if (e->b->kind != T_NAME || !(bits = int_bits(e->b->s, &sg)))
        failn(vm, e, "cast to this type is not supported in compile-time code");
    if (!is_int(&v))
        failn(vm, e, "cannot cast %s to %s", vdesc(v), e->b->s);
    raw = v.k == V_U64 ? v.as.u : (unsigned long long)v.as.i;
    if (sg)
        return typed(vint(sext_bits(raw, bits)), bits);
    return typed(vuint(trunc_bits(raw, bits)), bits);
}

/* The list token inside a token value: elements are syntax, not values. */
static const Node *list_of(Vm *vm, Value v, const Node *at)
{
    if (v.k != V_TOKEN || v.as.t.root->kind != E_ARRLIT)
        failn(vm, at, "this value is not a list token");
    return v.as.t.root;
}

static Value dot_value(Vm *vm, const Node *e)
{
    Value v = eval(vm, e->a);

    if (v.k == V_TOKEN && v.as.t.root->kind == E_ARRLIT &&
        (strcmp(e->s, "length") == 0 || strcmp(e->s, "len") == 0))
        return vint(v.as.t.root->list.n);
    failn(vm, e, "%s has no compile-time field '%s'", vdesc(v), e->s);
}

static Value index_value(Vm *vm, const Node *e)
{
    Value b = eval(vm, e->a);
    Value i = eval(vm, e->b);
    const Node *lst = list_of(vm, b, e);
    unsigned long long k;

    if (!is_int(&i))
        failn(vm, e, "index must be an integer, got %s", vdesc(i));
    k = i.k == V_U64 ? i.as.u : (unsigned long long)i.as.i;
    if (i.k == V_I64 && i.as.i < 0)
        failn(vm, e, "index %lld is out of range", i.as.i);
    if (k >= (unsigned long long)lst->list.n)
        failn(vm, e, "index %llu is out of range for a list of %d", k, lst->list.n);
    return vtok(lst->list.v[k], CAT_EXPR, e->file, e->line);
}

/* A list literal used as a compile-time value: each element is evaluated to a node. */
static Value list_value(Vm *vm, const Node *e)
{
    Node *lst = mkn(vm, E_ARRLIT, e);

    lst->b = e->b;
    for (int i = 0; i < e->list.n; i++) {
        Value v = eval(vm, e->list.v[i]);
        Node *x;

        if (v.k == V_TOKEN) {
            if (v.as.t.cat != CAT_EXPR && v.as.t.cat != CAT_IDENT)
                failn(vm, e->list.v[i], "a %s token cannot be an array element", vm_cat_name(v.as.t.cat));
            x = node_clone(vm->ar, v.as.t.root, NULL);
        } else {
            x = vm_value_node(vm, v, e->list.v[i]);
            if (!x)
                failn(vm, e->list.v[i], "a %s value cannot be an array element", vdesc(v));
        }
        list_push(vm->ar, &lst->list, x);
    }
    return vtok(lst, CAT_EXPR, e->file, e->line);
}

static Value call_fn(Vm *vm, const Node *f, const Node *call, Value *args, int n)
{
    Value rv;
    int base, ran;

    if (n != f->list.n)
        failn(vm, call, "'%s' expects %d argument(s), got %d", f->s, f->list.n, n);
    if (vm->nfr == MAX_FRAMES)
        failn(vm, call, "compile-time calls nest deeper than %d frames", MAX_FRAMES);
    base = vm->nvars;
    vm->fr[vm->nfr].fn = f;
    vm->fr[vm->nfr].line = f->line;
    vm->fr[vm->nfr].ret = mkval(V_VOID);
    vm->fr[vm->nfr].base = base;
    vm->nfr++;
    for (int i = 0; i < n; i++) {
        const Node *p = f->list.v[i];

        declare(vm, p->s, coerce(vm, p->a, args[i], call), 0);
    }
    ran = exec_block(vm, f->b);
    if (ran > 1)
        failn(vm, f, "'break' or 'continue' outside a loop in compile-time function @%s", f->s);
    rv = ran ? vm->fr[vm->nfr - 1].ret : mkval(V_VOID);
    vm->nfr--;
    vm->nvars = base;
    if (!ran && !(f->a->kind == T_NAME && strcmp(f->a->s, "void") == 0))
        failn(vm, f, "compile-time function @%s ended without returning a value", f->s);
    return coerce(vm, f->a, rv, f);
}

static Value call_value(Vm *vm, const Node *e)
{
    const Node *cal = e->a;
    const Node *f;
    Value *args;
    int n = e->list.n;

    if (cal->kind != E_ID)
        failn(vm, e, "calling a value is not supported in compile-time code");
    f = find_item(vm, cal->s, I_FN);
    if (f) {
        args = arena_alloc(vm->ar, sizeof *args * (size_t)(n ? n : 1));
        for (int i = 0; i < n; i++) {
            const Node *pt = i < f->list.n ? f->list.v[i]->a : NULL;
            const Node *arg = e->list.v[i];

            if (pt && pt->kind == T_NAME && strcmp(pt->s, "token") == 0 && arg->kind != E_QUOTE) {
                /* spec 3.5: a `token` parameter receives the argument's syntax, unevaluated, so a
                   run-time name inside it (for example a local variable) stays a name at the splice. */
                args[i] = vtok(arg, CAT_EXPR, arg->file, arg->line);
            } else {
                args[i] = eval_typed(vm, arg, pt);
            }
        }
        return call_fn(vm, f, e, args, n);
    }
    if (strcmp(cal->s, "error") == 0) {
        Value m;

        if (n != 1)
            failn(vm, e, "'error' expects 1 argument, got %d", n);
        m = eval(vm, e->list.v[0]);
        if (m.k != V_STR)
            failn(vm, e, "'error' takes a str message, got %s", vdesc(m));
        vm_error(vm, e->file, e->line, "%.*s", (int)m.as.s.n, m.as.s.p);
    }
    if (strcmp(cal->s, "file") == 0 && n == 0)
        return vstr(e->file, strlen(e->file));
    if (strcmp(cal->s, "line") == 0 && n == 0)
        return vint(e->line);
    if (strcmp(cal->s, "include") == 0)
        failn(vm, e, "include() is only allowed at the top level");
    failn(vm, e, "'%s' is not a compile-time function", cal->s);
}

static Value eval(Vm *vm, const Node *e)
{
    tick(vm, e);
    switch (e->kind) {
    case E_NUM: return num_value(vm, e);
    case E_BOOL: return vbool(e->s[0] == '1');
    case E_STR: return str_lit(vm, e);
    case E_ID: return id_value(vm, e);
    case E_UN: return unary_value(vm, e);
    case E_BIN: return bin_value(vm, e);
    case E_CAST: return cast_value(vm, e);
    case E_DOT: return dot_value(vm, e);
    case E_INDEX: return index_value(vm, e);
    case E_CALL: return call_value(vm, e);
    case E_QUOTE: return eval_quote(vm, e, CAT_ANY);
    case E_LAMBDA: return vtok(e, CAT_ANY, e->file, e->line);
    case E_ARRLIT: return list_value(vm, e);
    case E_SPLICE: failn(vm, e, "'$%s' is only allowed inside a quote", e->a->s);
    default: break;
    }
    failn(vm, e, "expression is not supported in compile-time code");
}

static Value eval_typed(Vm *vm, const Node *e, const Node *tn)
{
    if (e->kind == E_QUOTE)
        return eval_quote(vm, e, want_of(tn));
    return eval(vm, e);
}

/* ---- quotes and splices ------------------------------------------------- */

static Value splice_value(Vm *vm, const Node *sp)
{
    Value v;

    if (!lookup(vm, sp->a->s, &v))
        failn(vm, sp, "'$%s' names no compile-time value", sp->a->s);
    return v;
}

static Node *splice_expr(Vm *vm, const Node *sp)
{
    Value v = splice_value(vm, sp);
    Node *n;

    if (v.k == V_TOKEN) {
        if (v.as.t.cat != CAT_EXPR && v.as.t.cat != CAT_IDENT)
            failn(vm, sp, "a %s token cannot be spliced where an expression is required (quote at %s:%d)",
                  vm_cat_name(v.as.t.cat), v.as.t.qfile, v.as.t.qline);
        return node_clone(vm->ar, v.as.t.root, NULL);
    }
    n = vm_value_node(vm, v, sp);
    if (!n)
        failn(vm, sp, "a void value cannot be spliced");
    return n;
}

static Node *num_node(Vm *vm, const Node *at, long long x)
{
    Node *n = mkn(vm, E_NUM, at);
    char buf[32];

    snprintf(buf, sizeof buf, "%lld", x);
    n->s = arena_strndup(vm->ar, buf, strlen(buf));
    return n;
}

static Node *shell(Vm *vm, const Node *n)
{
    Node *c = node_new(vm->ar, n->kind, n->line);

    c->file = n->file;
    c->s = n->s;
    c->flag = n->flag;
    c->ct = n->ct;
    c->a = inst_any(vm, n->a);
    c->b = inst_any(vm, n->b);
    c->c = inst_any(vm, n->c);
    for (int i = 0; i < n->list.n; i++)
        list_push(vm->ar, &c->list, inst_any(vm, n->list.v[i]));
    return c;
}

static Node *inst_expr(Vm *vm, const Node *e)
{
    if (e->kind == E_SPLICE)
        return splice_expr(vm, e);
    if (e->kind == E_DOT && e->a->kind == E_SPLICE &&
        (strcmp(e->s, "length") == 0 || strcmp(e->s, "len") == 0)) {
        Value v = splice_value(vm, e->a);

        if (v.k == V_TOKEN && v.as.t.root->kind == E_ARRLIT)
            return num_node(vm, e, v.as.t.root->list.n);
    }
    if (e->kind == E_CALL && e->a->kind == E_SPLICE) {
        Value v = splice_value(vm, e->a);

        if (v.k == V_TOKEN && v.as.t.root->kind == E_LAMBDA)
            failn(vm, e, "a block token can only be applied in statement position");
    }
    return shell(vm, e);
}

static Node *inst_block(Vm *vm, const Node *b)
{
    Node *c = node_new(vm->ar, S_BLOCK, b->line);

    c->file = b->file;
    inst_list(vm, &b->list, &c->list);
    return c;
}

/* Copies a node of a quote, resolving the splices inside it. */
static Node *inst_any(Vm *vm, const Node *n)
{
    if (!n)
        return NULL;
    if (n->kind == S_BLOCK)
        return inst_block(vm, n);
    if (n->kind >= E_NUM && n->kind <= E_ARRLIT)
        return inst_expr(vm, n);
    if (n->kind >= T_NAME && n->kind <= T_DYN)
        return node_clone(vm->ar, n, NULL);
    return shell(vm, n);
}

/* $x as a statement: a stmt or decl token is spliced in place, an expr becomes a statement. */
static void inst_splice_stmt(Vm *vm, const Node *s, NodeList *dst)
{
    Value v = splice_value(vm, s->a);
    Node *x;

    if (v.k == V_VOID)
        return;
    if (v.k == V_TOKEN && (v.as.t.cat == CAT_STMT || v.as.t.cat == CAT_DECL)) {
        for (int i = 0; i < v.as.t.root->list.n; i++)
            list_push(vm->ar, dst, node_clone(vm->ar, v.as.t.root->list.v[i], NULL));
        return;
    }
    x = node_new(vm->ar, S_EXPR, s->line);
    x->file = s->file;
    x->flag = s->flag;
    x->a = v.k == V_TOKEN ? node_clone(vm->ar, v.as.t.root, NULL) : vm_value_node(vm, v, s->a);
    list_push(vm->ar, dst, x);
}

/* (p) => { body } applied to an argument: const p = arg; body, in a block of its own. */
static void inst_lambda_stmt(Vm *vm, const Node *s, const Node *lam, NodeList *dst)
{
    Node *blk = node_new(vm->ar, S_BLOCK, s->line);
    Node *d;

    if (s->a->list.n != 1)
        failn(vm, s, "a block token takes one argument, got %d", s->a->list.n);
    blk->file = s->file;
    d = node_new(vm->ar, S_DECL, s->line);
    d->file = s->file;
    d->s = lam->s;
    d->b = inst_expr(vm, s->a->list.v[0]);
    list_push(vm->ar, &blk->list, d);
    for (int i = 0; i < lam->a->list.n; i++)
        list_push(vm->ar, &blk->list, node_clone(vm->ar, lam->a->list.v[i], NULL));
    list_push(vm->ar, dst, blk);
}

static void inst_list(Vm *vm, const NodeList *src, NodeList *dst)
{
    for (int i = 0; i < src->n; i++) {
        const Node *s = src->v[i];

        if (s->kind == S_EXPR && s->a->kind == E_SPLICE) {
            inst_splice_stmt(vm, s, dst);
            continue;
        }
        if (s->kind == S_EXPR && s->a->kind == E_CALL && s->a->a->kind == E_SPLICE) {
            Value v = splice_value(vm, s->a->a);

            if (v.k == V_TOKEN && v.as.t.root->kind == E_LAMBDA) {
                inst_lambda_stmt(vm, s, v.as.t.root, dst);
                continue;
            }
        }
        list_push(vm->ar, dst, inst_any(vm, s));
    }
}

static int is_item_kind(Kind k)
{
    return k == I_FN || k == I_STRUCT || k == I_CONST || k == I_EXTERN;
}

/* Builds the token of a quote. Its category comes from its shape; want is the category the
 * context requires (a return type or a declared type), checked here at the quote. */
static Value eval_quote(Vm *vm, const Node *q, Cat want)
{
    NodeList out = {NULL, 0, 0};
    Node *root;
    Cat cat;
    int items = 1;

    tick(vm, q);
    inst_list(vm, &q->a->list, &out);
    if (out.n == 1 && out.v[0]->kind == S_EXPR && out.v[0]->flag == 2) {
        root = out.v[0]->a;
        cat = root->kind == E_ID ? CAT_IDENT : CAT_EXPR;
    } else {
        for (int i = 0; i < out.n; i++)
            if (!is_item_kind(out.v[i]->kind))
                items = 0;
        cat = (out.n > 0 && items) || (out.n == 1 && out.v[0]->kind == S_DECL) ? CAT_DECL : CAT_STMT;
        root = node_new(vm->ar, S_BLOCK, q->line);
        root->file = q->file;
        root->list = out;
    }
    if (!cat_accepts(want, cat))
        vm_error(vm, q->file, q->line, "quote builds a %s token, but the context requires %s",
                 vm_cat_name(cat), vm_cat_name(want));
    return vtok(root, cat, q->file, q->line);
}

/* ---- statements --------------------------------------------------------- */

static int exec_block(Vm *vm, const Node *b)
{
    int mark = vm->nvars;
    int r = 0;

    for (int i = 0; i < b->list.n && !r; i++)
        r = exec(vm, b->list.v[i]);
    vm->nvars = mark;
    return r;
}

static int need_bool(Vm *vm, const Node *e, Value v)
{
    if (v.k != V_BOOL)
        failn(vm, e, "condition must be bool, got %s", vdesc(v));
    return v.as.b;
}

/* Matches an integer scrutinee against a match arm's pattern text. */
static int arm_matches(Vm *vm, const Node *arm, Value sv)
{
    const char *p = arm->s;
    int neg = p[0] == '-';
    unsigned long long mag;
    long long x;

    if (strcmp(p, "default") == 0)
        return 1;
    if (lit_parse(neg ? p + 1 : p, &mag) != 0)
        failn(vm, arm, "match pattern '%s' is not an integer literal", p);
    if (sv.k == V_U64)
        return !neg && sv.as.u == mag;
    x = neg ? (long long)(0ULL - mag) : (long long)mag;
    return sv.as.i == x;
}

static int exec(Vm *vm, const Node *s)
{
    tick(vm, s);
    switch (s->kind) {
    case S_BLOCK:
        return exec_block(vm, s);
    case S_DECL: {
        Value v = eval_typed(vm, s->b, s->a);

        declare(vm, s->s, coerce(vm, s->a, v, s), s->flag);
        return 0;
    }
    case S_ASSIGN: {
        Value r = eval(vm, s->b);
        Var *x;

        if (s->a->kind != E_ID || !(x = find_var(vm, s->a->s)))
            failn(vm, s, "assignment target must be a local variable of the compile-time function");
        if (!x->mut)
            failn(vm, s, "assignment to const '%s'", s->a->s);
        if (strcmp(s->s, "=") == 0) {
            if (x->v.k != r.k)
                failn(vm, s, "cannot assign %s to '%s' of type %s", vdesc(r), s->a->s, vdesc(x->v));
            x->v = r;
        } else {
            char op[4];
            size_t n = strlen(s->s) - 1;

            memcpy(op, s->s, n);
            op[n] = '\0';
            x->v = binop(vm, s, op, x->v, r);
        }
        return 0;
    }
    case S_EXPR:
        eval(vm, s->a);
        return 0;
    case S_IF: {
        int c = need_bool(vm, s->a, eval(vm, s->a));

        if (c)
            return exec_block(vm, s->b);
        if (s->c)
            return exec_block(vm, s->c);
        return 0;
    }
    case S_WHILE:
        for (;;) {
            int r;

            if (!need_bool(vm, s->a, eval(vm, s->a)))
                return 0;
            r = exec_block(vm, s->b);
            if (r == 1)
                return 1;
            if (r == EX_BREAK)
                return 0;
            tick(vm, s);
        }
    case S_FOR: {
        Value lo = eval(vm, s->a), hi = eval(vm, s->c);
        int mark = vm->nvars;

        if (!is_int(&lo) || !is_int(&hi) || lo.k != hi.k)
            failn(vm, s, "range bounds must be integers of one type");
        declare(vm, s->s, lo, 0);
        for (;;) {
            Value cur = vm->vars[mark].v;
            int more = lo.k == V_U64 ? cur.as.u < hi.as.u : cur.as.i < hi.as.i;
            int r;

            if (!more)
                break;
            r = exec_block(vm, s->b);
            if (r == 1) {
                vm->nvars = mark;
                return 1;
            }
            if (r == EX_BREAK)
                break;
            tick(vm, s);
            vm->vars[mark].v = lo.k == V_U64 ? vuint(cur.as.u + 1) : vint(cur.as.i + 1);
        }
        vm->nvars = mark;
        return 0;
    }
    case S_WHEN: {
        int c = need_bool(vm, s->a, eval(vm, s->a));

        if (c)
            return exec_block(vm, s->b);
        if (s->c)
            return exec_block(vm, s->c);
        return 0;
    }
    case S_MATCH: {
        Value sv = eval(vm, s->a);

        if (!is_int(&sv))
            failn(vm, s, "match scrutinee must be an integer, got %s", vdesc(sv));
        for (int i = 0; i < s->list.n; i++) {
            const Node *arm = s->list.v[i];

            if (strcmp(arm->s, "default") == 0)
                continue;
            if (arm_matches(vm, arm, sv))
                return exec_block(vm, arm->a);
        }
        for (int i = 0; i < s->list.n; i++)
            if (strcmp(s->list.v[i]->s, "default") == 0)
                return exec_block(vm, s->list.v[i]->a);
        return 0;
    }
    case S_RETURN: {
        Value v = mkval(V_VOID);

        if (vm->nfr == 0)
            failn(vm, s, "return outside a compile-time function");
        if (s->a)
            v = eval_typed(vm, s->a, vm->fr[vm->nfr - 1].fn->a);
        vm->fr[vm->nfr - 1].ret = v;
        return 1;
    }
    case S_UNSAFE:
        return exec_block(vm, s->a);
    case S_BREAK:
        return EX_BREAK;
    case S_CONTINUE:
        return EX_CONTINUE;
    default: break;
    }
    failn(vm, s, "statement is not supported in compile-time code");
}

/* ---- public evaluation -------------------------------------------------- */

int vm_has_fn(const Vm *vm, const char *name)
{
    return find_item(vm, name, I_FN) != NULL;
}

Value vm_eval(Vm *vm, const Node *e)
{
    return eval(vm, e);
}

int vm_bool(Vm *vm, const Node *e)
{
    return need_bool(vm, e, eval(vm, e));
}
