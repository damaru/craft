#include "sema/gen_hir.h"
#include "sema/collect.h"

#include <string.h>

#include "sema/resolve.h"
#include "syntax/ast.h"
#include "sema/dropck.h"

/* M4b B06: `Sat` from `satisfy` items, and coherence.

   M2 reads a source `satisfy` as far as its own parameters, its requirement
   declaration and its argument list (`as.sat.gen`, `as.sat.req`,
   `as.sat.args`; the argument list is built with the parameters in scope so
   `satisfy(T: type) Has(Vec(T))` resolves `T`).  `as.sat.ops` is filled by
   the `.crafti` reader, which does not even build `satisfy` records --
   imported satisfactions come from B11's `@sats` section.  For the unit
   being compiled the AST (`NK_SATISFY`) is authoritative:

     a    NK_GENERICS       the satisfaction's own parameters;
     b    NK_WHERE          its `where` clauses;
     c    NK_PATH           the requirement (resolved by M2 into as.sat.req);
     list types             the argument tuple;
     list2 members          NK_CONST (a binding `const op = expr;`),
                            NK_SAT_LAW (a law line with its `by MODE`),
                            NK_SAT_CONTRACT (`requires`/`ensures by MODE`).

   `Sat.gen.params` are noted in the satisfaction's declaration (synthesized
   parameter defs, one `CollectPK` per parameter with `owner` = the
   satisfaction), and the argument tuple and `where` are elaborated with that
   key.  A binding's `fn` is the declaration its right-hand side names
   (`resolve_path`/`resolve_member`); an anonymous or computed right-hand side
   keeps `fn == NULL` and the original node stays in `SatBind.expr` for B13
   (which reports what it cannot check).  `SatBind.op` is the operation's index
   in the requirement (`req_op_index`), `UINT32_MAX` when no operation has that
   name (B13's E508).  A law line's `law` index is its requirement law's index
   in `Req.laws` (`UINT32_MAX` for an extra line); its mode is the `by` word of
   its discharge, mapped like `genh_law_mode_of` (undischarged = `LM_TEST`).

   A contract line `requires by MODE;` / `ensures by MODE;` names no operation
   in the grammar; `SatClause.op` takes the index of the requirement's unique
   operation that carries that clause (the normal shape: `Index.get` has
   `requires`), and `UINT32_MAX` when the requirement has none or several, so
   B13's contract-line rule (E508) sees the line and decides.

   Finally `coh_add` runs for every satisfaction of the unit, after all are
   collected, in source order: placement (E507) then overlap (E506) then the
   table.  A unit's own satisfactions must see each other, which is why the
   pass is two-phase; imported satisfactions are loaded before this by B11. */

static LawMode mode_of_discharge(GenCtx *g, const Node *dis) {
    const char *w = NULL;
    Sym m = 0;

    if (dis && dis->kind == NK_DISCHARGE) {
        switch (dis->aux) {
        case DIS_PROOF: w = "proof"; break;
        case DIS_TEST: w = "test"; break;
        case DIS_ASSUME: w = "assume"; break;
        case DIS_CHECK: w = "check"; break;
        default: break;
        }
    }
    if (w && g->in)
        m = intern(g->in, w, strlen(w));
    return genh_law_mode_of(g->in, m);
}

static Decl find_type_method(const HirUnit *u, const HirDef *ty, Sym name) {
    uint32_t i;

    if (!u || !ty || !name)
        return NULL;
    for (i = 0; i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];

        if (!d || d->kind != DK_METHOD || d->name != name)
            continue;
        if (d->parent == ty)
            return genh_decl(d);
        if (!d->parent && d->ast && d->ast->kind == NK_FN &&
            d->ast->a && d->ast->a->kind == NK_TYPE_HEAD &&
            d->ast->a->name == ty->name)
            return genh_decl(d);
    }
    return NULL;
}

/* The declaration a binding's right-hand side names, or NULL. */
static Decl resolve_bound(Sema *s, HirScope *sc, const Node *e) {
    ResolvedPath rp;

    if (!s || !sc || !e)
        return NULL;
    if (e->kind == NK_IDENT || e->kind == NK_PATH) {
        if (resolve_path(s, sc, UINT32_MAX, e, &rp) == 0 && rp.def)
            return genh_decl(rp.def);
        if (e->kind == NK_PATH && e->list.n >= 2) {
            const Node *head = e->list.v[0];
            const Node *mem = e->list.v[e->list.n - 1];
            HirDef *base = (head && head->name) ? scope_member(sc, head->name) : NULL;

            if (base && mem && mem->name) {
                if (resolve_member(s, base, mem->name, node_pos(e), &rp) == 0 && rp.def)
                    return genh_decl(rp.def);
                return find_type_method(base->unit ? base->unit : sc->unit, base, mem->name);
            }
        }
        return NULL;
    }
    if (e->kind == NK_DOT && e->a) {
        const Node *base = e->a;

        /* MD-1: a binding through a type-application receiver,
           `const has = Map(K, V).has;` — the parser reads `Map(K, V)` as a
           call of the type head, and the member is the method on that type
           (or, through a transparent alias, on its target, Q175). */
        if (base->kind == NK_CALL && base->a) {
            HirDef *bd;

            if (resolve_path(s, sc, UINT32_MAX, base->a, &rp) != 0 || !rp.def)
                return NULL;
            bd = rp.def;
            if (resolve_member(s, bd, e->name, node_pos(e), &rp) == 0 && rp.def)
                return genh_decl(rp.def);
            return find_type_method(bd->unit ? bd->unit : sc->unit, bd, e->name);
        }
        if (resolve_path(s, sc, UINT32_MAX, base, &rp) != 0 || !rp.def)
            return NULL;
        {
            HirDef *bd = rp.def;

            if (resolve_member(s, bd, e->name, node_pos(e), &rp) == 0 && rp.def)
                return genh_decl(rp.def);
            return find_type_method(bd->unit ? bd->unit : sc->unit, bd, e->name);
        }
    }
    return NULL;
}

/* The index of the requirement's unique operation that carries the
   `requires` (or `ensures`) clause, or UINT32_MAX. */
static uint32_t contract_op_index(const HirDef *reqdecl, bool ensures) {
    const Node *ast = reqdecl ? reqdecl->ast : NULL;
    uint32_t i, op = 0, hit = 0, found = UINT32_MAX;

    if (!ast || ast->kind != NK_REQUIREMENT)
        return UINT32_MAX;
    for (i = 0; i < ast->list.n; i++) {
        const Node *m = ast->list.v[i];
        uint32_t k;
        bool has = false;

        if (!m || m->kind != NK_FN)
            continue;
        for (k = 0; k < m->list2.n; k++) {
            const Node *c = m->list2.v[k];

            if (c && c->kind == NK_CONTRACT &&
                c->aux == (uint16_t)(ensures ? CT_ENSURES : CT_REQUIRES))
                has = true;
        }
        if (has) {
            hit++;
            if (hit == 1)
                found = op;
        }
        op++;
    }
    return hit == 1 ? found : UINT32_MAX;
}

static uint32_t law_index(const Req *req, Sym name) {
    uint32_t i;

    if (!req)
        return UINT32_MAX;
    for (i = 0; i < req->nlaws; i++)
        if (req->laws[i].name == name)
            return i;
    return UINT32_MAX;
}

static void collect_one(GenCtx *g, Sema *s, Tc *tc, HirUnit *hu, HirDef *d, Sat **out) {
    const Node *ast = d->ast;
    const HirDef *reqdecl = genh_sat_req(d);
    ReqId rid;
    const Req *req;
    Decl satdef = genh_decl(d);
    HirScope *sc;
    GParam *gps = NULL;
    CollectPK *pk = NULL;
    uint32_t ngp = 0, npk = 0;
    Pred *preds = NULL;
    uint32_t npreds = 0, nargs = 0, nb = 0, nl = 0, nc = 0, i;
    const Type **args = NULL;
    SatBind *binds = NULL;
    SatLaw *laws = NULL;
    SatClause *clauses = NULL;
    Sat *sat;

    *out = NULL;
    if (!ast || ast->kind != NK_SATISFY || !reqdecl || reqdecl->kind != DK_REQ)
        return;
    rid = gen_collect_req(g, genh_decl(reqdecl));
    if (!rid)
        return;
    req = req_get(g, rid);
    sc = collect_scope(s, hu->scope);
    collect_ast_generics(g, s, sc, satdef, ast->a, &gps, &ngp, &pk, &npk);
    collect_ast_where(g, s, sc, ast->b, pk, npk, &preds, &npreds);
    if (ast->list.n) {
        args = arena_alloc(g->ar, (size_t)ast->list.n * sizeof *args);
        nargs = ast->list.n;
        for (i = 0; i < ast->list.n; i++) {
            const Type *t = collect_ast_type(g, s, sc, ast->list.v[i], pk, npk, TYOF_LOCAL);

            args[i] = t ? t : ty_err(g->tc);   /* keep the arity on an error */
        }
    }
    sat = arena_alloc(g->ar, sizeof *sat);
    memset(sat, 0, sizeof *sat);
    sat->def = satdef;
    sat->req = rid;
    sat->unit = (Unit)hu;
    sat->gen.owner = satdef;
    sat->gen.params = gps;
    sat->gen.nparams = ngp;
    sat->gen.where = preds;
    sat->gen.nwhere = npreds;
    sat->args = args;
    sat->nargs = nargs;
    sat->is_unsafe = (d->flags & DF_UNSAFE) != 0 || (ast->flags & NF_UNSAFE) != 0;
    sat->may_dangle = dropck_may_dangle_mask(s, d);
    sat->imported = false;
    sat->at = d->pos;

    for (i = 0; i < ast->list2.n; i++) {
        const Node *m = ast->list2.v[i];

        if (!m)
            continue;
        if (m->kind == NK_CONST)
            nb++;
        else if (m->kind == NK_SAT_LAW)
            nl++;
        else if (m->kind == NK_SAT_CONTRACT)
            nc++;
    }
    if (nb)
        binds = arena_alloc(g->ar, (size_t)nb * sizeof *binds);
    if (nl)
        laws = arena_alloc(g->ar, (size_t)nl * sizeof *laws);
    if (nc)
        clauses = arena_alloc(g->ar, (size_t)nc * sizeof *clauses);
    nb = nl = nc = 0;
    for (i = 0; i < ast->list2.n; i++) {
        const Node *m = ast->list2.v[i];
        int oi;

        if (!m)
            continue;
        if (m->kind == NK_CONST) {
            memset(&binds[nb], 0, sizeof binds[nb]);
            oi = req_op_index(req, m->name);
            binds[nb].op = oi >= 0 ? (uint32_t)oi : UINT32_MAX;
            binds[nb].fn = resolve_bound(s, hu->scope, m->b);
            binds[nb].expr = m->b;
            binds[nb].at = node_pos(m);
            nb++;
        } else if (m->kind == NK_SAT_LAW) {
            memset(&laws[nl], 0, sizeof laws[nl]);
            laws[nl].law = law_index(req, m->name);
            laws[nl].mode = mode_of_discharge(g, m->b);
            laws[nl].at = node_pos(m);
            nl++;
        } else if (m->kind == NK_SAT_CONTRACT) {
            bool ensures = m->aux == CT_ENSURES;

            memset(&clauses[nc], 0, sizeof clauses[nc]);
            clauses[nc].op = contract_op_index(reqdecl, ensures);
            clauses[nc].ensures = ensures;
            clauses[nc].mode = mode_of_discharge(g, m->a);
            clauses[nc].at = node_pos(m);
            nc++;
        }
    }
    sat->binds = binds;
    sat->nbinds = nb;
    sat->laws = laws;
    sat->nlaws = nl;
    sat->clauses = clauses;
    sat->nclauses = nc;
    gen_def(g, satdef, &sat->gen);
    *out = sat;
    (void)tc;
}

uint32_t sat_collect_unit(GenCtx *g, Unit u) {
    const HirUnit *hu = genh_unit(u);
    Sema *s = collect_sema(g);
    Tc *tc = collect_tc(g);
    Sat **sats;
    uint32_t i, n = 0, errs = 0;
    HirUnit *u0;
    HirDef *f0;

    if (!g || !hu || !s || !tc)
        return 0;
    for (i = 0; i < hu->items.n; i++)
        if (hu->items.v[i] && hu->items.v[i]->kind == DK_SATISFY)
            n++;
    if (!n)
        return 0;
    sats = arena_alloc(g->ar, (size_t)n * sizeof *sats);
    memset(sats, 0, (size_t)n * sizeof *sats);
    u0 = tc->unit;
    f0 = tc->fn;
    tc->unit = (HirUnit *)hu;
    tc->fn = NULL;
    n = 0;
    for (i = 0; i < hu->items.n; i++) {
        HirDef *d = hu->items.v[i];
        Sat *sat = NULL;

        if (!d || d->kind != DK_SATISFY)
            continue;
        collect_one(g, s, tc, (HirUnit *)hu, d, &sat);
        if (sat)
            sats[n++] = sat;
    }
    tc->unit = u0;
    tc->fn = f0;
    /* Coherence runs after every satisfaction of the unit is collected, in
       source order, so two satisfactions of one requirement see each other. */
    for (i = 0; i < n; i++)
        errs += coh_add(g, sats[i]);
    return errs;
}
