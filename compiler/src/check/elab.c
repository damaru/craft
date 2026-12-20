/* Static drop elaboration driver (spec/borrow-checker.md §10.7, Q82, Q137;
 * compiler/docs/sir.md "Static drop elaboration").
 *
 * `elab_run` runs after the ownership dataflow has converged:
 *
 *   1. it replays every reachable block from its `OwnInfo` entry state to
 *      obtain the block exit states (with diagnostics off);
 *   2. it deletes every `ST_DROP` whose root local is not `Owned` at that
 *      point (a moved or freed value is never dropped again; a drop of an
 *      untracked local is a no-op);
 *   3. it collects the Q82 inserted-drop edges: at a join whose entry state
 *      for an owner is `Moved`, every reachable incoming edge on which the
 *      owner is still `Owned` receives a static `DROP_INSERTED` drop, and
 *      so does the implicit function-entry edge when the entry block is a
 *      loop header;
 *   4. it hands the plan to `elab_apply` (elab_apply.c), which splits
 *      critical edges, inserts the drops, grows `OwnInfo` for the new
 *      blocks, renumbers the body and verifies it.
 *
 * Unreachable blocks keep their statements: their drops are vacuously
 * unconditional and are not part of any path. */

#include <stdlib.h>
#include <string.h>

#include "codes.h"
#include "sema/hir.h"
#include "sema/types.h"

#include "own_int.h"

bool elab_plan_add(ElabPlan *p, SirBlock pred, SirBlock succ, SirLocal local) {
    size_t i;

    if (!p)
        return false;
    for (i = 0; i < p->nreq; i++) {
        const ElabDropReq *r = &p->reqs[i];

        if (r->pred == pred && r->succ == succ && r->local == local)
            return true;
    }
    if (p->nreq == p->capreq) {
        size_t cap = p->capreq ? p->capreq * 2 : 16;

        p->reqs = (ElabDropReq *)xrealloc(p->reqs, cap * sizeof *p->reqs);
        p->capreq = cap;
    }
    p->reqs[p->nreq].pred = pred;
    p->reqs[p->nreq].succ = succ;
    p->reqs[p->nreq].local = local;
    p->nreq++;
    return true;
}

void elab_plan_free(ElabPlan *p) {
    if (!p)
        return;
    free(p->reqs);
    p->reqs = NULL;
    p->nreq = 0;
    p->capreq = 0;
}

/* True when LOCAL carries a value that needs a drop (the Q82 rule speaks of
 * owners; move-only exclusive views need no drop and receive none). */
static bool elab_local_needs_drop(const SirBody *b, SirLocal local) {
    const SirLocalDecl *d;

    if (!b || local >= b->nlocals || !b->locals)
        return false;
    d = &b->locals[local];
    if (own_type_needs_drop(b, d->ty))
        return true;
    return (d->flags & (LF_OWNER | LF_NEEDS_DROP)) != 0;
}

/* A drop statement is real only when its root local is Owned here (I1).  A
 * global-rooted overwrite drop (a `var` global assignment) is kept: globals
 * are never tracked in the local lattice. */
static bool elab_drop_keep(const SirBody *b, const SirStmt *s, SirLocal root,
                           const OwnState *state) {
    if (!s || s->kind != ST_DROP)
        return true;
    if (root == SIR_NONE)
        return true;                 /* global or absent root */
    if (!own_is_tracked(b, root))
        return false;
    return state[root] == OS_OWNED;
}

int elab_run(CheckCx *cx, SirBody *b, OwnInfo *own) {
    OwnCx oc;
    ElabPlan plan;
    SirBlock *order = NULL;
    uint32_t norder = 0, nblocks, nloc, i, l;
    uint32_t *pfirst = NULL;
    SirBlock *plist = NULL;
    OwnState *st = NULL, *init = NULL;
    SirPt *si = NULL, *initsite = NULL;
    int rc = 0;

    if (!b || !own || !own->entry || !b->nblocks || !b->nlocals)
        return 0;
    if (b->entry == SIR_NONE || b->entry >= b->nblocks)
        return 0;
    if (!own_ctx_init(&oc, cx, b, own))
        return 0;
    if (!oc.out || !oc.out_site || !oc.reach) {
        own_ctx_free(&oc);
        return 0;
    }
    oc.report = false;
    memset(&plan, 0, sizeof plan);
    nblocks = b->nblocks;
    nloc = b->nlocals;
    plan.old_nblocks = nblocks;

    order = (SirBlock *)xmalloc((size_t)nblocks * sizeof *order);
    sir_rpo(b, order, &norder);
    for (i = 0; i < norder; i++)
        oc.reach[order[i]] = 1;
    if (norder == 0) {
        free(order);
        own_ctx_free(&oc);
        return 0;
    }

    /* Block exit states from the converged entry states. */
    for (i = 0; i < nblocks; i++) {
        size_t base;
        const SirPt *in_site;

        if (!oc.reach[i])
            continue;
        base = (size_t)i * nloc;
        in_site = own->move_site ? &own->move_site[base] : NULL;
        own_xfer_block(&oc, i, &own->entry[base], in_site,
                       &oc.out[base], &oc.out_site[base]);
    }

    /* Delete no-op drops and compact each reachable block in place. */
    st = (OwnState *)xmalloc((size_t)nloc * sizeof *st);
    si = (SirPt *)xmalloc((size_t)nloc * sizeof *si);
    for (i = 0; i < nblocks; i++) {
        SirBlockData *bd;
        uint32_t j, k = 0;
        size_t base;

        if (!oc.reach[i])
            continue;
        bd = &b->blocks[i];
        base = (size_t)i * nloc;
        memcpy(st, &own->entry[base], (size_t)nloc * sizeof *st);
        if (own->move_site) {
            memcpy(si, &own->move_site[base], (size_t)nloc * sizeof *si);
        } else {
            for (l = 0; l < nloc; l++)
                si[l] = SIR_NONE;
        }
        oc.cur_block = i;
        for (j = 0; j < bd->nstmt; j++) {
            SirStmt s = bd->stmt[j];
            SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + j;
            bool keep = true;

            if (s.kind == ST_STORAGE_DEAD && s.u.local < b->nlocals
                && st[s.u.local] == OS_OWNED
                && !(b->locals[s.u.local].flags & LF_RET)) {
                const Type *rt = ty_prune(b->locals[s.u.local].ty);
                if (rt && rt->kind == TY_ADT && rt->decl &&
                    (((const HirDef *)rt->decl)->as.agg.pragmas & PR_MUST_CONSUME)) {
                    diag_add(cx->diags, SEV_ERROR, E_002, s.org.pos,
                             "value of `must_consume` type must be explicitly consumed before scope exit");
                    rc++;
                }
            }
            if (s.kind == ST_DROP) {
                SirLocal root = own_place_root_local(b, &s.u.drop.place);

                keep = elab_drop_keep(b, &s, root, st);
            }
            if (!keep)
                continue;
            bd->stmt[k] = s;
            oc.cur_pt = pt;
            own_xfer_stmt(&oc, &bd->stmt[k], pt, st, si);
            k++;
        }
        bd->nstmt = k;
    }

    /* Q82 inserted-drop edges: an Owned incoming edge into a Moved join.
     * The implicit function-entry edge into the entry block is a join edge
     * too when the entry is a loop header. */
    sir_preds(b, &pfirst, &plist);
    init = (OwnState *)xmalloc((size_t)nloc * sizeof *init);
    initsite = (SirPt *)xmalloc((size_t)nloc * sizeof *initsite);
    own_state_init(&oc, init, initsite);
    for (i = 0; i < nblocks; i++) {
        size_t base;
        uint32_t pi;

        if (!oc.reach[i])
            continue;
        base = (size_t)i * nloc;
        for (l = 0; l < nloc; l++) {
            OwnState join = own->entry[base + l];

            if (!elab_local_needs_drop(b, (SirLocal)l))
                continue;
            for (pi = pfirst[i]; pi < pfirst[i + 1]; pi++) {
                SirBlock pred = plist[pi];

                if (pred >= nblocks || !oc.reach[pred])
                    continue;
                if (own_edge_inserts_drop(join, oc.out[(size_t)pred * nloc + l]))
                    (void)elab_plan_add(&plan, pred, i, (SirLocal)l);
            }
            if (i == b->entry && own_edge_inserts_drop(join, init[l]))
                (void)elab_plan_add(&plan, SIR_NONE, i, (SirLocal)l);
        }
    }

    rc += elab_apply(cx, b, own, &oc, &plan);

    free(initsite);
    free(init);
    free(si);
    free(st);
    free(order);
    elab_plan_free(&plan);
    own_ctx_free(&oc);
    return rc;
}
