/* M4b B11: the `@sats` interface section (Requirement 27).

   One registration with M2's section registry (`iface_register_kind`,
   decisions R3-6/R4-3) gives the writer and the reader below.  The records
   are the satisfactions of the unit being written, in satisfaction-table
   order, one canonical one-line record each:

     (@sats
       (sat "PartialEq" (args "Point") (bind eq eq) (law refl proof)
            (clause eq requires proof) unsafe)
     )

   Only the parts that exist are written: `(args ...)` when the tuple is
   non-empty, one `(bind FN OP)` per bound operation, one `(law NAME MODE)`
   per law, one `(clause OP requires|ensures MODE)` per contract, and the
   trailing atom `unsafe` when the satisfaction is `unsafe`.  A unit with no
   satisfactions writes nothing at all, so every existing `.crafti` keeps its
   exact bytes.

   Reading follows the same trick as `@inline`: the registry calls the reader
   while `sci_read` runs, with `Module == NULL`, so the reader can only
   validate the section and queue its records on `Sema` (`Sema.iface_sats`).
   `modules_import` calls `iface_sats_attach` immediately after the load, and
   that turns the queued records into table entries with `imported = true`.
   A later read starts with an empty queue, so a load that is never attached
   (a staleness probe) cannot leak into the next import.

   Coherence order: imported satisfactions are added with `sattab_add`, not
   `coh_add`.  `coh_add` is the per-unit check of Requirement 8 and includes
   placement (E507/E506) and the compiler-provided-name rule for a source
   `satisfy`; re-running those diagnostics when another unit imports an
   already-checked satisfaction would report it twice.  The ordering H.2
   needs is positional, not part of `coh_add`: imports attach before the
   importing unit's own satisfactions are collected and checked, so the
   unit's `coh_add` sees every imported entry, and B18's link check
   (`coh_check_all`) covers imported against imported.

   TODO(B18): `Sat.binds`, `Sat.laws` and `Sat.clauses` name declarations by
   spelling here; attaching them needs the declaration lookup of the collect
   pass (`collect_sat.c`), and a non-parameter, non-primitive argument type
   (an ADT such as `Point` or `Vec(i32)`) needs the name resolution that pass
   provides.  Such a record is parsed and kept queued; `iface_sats_attach`
   skips it (never invents a type) until B18 finishes the construction. */

#include "sema/iface_sats.h"

#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "intern.h"
#include "strbuf.h"

#include "sema/generics.h"
#include "sema/interface.h"
#include "sema/reqs.h"
#include "sema/sci_doc.h"
#include "sema/sci_sections.h"
#include "sema/sexp.h"
#include "sema/types.h"

/* ---- the queued record ---- */

typedef struct SatsRec {
    const char *req;
    const char **arg; uint32_t narg;
    const char **bfn, **bop; uint32_t nbind;
    const char **lname; uint8_t *lmode; uint32_t nlaw;
    const char **cop; bool *cens; uint8_t *cmode; uint32_t nclause;
    uint32_t may_dangle; bool has_may_dangle;
    bool is_unsafe, done;
    struct SatsRec *next;
} SatsRec;

typedef struct SatsQueue { SatsRec *head, *tail; uint32_t n; } SatsQueue;

static SatsQueue *queue_of(Sema *s) {
    SatsQueue *q = s->iface_sats;

    if (!q) {
        q = arena_alloc(s->arena, sizeof *q);
        memset(q, 0, sizeof *q);
        s->iface_sats = q;
    }
    return q;
}

static const char *dupstr(Sema *s, const char *p) {
    return p ? arena_strndup(s->arena, p, strlen(p)) : NULL;
}

static const char *sym_name(const GenCtx *g, Sema *s, Sym sym) {
    const Interner *in = g && g->in ? g->in : (s ? s->in : NULL);
    const char *p;

    if (!in || !sym)
        return NULL;
    p = intern_str(in, sym, NULL);
    return p && *p ? p : NULL;
}

static const char *mode_name(LawMode m) {
    switch (m) {
    case LM_PROOF: return "proof";
    case LM_TEST: return "test";
    case LM_ASSUME: return "assume";
    case LM_CHECK: return "check";
    }
    return "proof";
}

static int mode_of(const char *w) {
    if (!w)
        return -1;
    if (strcmp(w, "proof") == 0) return LM_PROOF;
    if (strcmp(w, "test") == 0) return LM_TEST;
    if (strcmp(w, "assume") == 0) return LM_ASSUME;
    if (strcmp(w, "check") == 0) return LM_CHECK;
    return -1;
}

/* ---- writer ---- */

typedef struct Nodes { Arena *a; SexpNode **v; size_t n, cap; } Nodes;

static void nodes_init(Nodes *b, Arena *a) {
    b->a = a;
    b->v = NULL;
    b->n = 0;
    b->cap = 0;
}

static void nodes_push(Nodes *b, SexpNode *x) {
    if (b->n == b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 8;
        SexpNode **v = arena_alloc(b->a, cap * sizeof *v);

        if (b->n)
            memcpy(v, b->v, b->n * sizeof *v);
        b->v = v;
        b->cap = cap;
    }
    b->v[b->n++] = x;
}

static SexpNode *nodes_done(Nodes *b) {
    return sexp_make_list(b->a, b->v, b->n);
}

static SexpNode *sym_atom(Arena *a, const char *s) {
    return sexp_make_atom(a, s ? s : "?");
}

static SexpNode *str_node(Arena *a, const char *s) {
    s = s ? s : "";
    return sexp_make_string(a, s, strlen(s));
}

static SexpNode *list2(Arena *a, const char *tag, SexpNode *x, SexpNode *y) {
    SexpNode *k[3];

    k[0] = sexp_make_atom(a, tag);
    k[1] = x;
    k[2] = y;
    return sexp_make_list(a, k, 3);
}

/* The spelled argument tuple, or false when any argument cannot be printed
   (no TyCtx, an error variable, a truncation): the caller skips the Sat
   rather than inventing text. */
static bool arg_spell(const GenCtx *g, const Type *t, char *buf, size_t n) {
    size_t len;

    if (!g || !g->tc || !t)
        return false;
    len = ty_str_buf(g->tc, t, buf, n);
    if (len == 0 || len >= n || buf[0] == '?')
        return false;
    if (strcmp(buf, "err") == 0 || strcmp(buf, "_") == 0)
        return false;
    return true;
}

/* One `sat` record for `sat`, or NULL when its requirement or argument tuple
   cannot be printed. */
static SexpNode *sat_rec(const GenCtx *g, Sema *s, Arena *a, const Sat *sat, const HirUnit *u) {
    const Req *req;
    const char *rn;
    Nodes top, ar;
    char buf[128];
    uint32_t i;
    SexpNode *n;

    if (!sat || (sat->unit && sat->unit != (Unit)u))
        return NULL;
    req = req_get(g, sat->req);
    if (!req || !(rn = sym_name(g, s, req->name)))
        return NULL;
    for (i = 0; i < sat->nargs; i++)
        if (!sat->args || !arg_spell(g, sat->args[i], buf, sizeof buf))
            return NULL;

    nodes_init(&top, a);
    nodes_push(&top, sexp_make_atom(a, "sat"));
    nodes_push(&top, str_node(a, rn));

    if (sat->nargs) {
        nodes_init(&ar, a);
        nodes_push(&ar, sexp_make_atom(a, "args"));
        for (i = 0; i < sat->nargs; i++) {
            (void)arg_spell(g, sat->args[i], buf, sizeof buf);
            nodes_push(&ar, str_node(a, buf));
        }
        nodes_push(&top, nodes_done(&ar));
    }
    if (sat->may_dangle) {
        char mb[16];
        SexpNode *k[2];

        snprintf(mb, sizeof mb, "%u", (unsigned)sat->may_dangle);
        k[0] = sexp_make_atom(a, "may-dangle");
        k[1] = sexp_make_atom(a, mb);
        nodes_push(&top, sexp_make_list(a, k, 2));
    }
    for (i = 0; i < sat->nbinds; i++) {
        const SatBind *b = &sat->binds[i];
        const char *fn = NULL, *op = NULL;

        if (b->op < req->nops)
            op = sym_name(g, s, req->ops[b->op].name);
        if (g->host.decl_name && b->fn)
            fn = sym_name(g, s, g->host.decl_name(g->host.ud, b->fn));
        if (fn && op)
            nodes_push(&top, list2(a, "bind", sym_atom(a, fn), sym_atom(a, op)));
    }
    for (i = 0; i < sat->nlaws; i++) {
        const SatLaw *l = &sat->laws[i];
        const char *ln = l->law < req->nlaws ? sym_name(g, s, req->laws[l->law].name) : NULL;

        if (ln)
            nodes_push(&top, list2(a, "law", sym_atom(a, ln), sexp_make_atom(a, mode_name(l->mode))));
    }
    for (i = 0; i < sat->nclauses; i++) {
        const SatClause *c = &sat->clauses[i];
        const char *op = c->op < req->nops ? sym_name(g, s, req->ops[c->op].name) : NULL;
        SexpNode *k[4];

        if (!op)
            continue;
        k[0] = sexp_make_atom(a, "clause");
        k[1] = sym_atom(a, op);
        k[2] = sexp_make_atom(a, c->ensures ? "ensures" : "requires");
        k[3] = sexp_make_atom(a, mode_name(c->mode));
        nodes_push(&top, sexp_make_list(a, k, 4));
    }
    if (sat->is_unsafe)
        nodes_push(&top, sexp_make_atom(a, "unsafe"));
    n = nodes_done(&top);
    return n;
}

static int sats_write(Sema *s, const HirUnit *u, Sb *out) {
    GenCtx *g;
    Arena *a;
    Nodes sec;
    uint32_t i, n;
    SexpNode *form;

    if (!s || !u || !out)
        return 1;
    g = gen_ctx(s);
    if (!g || sattab_count(g) == 0)
        return 0;
    a = arena_new();
    nodes_init(&sec, a);
    nodes_push(&sec, sexp_make_atom(a, "@" SCI_SECTION_SATS));
    n = sattab_count(g);
    for (i = 1; i <= n; i++) {
        SexpNode *r = sat_rec(g, s, a, sat_get(g, i), u);

        if (r)
            nodes_push(&sec, r);
    }
    if (sec.n > 1) {
        form = nodes_done(&sec);
        sexp_write(out, form);
        sb_putc(out, '\n');
    }
    arena_free(a);
    return 0;
}

/* ---- reader ---- */

static const char *text_of(const SexpNode *n) {
    if (!n || (n->kind != SEXP_ATOM && n->kind != SEXP_STRING))
        return NULL;
    return n->text;
}

static bool is_list_tagged(const SexpNode *n, const char *tag) {
    return n && n->kind == SEXP_LIST && sexp_is_atom(sexp_head(n), tag);
}

/* Parse one `(sat ...)` record into the arena of `s`; NULL when malformed. */
static SatsRec *parse_rec(Sema *s, const SexpNode *node) {
    SatsRec *r = arena_alloc(s->arena, sizeof *r);
    const SexpNode *k;
    uint32_t nb = 0, nl = 0, nc = 0;
    bool seen_args = false;

    memset(r, 0, sizeof *r);
    if (!is_list_tagged(node, "sat"))
        return NULL;
    r->req = dupstr(s, text_of(sexp_child(node, 1)));
    if (!r->req)
        return NULL;
    for (k = sexp_child(node, 2); k; k = k->next) {
        if (k->kind == SEXP_ATOM && sexp_is_atom(k, "unsafe"))
            r->is_unsafe = true;
        else if (is_list_tagged(k, "may-dangle")) {
            uint64_t v = 0;

            if (r->has_may_dangle || sexp_child(k, 2) ||
                !sexp_u64(sexp_child(k, 1), &v) || v > 0xffffffffu)
                return NULL;
            r->may_dangle = (uint32_t)v;
            r->has_may_dangle = true;
        }
        else if (is_list_tagged(k, "args")) {
            const SexpNode *c;
            uint32_t n = 0, i = 0;

            if (seen_args)
                return NULL;
            seen_args = true;
            for (c = sexp_child(k, 1); c; c = c->next)
                n++;
            if (n == 0)
                return NULL;
            r->arg = arena_alloc(s->arena, n * sizeof *r->arg);
            for (c = sexp_child(k, 1); c; c = c->next) {
                const char *t = text_of(c);

                if (!t || !*t)
                    return NULL;
                r->arg[i++] = dupstr(s, t);
            }
            r->narg = n;
        } else if (is_list_tagged(k, "bind")) {
            if (!text_of(sexp_child(k, 1)) || !text_of(sexp_child(k, 2)) || sexp_child(k, 3))
                return NULL;
            nb++;
        } else if (is_list_tagged(k, "law")) {
            if (!text_of(sexp_child(k, 1)) || mode_of(text_of(sexp_child(k, 2))) < 0
                || sexp_child(k, 3))
                return NULL;
            nl++;
        } else if (is_list_tagged(k, "clause")) {
            const char *dir = text_of(sexp_child(k, 2));

            if (!text_of(sexp_child(k, 1)) || !dir || mode_of(text_of(sexp_child(k, 3))) < 0
                || sexp_child(k, 4))
                return NULL;
            if (strcmp(dir, "requires") != 0 && strcmp(dir, "ensures") != 0)
                return NULL;
            nc++;
        } else {
            return NULL;
        }
    }
    if (nb) {
        uint32_t i = 0;

        r->bfn = arena_alloc(s->arena, nb * sizeof *r->bfn);
        r->bop = arena_alloc(s->arena, nb * sizeof *r->bop);
        for (k = sexp_child(node, 2); k; k = k->next)
            if (is_list_tagged(k, "bind")) {
                r->bfn[i] = dupstr(s, text_of(sexp_child(k, 1)));
                r->bop[i] = dupstr(s, text_of(sexp_child(k, 2)));
                i++;
            }
        r->nbind = nb;
    }
    if (nl) {
        uint32_t i = 0;

        r->lname = arena_alloc(s->arena, nl * sizeof *r->lname);
        r->lmode = arena_alloc(s->arena, nl * sizeof *r->lmode);
        for (k = sexp_child(node, 2); k; k = k->next)
            if (is_list_tagged(k, "law")) {
                r->lname[i] = dupstr(s, text_of(sexp_child(k, 1)));
                r->lmode[i] = (uint8_t)mode_of(text_of(sexp_child(k, 2)));
                i++;
            }
        r->nlaw = nl;
    }
    if (nc) {
        uint32_t i = 0;

        r->cop = arena_alloc(s->arena, nc * sizeof *r->cop);
        r->cens = arena_alloc(s->arena, nc * sizeof *r->cens);
        r->cmode = arena_alloc(s->arena, nc * sizeof *r->cmode);
        for (k = sexp_child(node, 2); k; k = k->next)
            if (is_list_tagged(k, "clause")) {
                r->cop[i] = dupstr(s, text_of(sexp_child(k, 1)));
                r->cens[i] = strcmp(text_of(sexp_child(k, 2)), "ensures") == 0;
                r->cmode[i] = (uint8_t)mode_of(text_of(sexp_child(k, 3)));
                i++;
            }
        r->nclause = nc;
    }
    return r;
}

static int sats_read(Sema *s, Module *m, const SexpNode *section) {
    const SexpNode *k;
    SatsQueue *q;
    SatsRec *head = NULL, *tail = NULL;

    (void)m;                                     /* queued; attach supplies the module */
    if (!s || !is_list_tagged(section, "@" SCI_SECTION_SATS))
        return 1;
    for (k = sexp_child(section, 1); k; k = k->next) {
        SatsRec *r = parse_rec(s, k);

        if (!r) {
            sema_diag(s, SEV_ERROR, 114, (Pos){0}, 0, "malformed @sats record");
            return 1;
        }
        if (tail)
            tail->next = r;
        else
            head = r;
        tail = r;
    }
    q = queue_of(s);
    /* A new interface load replaces what an earlier load left queued: attach
       runs right after the load, so anything still here was a probe. */
    q->head = head;
    q->tail = tail;
    q->n = 0;
    for (k = sexp_child(section, 1); k; k = k->next)
        q->n++;
    return 0;
}

int iface_sats_register(void) {
    if (iface_kind_find(SCI_SECTION_SATS))
        return 0;
    return iface_register_kind("@" SCI_SECTION_SATS, sats_write, sats_read) == 0 ? 0 : -1;
}

/* ---- attach ---- */

static ReqId req_lookup(GenCtx *g, Sema *s, const char *name) {
    uint32_t i, n = req_count(g);

    for (i = 1; i <= n; i++) {
        const Req *r = req_get(g, i);
        const char *nm;

        if (!r)
            continue;
        nm = sym_name(g, s, r->name);
        if (nm && strcmp(nm, name) == 0)
            return i;
    }
    return 0;
}

/* Rebuild one argument type from its written spelling.  Only what the record
   carries unambiguously is rebuilt: a requirement parameter and a primitive.
   TODO(B18): resolve a named ADT through the module's exports (the collect
   pass that knows the declaration class), and compound spellings with it. */
static const Type *rebuild_arg(GenCtx *g, Sema *s, const Req *req, const char *sp) {
    PrimKind pk;
    size_t n;
    uint32_t k;

    if (!g->tc || !sp || !*sp)
        return NULL;
    n = strlen(sp);
    if (prim_by_name(sp, n, &pk))
        return ty_prim(g->tc, pk);
    if (req) {
        for (k = 0; k < req->gen.nparams; k++) {
            const char *nm = sym_name(g, s, req->gen.params[k].name);

            if (nm && strlen(nm) == n && memcmp(nm, sp, n) == 0)
                return ty_param(g->tc, req->def, k);
        }
    }
    return NULL;
}

uint32_t iface_sats_attach(Sema *s, Module *m) {
    SatsQueue *q;
    SatsRec *r;
    GenCtx *g;
    uint32_t added = 0;

    if (!s || !m)
        return 0;
    q = s->iface_sats;
    if (!q || !q->head)
        return 0;
    g = gen_ctx(s);
    if (!g)
        return 0;
    for (r = q->head; r; r = r->next) {
        ReqId id;
        const Req *req;
        const Type **args = NULL;
        Sat sat;
        uint32_t i;

        if (r->done)
            continue;                            /* idempotent across repeated attach */
        if (!r->req || (id = req_lookup(g, s, r->req)) == 0)
            continue;                            /* requirement not collected yet */
        req = req_get(g, id);
        if (r->narg) {
            if (!g->tc || !g->ar)
                continue;
            args = arena_alloc(g->ar, r->narg * sizeof *args);
            for (i = 0; i < r->narg; i++) {
                args[i] = rebuild_arg(g, s, req, r->arg[i]);
                if (!args[i])
                    break;
            }
            if (i != r->narg)
                continue;                        /* TODO(B18): see rebuild_arg */
        }
        memset(&sat, 0, sizeof sat);
        sat.req = id;
        sat.unit = (Unit)m->unit;
        sat.args = args;
        sat.nargs = r->narg;
        sat.is_unsafe = r->is_unsafe;
        sat.may_dangle = r->may_dangle;
        sat.imported = true;
        /* sattab_add, not coh_add: the file header records the coherence
           ordering this relies on (imports first, the unit's own coh_add
           after, and B18's coh_check_all for imported-against-imported). */
        sat.id = sattab_add(g, &sat);
        r->done = true;
        added++;
    }
    return added;
}
