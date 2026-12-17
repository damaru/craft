/* Drop-elaboration application: critical-edge splitting, inserted drops,
 * `BF_INSERTED` blocks, OwnInfo growth, renumbering and verification
 * (spec/borrow-checker.md §10.7, Q82, Q137; compiler/docs/sir.md "Static
 * drop elaboration", invariants I1 and I7).
 *
 * `elab_run` (elab.c) deletes the no-op drops and hands over the list of
 * `(pred, succ, local)` edges that need a static drop.  This file groups
 * those requests per edge, orders the drops of one edge in reverse
 * declaration order, and:
 *
 *   - splits an edge when its predecessor has more than one distinct
 *     successor (the drop must run on this edge only), creating a new
 *     `BF_INSERTED` block that holds the drops and a `GOTO` to the join;
 *   - appends the drops to the predecessor when the edge is not critical;
 *   - handles the implicit function-entry edge into the entry block by
 *     creating a new `BF_INSERTED` entry block with the drops and a `GOTO`
 *     to the old entry (so back-edge iterations do not run them again);
 *   - emits the `implicit_drop` lint for every inserted drop;
 *   - grows `OwnInfo` for the appended blocks (a split block inherits its
 *     predecessor's exit state; a new entry block inherits the function's
 *     initial argument state);
 *   - renumbers the body with `sir_number` and verifies it with
 *     `sir_verify` (invariant I7). */

#include <stdlib.h>
#include <string.h>

#include "own_int.h"

typedef struct ElabEdgeGroup {
    SirBlock pred, succ;
    SirLocal *locals;
    size_t n, cap;
} ElabEdgeGroup;

typedef struct ElabNewBlock {
    SirBlock blk;
    bool is_entry;
    SirBlock pred;               /* state source for a split block */
} ElabNewBlock;

static bool apply_origin_has_source(const SirOrigin *org) {
    return org && (org->hir != SIR_NONE || org->hexpr != NULL);
}

static SirOrigin apply_body_origin(const SirBody *b) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.pos = b ? b->pos : (Pos){ 0, 0 };
    o.hir = b ? b->decl : SIR_NONE;
    o.defer = SIR_NONE;
    o.edge = 0;
    return o;
}

/* The origin of an inserted drop on PRED -> SUCC: the predecessor's
 * terminator origin when it names source, else its last source statement,
 * else the first source point of SUCC, else the body position. */
static SirOrigin edge_origin(const SirBody *b, SirBlock pred, SirBlock succ) {
    const SirBlockData *bd;
    uint32_t i;

    if (!b)
        return apply_body_origin(NULL);
    if (pred < b->nblocks) {
        bd = &b->blocks[pred];
        if (apply_origin_has_source(&bd->term.org))
            return bd->term.org;
        i = bd->nstmt;
        while (i-- > 0) {
            if (apply_origin_has_source(&bd->stmt[i].org))
                return bd->stmt[i].org;
        }
    }
    if (succ < b->nblocks) {
        bd = &b->blocks[succ];
        for (i = 0; i < bd->nstmt; i++) {
            if (apply_origin_has_source(&bd->stmt[i].org))
                return bd->stmt[i].org;
        }
        if (apply_origin_has_source(&bd->term.org))
            return bd->term.org;
    }
    return apply_body_origin(b);
}

static ElabEdgeGroup *group_get(ElabEdgeGroup **groups, size_t *n,
                                size_t *cap, SirBlock pred, SirBlock succ) {
    size_t i;

    for (i = 0; i < *n; i++) {
        if ((*groups)[i].pred == pred && (*groups)[i].succ == succ)
            return &(*groups)[i];
    }
    if (*n == *cap) {
        size_t c = *cap ? *cap * 2 : 8;

        *groups = (ElabEdgeGroup *)xrealloc(*groups, c * sizeof **groups);
        *cap = c;
    }
    memset(&(*groups)[*n], 0, sizeof **groups);
    (*groups)[*n].pred = pred;
    (*groups)[*n].succ = succ;
    return &(*groups)[(*n)++];
}

static void group_add_local(ElabEdgeGroup *g, SirLocal local) {
    size_t i;

    for (i = 0; i < g->n; i++)
        if (g->locals[i] == local)
            return;
    if (g->n == g->cap) {
        size_t cap = g->cap ? g->cap * 2 : 8;

        g->locals = (SirLocal *)xrealloc(g->locals, cap * sizeof *g->locals);
        g->cap = cap;
    }
    g->locals[g->n++] = local;
}

/* Reverse declaration order (the Q41/Q137 drop order). */
static void group_sort_desc(ElabEdgeGroup *g) {
    size_t i, j;

    for (i = 1; i < g->n; i++) {
        SirLocal v = g->locals[i];

        j = i;
        while (j > 0 && g->locals[j - 1] < v) {
            g->locals[j] = g->locals[j - 1];
            j--;
        }
        g->locals[j] = v;
    }
}

static SirTerm make_goto(SirOrigin org, SirBlock target) {
    SirTerm t;

    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_GOTO;
    t.org = org;
    t.u.go = target;
    return t;
}

static void append_drops(CheckCx *cx, SirBody *b, SirBlock blk,
                         const ElabEdgeGroup *g, SirBlock branch,
                         SirOrigin org) {
    size_t i;

    for (i = 0; i < g->n; i++) {
        SirStmt s;

        memset(&s, 0, sizeof s);
        s.kind = (uint8_t)ST_DROP;
        s.org = org;
        s.u.drop.place = sir_place_local(b, g->locals[i]);
        s.u.drop.dk = (uint8_t)DROP_INSERTED;
        sir_push_stmt(b, blk, s);
        own_report_implicit_drop(cx, b, g->locals[i], branch, g->succ,
                                 org.pos);
    }
}

/* True when PRED's terminator has a real successor other than SUCC. */
static bool term_has_other_succ(const SirBody *b, SirBlock pred,
                                SirBlock succ) {
    const SirTerm *t;
    uint32_t i;

    if (!b || pred >= b->nblocks)
        return false;
    t = &b->blocks[pred].term;
    switch (t->kind) {
    case TM_GOTO:
        return t->u.go != SIR_NONE && t->u.go != succ;
    case TM_CALL:
        return t->u.call.target != SIR_NONE && t->u.call.target != succ;
    case TM_SWITCH:
        if (t->u.sw.cases) {
            for (i = 0; i < t->u.sw.ncase; i++) {
                SirBlock to = t->u.sw.cases[i].target;

                if (to != SIR_NONE && to != succ)
                    return true;
            }
        }
        return t->u.sw.otherwise != SIR_NONE && t->u.sw.otherwise != succ;
    default:
        return false;
    }
}

/* Redirect every edge PRED -> SUCC to NEWBLK. */
static void redirect_edge(SirBody *b, SirBlock pred, SirBlock succ,
                          SirBlock newblk) {
    SirTerm *t;
    uint32_t i;
    bool cases_change = false;

    if (!b || pred >= b->nblocks)
        return;
    t = &b->blocks[pred].term;
    switch (t->kind) {
    case TM_GOTO:
        if (t->u.go == succ)
            t->u.go = newblk;
        break;
    case TM_CALL:
        if (t->u.call.target == succ)
            t->u.call.target = newblk;
        break;
    case TM_SWITCH:
        if (t->u.sw.cases) {
            for (i = 0; i < t->u.sw.ncase; i++) {
                if (t->u.sw.cases[i].target == succ) {
                    cases_change = true;
                    break;
                }
            }
        }
        if (cases_change && b->arena) {
            SirCase *cs = (SirCase *)arena_alloc(b->arena,
                                                 (size_t)t->u.sw.ncase * sizeof *cs);

            for (i = 0; i < t->u.sw.ncase; i++) {
                cs[i] = t->u.sw.cases[i];
                if (cs[i].target == succ)
                    cs[i].target = newblk;
            }
            t->u.sw.cases = cs;
        }
        if (t->u.sw.otherwise == succ)
            t->u.sw.otherwise = newblk;
        break;
    default:
        break;
    }
}

static void record_new_block(ElabNewBlock **nb, size_t *n, size_t *cap,
                             SirBlock blk, bool is_entry, SirBlock pred) {
    if (*n == *cap) {
        size_t c = *cap ? *cap * 2 : 8;

        *nb = (ElabNewBlock *)xrealloc(*nb, c * sizeof **nb);
        *cap = c;
    }
    (*nb)[*n].blk = blk;
    (*nb)[*n].is_entry = is_entry;
    (*nb)[*n].pred = pred;
    (*n)++;
}

int elab_apply(CheckCx *cx, SirBody *b, OwnInfo *own, OwnCx *oc,
               ElabPlan *p) {
    ElabEdgeGroup *groups = NULL;
    size_t ngroups = 0, capgroups = 0;
    ElabNewBlock *nb = NULL;
    size_t nnb = 0, capnb = 0;
    uint32_t old_nblocks, nloc;
    size_t i;
    int rc;

    if (!b || !own || !oc || !p)
        return 0;
    old_nblocks = p->old_nblocks ? p->old_nblocks : b->nblocks;
    nloc = b->nlocals;

    for (i = 0; i < p->nreq; i++) {
        ElabEdgeGroup *g = group_get(&groups, &ngroups, &capgroups,
                                     p->reqs[i].pred, p->reqs[i].succ);

        group_add_local(g, p->reqs[i].local);
    }
    for (i = 0; i < ngroups; i++)
        group_sort_desc(&groups[i]);

    for (i = 0; i < ngroups; i++) {
        ElabEdgeGroup *g = &groups[i];
        SirOrigin org;

        if (g->pred == SIR_NONE) {
            SirBlock nblk;
            SirOrigin borg = apply_body_origin(b);

            if (g->succ >= b->nblocks)
                continue;
            org = borg;
            nblk = sir_new_block(b);
            if (nblk == SIR_NONE)
                continue;
            b->blocks[nblk].flags |= BF_INSERTED;
            append_drops(cx, b, nblk, g, SIR_NONE, org);
            sir_set_term(b, nblk, make_goto(org, g->succ));
            if (b->entry == g->succ)
                b->entry = nblk;
            record_new_block(&nb, &nnb, &capnb, nblk, true, SIR_NONE);
            continue;
        }
        if (g->pred >= b->nblocks || g->succ >= b->nblocks)
            continue;
        org = edge_origin(b, g->pred, g->succ);
        if (term_has_other_succ(b, g->pred, g->succ)) {
            SirBlock nblk = sir_new_block(b);

            if (nblk == SIR_NONE)
                continue;
            b->blocks[nblk].flags |= BF_INSERTED;
            append_drops(cx, b, nblk, g, g->pred, org);
            sir_set_term(b, nblk, make_goto(org, g->succ));
            redirect_edge(b, g->pred, g->succ, nblk);
            record_new_block(&nb, &nnb, &capnb, nblk, false, g->pred);
        } else {
            append_drops(cx, b, g->pred, g, g->pred, org);
        }
    }

    if (b->nblocks > old_nblocks && nloc) {
        size_t oldn = (size_t)old_nblocks * nloc;
        size_t newn = (size_t)b->nblocks * nloc;

        if (own->entry) {
            own->entry = (OwnState *)base_realloc_n(own->entry, newn,
                                                    sizeof *own->entry,
                                                    "own info entry");
            memset(&own->entry[oldn], 0,
                   (newn - oldn) * sizeof *own->entry);
        }
        if (own->move_site) {
            size_t k;

            own->move_site = (SirPt *)base_realloc_n(own->move_site, newn,
                                                     sizeof *own->move_site,
                                                     "own info move site");
            for (k = oldn; k < newn; k++)
                own->move_site[k] = SIR_NONE;
        }
        for (i = 0; i < nnb; i++) {
            size_t row = (size_t)nb[i].blk * nloc;

            if (nb[i].blk >= b->nblocks)
                continue;
            if (nb[i].is_entry) {
                own_state_init(oc, own->entry ? &own->entry[row] : NULL,
                               own->move_site ? &own->move_site[row] : NULL);
            } else {
                size_t src = (size_t)nb[i].pred * nloc;

                if (own->entry && oc->out && nb[i].pred < old_nblocks)
                    memcpy(&own->entry[row], &oc->out[src],
                           (size_t)nloc * sizeof *own->entry);
                if (own->move_site && oc->out_site && nb[i].pred < old_nblocks)
                    memcpy(&own->move_site[row], &oc->out_site[src],
                           (size_t)nloc * sizeof *own->move_site);
            }
        }
    }

    for (i = 0; i < ngroups; i++)
        free(groups[i].locals);
    free(groups);
    free(nb);

    (void)sir_number(b);
    rc = sir_verify(b, NULL) != 0 ? 1 : 0;
    return rc;
}
