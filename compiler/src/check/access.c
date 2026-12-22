/* borrowck e14: place accesses of one SIR point
 * (spec/borrow-checker.md §10.4, §10.12 phase 4; spec/language.md §7.5,
 * §10.12; compiler/docs/sir.md "Region inference" item 8).
 *
 * The pass lists the place accesses of every statement and terminator in
 * evaluation order, with the loan formation kind of a borrow and the loan
 * an activation belongs to. It does not check anything: `conflict.c` checks
 * the list against the live loans and `conflict_rules.c` applies the static
 * place rules. The access vocabulary is the six action rows of the conflict
 * matrix plus the two two-phase actions (reserved formation and activation).
 *
 * A loan is formed at the `RV_REF` statement that defines it; its kind comes
 * from `SirRvalue.sub` (`SB_SHARED`, `SB_MUT`, `SB_MUT_2PHASE`). An immediate
 * loan is active as soon as it is in scope; a two-phase loan stays reserved
 * until the call terminator that lists it in `activate[]`, where the
 * activation is checked as an exclusive borrow of the loan's place. The
 * state-transfer helpers mirror `loanscope.c` (creation, activation and the
 * kill of a loan on an assignment to a deref-bearing prefix) so that the
 * conflict pass can replay a block point by point from the block-entry
 * `LoanFlow` state without touching the region files. */

#include <string.h>

#include "access.h"

#include "sir/intrin.h"
#include "sir/tyview.h"

/* ---- place helpers ---- */

bool access_place_present(const SirBody *b, const SirPlace *p) {
    if (!p)
        return false;
    if (p->base == (uint8_t)PB_LOCAL) {
        if (p->id == SIR_NONE)
            return false;
        return !b || !b->locals || p->id < b->nlocals;
    }
    if (p->base == (uint8_t)PB_GLOBAL) {
        if (p->id == SIR_NONE)
            return false;
        return !b || !b->globals || p->id < b->nglobals;
    }
    return false;
}

static SirTy place_root_type(const SirBody *b, const SirPlace *p) {
    if (!b || !p)
        return NULL;
    if (p->base == (uint8_t)PB_LOCAL && b->locals && p->id < b->nlocals)
        return b->locals[p->id].ty;
    if (p->base == (uint8_t)PB_GLOBAL && b->globals && p->id < b->nglobals)
        return b->globals[p->id].ty;
    return NULL;
}

SirTy access_place_type(const SirBody *b, const SirPlace *p) {
    const TyView *tv = b ? b->tv : NULL;
    SirTy cur = place_root_type(b, p);
    uint32_t i, n;

    if (!p)
        return NULL;
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];

        if (!cur)
            return NULL;
        if (!tv || !tv->kind)
            return NULL;
        switch (pr->kind) {
        case PJ_FIELD:
            if (!tv->field || !tv->nfields)
                return NULL;
            cur = tv->field(tv->cx, cur, pr->idx);
            break;
        case PJ_INDEX:
        case PJ_DEREF:
            if (!tv->arg)
                return NULL;
            cur = tv->arg(tv->cx, cur, 0);
            break;
        case PJ_DOWNCAST:
        default:
            return NULL;
        }
    }
    return cur;
}

/* ---- list helpers ---- */

void access_list_free(AccessList *list) {
    if (list)
        vec_free(list);
}

static void push_access(AccessList *out, uint8_t action, uint8_t bor_kind,
                        const SirPlace *place, SirLoan loan, SirTy ty,
                        const SirOrigin *org, bool in_unsafe) {
    Access a;

    if (!out || !place)
        return;
    memset(&a, 0, sizeof a);
    a.action = action;
    a.bor_kind = bor_kind;
    a.in_unsafe = in_unsafe ? 1 : 0;
    a.place = *place;
    a.loan = loan;
    a.ty = ty;
    a.org = org;
    if (org) {
        a.pos = org->pos;
        a.hir = org->hir;
    }
    vec_push(out, a);
}

static void push_place_keys(const SirBody *b, const SirPlace *p,
                            const SirOrigin *org, bool in_unsafe,
                            AccessList *out) {
    uint32_t i;

    if (!b || !p || !p->proj)
        return;
    for (i = 0; i < p->nproj; i++) {
        const SirProj *pr = &p->proj[i];
        SirPlace kp;

        if (pr->kind != (uint8_t)PJ_INDEX || pr->key == SIR_NONE ||
            pr->key >= b->nlocals)
            continue;
        kp = sir_place_local((SirBody *)b, pr->key);
        push_access(out, ACC_READ, 0, &kp, SIR_NONE,
                    b->locals[pr->key].ty, org, in_unsafe);
    }
}

static void push_operand(const SirBody *b, const SirOperand *op,
                         const SirOrigin *org, bool in_unsafe,
                         AccessList *out) {
    if (!op || !b)
        return;
    if (op->kind == (uint8_t)SO_CONST)
        return;
    if (op->kind != (uint8_t)SO_COPY && op->kind != (uint8_t)SO_MOVE)
        return;
    if (!access_place_present(b, &op->place))
        return;
    push_place_keys(b, &op->place, org, in_unsafe, out);
    push_access(out,
                op->kind == (uint8_t)SO_MOVE ? (uint8_t)ACC_MOVE
                                             : (uint8_t)ACC_READ,
                0, &op->place, SIR_NONE, op->ty, org, in_unsafe);
}

uint8_t access_borrow_action(uint8_t sb_kind) {
    switch (sb_kind) {
    case SB_SHARED: return (uint8_t)ACC_BORROW_SHARED;
    case SB_MUT: return (uint8_t)ACC_BORROW_MUT;
    case SB_MUT_2PHASE: return (uint8_t)ACC_BORROW_RESERVED;
    default: return (uint8_t)ACC_BORROW_MUT;
    }
}

const char *access_action_name(uint8_t action) {
    switch (action) {
    case ACC_READ: return "read";
    case ACC_WRITE: return "write";
    case ACC_MOVE: return "move";
    case ACC_FREE: return "free";
    case ACC_DROP: return "drop";
    case ACC_BORROW_SHARED: return "shared-borrow";
    case ACC_BORROW_MUT: return "exclusive-borrow";
    case ACC_BORROW_RESERVED: return "reserved-borrow";
    case ACC_ACTIVATE: return "activation";
    default: return "access";
    }
}

const char *access_borrow_name(uint8_t sb_kind) {
    switch (sb_kind) {
    case SB_SHARED: return "shared";
    case SB_MUT: return "mutable";
    case SB_MUT_2PHASE: return "two-phase mutable";
    default: return "borrow";
    }
}

bool access_loan_two_phase(const SirBody *b, SirLoan l) {
    if (!b || !b->loans || l == SIR_NONE || l >= b->nloans)
        return false;
    return b->loans[l].kind == (uint8_t)SB_MUT_2PHASE ||
           b->loans[l].two_phase != 0;
}

/* ---- rvalue and statement accesses ---- */

static void push_rvalue(const SirBody *b, const SirRvalue *rv,
                        const SirOrigin *org, bool in_unsafe,
                        AccessList *out) {
    uint32_t i;

    if (!rv)
        return;
    switch (rv->kind) {
    case RV_USE:
    case RV_UNARY:
    case RV_CAST:
    case RV_BOX:
        if (rv->n && rv->ops)
            push_operand(b, &rv->ops[0], org, in_unsafe, out);
        break;
    case RV_BINARY:
    case RV_AGG:
    case RV_CLOSURE:
        for (i = 0; rv->ops && i < rv->n; i++)
            push_operand(b, &rv->ops[i], org, in_unsafe, out);
        break;
    case RV_REF:
        push_place_keys(b, &rv->place, org, in_unsafe, out);
        if (access_place_present(b, &rv->place))
            push_access(out, access_borrow_action(rv->sub), rv->sub,
                        &rv->place, rv->loan,
                        access_place_type(b, &rv->place), org, in_unsafe);
        break;
    case RV_LEN:
    case RV_DISCR:
        push_place_keys(b, &rv->place, org, in_unsafe, out);
        if (access_place_present(b, &rv->place))
            push_access(out, ACC_READ, 0, &rv->place, SIR_NONE,
                        access_place_type(b, &rv->place), org, in_unsafe);
        break;
    default:
        break;
    }
}

void access_stmt(const SirBody *b, const SirStmt *s, bool in_unsafe,
                 AccessList *out) {
    const SirOrigin *org;

    if (!b || !s || !out)
        return;
    org = &s->org;
    switch (s->kind) {
    case ST_ASSIGN:
        push_place_keys(b, &s->u.assign.dst, org, in_unsafe, out);
        push_rvalue(b, &s->u.assign.rv, org, in_unsafe, out);
        if (access_place_present(b, &s->u.assign.dst))
            push_access(out, ACC_WRITE, 0, &s->u.assign.dst, SIR_NONE,
                        access_place_type(b, &s->u.assign.dst), org,
                        in_unsafe);
        break;
    case ST_DROP:
        push_place_keys(b, &s->u.drop.place, org, in_unsafe, out);
        if (access_place_present(b, &s->u.drop.place))
            push_access(out, ACC_DROP, 0, &s->u.drop.place, SIR_NONE,
                        access_place_type(b, &s->u.drop.place), org,
                        in_unsafe);
        break;
    case ST_FREE:
        push_place_keys(b, &s->u.place, org, in_unsafe, out);
        if (access_place_present(b, &s->u.place))
            push_access(out, ACC_FREE, 0, &s->u.place, SIR_NONE,
                        access_place_type(b, &s->u.place), org, in_unsafe);
        break;
    case ST_CONSUME:
        push_place_keys(b, &s->u.place, org, in_unsafe, out);
        if (access_place_present(b, &s->u.place))
            push_access(out, ACC_MOVE, 0, &s->u.place, SIR_NONE,
                        access_place_type(b, &s->u.place), org, in_unsafe);
        break;
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
    default:
        break;
    }
}

/* ---- terminator accesses ---- */

static bool call_intrin(const SirTerm *t, IntrinId id) {
    return t && t->kind == (uint8_t)TM_CALL &&
           t->u.call.callee.kind == (uint8_t)CL_INTRINSIC &&
           t->u.call.callee.intrinsic == (uint16_t)id;
}

void access_term(const SirBody *b, const SirTerm *t, bool in_unsafe,
                 AccessList *out) {
    const SirOrigin *org;
    uint32_t i;

    if (!b || !t || !out)
        return;
    org = &t->org;
    switch (t->kind) {
    case TM_CALL: {
        const SirTerm *ct = t;
        bool is_free = call_intrin(ct, IN_FREE);
        bool is_drop = call_intrin(ct, IN_DROP);

        if (ct->u.call.callee.kind == (uint8_t)CL_INDIRECT)
            push_operand(b, &ct->u.call.callee.fnval, org, in_unsafe, out);
        for (i = 0; ct->u.call.args && i < ct->u.call.nargs; i++) {
            const SirOperand *arg = &ct->u.call.args[i];

            if (i == 0 && (is_free || is_drop)) {
                if (arg->kind == (uint8_t)SO_CONST ||
                    !access_place_present(b, &arg->place))
                    continue;
                push_place_keys(b, &arg->place, org, in_unsafe, out);
                push_access(out, is_free ? (uint8_t)ACC_FREE
                                         : (uint8_t)ACC_DROP,
                            0, &arg->place, SIR_NONE,
                            access_place_type(b, &arg->place), org,
                            in_unsafe);
            } else {
                push_operand(b, arg, org, in_unsafe, out);
            }
        }
        /* Activation of two-phase loans happens at the call instruction,
         * after the arguments have been evaluated (§10.4, Q81). */
        for (i = 0; ct->u.call.act && i < ct->u.call.nact; i++) {
            SirLoan l = ct->u.call.act[i];
            SirPlace lp;
            uint32_t j;
            bool dup = false;

            if (l == SIR_NONE || !b->loans || l >= b->nloans)
                continue;
            for (j = 0; j < out->n; j++) {
                if (out->v[j].action == (uint8_t)ACC_ACTIVATE &&
                    out->v[j].loan == l) {
                    dup = true;
                    break;
                }
            }
            if (dup)
                continue;
            lp = b->loans[l].place;
            push_access(out, ACC_ACTIVATE, SB_MUT_2PHASE, &lp, l,
                        access_place_type(b, &lp), org, in_unsafe);
        }
        if (access_place_present(b, &ct->u.call.dest))
            push_access(out, ACC_WRITE, 0, &ct->u.call.dest, SIR_NONE,
                        access_place_type(b, &ct->u.call.dest), org,
                        in_unsafe);
        break;
    }
    case TM_SWITCH:
        push_operand(b, &t->u.sw.discr, org, in_unsafe, out);
        break;
    case TM_TRAP:
        push_operand(b, &t->u.trap.msg, org, in_unsafe, out);
        break;
    case TM_GOTO:
    case TM_RETURN:
    default:
        break;
    }
}

/* ---- loan state transfer (mirror of loanscope.c) ---- */

static bool proj_same(const SirProj *a, const SirProj *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case PJ_FIELD:
    case PJ_DOWNCAST:
        return a->idx == b->idx;
    case PJ_INDEX:
        if (a->key == SIR_NONE && b->key == SIR_NONE)
            return a->idx == b->idx;
        return true;
    case PJ_DEREF:
        return true;
    default:
        return a->idx == b->idx;
    }
}

bool access_place_deref_prefix(const SirPlace *loan_place,
                               const SirPlace *dst) {
    uint32_t nd, nl, i;
    bool deref = false;

    if (!loan_place || !dst || loan_place->base != dst->base ||
        loan_place->id != dst->id)
        return false;
    nd = dst->proj ? dst->nproj : 0;
    nl = loan_place->proj ? loan_place->nproj : 0;
    if (nd > nl)
        return false;
    for (i = 0; i < nd; i++) {
        if (!proj_same(&dst->proj[i], &loan_place->proj[i]))
            return false;
        if (dst->proj[i].kind == (uint8_t)PJ_DEREF)
            deref = true;
    }
    return deref;
}

static void kill_loans(const SirBody *b, Bits *scope, Bits *active,
                       const SirPlace *dst) {
    uint32_t l;

    if (!b || !scope || !dst)
        return;
    for (l = bits_next(scope, 0); l < scope->n; l = bits_next(scope, l + 1)) {
        if (l < b->nloans &&
            access_place_deref_prefix(&b->loans[l].place, dst)) {
            bits_clear(scope, l);
            if (active)
                bits_clear(active, l);
        }
    }
}

void access_apply_stmt_loans(const SirBody *b, const SirStmt *s, Bits *scope,
                             Bits *active) {
    const SirRvalue *rv;

    if (!b || !s || !scope || s->kind != ST_ASSIGN)
        return;
    rv = &s->u.assign.rv;
    if (rv->kind == RV_REF && rv->loan != SIR_NONE && rv->loan < b->nloans) {
        bits_set(scope, rv->loan);
        if (!access_loan_two_phase(b, rv->loan) && active)
            bits_set(active, rv->loan);
    }
    kill_loans(b, scope, active, &s->u.assign.dst);
}

void access_apply_term_loans(const SirBody *b, const SirTerm *t, Bits *scope,
                             Bits *active) {
    uint32_t i;

    if (!b || !t || !scope || t->kind != TM_CALL)
        return;
    for (i = 0; t->u.call.act && i < t->u.call.nact; i++) {
        SirLoan l = t->u.call.act[i];

        if (l == SIR_NONE || l >= b->nloans)
            continue;
        if (bits_test(scope, l) && active)
            bits_set(active, l);
    }
}
