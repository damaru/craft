/* range_oblig.c - IN_RANGE obligations (M5; spec FR-23.6 lowering precondition).
 *
 * For each index expression NAME[LITERAL] where NAME is a parameter or a local of type [N]T
 * with a literal N, the obligation IN_RANGE(LITERAL, N) holds when 0 <= LITERAL < N. Dynamic
 * indices produce no obligation in the prototype; the runtime check of the VM is not used. */
#include <stdlib.h>
#include <string.h>

#include "range_oblig.h"
#include "types.h"

static long long lit_len(const char *s)
{
    unsigned long long m = 0;

    lit_parse(s, &m);
    return (long long)m;
}

#define MAX_ARR 64

typedef struct Arr {
    const char *name;
    long long len;
} Arr;

typedef struct RGen {
    Engine *e;
    const char *file;
    Arr arr[MAX_ARR];
    int narr;
} RGen;

static void add_arr(RGen *g, const Node *decl)
{
    if (g->narr == MAX_ARR) return;
    g->arr[g->narr].name = decl->s;
    g->arr[g->narr].len = lit_len(decl->a->a->s);
    g->narr++;
}

static const Arr *find_arr(const RGen *g, const char *name)
{
    for (int i = g->narr - 1; i >= 0; i--)
        if (strcmp(g->arr[i].name, name) == 0) return &g->arr[i];
    return NULL;
}

static int is_array_type(const Node *ty)
{
    return ty && ty->kind == T_ARRAY && ty->a && ty->a->kind == E_NUM;
}

static void walk(RGen *g, const Node *n)
{
    if (!n) return;
    if (n->kind == I_PARAM) {
        if (is_array_type(n->a)) add_arr(g, n);
        return;
    }
    if (n->kind == S_DECL) {
        walk(g, n->b);
        if (is_array_type(n->a)) add_arr(g, n);
        return;
    }
    if (n->kind == E_INDEX && n->a && n->a->kind == E_ID && n->b && n->b->kind == E_NUM) {
        const Arr *ar = find_arr(g, n->a->s);

        if (ar) {
            Oblig o;

            memset(&o, 0, sizeof o);
            o.point = oblig_point(g->e);
            o.pred.kind = P_IN_RANGE;
            o.pred.u.rng.key = lit_len(n->b->s);
            o.pred.u.rng.bound = ar->len;
            o.span.file = g->file;
            o.span.line = n->line;
            o.origin = OR_RANGE;
            o.fact = ar->name;
            oblig_add(g->e, &o);
        }
    }
    for (int i = 0; i < n->list.n; i++) walk(g, n->list.v[i]);
    walk(g, n->a);
    walk(g, n->b);
    walk(g, n->c);
}

static int ir_discharge(void *cx, Oblig *o)
{
    (void)cx;
    return o->pred.u.rng.key >= 0 && o->pred.u.rng.key < o->pred.u.rng.bound;
}

static void ir_report(void *cx, const Oblig *o, Failure *f)
{
    char buf[256];

    (void)cx;
    snprintf(f->code, sizeof f->code, "R001");
    snprintf(f->title, sizeof f->title, "index %lld is out of range for '%s' of length %lld",
             o->pred.u.rng.key, (const char *)o->fact, o->pred.u.rng.bound);
    snprintf(f->obligation, sizeof f->obligation, "IN_RANGE(%lld, %lld, p%d)", o->pred.u.rng.key,
             o->pred.u.rng.bound, o->point);
    snprintf(buf, sizeof buf, "index %lld, valid indices 0..%lld", o->pred.u.rng.key, o->pred.u.rng.bound - 1);
    fail_add(f, "index", buf);
}

void range_register(Engine *e)
{
    static const PredOps ops = {"IN_RANGE", NULL, ir_discharge, ir_report};

    oblig_set_ops(e, P_IN_RANGE, &ops);
}

int range_gen(Engine *e, const Node *fn, const char *file)
{
    RGen g;

    memset(&g, 0, sizeof g);
    g.e = e;
    g.file = file;
    walk(&g, fn);
    return 0;
}
