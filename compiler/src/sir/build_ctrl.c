/* Control-flow lowering for the HIR -> SIR builder (M5a a31):
 * `return`, `break`, `continue`, `?`, block tails and value blocks,
 * `trap`/`unreachable` terminators, and `unsafe` blocks.
 *
 * The rules come from spec/language.md §8.2 (blocks and block values),
 * §8.7 (`return`), §8.8 (`defer`), §8.9 (`unsafe`), §13.1 and §14.4
 * (`trap`/`unreachable`), spec/borrow-checker.md §10.3 (early exits run the
 * exit sequence of every scope they leave; traps and diverging calls run no
 * drop or `defer`), and compiler/docs/sir.md ("Statements", "Terminators",
 * "Unsafe boundary").
 *
 * `bld_ctrl` is the single entry point.  It takes exactly one of `s` (an
 * HS_* statement) or `e` (an HX_* expression) and, for a value expression,
 * `dst` (NULL when the value is discarded):
 *
 *   HS_RETURN      evaluate into `_0` unless the result type is void, run
 *                  bld_exit to depth 0 with BX_RETURN, then TM_RETURN.
 *   HS_BREAK       bld_exit to just above the target loop's BS_LOOP scope
 *   HS_CONTINUE    with BX_BREAK / BX_CONTINUE; the loop builder owns and
 *                  pops the loop scope itself.  The jump is a TM_GOTO to the
 *                  loop's brk/cont block.
 *   HS_BLOCK       delegate to bld_block (scope, statements and tail).
 *   HS_UNSAFE      ST_UNSAFE_BEGIN, the block, ST_UNSAFE_END, and SF_UNSAFE
 *                  on the statements and terminators inside.
 *   HX_BLOCK       value block: delegate tail/scope handling to bld_block;
 *                  an `unsafe { ... }` written in expression or tail
 *                  position carries F2_UNSAFE_BLOCK and gets the same
 *                  begin/end markers and flags.
 *   HX_CALL        a call of the prelude builtins `trap(msg)` or
 *                  `unreachable()` becomes TM_TRAP with trap kind explicit
 *                  (1, with its message operand) or unreachable (0).
 *   HX_TRY         `?` is rewritten in place to HX_MATCH by M3's check_try
 *                  (sema/sugar_try.c), whose early-exit arm is an HX_BLOCK
 *                  containing HS_RETURN, so the ordinary paths above lower
 *                  it.  A residual HX_TRY is an error node (for example the
 *                  `?` inside a `defer` body rejected by M3); if one is ever
 *                  handed to the builder it evaluates its operand and ends
 *                  the path as an unreachable trap instead of leaving an
 *                  unterminated block.
 *
 * `?`, `or`/`or else` and `break` in expression position all arrive as
 * ordinary HIR blocks/matches by the time the builder runs.  Jumps out of a
 * `defer` body were already diagnosed by M3 (stmt.c), so none is special
 * here.
 *
 * Known interface gaps of the a02 sirbuild.h, worked around without touching
 * the shared header:
 *   - `SirTerm.u.trap.trap_kind` has no shared enum; the numeric values are
 *     those of dump.c/docs/sir.md: 0 = unreachable, 1 = explicit.
 *   - `Bld` has no `in_unsafe` depth.  `ctrl_unsafe_region` records the
 *     statement/block ranges emitted while lowering the body and stamps
 *     SF_UNSAFE on their statements and terminators afterwards, skipping the
 *     ST_UNSAFE_BEGIN/END markers themselves.
 *   - M2's DK_LABEL HirDef carries no `ast` pointer; build_loop.c stamps the
 *     NK_LABEL node on it.  `break`/`continue` use that NodeId as the HirId,
 *     and fall back to the innermost loop if it is absent.
 *   - `bld_exit` pops the scopes it runs.  A `return` unwinds to depth 0
 *     (including BS_FN, so parameter drops run before TM_RETURN); break and
 *     continue unwind to the target loop depth + 1 so the loop builder's own
 *     pop_loop_scopes still owns the BS_LOOP scope.
 */

#include <string.h>

#include "sirbuild.h"

#include "sema/hir_core.h"
#include "syntax/ast.h"

/* Trap kinds printed by dump.c (`unreachable`, `explicit`, ...). */
enum { CTRL_TRAP_UNREACHABLE = 0, CTRL_TRAP_EXPLICIT = 1 };

/* M3's block body terminator kind before sir_set_term (body.c). */
#define CTRL_TERM_UNSET 0xFFu

/* ---- origins ---- */

/* A statement has no HirExpr of its own; bld_origin still supplies the
 * innermost defer-copy id.  Position and NodeId come from the statement,
 * and hexpr stays NULL because there is no expression node. */
static SirOrigin ctrl_stmt_origin(Bld *b, const HirStmt *s) {
    SirOrigin o = bld_origin(b, NULL);

    o.pos = s ? s->pos : o.pos;
    o.hir = (s && s->ast) ? (HirId)s->ast->id : SIR_NONE;
    o.hexpr = NULL;
    o.edge = 0;
    return o;
}

/* ---- operands ---- */

/* The absent operand used by `unreachable` and by internal trap
 * terminators: verifier and dump both recognize PB_LOCAL/SIR_NONE with
 * ty == NULL as missing (build_match.c uses the same shape). */
static SirOperand ctrl_absent_operand(void) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.place.base = PB_LOCAL;
    o.place.id = SIR_NONE;
    o.ty = NULL;
    return o;
}

/* ---- traps ---- */

static void ctrl_emit_trap(Bld *b, uint8_t trap_kind, SirOperand msg, SirOrigin org) {
    SirTerm t;

    if (!b || b->cur == SIR_NONE)
        return;
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_TRAP;
    t.org = org;
    t.u.trap.trap_kind = trap_kind;
    t.u.trap.msg = msg;
    bld_term(b, t);
}

/* 1 for the prelude `trap`, 0 for `unreachable`, -1 for any other call.  The
 * builtin is the prelude (provided-unit) function declaration of that name;
 * a local variable or user method that happens to be named `trap` is not a
 * builtin call and stays with build_call.c. */
static int ctrl_trap_kind(const HirExpr *e) {
    const HirExpr *cal;
    const HirDef *d = NULL;
    const char *nm;

    if (!e || e->kind != HX_CALL)
        return -1;
    cal = e->a;
    if (cal) {
        switch (cal->kind) {
        case HX_DEF:
        case HX_QUAL:
        case HX_MEMBER:
            d = cal->def;
            break;
        default:
            break;
        }
    }
    if (!d)
        d = e->def;
    if (!d || d->kind != DK_FN || !d->unit || !d->unit->provided || !d->name)
        return -1;
    nm = intern_str_any(d->name);
    if (!nm)
        return -1;
    if (strcmp(nm, "trap") == 0)
        return CTRL_TRAP_EXPLICIT;
    if (strcmp(nm, "unreachable") == 0)
        return CTRL_TRAP_UNREACHABLE;
    return -1;
}

/* A diverging builtin call: its argument (if any) is evaluated left to right
 * before the trap, then TM_TRAP ends the block with no successors and no
 * drop points (Q133, Q149).  `dst` is deliberately not assigned: no path
 * continues past the trap. */
static void ctrl_trap_call(Bld *b, const HirExpr *e, int kind) {
    SirOperand msg;

    if (!b || !e || b->cur == SIR_NONE)
        return;
    msg = ctrl_absent_operand();
    if (kind == CTRL_TRAP_EXPLICIT && e->list.n > 0 && e->list.v && e->list.v[0]) {
        msg = bld_operand(b, e->list.v[0]);
        if (b->cur == SIR_NONE)
            return;            /* the message expression itself diverged */
    }
    ctrl_emit_trap(b, (uint8_t)kind, msg, bld_origin(b, e));
}

/* ---- return ---- */

static bool ctrl_ty_void(const TyView *tv, SirTy ty) {
    if (!ty)
        return true;
    if (tv && tv->kind)
        return tv->kind(tv->cx, ty) == STK_VOID;
    return false;
}

/* `return e;` assigns the value to the return slot `_0` (a `void` result
 * has no value: an expression, if one appears in erroneous HIR, is still
 * evaluated for its side effects and discarded).  The exit sequence of every
 * open scope runs with edge kind BX_RETURN, including the function scope, so
 * owned parameters are dropped and `defer` bodies run before TM_RETURN.  A
 * return expression that diverges (a trap or a `diverges` call) leaves
 * `cur == SIR_NONE`; then neither the exit sequence nor TM_RETURN is emitted
 * (traps run no drops, §10.3).  The same holds when a copied `defer` body on
 * this exit traps. */
static void ctrl_return(Bld *b, const HirStmt *s) {
    SirOrigin org;
    SirTerm t;

    if (!b || !s || b->cur == SIR_NONE)
        return;
    if (s->e) {
        bool ret_void = true;

        if (b->body && b->body->nlocals > 0)
            ret_void = ctrl_ty_void(b->tv, b->body->locals[0].ty);
        if (ret_void) {
            bld_expr(b, s->e, NULL);
        } else {
            SirPlace ret = sir_place_local(b->body, 0);

            bld_expr(b, s->e, &ret);
        }
        org = bld_origin(b, s->e);
    } else {
        org = ctrl_stmt_origin(b, s);
    }
    if (b->cur == SIR_NONE)
        return;
    bld_exit(b, 0, BX_RETURN);
    if (b->cur == SIR_NONE)
        return;
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_RETURN;
    t.org = org;
    bld_term(b, t);
}

/* ---- break / continue ---- */

/* The target loop's HirId: the label definition stamped by build_loop.c
 * (a27), or SIR_NONE for an unlabelled jump. */
static HirId ctrl_label_id(const HirStmt *s) {
    if (!s || !s->def)
        return SIR_NONE;
    if (s->def->ast)
        return (HirId)s->def->ast->id;
    return SIR_NONE;
}

/* `break`/`continue`: run the exit sequence of every scope strictly inside
 * the target loop (exit edge BX_BREAK / BX_CONTINUE) and jump to the loop's
 * brk/cont block.  The BS_LOOP scope itself is kept for the loop builder,
 * which pops it when the loop exits; this matches bld_exit's pop semantics
 * and the loop builder's single pop after its body.  A jump whose target is
 * absent (only possible on HIR that M3 already rejected) terminates the
 * path with an unreachable trap so the CFG stays structurally valid. */
static void ctrl_jump(Bld *b, const HirStmt *s, bool is_continue) {
    BldScope *lp;
    SirOrigin org;
    SirBlock target;
    SirTerm t;
    uint32_t depth;

    if (!b || !s || b->cur == SIR_NONE)
        return;
    org = ctrl_stmt_origin(b, s);
    lp = bld_loop_find(b, ctrl_label_id(s));
    if (!lp && s->def)
        lp = bld_loop_find(b, SIR_NONE);
    if (!lp) {
        ctrl_emit_trap(b, (uint8_t)CTRL_TRAP_UNREACHABLE,
                       ctrl_absent_operand(), org);
        return;
    }
    depth = (uint32_t)(lp - b->scopes.v);
    target = is_continue ? lp->cont : lp->brk;
    bld_exit(b, depth + 1u, is_continue ? BX_CONTINUE : BX_BREAK);
    if (b->cur == SIR_NONE)
        return;                 /* a defer copy on this exit trapped */
    if (target == SIR_NONE) {
        ctrl_emit_trap(b, (uint8_t)CTRL_TRAP_UNREACHABLE,
                       ctrl_absent_operand(), org);
        return;
    }
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_GOTO;
    t.org = org;
    t.u.go = target;
    bld_term(b, t);
}

/* ---- unsafe regions ---- */

static void ctrl_mark_block_range(SirBody *sb, uint32_t blk, uint32_t from,
                                  uint32_t to, bool mark_term) {
    SirBlockData *bd;
    uint32_t j;

    if (!sb || blk >= sb->nblocks)
        return;
    bd = &sb->blocks[blk];
    if (from > bd->nstmt)
        from = bd->nstmt;
    if (to > bd->nstmt)
        to = bd->nstmt;
    for (j = from; j < to; j++) {
        uint8_t k = bd->stmt[j].kind;

        /* The region markers are delimiters, not statements inside it. */
        if (k == (uint8_t)ST_UNSAFE_BEGIN || k == (uint8_t)ST_UNSAFE_END)
            continue;
        bd->stmt[j].flags |= (uint8_t)SF_UNSAFE;
    }
    if (mark_term && bd->term.kind != (uint8_t)CTRL_TERM_UNSET)
        bd->term.flags |= (uint8_t)SF_UNSAFE;
}

/* Marks every statement and terminator emitted while lowering one `unsafe`
 * body.  `begin_blk`/`begin_idx` locate the ST_UNSAFE_BEGIN marker in the
 * block that was current on entry; `first_new` is the block count after the
 * marker, so every block at or above it was created inside the region.
 * `end_blk`/`end_idx` locate ST_UNSAFE_END when the body fell through; a
 * path that diverges emits no END and its terminator is inside the region. */
static void ctrl_mark_unsafe(Bld *b, uint32_t begin_blk, uint32_t begin_idx,
                             uint32_t first_new, bool end_emitted,
                             uint32_t end_blk, uint32_t end_idx) {
    SirBody *sb = b->body;
    uint32_t i;

    if (!sb || begin_blk >= sb->nblocks)
        return;
    for (i = first_new; i < sb->nblocks; i++) {
        uint32_t to = sb->blocks[i].nstmt;
        bool mark_term = true;

        if (end_emitted && i == end_blk) {
            to = end_idx;
            mark_term = false;  /* the continuation's terminator is outside */
        }
        ctrl_mark_block_range(sb, i, 0, to, mark_term);
    }
    /* Statements appended to the block holding BEGIN lie above the marker;
     * when END is in the same block, stop before it. */
    ctrl_mark_block_range(sb, begin_blk, begin_idx + 1u,
                          sb->blocks[begin_blk].nstmt,
                          !(end_emitted && begin_blk == end_blk));
}

/* Lower one `unsafe` block: emit ST_UNSAFE_BEGIN, lower the block (scope,
 * statements and tail through bld_block), emit ST_UNSAFE_END when the path
 * falls through, then stamp SF_UNSAFE on everything inside.  Owner locals
 * declared in the block are dropped by the block scope as usual (§10.3). */
static void ctrl_unsafe_region(Bld *b, const HirBlock *blk, SirPlace *dst,
                               SirOrigin org) {
    SirStmt st;
    uint32_t begin_blk, begin_idx, first_new;
    uint32_t end_blk = SIR_NONE, end_idx = 0;
    bool end_emitted = false;

    if (!b || !b->body || b->cur == SIR_NONE)
        return;
    begin_blk = b->cur;
    if (begin_blk >= b->body->nblocks)
        return;
    begin_idx = b->body->blocks[begin_blk].nstmt;

    memset(&st, 0, sizeof st);
    st.kind = (uint8_t)ST_UNSAFE_BEGIN;
    st.org = org;
    bld_emit(b, st);

    first_new = b->body->nblocks;
    if (blk)
        bld_block(b, blk, dst);

    if (b->cur != SIR_NONE && b->cur < b->body->nblocks) {
        end_blk = b->cur;
        end_idx = b->body->blocks[end_blk].nstmt;
        memset(&st, 0, sizeof st);
        st.kind = (uint8_t)ST_UNSAFE_END;
        st.org = org;
        bld_emit(b, st);
        end_emitted = true;
    }
    ctrl_mark_unsafe(b, begin_blk, begin_idx, first_new, end_emitted,
                     end_blk, end_idx);
}

/* ---- fallback for a residual HX_TRY ---- */

/* M3's check_try rewrites `?` in place to HX_MATCH; the only HX_TRY node
 * that can survive is the error-marked one from `?` inside a `defer` body
 * (stmt.c).  If such a body is ever lowered, keep the CFG well formed by
 * evaluating the operand (for its side effects, as far as the typed tree
 * allows) and ending the path with an unreachable trap. */
static void ctrl_residual_try(Bld *b, const HirExpr *e) {
    if (!b || !e || b->cur == SIR_NONE)
        return;
    if (e->a)
        bld_expr(b, e->a, NULL);
    if (b->cur != SIR_NONE)
        ctrl_emit_trap(b, (uint8_t)CTRL_TRAP_UNREACHABLE,
                       ctrl_absent_operand(), bld_origin(b, e));
}

/* ---- entry point ---- */

static SirPlace ctrl_absent_place(void) {
    SirPlace p;

    memset(&p, 0, sizeof p);
    p.base = PB_LOCAL;
    p.id = SIR_NONE;
    return p;
}

void bld_ctrl(Bld *b, const HirStmt *s, const HirExpr *e, SirPlace *dst) {
    if (!b)
        return;
    if (s && e)
        return;                 /* contract: exactly one of s/e is non-NULL */

    if (s) {
        switch (s->kind) {
        case HS_RETURN:
            ctrl_return(b, s);
            return;
        case HS_BREAK:
            ctrl_jump(b, s, false);
            return;
        case HS_CONTINUE:
            ctrl_jump(b, s, true);
            return;
        case HS_BLOCK:
            if (b->cur != SIR_NONE && s->then)
                bld_block(b, s->then, NULL);
            return;
        case HS_UNSAFE:
            if (b->cur != SIR_NONE) {
                SirOrigin org = ctrl_stmt_origin(b, s);

                ctrl_unsafe_region(b, s->then, NULL, org);
            }
            return;
        default:
            return;
        }
    }

    if (e) {
        switch (e->kind) {
        case HX_BLOCK: {
            bool unsafe_block = (e->flags2 & (uint32_t)F2_UNSAFE_BLOCK) != 0;

            if (b->cur == SIR_NONE)
                return;
            if (unsafe_block)
                ctrl_unsafe_region(b, e->block, dst, bld_origin(b, e));
            else if (e->block)
                bld_block(b, e->block, dst);
            return;
        }
        case HX_TRY:
            ctrl_residual_try(b, e);
            return;
        case HX_CALL: {
            int kind = ctrl_trap_kind(e);

            if (kind >= 0) {
                ctrl_trap_call(b, e, kind);
            } else {
                /* Not a trap builtin: this entry is not normally reached for
                 * ordinary calls (the dispatcher sends them to build_call.c),
                 * but delegating keeps a direct caller correct. */
                bld_call(b, e, dst ? *dst : ctrl_absent_place());
            }
            return;
        }
        default:
            return;
        }
    }
}
