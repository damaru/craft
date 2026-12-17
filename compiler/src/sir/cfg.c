/* SIR control-flow utilities: point numbering, successor/predecessor
 * queries, reverse postorder reachability and loop-header marking.
 *
 * A block is a sequence of statements followed by exactly one terminator.
 * Every terminator has at most one outgoing edge, except a switch, which has
 * one edge per case plus its `otherwise` edge.  A `SIR_NONE` target (a
 * diverging call, an omitted literal-false case) is not an edge, and a
 * `TM_RETURN` or `TM_TRAP` has no successors.
 *
 * Reference: compiler/docs/sir.md ("Points and numbering", "Terminators"). */

#include <stdlib.h>

#include "sir.h"

/* Successor iteration ---------------------------------------------------- */

/* Appends TARGET to OUT when OUT is non-NULL and the target is a real block.
 * Targets outside the body are ignored, so malformed SIR cannot make the CFG
 * walkers index out of range; sir_verify reports them separately. */
static void cfg_add_succ(const SirBody *b, SirBlock *out, uint32_t *n, SirBlock target) {
    if (target == SIR_NONE || target >= b->nblocks)
        return;
    if (out)
        out[*n] = target;
    (*n)++;
}

/* Collects the outgoing edges of T in terminator order (switch cases, then
 * otherwise).  OUT may be NULL to count the edges only. */
static uint32_t cfg_collect_succs(const SirBody *b, const SirTerm *t, SirBlock *out) {
    uint32_t n = 0, i;

    if (!b || !t)
        return 0;
    switch (t->kind) {
    case TM_GOTO:
        cfg_add_succ(b, out, &n, t->u.go);
        break;
    case TM_SWITCH:
        if (t->u.sw.cases) {
            for (i = 0; i < t->u.sw.ncase; i++)
                cfg_add_succ(b, out, &n, t->u.sw.cases[i].target);
        }
        cfg_add_succ(b, out, &n, t->u.sw.otherwise);
        break;
    case TM_CALL:
        cfg_add_succ(b, out, &n, t->u.call.target);
        break;
    case TM_RETURN:
    case TM_TRAP:
    default:
        break;
    }
    return n;
}

uint32_t sir_succs(const SirBody *b, SirBlock blk, SirBlock out[]) {
    if (!b || blk >= b->nblocks)
        return 0;
    return cfg_collect_succs(b, &b->blocks[blk].term, out);
}

/* A flat adjacency representation used by the DFS-based queries below. */
typedef struct {
    size_t *off;               /* nblocks + 1 offsets into `to` */
    SirBlock *to;
    size_t nedges;
} CfgAdj;

static void cfg_adj_build(const SirBody *b, CfgAdj *g) {
    size_t i, nb = b ? (size_t)b->nblocks : 0;

    g->off = base_calloc_n(nb + 1, sizeof *g->off, "cfg offsets");
    g->to = NULL;
    g->nedges = 0;
    for (i = 0; i < nb; i++) {
        uint32_t cnt = cfg_collect_succs(b, &b->blocks[i].term, NULL);

        g->off[i + 1] = g->off[i] + cnt;
    }
    g->nedges = g->off[nb];
    g->to = base_calloc_n(g->nedges ? g->nedges : 1, sizeof *g->to, "cfg successors");
    for (i = 0; i < nb; i++) {
        uint32_t cnt = cfg_collect_succs(b, &b->blocks[i].term, g->to + g->off[i]);

        (void)cnt;
    }
}

static void cfg_adj_free(CfgAdj *g) {
    free(g->off);
    free(g->to);
    g->off = NULL;
    g->to = NULL;
    g->nedges = 0;
}

/* Predecessor CSR -------------------------------------------------------- */

/* Allocates *FIRST (nblocks + 1 offsets) and *LIST (one entry per edge) in
 * the body arena, so callers do not free them.  Predecessors of a block are
 * listed in ascending source-block order. */
void sir_preds(const SirBody *b, uint32_t **first, SirBlock **list) {
    Arena *a;
    CfgAdj g;
    uint32_t *f, *cursor;
    SirBlock *l;
    uint32_t i, nb;
    size_t total, e;

    if (first)
        *first = NULL;
    if (list)
        *list = NULL;
    if (!first || !list || !b)
        return;
    a = ((SirBody *)b)->arena;
    nb = b->nblocks;
    cfg_adj_build(b, &g);
    f = arena_alloc(a, ((size_t)nb + 1) * sizeof *f);
    for (e = 0; e < g.nedges; e++)
        f[(uint32_t)g.to[e] + 1]++;
    for (i = 0; i < nb; i++)
        f[i + 1] += f[i];
    total = f[nb];
    l = total ? arena_alloc(a, total * sizeof *l) : NULL;
    if (total) {
        cursor = base_calloc_n(nb, sizeof *cursor, "cfg preds");
        for (i = 0; i < nb; i++)
            cursor[i] = f[i];
        for (i = 0; i < nb; i++) {
            for (e = g.off[i]; e < g.off[i + 1]; e++)
                l[cursor[g.to[e]]++] = i;
        }
        free(cursor);
    }
    cfg_adj_free(&g);
    *first = f;
    *list = l;
}

/* Reverse postorder (reachability) ---------------------------------------- */

/* Writes the blocks reachable from the entry in reverse postorder into ORDER
 * (which has room for nblocks entries) and their count into *N.  Blocks not
 * reachable from the entry are omitted; a body without a valid entry has no
 * reachable blocks.  Successors are visited in terminator order, so the
 * result is deterministic. */
void sir_rpo(const SirBody *b, SirBlock *order, uint32_t *n) {
    typedef struct { size_t blk, next; } Frame;
    CfgAdj g;
    uint8_t *state;
    Frame *stack;
    size_t sp = 0, i, nb;
    uint32_t npost = 0;

    if (n)
        *n = 0;
    if (!b || !order || !n || b->nblocks == 0 || b->entry == SIR_NONE || b->entry >= b->nblocks)
        return;
    cfg_adj_build(b, &g);
    nb = b->nblocks;
    state = base_calloc_n(nb, 1, "cfg rpo state");
    stack = base_calloc_n(nb, sizeof *stack, "cfg rpo stack");
    state[b->entry] = 1;
    stack[sp].blk = b->entry;
    stack[sp].next = g.off[b->entry];
    sp++;
    while (sp) {
        Frame *fr = &stack[sp - 1];

        if (fr->next < g.off[fr->blk + 1]) {
            SirBlock w = g.to[fr->next++];

            if (!state[w]) {
                state[w] = 1;
                stack[sp].blk = w;
                stack[sp].next = g.off[w];
                sp++;
            }
        } else {
            order[npost++] = (SirBlock)fr->blk;
            state[fr->blk] = 2;
            sp--;
        }
    }
    for (i = 0; i < npost / 2; i++) {
        SirBlock tmp = order[i];

        order[i] = order[npost - 1 - i];
        order[npost - 1 - i] = tmp;
    }
    *n = npost;
    free(stack);
    free(state);
    cfg_adj_free(&g);
}

/* Loop headers ----------------------------------------------------------- */

/* Marks every target of a DFS back edge with BF_LOOP_HEADER.  The DFS starts
 * at the entry and visits successors in terminator order; an edge to a block
 * that is still active on the DFS stack is a back edge.  Existing flags are
 * kept (the builder may already have marked a source-level loop header). */
void sir_mark_loop_headers(SirBody *b) {
    typedef struct { size_t blk, next; } Frame;
    CfgAdj g;
    uint8_t *state;
    Frame *stack;
    size_t sp = 0, nb;

    if (!b || b->nblocks == 0 || b->entry == SIR_NONE || b->entry >= b->nblocks)
        return;
    cfg_adj_build(b, &g);
    nb = b->nblocks;
    state = base_calloc_n(nb, 1, "cfg dfs state");
    stack = base_calloc_n(nb, sizeof *stack, "cfg dfs stack");
    state[b->entry] = 1;
    stack[sp].blk = b->entry;
    stack[sp].next = g.off[b->entry];
    sp++;
    while (sp) {
        Frame *fr = &stack[sp - 1];

        if (fr->next < g.off[fr->blk + 1]) {
            SirBlock w = g.to[fr->next++];

            if (!state[w]) {
                state[w] = 1;
                stack[sp].blk = w;
                stack[sp].next = g.off[w];
                sp++;
            } else if (state[w] == 1) {
                b->blocks[w].flags |= BF_LOOP_HEADER;
            }
        } else {
            state[fr->blk] = 2;
            sp--;
        }
    }
    free(stack);
    free(state);
    cfg_adj_free(&g);
}

/* Point numbering -------------------------------------------------------- */

/* Assigns each statement and each terminator a SirPt, block by block in
 * block-index order: a block's statements take its first nstmt points and
 * its terminator takes the next one.  Sets each block's `first` and the
 * body's `npoints` and returns npoints. */
uint32_t sir_number(SirBody *b) {
    uint32_t pt = 0, i;

    if (!b)
        return 0;
    for (i = 0; i < b->nblocks; i++) {
        b->blocks[i].first = pt;
        pt += b->blocks[i].nstmt;
        pt += 1;               /* the terminator's point */
    }
    b->npoints = pt;
    return pt;
}
