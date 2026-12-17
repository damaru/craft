/* M5d d15: `setjmp` positions and the owner/`defer` rule (spec/errors.md §5,
 * spec/language.md §15.2 E407; compiler/docs/sir.md "Unsafe boundary").
 *
 * The SIR keeps the HIR expression pointer of every statement/terminator in
 * SirOrigin.hexpr.  A setjmp call is a TM_CALL of IN_SETJMP; its result is
 * written to a local, and the C99 7.13.1.1 positions are exactly the value
 * uses that can flow from that local to a condition:
 *
 *   - no use at all: an expression statement on its own;
 *   - a direct discriminant of an SW_IF / SW_WHILE / SW_MATCH switch whose
 *     tested condition is the whole written condition (cond == cond_whole),
 *     for a match only when the switch is the match on the setjmp value;
 *   - one comparison with an integer constant expression (BIN_EQ/NE/LT/LE/
 *     GT/GE against an SO_CONST operand) or one `!` (UN_NOT), whose result
 *     then flows to an if/while condition in the same way.
 *
 * Any other read of the result (an assignment value, an argument, a cast, a
 * binding pattern, a range test, arithmetic, `&&`/`||` context, a return)
 * is E407.  A match on setjmp is also rejected when a guard switch on a
 * different temporary names the same scrutinee, which is how build_match
 * lowers an arm guard.
 *
 * Transparent `unsafe { setjmp(...) }`: when the call is wrapped in unsafe
 * region markers inside its block, the markers must be a single region with
 * no nested marker and no extra statement (an argument-evaluation temporary
 * is allowed), and the region must end in the call's continuation block
 * before any other statement.  A block with a declaration or another
 * expression beside setjmp is therefore E407.
 *
 * A function that calls setjmp anywhere may not declare an owner local
 * (`LF_OWNER` / `LF_NEEDS_DROP`; parameters and the return slot are not
 * declared locals) or contain a defer (a ST_DEFER_ARM marker, a copied
 * defer statement with org.defer set, or body->ndefers). */

#include <stdio.h>
#include <string.h>

#include "unsafe_setjmp.h"

#include "check.h"
#include "intern.h"
#include "base/codes.h"
#include "sema/hir.h"
#include "sema/hir_core.h"
#include "sir/intrin.h"
#include "syntax/ast.h"

/* ---- small queries ---- */

static bool sj_is_call(const SirTerm *t) {
    return t && t->kind == (uint8_t)TM_CALL &&
           t->u.call.callee.kind == (uint8_t)CL_INTRINSIC &&
           t->u.call.callee.intrinsic == (uint16_t)IN_SETJMP;
}

bool unsafe_setjmp_in_body(const SirBody *b) {
    uint32_t i;

    if (!b || !b->blocks)
        return false;
    for (i = 0; i < b->nblocks; i++)
        if (sj_is_call(&b->blocks[i].term))
            return true;
    return false;
}

static bool op_reads_local(const SirOperand *op, SirLocal l) {
    if (!op || (op->kind != (uint8_t)SO_COPY && op->kind != (uint8_t)SO_MOVE))
        return false;
    if (op->place.base != (uint8_t)PB_LOCAL)
        return false;
    return op->place.id == l;
}

static bool place_root_is(const SirPlace *p, SirLocal l) {
    return p && p->base == (uint8_t)PB_LOCAL && p->id == l;
}

static bool place_has_key(const SirPlace *p, SirLocal l) {
    uint32_t i, n;

    if (!p || !p->proj)
        return false;
    n = p->nproj;
    for (i = 0; i < n; i++)
        if (p->proj[i].key == l)
            return true;
    return false;
}

static bool place_reads_local(const SirPlace *p, SirLocal l) {
    if (!p)
        return false;
    return place_root_is(p, l) || place_has_key(p, l);
}

static bool rv_reads_local(const SirRvalue *rv, SirLocal l) {
    uint32_t i;

    if (!rv)
        return false;
    if (rv->ops) {
        for (i = 0; i < rv->n; i++)
            if (op_reads_local(&rv->ops[i], l))
                return true;
    }
    switch (rv->kind) {
    case RV_REF:
    case RV_LEN:
    case RV_DISCR:
        if (place_reads_local(&rv->place, l))
            return true;
        break;
    default:
        break;
    }
    return false;
}

static bool cmp_op(uint8_t op) {
    switch ((BinOp)op) {
    case BIN_EQ: case BIN_NE: case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE:
        return true;
    default:
        return false;
    }
}

static SirLocal place_whole_local(const SirPlace *p, const SirBody *b) {
    if (!b || !p || p->base != (uint8_t)PB_LOCAL || p->id >= b->nlocals)
        return SIR_NONE;
    if (p->proj && p->nproj != 0)
        return SIR_NONE;
    return p->id;
}

static const char *sj_local_name(const SirBody *b, SirLocal l) {
    const char *p;

    if (!b || l >= b->nlocals)
        return "?";
    p = b->locals[l].name ? intern_str_any(b->locals[l].name) : NULL;
    return p && p[0] ? p : "?";
}

/* ---- switch validity ---- */

static bool sj_switch_whole(const SirTerm *t) {
    return t && t->kind == (uint8_t)TM_SWITCH &&
           t->u.sw.cond == t->u.sw.cond_whole;
}

/* Does ORIGIN name PRODUCER?  A transparent `unsafe { expr }` block is the
 * expression expr, so its HIR block origin matches the tail's node. */
static bool sj_origin_is(const HirExpr *origin, const HirExpr *producer) {
    if (!origin || !producer)
        return true;
    if (origin == producer)
        return true;
    if (origin->kind == HX_BLOCK &&
        (origin->flags2 & (uint32_t)F2_UNSAFE_BLOCK) &&
        origin->block && origin->block->tail == producer)
        return true;
    return false;
}

static bool sj_origin_same(const HirExpr *a, const HirExpr *b) {
    if (!a || !b)
        return false;
    if (a == b)
        return true;
    if (a->kind == HX_BLOCK &&
        (a->flags2 & (uint32_t)F2_UNSAFE_BLOCK) &&
        a->block && a->block->tail == b)
        return true;
    if (b->kind == HX_BLOCK &&
        (b->flags2 & (uint32_t)F2_UNSAFE_BLOCK) &&
        b->block && b->block->tail == a)
        return true;
    return false;
}

/* Is there a match switch on a different temporary whose origin names the
 * same scrutinee?  build_match lowers a guarded arm that way. */
static bool sj_match_guard_switch(const SirBody *b, const SirTerm *self,
                                  const HirExpr *scrut, SirLocal l) {
    uint32_t i;

    if (!b || !b->blocks || !scrut)
        return false;
    for (i = 0; i < b->nblocks; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t == self || t->kind != (uint8_t)TM_SWITCH)
            continue;
        if (t->u.sw.origin_kind != (uint8_t)SW_MATCH)
            continue;
        if (!sj_origin_same(t->org.hexpr, scrut))
            continue;
        if (!op_reads_local(&t->u.sw.discr, l))
            return true;
    }
    return false;
}

/* A direct condition/scrutinee switch on L.  ALLOW_MATCH is true only at
 * the top level (a match on setjmp itself, not on a comparison result). */
static bool sj_switch_ok(const SirBody *b, const SirTerm *t, SirLocal l,
                         const HirExpr *producer, bool allow_match) {
    uint8_t kind;
    const SirPlace *dp;

    if (!sj_switch_whole(t))
        return false;
    if (!op_reads_local(&t->u.sw.discr, l))
        return false;
    dp = &t->u.sw.discr.place;
    if (dp->proj && dp->nproj != 0)
        return false;
    kind = t->u.sw.origin_kind;
    if (kind != (uint8_t)SW_IF && kind != (uint8_t)SW_WHILE &&
        kind != (uint8_t)SW_MATCH)
        return false;
    if (kind == (uint8_t)SW_MATCH && !allow_match)
        return false;
    if (!sj_origin_is(t->org.hexpr, producer))
        return false;
    if (kind == (uint8_t)SW_MATCH &&
        sj_match_guard_switch(b, t, producer, l))
        return false;
    return true;
}

/* ---- result-use chain ---- */

/* Validate that the value of L is used only in a C99 7.13.1.1 position.
 * PRODUCER is the HIR expression that produced L (the call, comparison or
 * `!` node).  ALLOW_DEAD permits L to have no uses (only for the call's own
 * expression-statement position).  ALLOW_MATCH permits a direct match
 * switch (only at the top level).  DEPTH bounds nested `!`. */
static bool sj_value_ok(const SirBody *b, SirLocal l, const HirExpr *producer,
                        bool allow_dead, bool allow_match, int depth) {
    uint32_t bi;
    bool consumer_seen = false;

    if (!b || !b->blocks || l == SIR_NONE || l >= b->nlocals)
        return false;
    if (b->locals[l].flags & (uint16_t)LF_RET)
        return false;
    if (depth > 8)
        return false;
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirBlockData *bd = &b->blocks[bi];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];

            if (s->kind == (uint8_t)ST_ASSIGN) {
                const SirPlace *dst = &s->u.assign.dst;
                const SirRvalue *rv = &s->u.assign.rv;
                bool reads = rv_reads_local(rv, l);
                bool dst_bad = place_has_key(dst, l) ||
                               (place_root_is(dst, l) &&
                                dst->proj && dst->nproj != 0);

                if (!reads && !dst_bad)
                    continue;
                if (consumer_seen)
                    return false;
                consumer_seen = true;
                if (dst_bad)
                    return false;
                if (rv->kind == (uint8_t)RV_BINARY && cmp_op(rv->sub) &&
                    rv->n == 2 && rv->ops) {
                    const SirOperand *a = &rv->ops[0];
                    const SirOperand *c = &rv->ops[1];
                    bool ok_a = (op_reads_local(a, l) &&
                                 c->kind == (uint8_t)SO_CONST) ||
                                (op_reads_local(c, l) &&
                                 a->kind == (uint8_t)SO_CONST);

                    if (!ok_a)
                        return false;
                } else if (rv->kind == (uint8_t)RV_UNARY &&
                           (UnOp)rv->sub == UN_NOT && rv->n == 1 && rv->ops &&
                           op_reads_local(&rv->ops[0], l)) {
                    /* allowed */
                } else {
                    return false;
                }
                {
                    SirLocal y = place_whole_local(dst, b);

                    if (y == SIR_NONE || y == l)
                        return false;
                    /* a comparison/negation in a C99 position is a
                     * condition temporary, never a user variable */
                    if (!(b->locals[y].flags & (uint16_t)LF_TEMP) ||
                        (b->locals[y].flags & (uint16_t)LF_RET))
                        return false;
                    if (!sj_value_ok(b, y, s->org.hexpr, false, false,
                                     depth + 1))
                        return false;
                }
            } else if (s->kind == (uint8_t)ST_DROP) {
                if (place_reads_local(&s->u.drop.place, l))
                    return false;
            } else if (s->kind == (uint8_t)ST_FREE ||
                       s->kind == (uint8_t)ST_CONSUME) {
                if (place_reads_local(&s->u.place, l))
                    return false;
            }
        }

        /* Terminator reads of L. */
        {
            const SirTerm *t = &bd->term;

            if (t->kind == (uint8_t)TM_SWITCH) {
                if (op_reads_local(&t->u.sw.discr, l)) {
                    if (consumer_seen)
                        return false;
                    consumer_seen = true;
                    if (!sj_switch_ok(b, t, l, producer, allow_match))
                        return false;
                }
            } else if (t->kind == (uint8_t)TM_CALL) {
                uint32_t k;

                if (t->u.call.callee.kind == (uint8_t)CL_INDIRECT &&
                    op_reads_local(&t->u.call.callee.fnval, l))
                    return false;
                for (k = 0; t->u.call.args && k < t->u.call.nargs; k++)
                    if (op_reads_local(&t->u.call.args[k], l))
                        return false;
                if (place_has_key(&t->u.call.dest, l))
                    return false;
            } else if (t->kind == (uint8_t)TM_TRAP) {
                if (op_reads_local(&t->u.trap.msg, l))
                    return false;
            }
        }
    }
    if (!consumer_seen)
        return allow_dead;
    return true;
}

/* ---- transparent unsafe wrapper ---- */

static bool sj_stmt_is_temp_eval(const SirBody *b, const SirStmt *s,
                                 const SirTerm *call) {
    if (s->kind == (uint8_t)ST_STORAGE_LIVE ||
        s->kind == (uint8_t)ST_STORAGE_DEAD) {
        if (!b || s->u.local >= b->nlocals)
            return false;
        return (b->locals[s->u.local].flags & (uint16_t)LF_TEMP) != 0;
    }
    if (s->kind != (uint8_t)ST_ASSIGN)
        return false;
    if (call->u.call.nargs == 0)
        return false;
    {
        const SirPlace *dst = &s->u.assign.dst;
        SirLocal l = place_whole_local(dst, b);

        if (l == SIR_NONE || l >= b->nlocals)
            return false;
        if (!(b->locals[l].flags & (uint16_t)LF_TEMP))
            return false;
        if (call->org.pos.file != 0 && s->org.pos.file == call->org.pos.file &&
            s->org.pos.off < call->org.pos.off)
            return false;       /* a statement before the call expression */
    }
    return true;
}

static bool sj_wrapper_ok(const SirBody *b, SirBlock blk, const SirTerm *call) {
    const SirBlockData *bd;
    uint32_t i, last_begin = SIR_NONE, depth = 0, before_end = 0;
    bool nested = false, flagged;

    if (!b || !b->blocks || blk >= b->nblocks)
        return true;
    bd = &b->blocks[blk];
    flagged = (call->flags & (uint8_t)SF_UNSAFE) != 0;

    for (i = 0; i < bd->nstmt; i++) {
        const SirStmt *s = &bd->stmt[i];

        if (s->kind == (uint8_t)ST_UNSAFE_BEGIN) {
            if (depth > 0)
                nested = true;
            depth++;
            last_begin = i;
        } else if (s->kind == (uint8_t)ST_UNSAFE_END) {
            if (depth > 0)
                depth--;
        }
    }
    if (depth == 0 && !flagged)
        return true;                    /* outside unsafe: E400, not E407 */
    if (depth == 0)
        return true;                    /* marker in a predecessor: flags guide */
    if (nested)
        return false;
    if (last_begin != SIR_NONE) {
        for (i = last_begin + 1u; i < bd->nstmt; i++) {
            const SirStmt *s = &bd->stmt[i];

            if (s->kind == (uint8_t)ST_UNSAFE_END)
                continue;
            if (!sj_stmt_is_temp_eval(b, s, call))
                return false;
        }
    }
    /* The transparent region must end in the call's continuation before any
     * other statement: the first non-cleanup statement there is END. */
    if (call->u.call.target != SIR_NONE &&
        call->u.call.target < b->nblocks) {
        const SirBlockData *cb = &b->blocks[call->u.call.target];

        before_end = cb->nstmt;
        for (i = 0; i < cb->nstmt; i++) {
            const SirStmt *s = &cb->stmt[i];

            if (s->kind == (uint8_t)ST_UNSAFE_END) {
                before_end = i;
                break;
            }
        }
        for (i = 0; i < before_end; i++) {
            const SirStmt *s = &cb->stmt[i];

            if (s->kind == (uint8_t)ST_STORAGE_LIVE ||
                s->kind == (uint8_t)ST_STORAGE_DEAD)
                continue;
            if (s->kind == (uint8_t)ST_DROP &&
                (s->u.drop.dk == (uint8_t)DROP_TEMP ||
                 s->u.drop.dk == (uint8_t)DROP_UNBOUND))
                continue;
            return false;
        }
    }
    return true;
}

/* ---- diagnostics ---- */

typedef struct SjDiag {
    CheckCx *cx;
    uint32_t errs;
} SjDiag;

static void sj_err(SjDiag *sd, Pos pos, const char *fmt, const char *arg) {
    if (!sd || !sd->cx || !sd->cx->diags)
        return;
    if (arg)
        diag_add(sd->cx->diags, SEV_ERROR, E_407, pos, fmt, arg);
    else
        diag_add(sd->cx->diags, SEV_ERROR, E_407, pos, "%s", fmt);
    sd->errs++;
}

/* ---- entry point ---- */

uint32_t unsafe_setjmp_check(CheckCx *cx, const SirBody *b) {
    SjDiag sd;
    uint32_t bi, i;
    bool calls;

    memset(&sd, 0, sizeof sd);
    sd.cx = cx;
    if (!cx || !cx->diags || !b || !b->blocks)
        return 0;
    calls = unsafe_setjmp_in_body(b);
    if (!calls)
        return 0;

    /* Every setjmp call: its value-use chain and its unsafe wrapper. */
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirTerm *t = &b->blocks[bi].term;
        SirLocal l;
        Pos pos;

        if (!sj_is_call(t))
            continue;
        pos = t->org.pos;
        if (pos.file == 0 && pos.off == 0)
            pos = b->pos;
        if (!sj_wrapper_ok(b, bi, t)) {
            sj_err(&sd, pos,
                   "`setjmp` must be the whole content of a transparent `unsafe` block", NULL);
            continue;
        }
        {
            const SirPlace *dp = &t->u.call.dest;
            bool absent = dp->base == (uint8_t)PB_LOCAL &&
                          dp->id == SIR_NONE && (!dp->proj || dp->nproj == 0);
            bool bad = false;

            if (!absent) {
                l = place_whole_local(dp, b);
                if (l == SIR_NONE ||
                    (b->locals[l].flags & (uint16_t)LF_RET))
                    bad = true;
                else {
                    bad = !sj_value_ok(b, l, t->org.hexpr,
                                       ((b->locals[l].flags &
                                         (uint16_t)LF_TEMP) != 0),
                                       true, 0);
                }
            }
            if (bad) {
                sj_err(&sd, pos,
                       "`setjmp` may appear only as the whole controlling expression of `if`, `match` or `while`, or as an expression statement", NULL);
            }
        }
    }

    /* Owner locals declared in a function that calls setjmp. */
    for (i = 0; i < b->nlocals; i++) {
        const SirLocalDecl *d = &b->locals[i];

        if (d->flags & (uint16_t)(LF_RET | LF_ARG))
            continue;
        if (d->flags & (uint16_t)(LF_OWNER | LF_NEEDS_DROP)) {
            Pos p = d->pos;

            if (p.file == 0 && p.off == 0)
                p = b->pos;
            sj_err(&sd, p,
                   "a function that calls `setjmp` may not declare the owner local `%s`",
                   sj_local_name(b, i));
        }
    }

    /* A defer anywhere in the function. */
    {
        bool found = false;
        Pos dp = b->pos;

        for (bi = 0; bi < b->nblocks && !found; bi++) {
            const SirBlockData *bd = &b->blocks[bi];
            uint32_t si;

            for (si = 0; si < bd->nstmt; si++) {
                const SirStmt *s = &bd->stmt[si];

                if (s->kind == (uint8_t)ST_DEFER_ARM) {
                    found = true;
                    if (s->org.pos.file != 0 || s->org.pos.off != 0)
                        dp = s->org.pos;
                    break;
                }
                if (s->org.defer != SIR_NONE) {
                    found = true;
                    if (s->org.pos.file != 0 || s->org.pos.off != 0)
                        dp = s->org.pos;
                    break;
                }
            }
        }
        if (!found && b->ndefers > 0)
            found = true;
        if (found)
            sj_err(&sd, dp,
                   "a function that calls `setjmp` may not contain `defer`", NULL);
    }
    return sd.errs;
}
