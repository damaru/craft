#include "sema/generics.h"
#include "sema/reqs.h"
#include "sema/collect.h"
#include "sema/sema.h"

#include <stdlib.h>
#include <string.h>

#include "strbuf.h"

/* the generics stage driver.

   Ordering. gen_prepare_unit (the collection half) runs before the type checker's
   sema_check_unit, because the type checker's typing pass needs the generics stage's TcGenHooks, the
   protocol/implementation tables and the generics stage's SatHost as soon as a body calls a
   generic: a call's `where` predicates resolve through gcall_close against
   the tables, and a generic body's `implement`/operator queries go through the
   SatHost. The rest runs in gen_check_unit after typeck:

     gen_prepare_unit -> gen_collect_unit, req_collect_unit, sat_collect_unit
                          (+ coh_add), then gen_hooks_install
     gen_check_unit -> sat_host_install (if not already in), then
     decl_rules_unit -> definition-time declaration rules (E321, B.3, B.5)
     sat_check_unit -> implementation checks (E505, E508, E300)
     wf_check_unit -> declaration-level well-formedness (Q156)
     wf_drain -> anything queued while collecting
     gen_check_bodies_unit -> generic bodies (and implementation bound bodies)

   The first prepare sweeps every module's unit (prelude and imported units
   loaded from source) so the tables answer for an imported protocol or
   implementation. That is one pass per loaded source unit, marked in
   GenCtx.prepared_units so a second prepare for another unit (cmd_build checks
   each user module) skips it; collect_* elaborate their signatures on demand
   with ty_elab, so the sweep can touch a unit before the type checker's item pass.

   Host installation is a deliberate lazy switch (CB-4). gen_prepare_unit
   installs the generics stage's TcGenHooks after collecting the unit's tables. The
   table-backed SatHost (and the ParamOracle) replaces the type checker's sat_simple host
   at the first generic item's declaration during typeck: hooks_check_item
   calls gen_hooks_install (true once prepare has collected) and
   sat_host_install, so that item's body is checked under the generics stage's host. A unit
   with no generic item never reaches check_item; its non-generic bodies
   keep the type checker's sat_simple host, and gen_check_unit installs the table-backed
   host after typeck for the sat_check pass. This split is kept on purpose:
   installing the table-backed host before typeck changes how the legacy
   `implement` fixtures resolve methods and indexing (methods/ok_satisfy,
   desugar/ok_user_indexset and friends), which still expect the type checker's host for a
   non-generic body.

   Generic calls are checked where they occur by 's gcall_open/gcall_close.

   The two golden dumps (`--dump-reqs`, `--dump-insts`) write one sorted
   record per line. Types are printed with the type checker's ty_fmt spelling. */

static const char *sym_text(const GenCtx *g, Sym s) {
    if (!s)
        return "?";
    if (g->tc) {
        const char *p = tyctx_sym_str(g->tc, s);

        if (p && *p)
            return p;
    }
    return intern_str(g->in, s, NULL);
}

static const char *decl_text(const GenCtx *g, Decl d) {
    if (!d || !g->host.decl_name)
        return "?";
    return sym_text(g, g->host.decl_name(g->host.ud, d));
}

static int64_t signed_const(uint64_t v) {
    int64_t x;

    memcpy(&x, &v, sizeof x);
    return x;
}

static void put_type(Sb *b, const GenCtx *g, const Type *t) {
    size_t n;
    char *buf;

    if (!g->tc || !t) {
        sb_puts(b, "?");
        return;
    }
    n = ty_str_buf(g->tc, t, NULL, 0);
    buf = arena_alloc(g->ar, n + 1);
    ty_str_buf(g->tc, t, buf, n + 1);
    sb_puts(b, buf);
}

static void put_cterm(Sb *b, const GenCtx *g, const ConstTerm *c) {
    if (!c) {
        sb_puts(b, "?");
        return;
    }
    switch (c->k) {
    case CONST_VAL:
        sb_printf(b, "%lld", (long long)signed_const(c->val));
        break;
    case CONST_PARAM:
        sb_puts(b, g->tc ? tyctx_param_name(g->tc, c->decl, c->idx) : "#param");
        break;
    case CONST_NEUTRAL: {
        const char *s = g->tc ? cterm_neutral_str(g->tc, c) : NULL;

        if (s)
            sb_puts(b, s);
        else
            sb_printf(b, "#%llx", (unsigned long long)c->nf_hash);
        break;
    }
    default:
        sb_puts(b, "?");
        break;
    }
}

static const char *gparam_kind(GParamKind k) {
    switch (k) {
    case GP_TYPE: return "type";
    case GP_LIFETIME: return "lifetime";
    case GP_CONST: return "const";
    }
    return "?";
}

static void put_params(Sb *b, const GenCtx *g, const Generics *gen) {
    uint32_t i;

    if (!gen) {
        sb_puts(b, "-");
        return;
    }
    for (i = 0; i < gen->nparams; i++) {
        const GParam *p = &gen->params[i];

        if (i)
            sb_puts(b, ", ");
        if (p->is_out)
            sb_puts(b, "out ");
        if (p->name)
            sb_puts(b, sym_text(g, p->name));
        else
            sb_printf(b, "#%u", i);
        sb_printf(b, ":%s", gparam_kind(p->kind));
    }
}

static void put_preds(Sb *b, const GenCtx *g, const Generics *gen) {
    uint32_t i;

    if (!gen || !gen->nwhere) {
        sb_puts(b, "-");
        return;
    }
    for (i = 0; i < gen->nwhere; i++) {
        if (i)
            sb_puts(b, ", ");
        sb_puts(b, gen_fmt_pred((GenCtx *)g, &gen->where[i]));
    }
}

static const char *law_mode_name(LawMode m) {
    switch (m) {
    case LM_PROOF: return "proof";
    case LM_TEST: return "test";
    case LM_ASSUME: return "assume";
    case LM_CHECK: return "check";
    }
    return "?";
}

static void put_flags(Sb *b, uint32_t f) {
    static const struct { uint32_t bit; const char *name; } tab[] = {
        { RQ_COMPILER_ONLY, "COMPILER_ONLY" },
        { RQ_UNIT_ONLY, "UNIT_ONLY" },
        { RQ_PRELUDE, "PRELUDE" },
        { RQ_UNSAFE_OK, "UNSAFE_OK" },
        { RQ_STRUCTURAL, "STRUCTURAL" },
    };
    size_t i;
    bool first = true;

    for (i = 0; i < sizeof tab / sizeof tab[0]; i++) {
        if (!(f & tab[i].bit))
            continue;
        if (!first)
            sb_puts(b, ",");
        sb_puts(b, tab[i].name);
        first = false;
    }
    if (first)
        sb_puts(b, "-");
}

static void req_line(Sb *b, const GenCtx *g, const Req *r) {
    uint32_t i;

    sb_printf(b, "req %s(", sym_text(g, r->name));
    put_params(b, g, &r->gen);
    sb_puts(b, ") where=[");
    put_preds(b, g, &r->gen);
    sb_puts(b, "] flags=");
    put_flags(b, r->flags);
    sb_puts(b, " ops=[");
    for (i = 0; i < r->nops; i++) {
        if (i)
            sb_puts(b, ", ");
        sb_puts(b, sym_text(g, r->ops[i].name));
    }
    sb_puts(b, "] laws=[");
    for (i = 0; i < r->nlaws; i++) {
        if (i)
            sb_puts(b, ", ");
        sb_puts(b, sym_text(g, r->laws[i].name));
    }
    sb_puts(b, "]");
}

static void sat_line(Sb *b, const GenCtx *g, const Sat *s) {
    const Req *req = req_get(g, s->req);
    uint32_t i;

    sb_printf(b, "sat %s(", req ? sym_text(g, req->name) : "?");
    for (i = 0; i < s->nargs; i++) {
        if (i)
            sb_puts(b, ", ");
        put_type(b, g, s->args[i]);
    }
    sb_puts(b, ") params=(");
    put_params(b, g, &s->gen);
    sb_puts(b, ") where=[");
    put_preds(b, g, &s->gen);
    sb_puts(b, "] binds=[");
    for (i = 0; i < s->nbinds; i++) {
        const SatBind *bd = &s->binds[i];
        Sym opn = (req && bd->op < req->nops) ? req->ops[bd->op].name : 0;

        if (i)
            sb_puts(b, ", ");
        sb_puts(b, sym_text(g, opn));
        sb_putc(b, '=');
        sb_puts(b, decl_text(g, bd->fn));
    }
    sb_puts(b, "] laws=[");
    for (i = 0; i < s->nlaws; i++) {
        const SatLaw *lw = &s->laws[i];
        Sym ln = (req && lw->law < req->nlaws) ? req->laws[lw->law].name : 0;

        if (i)
            sb_puts(b, ", ");
        sb_puts(b, sym_text(g, ln));
        sb_putc(b, ':');
        sb_puts(b, law_mode_name(lw->mode));
    }
    sb_puts(b, "] clauses=[");
    for (i = 0; i < s->nclauses; i++) {
        const SatClause *cl = &s->clauses[i];
        Sym opn = (req && cl->op < req->nops) ? req->ops[cl->op].name : 0;

        if (i)
            sb_puts(b, ", ");
        sb_puts(b, sym_text(g, opn));
        sb_puts(b, cl->ensures ? ":ensures:" : ":requires:");
        sb_puts(b, law_mode_name(cl->mode));
    }
    sb_puts(b, "] unit=");
    if (g->host.unit_name && s->unit)
        sb_puts(b, sym_text(g, g->host.unit_name(g->host.ud, s->unit)));
    else
        sb_puts(b, "?");
    sb_printf(b, " imported=%u", s->imported ? 1u : 0u);
}

static void inst_line(Sb *b, const GenCtx *g, const Inst *in) {
    uint32_t i, nt = 0, nc = 0;
    const Type *const *ta = inst_targs(in, &nt);
    const ConstTerm *const *ca = inst_cargs(in, &nc);

    sb_printf(b, "inst %s targs=[", decl_text(g, in->def));
    for (i = 0; i < nt; i++) {
        if (i)
            sb_puts(b, ", ");
        put_type(b, g, ta[i]);
    }
    sb_puts(b, "] cargs=[");
    for (i = 0; i < nc; i++) {
        if (i)
            sb_puts(b, ", ");
        put_cterm(b, g, ca[i]);
    }
    sb_puts(b, "]");
}

/* ---- sorted line collection ---- */

typedef struct Lines {
    char **v;
    size_t n, cap;
} Lines;

static void lines_add(Lines *ls, Sb *b) {
    char *s;

    if (ls->n == ls->cap) {
        size_t cap = ls->cap ? ls->cap * 2 : 16;
        char **nv = realloc(ls->v, cap * sizeof *nv);

        if (!nv)
            return;
        ls->v = nv;
        ls->cap = cap;
    }
    s = malloc(sb_len(b) + 1);
    if (!s)
        return;
    memcpy(s, sb_str(b), sb_len(b) + 1);
    ls->v[ls->n++] = s;
}

static int line_cmp(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static void lines_write(Lines *ls, FILE *out) {
    size_t i;

    qsort(ls->v, ls->n, sizeof *ls->v, line_cmp);
    for (i = 0; i < ls->n; i++) {
        fputs(ls->v[i], out);
        fputc('\n', out);
        free(ls->v[i]);
    }
    free(ls->v);
    ls->v = NULL;
    ls->n = ls->cap = 0;
}

/* ---- the stage entry ---- */

static bool unit_prepared(const GenCtx *g, Unit u) {
    uint32_t i;

    for (i = 0; i < g->nprepared; i++)
        if (g->prepared_units[i] == u)
            return true;
    return false;
}

static void mark_prepared(GenCtx *g, Unit u) {
    if (g->nprepared == g->capprepared) {
        uint32_t cap = g->capprepared ? g->capprepared * 2u : 8u;
        Unit *nv = arena_alloc(g->ar, (size_t)cap * sizeof *nv);

        if (g->nprepared)
            memcpy(nv, g->prepared_units, (size_t)g->nprepared * sizeof *nv);
        g->prepared_units = nv;
        g->capprepared = cap;
    }
    g->prepared_units[g->nprepared++] = u;
}

static void prepare_one(GenCtx *g, Unit u, uint32_t *errs) {
    if (!u || unit_prepared(g, u))
        return;
    gen_collect_unit(g, u);
    (void)req_collect_unit(g, u);
    *errs += sat_collect_unit(g, u);
    mark_prepared(g, u);
}

extern const Type *ty_ctor_dyn(void *self, Tc *tc, HirTy *t);

uint32_t gen_prepare_unit(GenCtx *g, Unit u) {
    Sema *s;
    uint32_t errs = 0, i;

    if (!g || !u)
        return 0;
    if (unit_prepared(g, u))
        return 0;
    /* Install ty_ctor_dyn before collecting imported units: collecting a
       protocol op signature can demand a struct whose field uses
       `dyn_ref`/`dyn_mut`/`dyn_own`, while SatHost must wait until the
       tables below are filled. */
    if (g->tcx && g->tcx->gen && g->tcx->gen->ctor_dyn != ty_ctor_dyn) {
        TcGenHooks *h = arena_alloc(g->ar, sizeof *h);

        *h = *g->tcx->gen;
        h->self = g;
        h->ctor_dyn = ty_ctor_dyn;
        tc_set_gen_hooks(g->tcx, h);
    }
    s = collect_sema(g);
    /* Source units other than the one being compiled (the prelude and
       imported units loaded from source) carry their own declarations and
       implementations; collect them first so the tables answer for an imported
       protocol or implementation. Imported.sci implementations are already
       in the table from iface_sats_attach. prepare_one marks each unit, so
       checking another module later does not collect it twice. */
    if (s) {
        for (i = 0; i < s->nmods; i++) {
            const Module *m = s->mods[i];

            if (m && m->unit)
                prepare_one(g, genh_unit_handle(m->unit), &errs);
        }
    }
    prepare_one(g, u, &errs);
    if (gen_hooks_install(g))
        (void)sat_host_install(g);
    for (i = g->resolved_typeof; i < g->nprepared; i++)
        gen_resolve_typeof_unit(g, g->prepared_units[i]);
    g->resolved_typeof = g->nprepared;
    return errs;
}

uint32_t gen_check_unit(GenCtx *g, Unit u) {
    uint32_t errs = 0;

    if (!g || !u)
        return 0;
    errs += gen_prepare_unit(g, u);
    if (gen_hooks_install(g))
        (void)sat_host_install(g);
    errs += decl_rules_unit(g, u);
    errs += sat_check_unit(g, u);
    errs += wf_check_unit(g, u);
    errs += wf_drain(g);
    errs += gen_check_bodies_unit(g, u);
    return errs;
}

/* ---- golden dumps ---- */

void gen_dump_reqs(GenCtx *g, FILE *out) {
    Lines ls = { 0 };
    uint32_t i, n;

    if (!g || !out)
        return;
    n = req_count(g);
    for (i = 1; i <= n; i++) {
        const Req *r = req_get(g, i);

        if (r) {
            Sb b;

            sb_init(&b);
            req_line(&b, g, r);
            lines_add(&ls, &b);
            sb_free(&b);
        }
    }
    n = sattab_count(g);
    for (i = 1; i <= n; i++) {
        const Sat *s = sat_get(g, i);

        if (s) {
            Sb b;

            sb_init(&b);
            sat_line(&b, g, s);
            lines_add(&ls, &b);
            sb_free(&b);
        }
    }
    lines_write(&ls, out);
}

void gen_dump_insts(GenCtx *g, FILE *out) {
    Lines ls = { 0 };
    uint32_t i, n;

    if (!g || !out)
        return;
    n = inst_count(g);
    for (i = 1; i <= n; i++) {
        const Inst *in = inst_get(g, i);

        if (in) {
            Sb b;

            sb_init(&b);
            inst_line(&b, g, in);
            lines_add(&ls, &b);
            sb_free(&b);
        }
    }
    lines_write(&ls, out);
}
