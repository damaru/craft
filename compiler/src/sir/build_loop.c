#include <string.h>

/*
 * Loop lowering for the HIR -> SIR builder:
 *   `while`, the C-style `for`, loop labels, loop-header marking.
 *
 * `break` and `continue` statements are lowered by build_ctrl.c; they find
 * the target loop through `bld_loop_find` and jump to the `brk`/`cont`
 * blocks installed on the BS_LOOP scope here. Loop labels wrap the loop in
 * an HS_LABEL statement, so bld_loop unwraps the label chain and installs
 * the label on the loop's scope instead of lowering the wrapper as a
 * statement of its own. A label around a non-loop statement is left to the
 * ordinary statement dispatcher (no goto target is built here; that is
 * build_goto.c's job).
 *
 * SIR reference: compiler/docs/sir.md ("Terminators", "Statements",
 * "Static drop elaboration"); borrow rules: spec/borrow-checker.md §10.7.
 */

#include "sirbuild.h"

#include "syntax/ast.h"

/* A condition test needs the whole written condition for `cond_whole` even
 * when `&&`/`||` is lowered into one SWITCH per operand. */
typedef struct LoopCond {
    Bld *b;
    const struct HirExpr *whole;
    uint8_t origin;          /* SwitchOrigin */
    uint32_t loop;           /* source loop id for condition provenance */
} LoopCond;

static HirId expr_hir(const struct HirExpr *e) {
    /* HirId is the parser NodeId of the node's AST. Synthetic typeck nodes have no
     * AST of their own; 0 is the parser "none" NodeId. */
    return (e && e->ast) ? (HirId)e->ast->id : 0;
}

static bool stmt_is_for_in(const struct HirStmt *s) {
    return s && s->ast && s->ast->kind == NK_FOR_IN;
}

/* HS_LABEL's body block holds the labelled statement. A label on a loop
 * wraps the loop's statement alone; return NULL for an empty or multi-item
 * label block so the caller falls back to ordinary statement lowering. */
static const struct HirStmt *label_inner_stmt(const struct HirStmt *s) {
    const HirBlock *b;

    if (!s || s->kind != HS_LABEL)
        return NULL;
    b = s->then;
    if (!b || b->tail || b->stmts.n != 1)
        return NULL;
    return b->stmts.v[0];
}

/* Label identity used by BldScope.label and bld_loop_find. sema builds the
 * DK_LABEL HirDef without linking it to its NK_LABEL node; stamp the node in
 * that case so the label has a NodeId that `break`/`continue` (and later
 * `goto`) can resolve. */
static HirId label_hir(const struct HirStmt *s) {
    if (!s || s->kind != HS_LABEL)
        return SIR_NONE;
    if (s->def && !s->def->ast && s->ast)
        s->def->ast = s->ast;
    if (s->def && s->def->ast)
        return (HirId)s->def->ast->id;
    if (s->ast)
        return (HirId)s->ast->id;
    return SIR_NONE;
}

static void collect_labels(const struct HirStmt *s, HirId *out, uint32_t n) {
    uint32_t i = 0;
    const struct HirStmt *t = s;

    while (t && t->kind == HS_LABEL && i < n) {
        out[i++] = label_hir(t);
        t = label_inner_stmt(t);
    }
    while (i < n)
        out[i++] = SIR_NONE;
}

/* bld_switch has no HirExpr argument, but the terminator origin still names
 * the tested condition node (proof reads SirOrigin.hexpr for synthetic nodes).
 * Install it on the block just terminated by bld_switch. */
static void set_switch_origin(Bld *b, SirBlock blk, const struct HirExpr *e) {
    if (!b || !b->body || blk == SIR_NONE || blk >= b->body->nblocks || !e)
        return;
    if (b->body->blocks[blk].term.kind != TM_SWITCH)
        return;
    b->body->blocks[blk].term.org = bld_origin(b, e);
}

/* Lowers the condition tests in `e` into branches to ON_TRUE / ON_FALSE.
 * `&&` and `||` become one SWITCH per tested operand with short-circuit
 * edges; each SWITCH carries its own operand as `cond` and the outermost
 * written condition as `cond_whole`. Condition temporaries live in a
 * BS_COND_TEMP scope and are dropped before the branch runs. */
static void lower_condition(LoopCond *lc, const struct HirExpr *e,
                            SirBlock on_true, SirBlock on_false) {
    Bld *b = lc->b;

    if (!e) {
        bld_goto(b, on_true);
        return;
    }
    if (e->kind == HX_BOOL) {
        bld_goto(b, e->lit.u.b ? on_true : on_false);
        return;
    }
    if (e->kind == HX_BINARY && (e->op == BIN_LAND || e->op == BIN_LOR)) {
        SirBlock mid = bld_new_block(b);

        if (e->op == BIN_LAND) {
            lower_condition(lc, e->a, mid, on_false);
            bld_set_cur(b, mid);
            lower_condition(lc, e->b, on_true, on_false);
        } else {
            lower_condition(lc, e->a, on_true, mid);
            bld_set_cur(b, mid);
            lower_condition(lc, e->b, on_true, on_false);
        }
        return;
    }

    bld_scope_push(b, BS_COND_TEMP, SIR_NONE);
    {
        SirOperand discr = bld_operand(b, e);

        bld_scope_pop(b);
        {
            SirBlock swblk = b->cur;
            SirCase *cs = (SirCase *)arena_alloc(b->a, sizeof *cs);

            cs[0].value = 1;
            cs[0].target = on_true;
            bld_switch(b, discr, cs, 1, on_false, lc->origin,
                       expr_hir(e), expr_hir(lc->whole), lc->loop);
            set_switch_origin(b, swblk, e);
        }
    }
}

/* Pushes one BS_LOOP scope and points break/continue at the loop targets.
 * More than one label on the same loop is represented by nested BS_LOOP
 * scopes sharing those targets. */
static void push_loop_scope(Bld *b, HirId label, SirBlock cont, SirBlock brk) {
    BldScope *sc;

    bld_scope_push(b, BS_LOOP, label);
    sc = bld_scope_top(b);
    if (sc) {
        sc->brk = brk;
        sc->cont = cont;
    }
}

static void pop_loop_scopes(Bld *b, uint32_t n) {
    uint32_t i;

    for (i = 0; i < n; i++)
        bld_scope_pop(b);
}

static void build_while(Bld *b, const struct HirStmt *s,
                        const HirId *labels, uint32_t nlabels) {
    uint32_t loop_id = s->ast ? (uint32_t)s->ast->id : (uint32_t)SIR_NONE;
    bool always = !s->e ||
                  (s->e->kind == HX_BOOL && s->e->lit.u.b);
    SirBlock head = bld_new_block(b);
    SirBlock body = always ? head : bld_new_block(b);
    SirBlock exit = bld_new_block(b);
    uint32_t pushed = nlabels ? nlabels : 1;
    uint32_t i;

    b->body->blocks[head].flags |= BF_LOOP_HEADER;
    for (i = 0; i < pushed; i++)
        push_loop_scope(b, labels ? labels[i] : SIR_NONE, head, exit);

    bld_goto(b, head);
    bld_set_cur(b, head);
    {
        SirRegion reg;

        memset(&reg, 0, sizeof reg);
        reg.kind = (uint8_t)SREG_LOOP;
        reg.origin = (uint8_t)SW_WHILE;
        reg.head = head;
        reg.thenb = body;
        reg.elseb = head;
        reg.join = SIR_NONE;
        reg.exit = exit;
        sir_add_region(b->body, reg);
    }
    if (!always) {
        LoopCond lc;

        lc.b = b;
        lc.whole = s->e;
        lc.origin = (uint8_t)SW_WHILE;
        lc.loop = loop_id;
        /* A non-true condition branches to the body on true and leaves the
         * loop on false. A literal `true` condition has no false edge. */
        lower_condition(&lc, s->e, body, exit);
        bld_set_cur(b, body);
    }

    bld_block(b, s->then, NULL);
    if (b->cur != SIR_NONE)
        bld_goto(b, head);

    bld_set_cur(b, exit);
    pop_loop_scopes(b, pushed);
}

static void build_cfor(Bld *b, const struct HirStmt *s,
                       const HirId *labels, uint32_t nlabels) {
    const struct HirStmt *init = (const struct HirStmt *)(const void *)s->init;
    const struct HirStmt *step = s->step;
    uint32_t loop_id = s->ast ? (uint32_t)s->ast->id : (uint32_t)SIR_NONE;
    bool always = !s->e ||
                  (s->e->kind == HX_BOOL && s->e->lit.u.b);
    SirBlock head = bld_new_block(b);
    SirBlock body = always ? head : bld_new_block(b);
    SirBlock stepblk = step ? bld_new_block(b) : SIR_NONE;
    SirBlock exit = bld_new_block(b);
    SirBlock cont = step ? stepblk : head;
    uint32_t pushed = nlabels ? nlabels : 1;
    uint32_t i;
    bool init_scope = init != NULL;

    b->body->blocks[head].flags |= BF_LOOP_HEADER;

    /* The C-for initialiser is in scope for the condition, body and step and
     * is dropped when the loop exits (including through `break`). It lives
     * in an ordinary enclosing scope below the BS_LOOP scopes, so every exit
     * (condition false, `break`, or fall-through) shares the single drop
     * sequence emitted at the loop exit block. */
    if (init_scope) {
        bld_scope_push(b, BS_BLOCK, SIR_NONE);
        if (init)
            bld_stmt(b, init);
    }
    for (i = 0; i < pushed; i++)
        push_loop_scope(b, labels ? labels[i] : SIR_NONE, cont, exit);

    bld_goto(b, head);
    bld_set_cur(b, head);
    {
        SirRegion reg;

        memset(&reg, 0, sizeof reg);
        reg.kind = (uint8_t)SREG_LOOP;
        reg.origin = (uint8_t)SW_CFOR;
        reg.head = head;
        reg.thenb = body;
        reg.elseb = cont;
        reg.join = SIR_NONE;
        reg.exit = exit;
        sir_add_region(b->body, reg);
    }
    if (!always) {
        LoopCond lc;

        lc.b = b;
        lc.whole = s->e;
        lc.origin = (uint8_t)SW_CFOR;
        lc.loop = loop_id;
        lower_condition(&lc, s->e, body, exit);
        bld_set_cur(b, body);
    }

    bld_block(b, s->then, NULL);
    if (b->cur != SIR_NONE) {
        if (step)
            bld_goto(b, stepblk);
        else
            bld_goto(b, head);
    }

    /* A `continue` reaches the step block even when no path falls out of the
     * body, so the step is always lowered and terminates its block. */
    if (step) {
        bld_set_cur(b, stepblk);
        bld_stmt(b, step);
        if (b->cur != SIR_NONE)
            bld_goto(b, head);
    }

    bld_set_cur(b, exit);
    pop_loop_scopes(b, pushed);
    if (init_scope)
        bld_scope_pop(b);
}

void bld_loop(Bld *b, const struct HirStmt *s) {
    const struct HirStmt *t;
    uint32_t nlab = 0;
    HirId *labels = NULL;

    if (!b || !s)
        return;

    t = s;
    while (t && t->kind == HS_LABEL) {
        (void)label_hir(t);
        nlab++;
        t = label_inner_stmt(t);
    }
    if (!t) {
        /* The label chain wraps a block with several statements or a tail;
         * build_goto.c defines the labels and lowers the block. */
        bld_goto_stmt(b, s);
        return;
    }

    if (t->kind == HS_FOR && stmt_is_for_in(t)) {
        /* Built-in range/element and iterator `for` belong to build_for.c.
         * Its entry takes no label; a labelled for-in cannot pass its label
         * through this header (see the report). */
        bld_for(b, t);
        return;
    }
    if (t->kind != HS_WHILE && t->kind != HS_FOR) {
        /* An HS_LABEL on a non-loop statement: build_goto.c defines the
         * label target and lowers the labelled statement. */
        bld_goto_stmt(b, s);
        return;
    }
    if (nlab) {
        labels = (HirId *)arena_alloc(b->a, (size_t)nlab * sizeof *labels);
        collect_labels(s, labels, nlab);
    }
    if (t->kind == HS_WHILE)
        build_while(b, t, labels, nlab);
    else
        build_cfor(b, t, labels, nlab);
}
