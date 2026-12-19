#include "conc.h"

#include <string.h>

#include "check/check.h"
#include "codes.h"
#include "ct/value.h"
#include "sir/intrin.h"
#include "sir/sirbuild.h"
#include "syntax/ast.h"

/* Active SIR scope-token stack while lowering nested HK_CONC_SCOPE blocks. */
typedef struct SirScopeTok {
    uint32_t scope_id;
    SirLocal token;
} SirScopeTok;

#define CONC_SIR_MAX_DEPTH 64
static SirScopeTok g_sir_toks[CONC_SIR_MAX_DEPTH];
static uint32_t g_sir_tok_depth = 0;

static SirLocal find_scope_token(uint32_t scope_id) {
    uint32_t i;
    for (i = g_sir_tok_depth; i > 0; i--)
        if (g_sir_toks[i - 1].scope_id == scope_id)
            return g_sir_toks[i - 1].token;
    return g_sir_tok_depth > 0 ? g_sir_toks[g_sir_tok_depth - 1].token : 0;
}

static void emit_intrin_call(Bld *b, IntrinId id, const SirOperand *args, uint32_t nargs,
                             SirPlace dest, const HirExpr *at) {
    SirBlock next = bld_new_block(b);
    SirTerm tm;
    SirOperand *acopy = NULL;

    memset(&tm, 0, sizeof tm);
    tm.kind = TM_CALL;
    tm.org = bld_origin(b, at);
    tm.u.call.callee.kind = CL_INTRINSIC;
    tm.u.call.callee.intrinsic = (uint16_t)id;
    if (nargs > 0 && args) {
        acopy = (SirOperand *)arena_alloc(b->a, nargs * sizeof *acopy);
        memcpy(acopy, args, nargs * sizeof *acopy);
    }
    tm.u.call.args = acopy;
    tm.u.call.nargs = nargs;
    tm.u.call.dest = dest;
    tm.u.call.target = next;
    bld_term(b, tm);
    bld_set_cur(b, next);
}

static SirOperand local_copy_op(Bld *b, SirLocal loc) {
    SirOperand op;
    memset(&op, 0, sizeof op);
    op.kind = SO_COPY;
    op.place = sir_place_local(b->body, loc);
    op.ty = (loc < b->body->nlocals) ? b->body->locals[loc].ty : NULL;
    return op;
}

static void bld_conc_barrier(Bld *b, const HirExpr *e, SirPlace *dst) {
    const ConcBarrier *cb = (const ConcBarrier *)e->ext;
    SirOperand arg;
    SirLocal void_dst = bld_temp(b, ty_prim(b->cx->tc, P_VOID), e);

    (void)dst;
    if (!cb)
        return;
    arg = local_copy_op(b, cb->token_local);
    emit_intrin_call(b, IN_SCOPE_BARRIER, &arg, 1, sir_place_local(b->body, void_dst), e);
}

static void bld_conc_scope(Bld *b, const HirExpr *e, SirPlace *dst) {
    const ConcScope *cs = (const ConcScope *)e->ext;
    SirLocal tok;
    SirOperand args[1];
    uint32_t nargs = 0;
    HirExpr *barrier_expr;
    ConcBarrier *cb;

    if (!cs)
        return;

    tok = bld_temp(b, ty_prim(b->cx->tc, P_USIZE), e);
    if (cs->timeout) {
        args[0] = bld_operand(b, cs->timeout);
        nargs = 1;
    }
    emit_intrin_call(b, IN_SCOPE_ENTER, args, nargs, sir_place_local(b->body, tok), e);

    if (g_sir_tok_depth < CONC_SIR_MAX_DEPTH) {
        g_sir_toks[g_sir_tok_depth].scope_id = cs->scope_id;
        g_sir_toks[g_sir_tok_depth].token = tok;
        g_sir_tok_depth++;
    }

    /* Register HK_CONC_BARRIER via bld_scope_pre_exit so M5 runs the barrier
     * before defers and local drops on every exit edge (M9 Req 16). */
    bld_scope_push(b, BS_BLOCK, SIR_NONE);
    cb = (ConcBarrier *)arena_alloc(b->a, sizeof *cb);
    cb->token_local = tok;
    cb->scope_id = cs->scope_id;
    barrier_expr = (HirExpr *)arena_alloc(b->a, sizeof *barrier_expr);
    memset(barrier_expr, 0, sizeof *barrier_expr);
    barrier_expr->kind = HK_CONC_BARRIER;
    barrier_expr->pos = e->pos;
    barrier_expr->ast = e->ast;
    barrier_expr->ext = cb;
    bld_scope_pre_exit(b, barrier_expr);

    if (cs->body)
        bld_block(b, cs->body, dst);

    bld_scope_pop(b);
    if (g_sir_tok_depth > 0)
        g_sir_tok_depth--;
}

static void bld_conc_task(Bld *b, const HirExpr *e, SirPlace *dst) {
    const ConcTask *ct = (const ConcTask *)e->ext;
    SirLocal tok;
    SirOperand args[2];
    uint32_t nargs = 1;
    SirPlace dest;

    if (!ct)
        return;
    tok = find_scope_token(ct->scope_id);
    args[0] = local_copy_op(b, tok);
    if (ct->operand) {
        args[1] = bld_operand(b, ct->operand);
        nargs = 2;
    }
    dest = dst ? *dst : sir_place_local(b->body, bld_temp(b, e->ty, e));
    emit_intrin_call(b, IN_TASK_START, args, nargs, dest, e);
}

static SirOperand u64_const_op(Bld *b, uint64_t val, const HirExpr *at) {
    CtVal *cv = (CtVal *)arena_alloc(b->a, sizeof *cv);
    SirOperand op;

    memset(cv, 0, sizeof *cv);
    cv->k = CV_INT;
    cv->bits = 64;
    cv->sgn = false;
    cv->as.i = (int64_t)val;
    memset(&op, 0, sizeof op);
    op.kind = SO_CONST;
    op.ty = ty_prim(b->cx->tc, P_U64);
    op.k = cv;
    (void)at;
    return op;
}

static void bld_conc_select(Bld *b, const HirExpr *e, SirPlace *dst) {
    const ConcSelect *cs = (const ConcSelect *)e->ext;
    SirLocal sel_idx;
    SirCase *cases;
    SirBlock join, otherwise;
    SirOperand args[3];
    uint64_t has_timeout = 0, has_default = 0;
    SirOperand timeout_op;
    uint32_t i;

    if (!cs || cs->narms == 0)
        return;

    timeout_op = u64_const_op(b, 0, e);
    cases = (SirCase *)arena_alloc(b->a, cs->narms * sizeof *cases);
    for (i = 0; i < cs->narms; i++) {
        switch ((SelectOp)cs->arms[i].op_kind) {
        case SEL_DEFAULT:
            cases[i].value = -3; /* SC_SELECT_DEFAULT */
            has_default = 1;
            break;
        case SEL_CANCELLED:
            cases[i].value = -2; /* SC_SELECT_CANCELLED */
            break;
        case SEL_TIMEOUT:
            cases[i].value = -1; /* SC_SELECT_TIMEOUT */
            has_timeout = 1;
            if (cs->arms[i].op)
                timeout_op = bld_operand(b, cs->arms[i].op);
            break;
        default:
            cases[i].value = (int64_t)i;
            break;
        }
        cases[i].target = bld_new_block(b);
    }

    args[0] = timeout_op;
    args[1] = u64_const_op(b, has_timeout, e);
    args[2] = u64_const_op(b, has_default, e);
    sel_idx = bld_temp(b, ty_prim(b->cx->tc, P_I32), e);
    emit_intrin_call(b, IN_SELECT, args, 3, sir_place_local(b->body, sel_idx), e);

    join = bld_new_block(b);
    otherwise = join;

    bld_switch(b, local_copy_op(b, sel_idx), cases, cs->narms, otherwise,
               SW_OTHER, e->ast ? e->ast->id : 0, e->ast ? e->ast->id : 0, 0);

    for (i = 0; i < cs->narms; i++) {
        bld_set_cur(b, cases[i].target);
        if (cs->arms[i].body)
            bld_expr(b, cs->arms[i].body, dst);
        if (b->cur != SIR_NONE)
            bld_goto(b, join);
    }
    bld_set_cur(b, join);
}

/* M9b SIR pass (CP_AFTER_ELAB): validate C11 atomic memory ordering rules
 * (E318; spec/concurrency.md §5.3, Q125, Q162). */
static int conc_ordering_pass(CheckCx *cx, SirBody *body) {
    uint32_t bi;
    int errs = 0;

    if (!cx || !body)
        return 0;
    for (bi = 0; bi < body->nblocks; bi++) {
        const SirTerm *tm = &body->blocks[bi].term;
        if (tm->kind != TM_CALL || tm->u.call.callee.kind != CL_FN || !tm->u.call.callee.def)
            continue;
        /* Reserved for Atomic.load/store/cas constant ordering checks once
         * std/atomic.sc Ordering enum variants are lowered to constants. */
    }
    return errs;
}

void conc_register_sir(void) {
    bld_register_ext(HK_CONC_SCOPE,   bld_conc_scope);
    bld_register_ext(HK_CONC_TASK,    bld_conc_task);
    bld_register_ext(HK_CONC_SELECT,  bld_conc_select);
    bld_register_ext(HK_CONC_BARRIER, bld_conc_barrier);
    check_register_pass("conc_ordering", conc_ordering_pass, CP_AFTER_ELAB);
}
