#include "conc.h"

#include <string.h>

#include "check/check.h"
#include "codes.h"
#include "ct/value.h"
#include "driver/session.h"
#include "sema/sema.h"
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

    /* Register HK_CONC_BARRIER via bld_scope_pre_exit so borrowck runs the barrier
     * before defers and local drops on every exit edge (conc Req 16). */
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
    SirOperand *args;
    uint32_t nargs = 3;
    uint64_t has_timeout = 0, has_default = 0;
    SirOperand timeout_op;
    uint32_t i;

    if (!cs || cs->narms == 0)
        return;

    timeout_op = u64_const_op(b, 0, e);
    cases = (SirCase *)arena_alloc(b->a, cs->narms * sizeof *cases);
    args = (SirOperand *)arena_alloc(b->a, (3 + 2 * cs->narms) * sizeof *args);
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
        default: {
            uint64_t arm_kind = ((SelectOp)cs->arms[i].op_kind == SEL_RECV) ? 1 : 2;
            cases[i].value = (int64_t)((nargs - 3) / 2);
            args[nargs++] = u64_const_op(b, arm_kind, e);
            args[nargs++] = cs->arms[i].op
                                ? bld_operand(b, cs->arms[i].op)
                                : u64_const_op(b, 0, e);
            break;
        }
        }
        cases[i].target = bld_new_block(b);
    }

    args[0] = timeout_op;
    args[1] = u64_const_op(b, has_timeout, e);
    args[2] = u64_const_op(b, has_default, e);
    sel_idx = bld_temp(b, ty_prim(b->cx->tc, P_I32), e);
    emit_intrin_call(b, IN_SELECT, args, nargs, sir_place_local(b->body, sel_idx), e);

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

/* Resolve a SIR operand to a compile-time integer/enum discriminant if possible. */
static bool resolve_const_ord(const SirBody *body, const SirOperand *op, int64_t *out) {
    uint32_t bi, si;
    SirLocal target;
    bool found = false;
    int64_t val = 0;

    if (!op)
        return false;
    if (op->kind == SO_CONST && op->k && op->k->k == CV_INT) {
        *out = op->k->as.i;
        return true;
    }
    if ((op->kind != SO_COPY && op->kind != SO_MOVE) || op->place.base != PB_LOCAL
        || op->place.nproj != 0)
        return false;
    target = op->place.id;
    if (target < body->nlocals && (body->locals[target].flags & LF_ARG))
        return false;
    for (bi = 0; bi < body->nblocks; bi++) {
        const SirBlockData *bd = &body->blocks[bi];
        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];
            if (st->kind != ST_ASSIGN || st->u.assign.dst.base != PB_LOCAL
                || st->u.assign.dst.id != target || st->u.assign.dst.nproj != 0)
                continue;
            if (found)
                return false;
            if (st->u.assign.rv.kind == RV_USE && st->u.assign.rv.n > 0) {
                const SirOperand *src = &st->u.assign.rv.ops[0];
                if (src->kind == SO_CONST && src->k && src->k->k == CV_INT) {
                    val = src->k->as.i;
                    found = true;
                } else {
                    return false;
                }
            } else if (st->u.assign.rv.kind == RV_AGG && st->u.assign.rv.sub == SAG_VARIANT) {
                if (st->u.assign.rv.n > 0 && st->u.assign.rv.ops[0].kind == SO_CONST
                    && st->u.assign.rv.ops[0].k && st->u.assign.rv.ops[0].k->k == CV_INT) {
                    val = st->u.assign.rv.ops[0].k->as.i;
                    found = true;
                } else {
                    return false;
                }
            } else {
                return false;
            }
        }
    }
    if (found)
        *out = val;
    return found;
}

static void emit_e318(CheckCx *cx, Pos pos, const char *msg) {
    if (cx && cx->diags)
        diag_add(cx->diags, SEV_ERROR, E_318, pos, "%s", msg);
}

static const char *adt_name_of(const Interner *in, const Type *t) {
    if (!in || !t)
        return NULL;
    t = ty_prune(t);
    while (t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_PTR))
        t = ty_prune(t->elem);
    if (t && t->kind == TY_ADT && t->decl)
        return intern_str(in, ((const HirDef *)t->decl)->name, NULL);
    return NULL;
}

/* conc SIR pass (CP_AFTER_ELAB): validate C11 atomic memory ordering rules
 * (E318; spec/concurrency.md §5.3, Q125, Q162).
 * Ordering codes: 0=Relaxed, 1=Acquire, 2=Release, 3=AcqRel, 4=SeqCst. */
static int conc_ordering_pass(CheckCx *cx, SirBody *body) {
    uint32_t bi;
    int errs = 0;
    const Interner *in;

    if (!cx || !body)
        return 0;
    in = (cx->sema && cx->sema->in) ? cx->sema->in : (cx->s ? cx->s->in : NULL);
    if (!in)
        return 0;
    for (bi = 0; bi < body->nblocks; bi++) {
        const SirTerm *tm = &body->blocks[bi].term;
        const char *fn;
        const char *owner = NULL;
        int64_t ord = 0, fail_ord = 0;

        if (tm->kind != TM_CALL || tm->u.call.callee.kind != CL_FN || !tm->u.call.callee.def)
            continue;
        fn = intern_str(in, tm->u.call.callee.def->name, NULL);
        if (!fn)
            continue;
        if (tm->u.call.nargs >= 1) {
            const SirOperand *a0 = &tm->u.call.args[0];
            const Type *a0_ty = a0->ty;
            if (!a0_ty && a0->place.base == PB_LOCAL && a0->place.id < body->nlocals)
                a0_ty = body->locals[a0->place.id].ty;
            owner = adt_name_of(in, a0_ty);
        }

        if (owner && strcmp(owner, "Atomic") == 0) {
            if (strcmp(fn, "load") == 0 && tm->u.call.nargs >= 2) {
                if (!resolve_const_ord(body, &tm->u.call.args[1], &ord)) {
                    emit_e318(cx, tm->org.pos, "Atomic.load ordering must be a compile-time constant");
                    errs++;
                } else if (ord == 2 || ord == 3) {
                    emit_e318(cx, tm->org.pos, "Atomic.load forbids Release and AcqRel memory ordering");
                    errs++;
                }
            } else if (strcmp(fn, "store") == 0 && tm->u.call.nargs >= 3) {
                if (!resolve_const_ord(body, &tm->u.call.args[2], &ord)) {
                    emit_e318(cx, tm->org.pos, "Atomic.store ordering must be a compile-time constant");
                    errs++;
                } else if (ord == 1 || ord == 3) {
                    emit_e318(cx, tm->org.pos, "Atomic.store forbids Acquire and AcqRel memory ordering");
                    errs++;
                }
            } else if ((strcmp(fn, "cas") == 0 || strcmp(fn, "compare_exchange") == 0)
                       && tm->u.call.nargs >= 5) {
                bool ok_c = resolve_const_ord(body, &tm->u.call.args[3], &ord);
                bool fail_c = resolve_const_ord(body, &tm->u.call.args[4], &fail_ord);
                if (!ok_c || !fail_c) {
                    emit_e318(cx, tm->org.pos, "Atomic.cas memory orderings must be compile-time constants");
                    errs++;
                } else if (fail_ord == 2 || fail_ord == 3) {
                    emit_e318(cx, tm->org.pos, "Atomic.cas failure ordering forbids Release and AcqRel");
                    errs++;
                } else if (fail_ord > ord) {
                    emit_e318(cx, tm->org.pos, "Atomic.cas failure ordering cannot be stronger than success ordering");
                    errs++;
                }
            }
        } else if (strcmp(fn, "fence") == 0 && tm->u.call.nargs >= 1
                   && owner && strcmp(owner, "Ordering") == 0) {
            if (!resolve_const_ord(body, &tm->u.call.args[0], &ord)) {
                emit_e318(cx, tm->org.pos, "atomic fence ordering must be a compile-time constant");
                errs++;
            } else if (ord == 0) {
                emit_e318(cx, tm->org.pos, "atomic fence forbids Relaxed memory ordering");
                errs++;
            }
        }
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
