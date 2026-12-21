/*
 * `if` / `else` lowering for the HIR -> SIR builder (M5a a26).
 *
 * Implements `bld_if` (sirbuild.h).  The entry receives a typed `HX_IF`
 * node (spec/language.md §8.2, §8.3; compiler/docs/sir.md "Terminators"
 * and "Builder rules"):
 *
 *   e->a  the condition (bool)
 *   e->b  the then branch: an HX_BLOCK, or a nested HX_IF in an `else if`
 *   e->c  the else branch: an HX_BLOCK, a nested HX_IF, or NULL for an
 *         `if` without `else` (statement form)
 *
 * `dst` is the place that receives the value of an expression-form `if`
 * (both branches lower their value straight into it, so the join block sees
 * the value whichever edge was taken); `dst == NULL` is statement position
 * and the branch values, if any, are discarded.
 *
 * Condition lowering follows the shape of build_loop.c's `lower_condition`:
 *
 *   - a literal `true`/`false` condition is a plain `TM_GOTO` to the taken
 *     edge, so the untaken edge does not exist at all (a literal `true`
 *     condition has no false edge; a literal `false` edge is omitted);
 *   - `a && b` and `a || b` lower to one `TM_SWITCH` per tested operand with
 *     short-circuit edges: the left operand jumps to a join block (or to
 *     the short-circuit target) and the right operand is tested there.  Each
 *     switch carries `cond` = the tested operand's HIR id and `cond_whole` =
 *     the outermost written condition, so M7 still sees `a && b` as a whole
 *     (SIR `SirTerm.u.sw`, docs/sir.md "TM_SWITCH details");
 *   - any other condition is one `TM_SWITCH` on the bool operand with case
 *     `1` -> true edge and `otherwise` -> false edge;
 *   - the temporaries of each tested operand live in a `BS_COND_TEMP`
 *     scope and are dropped before the switch terminator runs (Q140,
 *     spec/language.md §7.5).
 *
 * Blocks allocated for one `if` (in order): the then block, the else block
 * when there is an else branch, and the join block; short-circuit join
 * blocks created while lowering the condition follow them.  Each branch
 * that falls through is terminated by a `TM_GOTO` to the join block; the
 * join block becomes the current block on return, so statements after the
 * `if` are appended there even when both branches diverge (the join is then
 * simply unreachable and the unreachable_code lint reports what follows).
 *
 * The switches are plain `SW_IF` terminators; `loop` is `SIR_NONE` because
 * an `if` is not a loop condition.
 *
 * Interface notes (reported with this task): `sirbuild.h` fixes `bld_if` as
 * taking an `HirExpr` (HX_IF).  A statement-position `if` in the typed HIR
 * is `HS_IF` (condition in `e`, branches as `HirBlock *`), so the statement
 * dispatcher (build_expr.c) must present it as an HX_IF-shaped node (or
 * route it here through the same lowering); this file lowers whatever
 * HX_IF it is handed, statement or expression position.  `sir_verify`
 * requires every switch `otherwise` target to be a real block, so the "no
 * false edge" rule for a literal condition is expressed as a `TM_GOTO`
 * rather than a `TM_SWITCH` with an absent edge.
 */

#include <string.h>

#include "sirbuild.h"
#include "syntax/ast.h"

/* The condition being lowered: the Bld, the outermost written condition
 * (for `cond_whole`) and the switch origin fields shared by every test. */
typedef struct IfCond {
    Bld *b;
    const struct HirExpr *whole;
    uint8_t origin;          /* SwitchOrigin */
    uint32_t loop;           /* source loop id; SIR_NONE for an if */
} IfCond;

static HirId if_hir(const struct HirExpr *e) {
    /* HirId is the M1 NodeId of the node's AST.  Synthetic M3 nodes have no
     * AST of their own; 0 is the M1 "none" NodeId (build_loop.c does the
     * same for while/for conditions). */
    return (e && e->ast) ? (HirId)e->ast->id : 0;
}

/* bld_switch has no HirExpr argument, but the terminator origin still names
 * the tested condition node so M7 can read SirOrigin.hexpr for synthetic
 * nodes.  Install it on the block just terminated by bld_switch. */
static void if_set_switch_origin(Bld *b, SirBlock blk, const struct HirExpr *e) {
    if (!b || !b->body || blk == SIR_NONE || blk >= b->body->nblocks || !e)
        return;
    if (b->body->blocks[blk].term.kind != TM_SWITCH)
        return;
    b->body->blocks[blk].term.org = bld_origin(b, e);
}

/* Lowers the condition tests in `e` into branches to on_true / on_false.
 * `&&` and `||` become one SWITCH per tested operand with short-circuit
 * edges; each SWITCH carries its own operand as `cond` and the outermost
 * written condition as `cond_whole`.  A literal bool condition is a direct
 * GOTO (no switch, no untaken edge).  Condition temporaries are created in
 * a BS_COND_TEMP scope and dropped before the branch runs. */
static void lower_condition(IfCond *lc, const struct HirExpr *e,
                            SirBlock on_true, SirBlock on_false) {
    Bld *b = lc->b;

    if (!e) {
        /* Missing condition (already diagnosed by the typer): take the true
         * edge, as build_loop.c does for a missing loop condition. */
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
            /* a && b: a false leaves for on_false, a true evaluates b. */
            lower_condition(lc, e->a, mid, on_false);
            bld_set_cur(b, mid);
            lower_condition(lc, e->b, on_true, on_false);
        } else {
            /* a || b: a true leaves for on_true, a false evaluates b. */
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
                       if_hir(e), if_hir(lc->whole), lc->loop);
            if_set_switch_origin(b, swblk, e);
        }
    }
}

/* Lowers one branch into the current block.  A block branch opens its own
 * scope through bld_block; a nested HX_IF is an `else if` in expression
 * form and is lowered recursively (it installs its own join block as the
 * current block); any other expression is the branch value. */
static void lower_branch(Bld *b, const struct HirExpr *br, SirPlace *dst) {
    if (!br)
        return;
    if (br->kind == HX_BLOCK && br->block) {
        bld_block(b, br->block, dst);
        return;
    }
    if (br->kind == HX_IF) {
        bld_if(b, br, dst);
        return;
    }
    bld_expr(b, br, dst);
}

/* `bld_if`: HX_IF; dst NULL: statement position. */
void bld_if(Bld *b, const struct HirExpr *e, SirPlace *dst) {
    const struct HirExpr *cond;
    const struct HirExpr *then_e;
    const struct HirExpr *else_e;
    IfCond ic;
    SirBlock thenblk, elseblk, joinblk, on_false;

    if (!b || !b->body || !e)
        return;
    if (e->kind != HX_IF) {
        /* Not an if node: lower it as an ordinary expression so a caller
         * that routes a diagnostic placeholder here loses nothing. */
        bld_expr(b, e, dst);
        return;
    }

    cond = e->a;
    then_e = e->b;
    else_e = e->c;

    thenblk = bld_new_block(b);
    elseblk = else_e ? bld_new_block(b) : SIR_NONE;
    joinblk = bld_new_block(b);
    on_false = else_e ? elseblk : joinblk;

    memset(&ic, 0, sizeof ic);
    ic.b = b;
    ic.whole = cond;
    ic.origin = (uint8_t)SW_IF;
    ic.loop = SIR_NONE;

    {
        SirRegion reg;
        SirBlock cond_entry = b->cur;

        memset(&reg, 0, sizeof reg);
        reg.kind = (uint8_t)SREG_IF;
        reg.has_else = else_e ? 1 : 0;
        reg.origin = (uint8_t)SW_IF;
        reg.head = cond_entry;
        reg.thenb = thenblk;
        reg.elseb = elseblk;
        reg.join = joinblk;
        reg.exit = SIR_NONE;
        sir_add_region(b->body, reg);
    }

    /* Condition evaluation and the branch terminators.  This consumes the
     * current block: after it, cur is SIR_NONE (or the switch's block was
     * terminated).  The true edge is the then block; the false edge is the
     * else block, or the join block for an `if` without `else`. */
    lower_condition(&ic, cond, thenblk, on_false);

    /* Then branch.  It is lowered even when the condition is a literal
     * `false`: the block is then unreachable, still terminated, and the
     * unreachable-code pass (diverge_run) reports the dead branch. */
    bld_set_cur(b, thenblk);
    lower_branch(b, then_e, dst);
    if (b->cur != SIR_NONE)
        bld_goto(b, joinblk);

    /* Else branch (absent for a statement `if` without `else`). */
    if (else_e) {
        bld_set_cur(b, elseblk);
        lower_branch(b, else_e, dst);
        if (b->cur != SIR_NONE)
            bld_goto(b, joinblk);
    }

    /* Both branches join here; an expression-form `if` has written `dst` on
     * whichever branch ran.  The join block is current on return. */
    bld_set_cur(b, joinblk);
}
