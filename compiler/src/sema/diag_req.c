#include <string.h>

#include "sema/reqs.h"

#include "base/codes.h"
#include "strbuf.h"

/* generics A14: the diagnostics of the protocol tables.

   E505 has three shapes (rules.md H.4 step 3, H.7): no implementation, a
   candidate whose `where` clause failed (naming the failing clause and the
   candidate), and a cycle (naming the chain). Every form names the
   protocol and its type arguments, and the caller's `why` becomes a note so
   generics can say "required by the where clause of max" and "in the call at...".

   E506 names both implementations and the unified argument tuple; E507 names the
   two legal places. GenHost.unit_name spells a unit ("std/vec", "user.craft");
   when it is absent the place is described by the declaration that defines it
   ("the unit that declares the protocol `Ord`"), which is what a reader
   needs and what GenHost can always supply. */

/* " in unit `std/vec`", or "" when the host has no name for it. */
static const char *fmt_in_unit(GenCtx *g, Unit u) {
    Sb b;
    Sym s;
    const char *out;

    if (!u || !g->host.unit_name)
        return "";
    s = g->host.unit_name(g->host.ud, u);
    if (!s)
        return "";
    sb_init(&b);
    sb_puts(&b, " in unit `");
    sb_puts(&b, tyctx_sym_str(g->tc, s));
    sb_puts(&b, "`");
    out = arena_strndup(g->ar, sb_str(&b), sb_len(&b));
    sb_free(&b);
    return out;
}

static const char *fmt_type(GenCtx *g, const Type *t, Sb *b) {
    char buf[256];

    if (!t) {
        sb_puts(b, "?");
        return sb_str(b);
    }
    ty_str_buf(g->tc, t, buf, sizeof buf);
    sb_puts(b, buf);
    return sb_str(b);
}

static const char *fmt_args(GenCtx *g, const Type *const *args, uint32_t n) {
    Sb b;
    uint32_t i;
    const char *out;

    sb_init(&b);
    for (i = 0; i < n; i++) {
        if (i)
            sb_puts(&b, ", ");
        fmt_type(g, args[i], &b);
    }
    out = arena_strndup(g->ar, sb_str(&b), sb_len(&b));
    sb_free(&b);
    return out;
}

static const char *fmt_req(GenCtx *g, ReqId id, const Type *const *args, uint32_t n) {
    const Req *r = req_get(g, id);
    Sb b;
    const char *name = r ? tyctx_sym_str(g->tc, r->name) : "?";

    sb_init(&b);
    if (!r)
        sb_printf(&b, "<unbound protocol #%u>", id);
    else
        sb_printf(&b, "%s(%s)", name, fmt_args(g, args, n));
    {
        char *out = arena_strndup(g->ar, sb_str(&b), sb_len(&b));

        sb_free(&b);
        return out;
    }
}

char *gen_fmt_pred(GenCtx *g, const Pred *p) {
    if (!p)
        return arena_strndup(g->ar, "?", 1);
    return (char *)fmt_req(g, p->req, p->args, p->nargs);
}

static const char *fmt_sat(GenCtx *g, const Sat *s) {
    return fmt_req(g, s ? s->req : 0, s ? s->args : NULL, s ? s->nargs : 0);
}

uint32_t diag_unsat(GenCtx *g, Pos at, const Resolution *res, ReqId r,
                    const Type *const *args, uint32_t n, const char *why) {
    const char *what = fmt_req(g, r, args, n);
    DiagId id;
    uint32_t i;

    if (!g->dg || !res)
        return 0;

    switch (res->kind) {
    case RES_FOUND:
    case RES_ASSUMED:
    case RES_BUILTIN:
        return 0;

    case RES_NONE:
        id = diag_add(g->dg, SEV_ERROR, E_505, at, "no implementation of %s", what);
        if (why && *why)
            diag_note(g->dg, id, at, "%s", why);
        return 1;

    case RES_WHERE_FAILED: {
        const char *clause = gen_fmt_pred(g, &res->failed);

        id = diag_add(g->dg, SEV_ERROR, E_505, at, "no implementation of %s", what);
        diag_note(g->dg, id, res->failed.at, "the `where` clause `%s` is not implemented",
                  clause);
        if (res->sat)
            diag_note(g->dg, id, res->sat->at, "the candidate implementation of %s",
                      fmt_sat(g, res->sat));
        if (why && *why)
            diag_note(g->dg, id, at, "%s", why);
        return 1;
    }

    case RES_CYCLE:
        id = diag_add(g->dg, SEV_ERROR, E_505, at,
                      "no implementation of %s: the resolution is cyclic", what);
        for (i = 0; i < res->nchain; i++)
            diag_note(g->dg, id, res->chain[i].at, "requires %s",
                      gen_fmt_pred(g, &res->chain[i]));
        diag_note(g->dg, id, res->failed.at, "reaches %s again", gen_fmt_pred(g, &res->failed));
        if (why && *why)
            diag_note(g->dg, id, at, "%s", why);
        return 1;

    case RES_STUCK:
        id = diag_add(g->dg, SEV_ERROR, E_505, at,
                      "cannot resolve %s: a type argument is not known yet", what);
        if (why && *why)
            diag_note(g->dg, id, at, "%s", why);
        return 1;
    }
    return 0;
}

uint32_t diag_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type *const *tuple,
                      uint32_t n) {
    const char *what = fmt_sat(g, b);
    const Req *req = b ? req_get(g, b->req) : NULL;
    const char *reqname = req ? tyctx_sym_str(g->tc, req->name) : "?";
    const char *tup = tuple ? fmt_args(g, tuple, n) : "?";
    DiagId id;

    if (!g->dg)
        return 0;
    id = diag_add(g->dg, SEV_ERROR, E_506, b->at,
                  "implementations of `%s` overlap on (%s)", reqname, tup);
    if (a)
        diag_note(g->dg, id, a->at, "first implementation of %s%s", fmt_sat(g, a),
                  fmt_in_unit(g, a->unit));
    diag_note(g->dg, id, b->at, "second implementation of %s%s", what,
              fmt_in_unit(g, b->unit));
    return 1;
}

uint32_t diag_possible_overlap(GenCtx *g, const Sat *a, const Sat *b,
                               const Type *const *tuple, uint32_t n) {
    const char *what = fmt_sat(g, b);
    const Req *req = b ? req_get(g, b->req) : NULL;
    const char *reqname = req ? tyctx_sym_str(g->tc, req->name) : "?";
    const char *tup = tuple ? fmt_args(g, tuple, n) : "?";
    DiagId id;

    if (!g->dg)
        return 0;
    id = diag_add(g->dg, SEV_ERROR, E_506, b->at,
                  "implementations of `%s` may overlap on (%s)", reqname, tup);
    if (a)
        diag_note(g->dg, id, a->at, "first implementation of %s%s", fmt_sat(g, a),
                  fmt_in_unit(g, a->unit));
    diag_note(g->dg, id, b->at, "second implementation of %s%s", what,
              fmt_in_unit(g, b->unit));
    diag_note(g->dg, id, b->at,
              "the two unify only if a neutral const term equals a closed one, and a "
              "neutral term has no known normal form (rules.md G.5.3)");
    return 1;
}

uint32_t diag_view_twice(GenCtx *g, const Sat *a, const Sat *b, const Type *const *tuple,
                         uint32_t n) {
    const char *tup = tuple ? fmt_args(g, tuple, n) : "?";
    DiagId id;

    if (!g->dg || !a || !b)
        return 0;
    id = diag_add(g->dg, SEV_ERROR, E_506, b->at,
                  "the range-index view of (%s) is implemented twice", tup);
    diag_note(g->dg, id, a->at, "implementation of %s%s", fmt_sat(g, a),
              fmt_in_unit(g, a->unit));
    diag_note(g->dg, id, b->at, "implementation of %s%s", fmt_sat(g, b),
              fmt_in_unit(g, b->unit));
    diag_note(g->dg, id, b->at,
              "a type may implement `AsSlice` or `AsStr`, not both (language Q139)");
    return 1;
}

uint32_t diag_provided(GenCtx *g, const Sat *s, const char *why) {
    const char *what = fmt_sat(g, s);
    DiagId id;

    if (!g->dg || !s)
        return 0;
    id = diag_add(g->dg, SEV_ERROR, E_506, s->at,
                  "`implement` may not be written for %s%s", what, fmt_in_unit(g, s->unit));
    if (why && *why)
        diag_note(g->dg, id, s->at, "%s", why);
    return 1;
}

uint32_t diag_placement(GenCtx *g, const Sat *s) {
    const Req *req = s ? req_get(g, s->req) : NULL;
    const char *what = fmt_sat(g, s);
    const char *reqname = req ? tyctx_sym_str(g->tc, req->name) : "?";
    DiagId id;

    if (!g->dg || !s)
        return 0;

    if (req && (req->flags & RQ_UNIT_ONLY)) {
        const char *decl = "?";

        if (s->nargs && s->args[0] && g->host.decl_name)
            decl = tyctx_sym_str(g->tc, g->host.decl_name(g->host.ud, s->args[0]->decl));
        id = diag_add(g->dg, SEV_ERROR, E_507, s->at,
                      "an implementation of %s may only be written in the unit that declares "
                      "`%s`, with the declared type itself as the first argument", what, decl);
        diag_note(g->dg, id, s->at,
                  "`%s` describes the representation of its type, so it does not move with "
                  "the head of a transparent wrapper", reqname);
        if (s->nargs && s->args[0] && g->host.decl_unit && g->host.unit_name
            && tyctx_sym_str(g->tc,
                             g->host.unit_name(g->host.ud,
                                               g->host.decl_unit(g->host.ud, s->args[0]->decl)))[0])
            diag_note(g->dg, id, s->at, "`%s` is declared%s", decl,
                      fmt_in_unit(g, g->host.decl_unit(g->host.ud, s->args[0]->decl)));
        return 1;
    }

    id = diag_add(g->dg, SEV_ERROR, E_507, s->at,
                  "an implementation of %s belongs in the unit that declares the protocol "
                  "`%s` or the unit that declares the head type of its first argument",
                  what, reqname);
    if (req)
        diag_note(g->dg, id, req->at, "`%s` is declared%s", reqname,
                  fmt_in_unit(g, req->unit));
    {
        Head head = s->nargs && s->args[0] ? orphan_head(g, s->args[0]) : (Head){ false, NULL };

        if (head.has && g->host.decl_name) {
            const char *where = "";

            if (g->host.decl_unit) {
                where = fmt_in_unit(g, g->host.decl_unit(g->host.ud, head.decl));
                if (!*where)
                    where = " in another unit";
            }
            diag_note(g->dg, id, s->at, "the head type of `%s` is `%s`, declared%s",
                      fmt_args(g, s->args, s->nargs ? 1 : 0),
                      tyctx_sym_str(g->tc, g->host.decl_name(g->host.ud, head.decl)), where);
        }
        else
            diag_note(g->dg, id, s->at,
                      "`%s` has no head type after peeling transparent wrappers, so only the "
                      "protocol's unit is legal", fmt_args(g, s->args, s->nargs ? 1 : 0));
    }
    return 1;
}
