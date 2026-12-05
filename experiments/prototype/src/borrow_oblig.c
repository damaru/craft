/* borrow_oblig.c - borrow rules as obligation generators (M5, experiment E3).
 *
 * The function body is lowered to events (own, borrow, access, free, if). Pass A computes
 * liveness of borrows (as src/borrowck.c does: live from creation to last use on each path).
 * Pass B walks the events with the flow state (borrows created on the path, owners freed on
 * some path) and records a fact per program point; each access then yields predicates:
 *
 *   access of owner o (read, write or free):    OWNER_LIVE(o), NO_CONFLICT(o)
 *   borrow creation of owner o:                 the access rules of the borrow's mode
 *   read, write or free through borrow b:       BORROW_LIVE(b), then the owner rules with b
 *                                               excluded from the conflicts
 *   write through shared borrow b:              SHARED_WRITE(b) only
 *
 * Discharge reads the facts. Nothing outside this file knows that a borrow exists.
 * Loops (while) are fixed points: liveness is the least fixed point of the backward pass over
 * the loop (exit path plus back-edge); the flow state is joined with the back-edge state until
 * the loop head stops changing. Obligations are generated once, in the final walk.
 * Limits as in borrowck.c: 64 names per function, no for, no match, borrows only of owners,
 * borrow initializers of the form &NAME or ^NAME. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "borrow_oblig.h"
#include "types.h"

#define MAX_SYM 64
#define MAX_PATH 32
#define MAX_USES 64
#define MAX_ITER 64
#define BIT(i) (1ULL << (i))

enum { M_READ, M_WRITE, M_FREE, M_MOVE };
enum { EV_OWN, EV_BORROW, EV_ACCESS, EV_FREE, EV_IF, EV_LOOP, EV_MATCH, EV_MOVE, EV_HOLD, EV_WRITE };

typedef struct PathEl {
    int line;
    int branch; /* if: 0 = then, 1 = else; loop: the iteration number */
    int loop;   /* 1 = loop iteration, 0 = if branch */
    int arm;    /* 1 = match arm; branch is then the arm index */
} PathEl;

typedef struct BSym {
    const char *name;
    int is_borrow, owner, is_mut, line, hidden, freed_line, moved_line;
    int parent; /* an own(T) field `o.f` of owner o (spec 10.2): o; otherwise -1 */
    int nuses, uses[MAX_USES];
    int cplen;
    PathEl cpath[MAX_PATH];
} BSym;

typedef struct BFn {
    const char *name;
    BSym syms[MAX_SYM];
    int nsyms;
} BFn;

typedef struct Ev {
    int kind, line, sym, mode, borrow, owner; /* EV_BORROW: the owner the borrow binds to */
    struct Ev *next, *then_b, *else_b;
    struct Ev *cond_b, *body_b; /* EV_LOOP: the condition's uses, the body */
    struct Ev **arms;           /* EV_MATCH: one event list per arm, in source order */
    int narms;
    uint64_t live_out;
} Ev;

/* The flow facts of one program point. Read by the discharge procedures. */
typedef struct BFact {
    const BFn *fn;
    int line, mode, excl, via;
    uint64_t live_out, avail, freed, moved;
    uint64_t bset[MAX_SYM]; /* owners each borrow may borrow on some path (bit o = owner sym o) */
    int plen;
    PathEl path[MAX_PATH];
} BFact;

typedef struct St {
    uint64_t avail; /* borrows created on some path */
    uint64_t freed; /* owners freed on some path */
    uint64_t moved; /* owners moved on some path (spec 10.2) */
    uint64_t bset[MAX_SYM]; /* owners each borrow may borrow on some path; a rebinding replaces it */
    int plen;
    PathEl path[MAX_PATH];
} St;

typedef struct List {
    Ev *head, *tail;
} List;

typedef struct Gen {
    Arena *ar;
    Engine *e;
    const char *file;
    BFn *fn;
    const Node *prog; /* the whole program: callee signatures for moves */
    int nerr;
    int quiet; /* inside a loop fixed-point round: no obligations */
} Gen;

static void gen_error(Gen *g, int line, const char *msg)
{
    fprintf(stderr, "%s:%d: error: %s\n", g->file, line, msg);
    g->nerr++;
}

static int find_sym(const Gen *g, const char *name)
{
    for (int i = g->fn->nsyms - 1; i >= 0; i--)
        if (!g->fn->syms[i].hidden && strcmp(g->fn->syms[i].name, name) == 0) return i;
    return -1;
}

static int new_sym(Gen *g, const char *name, int is_borrow, int owner, int is_mut, int line)
{
    BSym *s;

    if (find_sym(g, name) >= 0) {
        gen_error(g, line, "redefinition of name");
        return -1;
    }
    if (g->fn->nsyms == MAX_SYM) {
        gen_error(g, line, "too many names (limit is 64 per function)");
        return -1;
    }
    s = &g->fn->syms[g->fn->nsyms];
    memset(s, 0, sizeof *s);
    s->name = name;
    s->is_borrow = is_borrow;
    s->owner = owner;
    s->is_mut = is_mut;
    s->line = line;
    s->parent = -1;
    return g->fn->nsyms++;
}

static void note_use(Gen *g, int sym, int line)
{
    BSym *s = &g->fn->syms[sym];

    if (s->nuses < MAX_USES) s->uses[s->nuses++] = line;
}

static Ev *new_ev(Gen *g, int kind, int line, int sym, int mode)
{
    Ev *ev = arena_alloc(g->ar, sizeof *ev);

    memset(ev, 0, sizeof *ev);
    ev->kind = kind;
    ev->line = line;
    ev->sym = sym;
    ev->mode = mode;
    return ev;
}

static void lpush(List *l, Ev *ev)
{
    if (l->tail) l->tail->next = ev;
    else l->head = ev;
    l->tail = ev;
}

/* ---------- lowering from the AST to events ---------- */

static void ev_expr(Gen *g, List *l, const Node *e, int mode);
static void build_block(Gen *g, const Node *blk, List *l);
static int own_param(const Gen *g, const Node *call, int i);
static void move_or_read(Gen *g, List *l, const Node *e);

static int is_ctor(const Node *ty, const char *name);

/* A declaration named s of kind k in the program, or NULL. */
static const Node *find_decl(const Gen *g, Kind k, const char *s)
{
    if (!g->prog) return NULL;
    for (int i = 0; i < g->prog->list.n; i++) {
        const Node *d = g->prog->list.v[i];

        if (d->kind == k && strcmp(d->s, s) == 0) return d;
    }
    return NULL;
}

/* The dotted path of an E_DOT chain over a name (t.b.c), written to buf. 0 when e is not such a
 * chain or the path does not fit. */
static int path_name(const Node *e, char *buf, size_t cap)
{
    size_t k;

    if (e->kind == E_ID) return snprintf(buf, cap, "%s", e->s) < (int)cap;
    if (e->kind != E_DOT || !path_name(e->a, buf, cap)) return 0;
    k = strlen(buf);
    return snprintf(buf + k, cap - k, ".%s", e->s) < (int)(cap - k);
}

/* The name at the root of an E_DOT chain (t for t.b.c), or NULL. */
static const char *root_name(const Node *e)
{
    while (e && e->kind == E_DOT) e = e->a;
    return e && e->kind == E_ID ? e->s : NULL;
}

/* The owner sym of the field path `o.f.g...` when o is an owner with an own(T) field at that path
 * (spec 10.2), else -1. Such fields are symbols of their own, created with the owner (own_fields). */
static int field_sym(const Gen *g, const Node *e)
{
    char nm[256];

    if (!e || e->kind != E_DOT || !path_name(e, nm, sizeof nm)) return -1;
    return find_sym(g, nm);
}

/* Creates a symbol for each own(T) field at any depth of the struct sd held by owner o, named by
 * its path from o (pre is the path of the struct so far). Fields of struct type by value are
 * descended into; an own(T) field is a symbol, and T's own fields are tracked with T's owner.
 * Every such symbol's parent is o (spec 10.2). */
static void own_fields(Gen *g, int o, const char *pre, const Node *sd, int line, int depth)
{
    char nm[256];
    int t;

    if (!sd || depth > MAX_PATH) return;
    for (int i = 0; i < sd->list.n; i++) {
        const Node *f = sd->list.v[i], *ft = f->a;

        if (f->kind != I_FIELD) continue;
        if (snprintf(nm, sizeof nm, "%s.%s", pre, f->s) >= (int)sizeof nm) continue;
        if (is_ctor(ft, "own")) {
            t = new_sym(g, arena_strndup(g->ar, nm, strlen(nm)), 0, -1, 0, line);
            if (t >= 0) g->fn->syms[t].parent = o;
        } else if (ft && ft->kind == T_NAME) {
            own_fields(g, o, nm, find_decl(g, I_STRUCT, ft->s), line, depth + 1);
        }
    }
}


/* A borrow binding `name = in` (spec 4.2, 9.3, 10.4). in is &x (or ^x when mut), or a call with
 * such an argument. decl: name is new. Otherwise name is a borrow variable being reassigned: it
 * is rebound to the new owner, not written through (the Ev carries the owner, walk sets bset). */
static void borrow_init(Gen *g, List *l, const char *name, int line, const Node *in, int mut, int decl)
{
    const Node *arg = NULL;
    const char *msg = mut ? "mut borrow initializer must be ^NAME" : "ref borrow initializer must be &NAME";
    int o, t, want = mut ? '^' : '&', call = 0;

    if (in && in->kind == E_UN && in->s[0] == want) {
        arg = in->a;
    } else if (in && in->kind == E_CALL && in->list.n >= 1 && in->list.v[0]->kind == E_UN &&
               in->list.v[0]->s[0] == want) {
        ev_expr(g, l, in, M_READ);
        arg = in->list.v[0]->a;
        call = 1;
    }
    if (!arg || arg->kind != E_ID) {
        gen_error(g, line, call ? "a borrow result must come from an owned argument" : msg);
        return;
    }
    o = find_sym(g, arg->s);
    if (o < 0 || (g->fn->syms[o].is_borrow && call)) {
        gen_error(g, line, call ? "a borrow result must come from an owned argument" : "unknown owner in borrow");
        return;
    }
    if (g->fn->syms[o].is_borrow) {
        gen_error(g, line, "borrowing a borrow is not supported");
        return;
    }
    t = decl ? new_sym(g, name, 1, o, mut, line) : find_sym(g, name);
    if (t >= 0) {
        Ev *ev = new_ev(g, EV_BORROW, line, t, M_READ);

        ev->owner = o;
        lpush(l, ev);
    }
}

static void access_ev(Gen *g, List *l, int sym, int mode, int line)
{
    Ev *ev;

    if (g->fn->syms[sym].is_borrow) note_use(g, sym, line);
    ev = new_ev(g, EV_ACCESS, line, sym, mode);
    ev->borrow = g->fn->syms[sym].is_borrow;
    lpush(l, ev);
}

static void free_ev(Gen *g, List *l, const Node *call)
{
    int t;

    if (call->list.n != 1 || call->list.v[0]->kind != E_ID) {
        gen_error(g, call->line, "free takes one owner name");
        return;
    }
    t = find_sym(g, call->list.v[0]->s);
    if (t < 0) return;
    if (g->fn->syms[t].is_borrow) {
        gen_error(g, call->line, "free requires an owner, not a borrow");
        return;
    }
    lpush(l, new_ev(g, EV_FREE, call->line, t, M_FREE));
}

/* Does the subtree name the owner s? */
static int mentions(const Node *n, const char *s)
{
    if (!n) return 0;
    if (n->kind == E_ID && strcmp(n->s, s) == 0) return 1;
    if (mentions(n->a, s) || mentions(n->b, s) || mentions(n->c, s)) return 1;
    for (int i = 0; i < n->list.n; i++)
        if (mentions(n->list.v[i], s)) return 1;
    return 0;
}

/* Does another argument of call (not i) name the owner s? */
static int other_arg_names(const Node *call, int i, const char *s)
{
    for (int k = 0; k < call->list.n; k++)
        if (k != i && mentions(call->list.v[k], s)) return 1;
    return 0;
}

/* A `&x` or `^x` argument i of a call, where another argument names the owner x (spec 7.5, 10.4):
 * the borrow must live until after the last argument, so it gets a hidden borrow symbol and its
 * EV_BORROW event is returned. NULL when no such borrow is needed: the ordinary access events are
 * then correct, because no other argument can conflict with it. */
static Ev *arg_borrow(Gen *g, const Node *call, int i)
{
    const Node *a = call->list.v[i];
    const Node *x = a->kind == E_UN ? a->a : NULL;
    char nm[256];
    int o, t;
    Ev *ev;

    if (a->kind != E_UN || (a->s[0] != '&' && a->s[0] != '^') || !x || x->kind != E_ID) return NULL;
    o = find_sym(g, x->s);
    if (o < 0 || g->fn->syms[o].is_borrow || !other_arg_names(call, i, x->s)) return NULL;
    snprintf(nm, sizeof nm, "%c%s", a->s[0], x->s);
    t = new_sym(g, arena_strndup(g->ar, nm, strlen(nm)), 1, o, a->s[0] == '^', a->line);
    if (t < 0) return NULL;
    g->fn->syms[t].hidden = 1;
    ev = new_ev(g, EV_BORROW, a->line, t, M_READ);
    ev->owner = o;
    return ev;
}

static void lsplice(List *l, const List *s)
{
    if (!s->head) return;
    if (l->tail) l->tail->next = s->head;
    else l->head = s->head;
    l->tail = s->tail;
}

static void ev_expr(Gen *g, List *l, const Node *e, int mode)
{
    if (!e) return;
    switch (e->kind) {
    case E_ID: {
        int t = find_sym(g, e->s);

        if (t >= 0) access_ev(g, l, t, mode, e->line);
        return;
    }
    case E_UN:
        ev_expr(g, l, e->a, e->s[0] == '^' ? M_WRITE : M_READ);
        return;
    case E_DOT:
        ev_expr(g, l, e->a, mode);
        if (field_sym(g, e) >= 0) access_ev(g, l, field_sym(g, e), mode, e->line);
        return;
    case E_INDEX:
        ev_expr(g, l, e->a, mode);
        ev_expr(g, l, e->b, M_READ);
        return;
    case E_SLIT:
        for (int i = 0; i < e->list.n; i++) move_or_read(g, l, e->list.v[i]->a);
        return;
    case E_CALL:
        if (e->a && e->a->kind == E_ID && strcmp(e->a->s, "free") == 0) {
            free_ev(g, l, e);
            return;
        }
        {
            List holds = {NULL, NULL};

            for (int i = 0; i < e->list.n; i++) {
                Ev *bev = arg_borrow(g, e, i);

                if (bev) {
                    lpush(l, bev);
                    note_use(g, bev->sym, e->line);
                    lpush(&holds, new_ev(g, EV_HOLD, e->line, bev->sym, M_READ));
                } else if (own_param(g, e, i)) {
                    move_or_read(g, l, e->list.v[i]);
                } else {
                    ev_expr(g, l, e->list.v[i], M_READ);
                }
            }
            lsplice(l, &holds);
        }
        return;
    default:
        ev_expr(g, l, e->a, M_READ);
        ev_expr(g, l, e->b, M_READ);
        ev_expr(g, l, e->c, M_READ);
        for (int i = 0; i < e->list.n; i++) ev_expr(g, l, e->list.v[i], M_READ);
        return;
    }
}

static int is_ctor(const Node *ty, const char *name)
{
    return ty && ty->kind == T_CTOR && strcmp(ty->s, name) == 0;
}

/* Is parameter i of the callee named by call an own(T) parameter (spec 10.2: a move)? */
static int own_param(const Gen *g, const Node *call, int i)
{
    if (!g->prog || !call->a || call->a->kind != E_ID) return 0;
    for (int k = 0; k < g->prog->list.n; k++) {
        const Node *fn = g->prog->list.v[k];
        if ((fn->kind == I_FN || fn->kind == I_EXTERN) && strcmp(fn->s, call->a->s) == 0)
            return i < fn->list.n && is_ctor(fn->list.v[i]->a, "own");
    }
    return 0;
}

/* An owner named as a value is moved (EV_MOVE); anything else is read. */
static void move_or_read(Gen *g, List *l, const Node *e)
{
    int t = e && e->kind == E_ID ? find_sym(g, e->s) : -1;
    int p = field_sym(g, e);

    if (t >= 0 && !g->fn->syms[t].is_borrow) {
        lpush(l, new_ev(g, EV_MOVE, e->line, t, M_MOVE));
        return;
    }
    /* A field is never moved out (spec 10.2, Q36): the checker rejects such a move, so here a
       field path is only read. */
    (void)p;
    ev_expr(g, l, e, M_READ);
}
/* spec 10.3, Q42: a value whose type contains own(T) is an owner: own(T), an array or a struct that
   holds one. Field types are resolved by the checker (Node.ty). */
static int move_only_ty(const Type *t, int depth)
{
    if (!t || depth > 16) return 0;
    if (t->k == TY_OWN) return 1;
    if (t->k == TY_ARRAY) return move_only_ty(t->elem, depth + 1);
    if (t->k == TY_STRUCT && t->decl) {
        for (int i = 0; i < t->decl->list.n; i++) {
            const Node *f = t->decl->list.v[i];

            if (f->kind == I_FIELD && f->a && move_only_ty(f->a->ty, depth + 1)) return 1;
        }
    }
    return 0;
}

/* The declared type of a binding is the checker's (set on S_DECL, spec 6.1), so an untyped
 * declaration is classified by what it is, not by its syntax (review R5-01). */
static void decl_stmt(Gen *g, List *l, const Node *s)
{
    const Type *t = s->ty;
    int o;

    if (!t || t->k == TY_ERR) {
        move_or_read(g, l, s->b);
        return;
    }
    if (t->k == TY_REF || t->k == TY_MUT) {
        borrow_init(g, l, s->s, s->line, s->b, t->k == TY_MUT, 1);
        return;
    }
    move_or_read(g, l, s->b);
    if (move_only_ty(t, 0)) {
        o = new_sym(g, s->s, 0, -1, 0, s->line);
        if (o >= 0) {
            lpush(l, new_ev(g, EV_OWN, s->line, o, 0));
            if (t->k == TY_OWN)
                own_fields(g, o, s->s, t->elem && t->elem->k == TY_STRUCT ? t->elem->decl : NULL, s->line, 0);
            else if (t->k == TY_STRUCT)
                own_fields(g, o, s->s, t->decl, s->line, 0);
        }
    }
}

/* Does the subtree name a tracked owner or borrow, or call free? Only such constructs are
 * outside the borrow subset; plain computation in a loop is not a borrow event. */
static int touches(const Gen *g, const Node *n)
{
    if (!n) return 0;
    if (n->kind == E_ID && find_sym(g, n->s) >= 0) return 1;
    if (n->kind == E_CALL && n->a && n->a->kind == E_ID && strcmp(n->a->s, "free") == 0) return 1;
    if (touches(g, n->a) || touches(g, n->b) || touches(g, n->c)) return 1;
    for (int i = 0; i < n->list.n; i++)
        if (touches(g, n->list.v[i])) return 1;
    return 0;
}

static void unsupported(Gen *g, const Node *s, const char *what)
{
    char msg[128];

    if (!touches(g, s)) return;
    snprintf(msg, sizeof msg, "%s is not in the M5 borrow subset", what);
    gen_error(g, s->line, msg);
}

static void ev_stmt(Gen *g, List *l, const Node *s)
{
    switch (s->kind) {
    case S_DECL:
        decl_stmt(g, l, s);
        return;
    case S_ASSIGN:
        if (s->s[0] == '=' && s->a->kind == E_ID) {
            int t = find_sym(g, s->a->s);

            if (t >= 0 && g->fn->syms[t].is_borrow) {
                borrow_init(g, l, s->a->s, s->line, s->b, g->fn->syms[t].is_mut, 0);
                return;
            }
            if (t >= 0 && !g->fn->syms[t].is_borrow) {
                /* reassigning an owner restores it (spec 10.2), and it is a write (spec 7.4): live
                   borrows of it conflict. Not an access: a moved or freed owner may be reassigned. */
                move_or_read(g, l, s->b);
                lpush(l, new_ev(g, EV_WRITE, s->line, t, M_WRITE));
                lpush(l, new_ev(g, EV_OWN, s->line, t, 0));
                return;
            }
        }
        if (s->s[0] == '=' && field_sym(g, s->a) >= 0) {
            /* assigning an own field restores it (spec 10.2); the owner must be live */
            move_or_read(g, l, s->b);
            access_ev(g, l, find_sym(g, root_name(s->a)), M_WRITE, s->line);
            lpush(l, new_ev(g, EV_OWN, s->line, field_sym(g, s->a), 0));
            return;
        }
        ev_expr(g, l, s->b, M_READ);
        if (s->s[0] != '=') ev_expr(g, l, s->a, M_READ);
        ev_expr(g, l, s->a, M_WRITE);
        return;
    case S_EXPR:
    case S_RETURN:
        ev_expr(g, l, s->a, M_READ);
        return;
    case S_UNSAFE:
        build_block(g, s->a, l);
        return;
    case S_BLOCK:
        build_block(g, s, l);
        return;
    case S_IF: {
        Ev *ev = new_ev(g, EV_IF, s->line, -1, 0);
        List lt = {NULL, NULL}, le = {NULL, NULL};

        ev_expr(g, l, s->a, M_READ);
        build_block(g, s->b, &lt);
        if (s->c) build_block(g, s->c, &le);
        ev->then_b = lt.head;
        ev->else_b = le.head;
        lpush(l, ev);
        return;
    }
    case S_WHILE:
        {
            Ev *ev = new_ev(g, EV_LOOP, s->line, -1, 0);
            List lc = {NULL, NULL}, lb = {NULL, NULL};

            ev_expr(g, &lc, s->a, M_READ);
            build_block(g, s->b, &lb);
            ev->cond_b = lc.head;
            ev->body_b = lb.head;
            lpush(l, ev);
        }
        return;
    case S_FOR:
        unsupported(g, s, "for");
        return;
    case S_BREAK:
    case S_CONTINUE:
        /* The event lists have no jump edges: a path that leaves a loop early would be analysed as if
           it ran the rest of the body, which can hide a use after free past the loop. With no
           owner or borrow in scope there is nothing to track, so the jump is not an event. */
        for (int i = 0; i < g->fn->nsyms; i++)
            if (!g->fn->syms[i].hidden) {
                gen_error(g, s->line, "break and continue are not in the M5 borrow subset "
                          "while an owner or borrow is in scope");
                break;
            }
        return;
    case S_MATCH: {
        Ev *ev = new_ev(g, EV_MATCH, s->line, -1, 0);
        int n = s->list.n;

        ev_expr(g, l, s->a, M_READ);
        ev->narms = n;
        ev->arms = arena_alloc(g->ar, sizeof(Ev *) * (size_t)(n > 0 ? n : 1));
        for (int k = 0; k < n; k++) {
            List la = {NULL, NULL};

            build_block(g, s->list.v[k]->a, &la);
            ev->arms[k] = la.head;
        }
        lpush(l, ev);
        return;
    }
        return;
    default:
        unsupported(g, s, "this statement");
        return;
    }
}

/* A block opens a scope: names declared in it are hidden after its closing brace. */
static void build_block(Gen *g, const Node *blk, List *l)
{
    int start = g->fn->nsyms;

    for (int i = 0; i < blk->list.n; i++) ev_stmt(g, l, blk->list.v[i]);
    for (int i = start; i < g->fn->nsyms; i++) g->fn->syms[i].hidden = 1;
}

/* ---------- pass A: backward liveness of borrows ---------- */

static uint64_t live_list(Ev *ev, uint64_t out)
{
    uint64_t after, t, e, h, nh;

    if (!ev) return out;
    after = live_list(ev->next, out);
    ev->live_out = after;
    switch (ev->kind) {
    case EV_IF:
        t = live_list(ev->then_b, after);
        e = live_list(ev->else_b, after);
        return t | e;
    case EV_MATCH: {
        uint64_t u = 0;

        for (int k = 0; k < ev->narms; k++)
            u |= live_list(ev->arms[k], after);
        return u;
    }
    case EV_LOOP:
        /* live at the head: the condition's uses, plus what the body needs on the back-edge
         * or what is needed after the loop; least fixed point. */
        h = 0;
        for (;;) {
            nh = live_list(ev->cond_b, live_list(ev->body_b, h) | after);
            if (nh == h) return h;
            h = nh;
        }
    case EV_BORROW:
        return after & ~BIT(ev->sym);
    case EV_ACCESS:
        return ev->borrow ? (after | BIT(ev->sym)) : after;
    case EV_HOLD:
        return after | BIT(ev->sym);
    default:
        return after;
    }
}

/* ---------- pass B: flow facts and obligations ---------- */

static void push_path(St *st, int line, int branch, int loop)
{
    if (st->plen < MAX_PATH) {
        st->path[st->plen].line = line;
        st->path[st->plen].branch = branch;
        st->path[st->plen].loop = loop;
        st->path[st->plen].arm = 0;
        st->plen++;
    }
}

/* A match arm on the path: the arm index, shown as `arm N`. */
static void push_arm(St *st, int line, int arm)
{
    push_path(st, line, arm, 0);
    if (st->plen > 0) st->path[st->plen - 1].arm = 1;
}

static BFact *mk_fact(Gen *g, const St *st, const Ev *ev, int mode, int excl, int via)
{
    BFact *f = arena_alloc(g->ar, sizeof *f);

    memset(f, 0, sizeof *f);
    f->fn = g->fn;
    f->line = ev->line;
    f->mode = mode;
    f->excl = excl;
    f->via = via;
    f->live_out = ev->live_out;
    f->avail = st->avail;
    f->freed = st->freed;
    f->moved = st->moved;
    memcpy(f->bset, st->bset, sizeof f->bset);
    f->plen = st->plen;
    memcpy(f->path, st->path, sizeof f->path);
    return f;
}

static void add_ob(Gen *g, const Ev *ev, PredKind k, int sym, const BFact *f)
{
    Oblig o;

    if (g->quiet) return;
    memset(&o, 0, sizeof o);
    o.point = oblig_point(g->e);
    o.pred.kind = k;
    if (k == P_OWNER_LIVE || k == P_NO_CONFLICT) o.pred.u.own.owner = sym;
    else o.pred.u.brw.borrow = sym;
    o.span.file = g->file;
    o.span.line = ev->line;
    o.origin = OR_BORROW;
    o.fact = f;
    oblig_add(g->e, &o);
}

/* An access of owner o: the freed-owner rule and the conflict rule. excl is the borrow used
 * to make the access (or -1); via is the same borrow, for the report (or -1). */
static void access_ob(Gen *g, const St *st, const Ev *ev, int owner, int mode, int excl, int via)
{
    const BFact *f = mk_fact(g, st, ev, mode, excl, via);

    add_ob(g, ev, P_OWNER_LIVE, owner, f);
    add_ob(g, ev, P_NO_CONFLICT, owner, f);
}

static void walk(Gen *g, Ev *ev, St *st);

static void st_join(St *d, const St *s)
{
    d->avail |= s->avail;
    d->freed |= s->freed;
    d->moved |= s->moved;
    for (int k = 0; k < MAX_SYM; k++) d->bset[k] |= s->bset[k];
}

static int st_eq(const St *a, const St *b)
{
    return a->avail == b->avail && a->freed == b->freed && a->moved == b->moved &&
           memcmp(a->bset, b->bset, sizeof a->bset) == 0;
}

/* The lowest owner a borrow may borrow on some path to the fact (its bset), or -1. */
static int bown(const BFact *f, int b)
{
    for (int o = 0; o < f->fn->nsyms; o++)
        if (f->bset[b] & BIT(o)) return o;
    return -1;
}

/* The loop head holds the join of the entry state and the back-edge state. The body is walked
 * with g->quiet set until the head stops changing (the state only grows, so this terminates);
 * the final walk at the fixed point generates the obligations of the condition and the body. */
static void walk_loop(Gen *g, Ev *ev, St *st)
{
    St head = *st, cur, back, nh;
    int saved = st->plen, quiet = g->quiet, k;

    g->quiet = 1;
    for (k = 1;; k++) {
        if (k > MAX_ITER) {
            fprintf(stderr, "%s:%d: internal error: loop did not reach a fixed point in %d iterations\n",
                    g->file, ev->line, MAX_ITER);
            g->nerr++;
            g->quiet = quiet;
            return;
        }
        cur = head;
        push_path(&cur, ev->line, k, 1);
        walk(g, ev->cond_b, &cur);
        back = cur;
        walk(g, ev->body_b, &back);
        nh = *st;
        st_join(&nh, &back);
        if (st_eq(&nh, &head)) break;
        head = nh;
    }
    g->quiet = quiet;
    cur = head;
    push_path(&cur, ev->line, k, 1);
    walk(g, ev->cond_b, &cur);
    back = cur;
    walk(g, ev->body_b, &back);
    *st = cur;
    st->plen = saved;
}

static void walk(Gen *g, Ev *ev, St *st)
{
    for (; ev; ev = ev->next) {
        BSym *s = ev->sym >= 0 ? &g->fn->syms[ev->sym] : NULL;

        switch (ev->kind) {
        case EV_OWN:
            st->avail |= BIT(ev->sym);
            st->freed &= ~BIT(ev->sym);
            st->moved &= ~BIT(ev->sym);
            for (int k = 0; k < g->fn->nsyms; k++)
                if (g->fn->syms[k].parent == ev->sym) {
                    st->freed &= ~BIT(k);
                    st->moved &= ~BIT(k);
                }
            break;
        case EV_BORROW:
            access_ob(g, st, ev, ev->owner, s->is_mut ? M_WRITE : M_READ, ev->sym, -1);
            st->avail |= BIT(ev->sym);
            st->bset[ev->sym] = BIT(ev->owner);
            memcpy(s->cpath, st->path, sizeof st->path);
            s->cplen = st->plen;
            break;
        case EV_HOLD:
            break;
        case EV_WRITE:
            add_ob(g, ev, P_NO_CONFLICT, ev->sym, mk_fact(g, st, ev, M_WRITE, -1, -1));
            break;
        case EV_ACCESS:
            if (!s->is_borrow) {
                access_ob(g, st, ev, ev->sym, ev->mode, -1, -1);
            } else if (ev->mode == M_WRITE && !s->is_mut) {
                add_ob(g, ev, P_SHARED_WRITE, ev->sym, mk_fact(g, st, ev, M_WRITE, -1, ev->sym));
            } else {
                add_ob(g, ev, P_BORROW_LIVE, ev->sym, mk_fact(g, st, ev, ev->mode, -1, ev->sym));
                for (int o = 0; o < g->fn->nsyms; o++)
                    if (st->bset[ev->sym] & BIT(o)) access_ob(g, st, ev, o, ev->mode, ev->sym, ev->sym);
            }
            break;
        case EV_FREE:
            access_ob(g, st, ev, ev->sym, M_FREE, -1, -1);
            if (!s->freed_line) s->freed_line = ev->line;
            st->freed |= BIT(ev->sym);
            for (int k = 0; k < g->fn->nsyms; k++)
                if (g->fn->syms[k].parent == ev->sym) {
                    st->freed |= BIT(k);
                    if (!g->fn->syms[k].freed_line) g->fn->syms[k].freed_line = ev->line;
                }
            break;
        case EV_MOVE:
            access_ob(g, st, ev, ev->sym, M_MOVE, -1, -1);
            if (!s->moved_line) s->moved_line = ev->line;
            st->moved |= BIT(ev->sym);
            break;
        case EV_IF: {
            int saved = st->plen;
            St a = *st, b = *st;

            push_path(&a, ev->line, 0, 0);
            push_path(&b, ev->line, 1, 0);
            walk(g, ev->then_b, &a);
            walk(g, ev->else_b, &b);
            *st = a;
            st_join(st, &b);
            st->plen = saved;
            break;
        }
        case EV_LOOP:
            walk_loop(g, ev, st);
            break;
        case EV_MATCH: {
            int saved = st->plen;
            St join = *st;
            int any = 0;

            for (int k = 0; k < ev->narms; k++) {
                St a = *st;

                push_arm(&a, ev->line, k);
                walk(g, ev->arms[k], &a);
                if (!any) {
                    join = a;
                    any = 1;
                } else {
                    st_join(&join, &a);
                }
            }
            if (any) *st = join;
            st->plen = saved;
            break;
        }
        }
    }
}

/* ---------- predicate procedures ---------- */

static void fmt_path(const PathEl *p, int n, char *out, size_t cap)
{
    size_t k = (size_t)snprintf(out, cap, "entry");

    for (int i = 0; i < n && k < cap; i++) {
        if (p[i].arm)
            k += (size_t)snprintf(out + k, cap - k, " -> match (line %d) arm %d", p[i].line, p[i].branch + 1);
        else if (p[i].loop)
            k += (size_t)snprintf(out + k, cap - k, " -> loop (line %d) iteration %d", p[i].line, p[i].branch);
        else
            k += (size_t)snprintf(out + k, cap - k, " -> if (line %d) took %s", p[i].line,
                                  p[i].branch ? "else" : "then");
    }
}

/* Names the loop that explains the fact: the outermost loop whose back-edge contributed (the
 * fixed point took more than one iteration), else the innermost loop on the path. */
static void loop_note(const PathEl *p, int n, Failure *f)
{
    char buf[160];
    int pick = -1;

    for (int i = 0; i < n; i++) {
        if (p[i].loop && p[i].branch > 1) {
            pick = i;
            break;
        }
    }
    for (int i = n - 1; pick < 0 && i >= 0; i--) {
        if (p[i].loop) pick = i;
    }
    if (pick < 0) return;
    if (p[pick].branch > 1)
        snprintf(buf, sizeof buf, "reached through the back-edge of the loop at line %d (fixed point at iteration %d)",
                 p[pick].line, p[pick].branch);
    else
        snprintf(buf, sizeof buf, "inside the loop at line %d (fixed point at iteration 1)", p[pick].line);
    fail_add(f, "loop", buf);
}

static void uses_after(const BSym *b, int line, char *out, size_t cap)
{
    size_t k = (size_t)snprintf(out, cap, "'%s' is used again at line", b->name);
    int any = 0;

    for (int i = 0; i < b->nuses; i++) {
        if (b->uses[i] >= line && k < cap) {
            k += (size_t)snprintf(out + k, cap - k, "%s %d", any ? "," : "", b->uses[i]);
            any = 1;
        }
    }
    if (!any) snprintf(out, cap, "'%s' is used again later, on a path through the loop back-edge", b->name);
}

/* OWNER_LIVE(o, p): the owner is not freed on any path to p (E002). */
static int ol_discharge(void *cx, Oblig *o)
{
    const BFact *f = o->fact;

    (void)cx;
    return !((f->freed | f->moved) & BIT(o->pred.u.own.owner));
}

static void ol_report(void *cx, const Oblig *o, Failure *f)
{
    const BFact *fa = o->fact;
    const BSym *os = &fa->fn->syms[o->pred.u.own.owner];
    char buf[1200], path[1024];
    int moved = (fa->moved & BIT(o->pred.u.own.owner)) != 0;

    (void)cx;
    snprintf(f->code, sizeof f->code, "E002");
    if (fa->mode == M_FREE && !moved)
        snprintf(f->title, sizeof f->title, "double free of '%s'", os->name);
    else
        snprintf(f->title, sizeof f->title, "cannot use '%s'%s after it was %s", os->name,
                 fa->via >= 0 ? " through a borrow" : "", moved ? "moved" : "freed");
    snprintf(f->obligation, sizeof f->obligation, "OWNER_LIVE(%s, p%d)", os->name, o->point);
    snprintf(buf, sizeof buf, "'%s' defined at line %d, %s at line %d", os->name, os->line,
             moved ? "moved" : "freed", moved ? os->moved_line : os->freed_line);
    fail_add(f, "allocation", buf);
    if (fa->via >= 0) {
        const BSym *bs = &fa->fn->syms[fa->via];

        snprintf(buf, sizeof buf, "'%s' created at line %d", bs->name, bs->line);
        fail_add(f, "borrow", buf);
    }
    fmt_path(fa->path, fa->plen, path, sizeof path);
    snprintf(buf, sizeof buf, "%s -> line %d", path, fa->line);
    fail_add(f, "path to use", buf);
    loop_note(fa->path, fa->plen, f);
}

/* BORROW_LIVE(b, p): the borrow was created on some path to p. With block scoping this always
 * holds in the Stage 1 subset; it is discharged like any other predicate. */
static int bl_discharge(void *cx, Oblig *o)
{
    const BFact *f = o->fact;

    (void)cx;
    return (f->avail & BIT(o->pred.u.brw.borrow)) != 0;
}

static void bl_report(void *cx, const Oblig *o, Failure *f)
{
    const BFact *fa = o->fact;

    (void)cx;
    snprintf(f->code, sizeof f->code, "E002");
    snprintf(f->title, sizeof f->title, "borrow '%s' is used before it is created on this path",
             fa->fn->syms[o->pred.u.brw.borrow].name);
    snprintf(f->obligation, sizeof f->obligation, "BORROW_LIVE(%s, p%d)",
             fa->fn->syms[o->pred.u.brw.borrow].name, o->point);
}

/* NO_CONFLICT(o, p): no borrow of o, other than the one used for the access, is live at p
 * and conflicts with the access. A shared borrow conflicts with write and free; an exclusive
 * borrow conflicts with read, write and free. A freed owner has no conflict: E002 reports it. */
static int nc_discharge(void *cx, Oblig *o)
{
    const BFact *f = o->fact;
    int ow = o->pred.u.own.owner;

    (void)cx;
    if ((f->freed | f->moved) & BIT(ow)) return 1;
    for (int b = 0; b < f->fn->nsyms; b++) {
        const BSym *s = &f->fn->syms[b];

        if (!s->is_borrow || b == f->excl) continue;
        if (!(f->bset[b] & BIT(ow))) continue;
        if (!(f->avail & BIT(b)) || !(f->live_out & BIT(b))) continue;
        if (f->mode == M_READ && !s->is_mut) continue;
        o->wit = b;
        return 0;
    }
    return 1;
}

static void nc_report(void *cx, const Oblig *o, Failure *f)
{
    const BFact *fa = o->fact;
    const BSym *os = &fa->fn->syms[o->pred.u.own.owner];
    const BSym *bs = &fa->fn->syms[o->wit];
    const char *act = fa->mode == M_FREE ? "free" : fa->mode == M_MOVE ? "move" : fa->mode == M_WRITE ? "write to" : "read";
    char buf[1200], path[1024], bpath[1024];

    (void)cx;
    snprintf(f->code, sizeof f->code, "E001");
    snprintf(f->title, sizeof f->title, "cannot %s '%s' while %s borrow '%s' is still live", act, os->name,
             bs->is_mut ? "exclusive" : "shared", bs->name);
    snprintf(f->obligation, sizeof f->obligation, "NO_CONFLICT(%s, p%d)", os->name, o->point);
    snprintf(buf, sizeof buf, "'%s' defined at line %d", os->name, os->line);
    fail_add(f, "allocation", buf);
    snprintf(buf, sizeof buf, "'%s' (%s) created at line %d", bs->name, bs->is_mut ? "exclusive" : "shared",
             bs->line);
    fail_add(f, "borrow", buf);
    uses_after(bs, fa->line, buf, sizeof buf);
    fail_add(f, "live", buf);
    snprintf(buf, sizeof buf, "line %d", fa->line);
    fail_add(f, "conflict", buf);
    fmt_path(fa->path, fa->plen, path, sizeof path);
    snprintf(buf, sizeof buf, "%s -> line %d", path, fa->line);
    fail_add(f, "path to conflict", buf);
    fmt_path(bs->cpath, bs->cplen, bpath, sizeof bpath);
    snprintf(buf, sizeof buf, "%s -> line %d", bpath, bs->line);
    fail_add(f, "path to borrow", buf);
    loop_note(fa->path, fa->plen, f);
}

/* SHARED_WRITE(b, p): a write through b is allowed only if b is exclusive (E003). */
static int sw_discharge(void *cx, Oblig *o)
{
    const BFact *f = o->fact;

    (void)cx;
    return f->fn->syms[o->pred.u.brw.borrow].is_mut;
}

static void sw_report(void *cx, const Oblig *o, Failure *f)
{
    const BFact *fa = o->fact;
    const BSym *bs = &fa->fn->syms[o->pred.u.brw.borrow];
    int ow = bown(fa, o->pred.u.brw.borrow);
    const BSym *os = &fa->fn->syms[ow >= 0 ? ow : bs->owner];
    char buf[1200], path[1024];

    (void)cx;
    snprintf(f->code, sizeof f->code, "E003");
    snprintf(f->title, sizeof f->title, "cannot write through shared borrow '%s'", bs->name);
    snprintf(f->obligation, sizeof f->obligation, "SHARED_WRITE(%s, p%d)", bs->name, o->point);
    snprintf(buf, sizeof buf, "'%s' defined at line %d", os->name, os->line);
    fail_add(f, "allocation", buf);
    snprintf(buf, sizeof buf, "'%s' (shared) created at line %d", bs->name, bs->line);
    fail_add(f, "borrow", buf);
    fmt_path(fa->path, fa->plen, path, sizeof path);
    snprintf(buf, sizeof buf, "%s -> line %d", path, fa->line);
    fail_add(f, "path to write", buf);
    loop_note(fa->path, fa->plen, f);
}

void borrow_register(Engine *e)
{
    static const PredOps ops[] = {
        {"OWNER_LIVE", NULL, ol_discharge, ol_report},
        {"BORROW_LIVE", NULL, bl_discharge, bl_report},
        {"NO_CONFLICT", NULL, nc_discharge, nc_report},
        {"SHARED_WRITE", NULL, sw_discharge, sw_report},
    };

    oblig_set_ops(e, P_OWNER_LIVE, &ops[0]);
    oblig_set_ops(e, P_BORROW_LIVE, &ops[1]);
    oblig_set_ops(e, P_NO_CONFLICT, &ops[2]);
    oblig_set_ops(e, P_SHARED_WRITE, &ops[3]);
}

/* ---------- entry ---------- */

int borrow_gen(Engine *e, Arena *ar, const Node *prog, const Node *fn, const char *file)
{
    Gen g;
    List top = {NULL, NULL};
    St st;

    memset(&g, 0, sizeof g);
    g.ar = ar;
    g.e = e;
    g.file = file;
    g.prog = prog;
    g.fn = arena_alloc(ar, sizeof *g.fn);
    memset(g.fn, 0, sizeof *g.fn);
    g.fn->name = fn->s;
    for (int i = 0; i < fn->list.n; i++) {
        const Node *pa = fn->list.v[i];
        int t;

        if (is_ctor(pa->a, "own")) {
            t = new_sym(&g, pa->s, 0, -1, 0, pa->line);
            if (t >= 0) {
                lpush(&top, new_ev(&g, EV_OWN, pa->line, t, 0));
                own_fields(&g, t, pa->s, pa->a->a && pa->a->a->kind == T_NAME
                           ? find_decl(&g, I_STRUCT, pa->a->a->s) : NULL, pa->line, 0);
            }
        }
    }
    if (fn->b) build_block(&g, fn->b, &top);
    live_list(top.head, 0);
    memset(&st, 0, sizeof st);
    walk(&g, top.head, &st);
    return g.nerr;
}
