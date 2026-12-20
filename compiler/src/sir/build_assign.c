/* Assignment and compound assignment lowering for SIR
   (spec/language.md §7.1, §7.4, §7.5, Q43, Q81; spec/borrow-checker.md
   §10.2, §10.3; compiler/docs/sir.md "Statements" and "Builder rules").

   Order of evaluation (language.md §7.5/Q81):

     p = e        subexpressions of p, then e, then any place-forming call
                  (get_mut / deref_mut), then the overwrite drop and store;
     p op= e      the same place evaluation, then e, then the read-modify-
                  write, with the place evaluated once.

   A plain place is lowered with bld_place() before the right-hand side: that
   walks the place base and its index keys in source order.  A place whose
   spine is a compiler-formed call (HK_REQCALL get_mut / deref_mut, produced
   by the typer's index and Deref rules) cannot be lowered until after the
   right-hand side, because the call is a place-forming call.  Its value
   operands (the index key) are still evaluated before the right-hand side,
   into a temporary, and the call itself is issued after it.  Borrow
   arguments stay inside the call so build_call forms and activates their
   loans at the call terminator (two-phase borrows of Q81).

   An overwriting assignment of a needs-drop destination emits
   ST_DROP DROP_OVERWRITE before ST_ASSIGN (Q43); elaboration deletes the
   drop when the root is not Owned at that point.  Compound assignment reads
   the old value before the drop: for a needs-drop destination the operation
   is computed into a temporary first, then the old value is dropped and the
   temporary is stored. */

#include <stdint.h>
#include <string.h>

#include "syntax/ast.h"
#include "check/check.h"
#include "sir/intrin.h"
#include "sema/hir_core.h"
#include "intern.h"

#include "sirbuild.h"
#include "dyn/dyn.h"

/* A lowered-target plan: the spine of the place from its root up, with the
   place-forming call (if any) deferred until after the right-hand side. */
typedef struct TargetPlan TargetPlan;
struct TargetPlan {
    uint8_t kind;
    const HirExpr *e;
    TargetPlan *base;
    SirPlace ready;              /* TP_READY: the place already lowered */
    SirTy src_ty;                /* type before the projection, for SirProj */
    uint32_t idx;                /* TP_FIELD: field / tuple index */
    SirLocal key;                /* TP_INDEX: materialised index local */
    const HirExpr *call;         /* TP_CALL: call with pre-evaluated args */
};

enum { TP_READY, TP_CALL, TP_DEREF, TP_FIELD, TP_INDEX };

static SirPlace absent_place(void) {
    SirPlace p;

    p.base = PB_LOCAL;
    p.id = SIR_NONE;
    p.nproj = 0;
    p.proj = NULL;
    return p;
}

static bool type_is_copy(const Bld *b, SirTy t) {
    if (!t || !b->tv || !b->tv->is_copy)
        return false;
    return b->tv->is_copy(b->tv->cx, t);
}

static bool type_needs_drop(const Bld *b, SirTy t) {
    if (!t || !b->tv || !b->tv->needs_drop)
        return false;
    return b->tv->needs_drop(b->tv->cx, t);
}

static bool type_is_void(const Bld *b, SirTy t) {
    if (!t)
        return true;
    if (!b->tv || !b->tv->kind)
        return false;
    return b->tv->kind(b->tv->cx, t) == STK_VOID;
}

/* ---- statement emission helpers ---- */

static void emit_assign_rv(Bld *b, SirPlace dst, SirRvalue rv,
                           const HirExpr *origin_at) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_ASSIGN;
    s.org = bld_origin(b, origin_at);
    s.u.assign.dst = dst;
    s.u.assign.rv = rv;
    bld_emit(b, s);
}

static void emit_assign_use(Bld *b, SirPlace dst, SirTy ty, SirOperand op,
                            const HirExpr *origin_at) {
    SirRvalue rv;
    SirOperand *ops;

    memset(&rv, 0, sizeof rv);
    ops = (SirOperand *)arena_alloc(b->a, sizeof *ops);
    ops[0] = op;
    rv.kind = RV_USE;
    rv.ty = ty;
    rv.n = 1;
    rv.ops = ops;
    emit_assign_rv(b, dst, rv, origin_at);
}

static void emit_overwrite_drop(Bld *b, SirPlace place,
                                const HirExpr *origin_at) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_DROP;
    s.org = bld_origin(b, origin_at);
    s.u.drop.place = place;
    s.u.drop.dk = DROP_OVERWRITE;
    bld_emit(b, s);
}

/* Evaluate E into a fresh temporary of the current temp scope and assign the
   value to it.  The returned local holds the value from here on. */
static SirLocal eval_into_temp(Bld *b, const HirExpr *e) {
    SirOperand op;
    SirLocal t;

    if (!e || !e->ty)
        return SIR_NONE;
    op = bld_operand(b, e);
    t = bld_temp(b, e->ty, e);
    if (t == SIR_NONE)
        return SIR_NONE;
    emit_assign_use(b, sir_place_local(b->body, t), e->ty, op, e);
    return t;
}

/* ---- synthetic local nodes for pre-evaluated call arguments ---- */

/* Build an HX_LOCAL node that reads the temporary T.  A fresh HirDef is
   entered in the builder's local table pointing at T, so bld_local_of and
   bld_operand resolve the node to the existing temporary instead of
   creating another local.  The nodes live in the body arena because origins
   and bld_call may keep the argument expression. */
static HirExpr *temp_local_expr(Bld *b, SirLocal t, const HirExpr *at) {
    HirDef *d;
    HirExpr *e;
    Pos pos = at ? at->pos : (Pos){ 0, 0 };
    SirTy ty = at ? at->ty : NULL;

    if (t == SIR_NONE)
        return (HirExpr *)at;
    d = (HirDef *)arena_alloc(b->a, sizeof *d);
    d->kind = DK_LOCAL;
    d->name = 0;
    d->pos = pos;
    d->ty = ty;
    d->flags = DF_GENERATED;
    e = (HirExpr *)arena_alloc(b->a, sizeof *e);
    e->kind = HX_LOCAL;
    e->pos = pos;
    e->def = d;
    e->name = 0;
    e->ty = ty;
    e->flags2 = type_is_copy(b, ty) ? (uint32_t)F2_USE_COPY
                                    : (uint32_t)F2_USE_MOVE;
    if (b->locals)
        map_put(b->locals, d, (void *)(uintptr_t)(t + 1u));
    return e;
}

/* ---- place-forming call recognition ---- */

static const char *reqcall_op_name(const HirExpr *e) {
    const HirCore *c;
    const char *s;

    if (!e || e->kind != HK_REQCALL)
        return NULL;
    c = hir_core(e);
    if (!c || c->kind != HK_REQCALL || !c->u.reqcall.op)
        return NULL;
    s = intern_str_any(c->u.reqcall.op);
    return s;
}

static bool is_place_forming_call(const HirExpr *e) {
    const char *op = reqcall_op_name(e);

    if (!op)
        return false;
    return strcmp(op, "get_mut") == 0 || strcmp(op, "deref_mut") == 0;
}

static bool spine_has_place_call(const HirExpr *e) {
    if (!e)
        return false;
    if (is_place_forming_call(e))
        return true;
    switch (e->kind) {
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
    case HX_MEMBER:
    case HX_INDEX:
        return spine_has_place_call(e->a);
    case HX_UNARY:
        return e->op == UN_DEREF && spine_has_place_call(e->a);
    default:
        return false;
    }
}

/* Shapes whose place-forming call can be deferred while every projection
   still becomes a SIR projection.  Struct fields (HX_MEMBER) need a field
   index the typed HIR node does not carry in a form this builder can read,
   so a call under one is left to the ordinary bld_place path. */
static bool spine_can_defer(const HirExpr *e) {
    if (!spine_has_place_call(e))
        return true;
    if (is_place_forming_call(e))
        return true;
    switch (e->kind) {
    case HK_DEREF_BI:
    case HK_FIELD_TUPLE:
    case HK_INDEX_BI:
        return spine_can_defer(e->a);
    default:
        return false;
    }
}

/* ---- target preparation ---- */

static TargetPlan *plan_new(Bld *b, uint8_t kind, const HirExpr *e) {
    TargetPlan *p = (TargetPlan *)arena_alloc(b->a, sizeof *p);

    p->kind = kind;
    p->e = e;
    p->key = SIR_NONE;
    return p;
}

/* Clone a requirement call with pre-evaluated argument nodes.  Borrow
   arguments are kept as written so build_call forms their loans and lists
   the two-phase ones in activate[] at the call terminator. */
static const HirExpr *prepare_call(Bld *b, const HirExpr *call) {
    const HirCore *c;
    const HirExprs *args;
    HirExpr **newargs;
    HirExpr *cl;
    HirCore *nc;
    uint32_t i;
    bool changed = false;

    if (!call || call->kind != HK_REQCALL)
        return call;
    c = hir_core(call);
    if (!c || c->kind != HK_REQCALL)
        return call;
    args = &c->u.reqcall.args;
    if (!args->n)
        return call;
    newargs = (HirExpr **)arena_alloc(b->a, (size_t)args->n * sizeof *newargs);
    for (i = 0; i < args->n; i++) {
        const HirExpr *a = args->v[i];

        if (!a || a->kind == HK_BORROW_CORE) {
            newargs[i] = (HirExpr *)a;
            continue;
        }
        {
            SirLocal t = eval_into_temp(b, a);

            newargs[i] = temp_local_expr(b, t, a);
            changed = true;
        }
    }
    if (!changed)
        return call;
    cl = (HirExpr *)arena_alloc(b->a, sizeof *cl);
    *cl = *call;
    nc = (HirCore *)arena_alloc(b->a, sizeof *nc);
    *nc = *c;
    nc->u.reqcall.args.v = newargs;
    nc->u.reqcall.args.n = args->n;
    cl->ext = nc;
    return cl;
}

static uint32_t field_tuple_index(const HirExpr *e) {
    const HirCore *c;

    if (!e)
        return 0;
    c = hir_core(e);
    if (c && c->kind == HK_FIELD_TUPLE)
        return c->u.field.field;
    return e->op;
}

static TargetPlan *prep_target(Bld *b, const HirExpr *e) {
    TargetPlan *p;

    if (!e)
        return NULL;
    if (!spine_has_place_call(e)) {
        p = plan_new(b, TP_READY, e);
        p->ready = bld_place(b, e, BA_EXCL);
        return p;
    }
    if (is_place_forming_call(e)) {
        p = plan_new(b, TP_CALL, e);
        p->call = prepare_call(b, e);
        p->src_ty = e->ty;
        return p;
    }
    switch (e->kind) {
    case HK_DEREF_BI:
        p = plan_new(b, TP_DEREF, e);
        p->base = prep_target(b, e->a);
        p->src_ty = e->a ? e->a->ty : NULL;
        return p;
    case HK_FIELD_TUPLE:
        p = plan_new(b, TP_FIELD, e);
        p->base = prep_target(b, e->a);
        p->src_ty = e->a ? e->a->ty : NULL;
        p->idx = field_tuple_index(e);
        return p;
    case HK_INDEX_BI: {
        const HirExpr *key = e->b;
        const HirCore *c = hir_core(e);

        if (!key && c && c->kind == HK_INDEX_BI)
            key = c->u.index.key;
        p = plan_new(b, TP_INDEX, e);
        p->base = prep_target(b, e->a);
        p->src_ty = e->a ? e->a->ty : NULL;
        p->key = key ? eval_into_temp(b, key) : SIR_NONE;
        return p;
    }
    default:
        p = plan_new(b, TP_READY, e);
        p->ready = bld_place(b, e, BA_EXCL);
        return p;
    }
}

static SirPlace finish_target(Bld *b, TargetPlan *p) {
    SirPlace base;
    SirProj pr;

    if (!p)
        return absent_place();
    switch (p->kind) {
    case TP_READY:
        return p->ready;
    case TP_CALL: {
        SirTy ct = p->call ? p->call->ty : NULL;
        SirPlace dest;

        if (type_is_void(b, ct)) {
            dest = absent_place();
        } else {
            SirLocal t = bld_temp(b, ct, p->call);

            dest = sir_place_local(b->body, t);
        }
        bld_call(b, p->call, dest);
        return dest;
    }
    case TP_DEREF:
        base = finish_target(b, p->base);
        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_DEREF;
        pr.idx = 0;
        pr.key = SIR_NONE;
        pr.ty = p->src_ty;
        return sir_place_proj(b->body, base, pr);
    case TP_FIELD:
        base = finish_target(b, p->base);
        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_FIELD;
        pr.idx = p->idx;
        pr.key = SIR_NONE;
        pr.ty = p->src_ty;
        return sir_place_proj(b->body, base, pr);
    case TP_INDEX:
        base = finish_target(b, p->base);
        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_INDEX;
        pr.idx = 0;
        pr.key = p->key;
        pr.ty = p->src_ty;
        return sir_place_proj(b->body, base, pr);
    default:
        return absent_place();
    }
}

/* ---- compound operator mapping ---- */

static uint32_t assign_binop(uint32_t op) {
    switch (op) {
    case AS_ADD: return BIN_ADD;
    case AS_SUB: return BIN_SUB;
    case AS_MUL: return BIN_MUL;
    case AS_DIV: return BIN_DIV;
    case AS_REM: return BIN_REM;
    case AS_AND: return BIN_BITAND;
    case AS_OR: return BIN_BITOR;
    case AS_XOR: return BIN_BITXOR;
    case AS_SHL: return BIN_SHL;
    case AS_SHR: return BIN_SHR;
    default: return 0;
    }
}

static SirRvalue binary_rv(SirTy ty, uint32_t binop, SirOperand lhs,
                           SirOperand rhs, Arena *a) {
    SirRvalue rv;
    SirOperand *ops;

    memset(&rv, 0, sizeof rv);
    ops = (SirOperand *)arena_alloc(a, 2 * sizeof *ops);
    ops[0] = lhs;
    ops[1] = rhs;
    rv.kind = RV_BINARY;
    rv.sub = (uint8_t)binop;
    rv.ty = ty;
    rv.n = 2;
    rv.ops = ops;
    return rv;
}

static SirPlace bld_dyn_intrin(Bld *b, const HirExpr *at, IntrinId id,
                              SirOperand *args, uint32_t nargs, SirTy ty) {
    SirBlock next = bld_new_block(b);
    SirTerm tm;
    SirLocal tmp;
    SirPlace dest;
    SirOperand *acopy = NULL;

    if (nargs > 0 && args) {
        acopy = (SirOperand *)arena_alloc(b->a, (size_t)nargs * sizeof *acopy);
        memcpy(acopy, args, (size_t)nargs * sizeof *acopy);
    }
    tmp = bld_temp(b, ty ? ty : ty_prim(b->cx->tc, P_VOID), at);
    dest = sir_place_local(b->body, tmp);
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_CALL;
    tm.org = bld_origin(b, at);
    tm.u.call.callee.kind = CL_INTRINSIC;
    tm.u.call.callee.intrinsic = (uint16_t)id;
    tm.u.call.args = acopy;
    tm.u.call.nargs = nargs;
    tm.u.call.dest = dest;
    tm.u.call.target = next;
    bld_term(b, tm);
    bld_set_cur(b, next);
    return dest;
}

static SirOperand dyn_copy_operand(SirPlace p, SirTy ty) {
    SirOperand op;

    memset(&op, 0, sizeof op);
    op.kind = SO_COPY;
    op.place = p;
    op.ty = ty;
    return op;
}

static IntrinId dyn_assign_intrin(uint32_t op) {
    switch (op) {
    case AS_ADD: return IN_DYN_ADD;
    case AS_SUB: return IN_DYN_SUB;
    case AS_MUL: return IN_DYN_MUL;
    case AS_DIV: return IN_DYN_DIV;
    case AS_REM: return IN_DYN_REM;
    default: return IN_COUNT;
    }
}

/* ---- entry point ---- */

void bld_assign(Bld *b, const HirStmt *st) {
    const HirExpr *target;
    const HirExpr *rhs;
    TargetPlan *plan = NULL;
    SirPlace place;
    SirOperand rhs_op;
    SirTy dst_ty;
    bool compound;
    bool defer_call;             /* place-forming call after the RHS */
    bool deferred_fallback;      /* unsupported spine: lower target after RHS */
    uint32_t binop = 0;

    if (!b || !st || !st->e || !st->init)
        return;
    target = st->e;
    rhs = st->init;
    compound = st->op != AS_SET;
    if (target->kind == (uint32_t)HK_DYN_INDEX && target->a && target->b) {
        SirOperand base_op = bld_operand(b, target->a);
        SirOperand key_op = bld_operand(b, target->b);
        SirOperand rhs_op = bld_operand(b, rhs);
        SirOperand args[3];

        args[0] = base_op;
        args[1] = key_op;
        if (!compound) {
            args[2] = rhs_op;
            (void)bld_dyn_intrin(b, target, IN_DYN_INDEX_SET, args, 3, NULL);
            return;
        }
        {
            IntrinId opid = dyn_assign_intrin(st->op);
            SirTy dty = target->ty;
            SirOperand getargs[2];
            SirOperand binargs[2];
            SirPlace oldp, newp;

            if (opid == IN_COUNT)
                return;
            getargs[0] = base_op;
            getargs[1] = key_op;
            oldp = bld_dyn_intrin(b, target, IN_DYN_INDEX_GET,
                                  getargs, 2, dty);
            binargs[0] = dyn_copy_operand(oldp, dty);
            binargs[1] = rhs_op;
            newp = bld_dyn_intrin(b, target, opid, binargs, 2, dty);
            args[2] = dyn_copy_operand(newp, dty);
            (void)bld_dyn_intrin(b, target, IN_DYN_INDEX_SET, args, 3, NULL);
            return;
        }
    }
    if (compound) {
        binop = assign_binop(st->op);
        if (!binop)
            return;
    }
    dst_ty = target->ty;
    defer_call = spine_has_place_call(target);
    deferred_fallback = defer_call && !spine_can_defer(target);

    memset(&place, 0, sizeof place);
    memset(&rhs_op, 0, sizeof rhs_op);

    if (deferred_fallback) {
        /* Unknown place-forming shape: still evaluate the RHS before the
           place-forming call by lowering the whole target afterwards. */
        rhs_op = bld_operand(b, rhs);
        place = bld_place(b, target, BA_EXCL);
    } else {
        if (defer_call)
            plan = prep_target(b, target);
        else
            place = bld_place(b, target, BA_EXCL);
        rhs_op = bld_operand(b, rhs);
        if (plan)
            place = finish_target(b, plan);
    }

    if (!compound) {
        SirRvalue rv;
        SirOperand *ops;

        memset(&rv, 0, sizeof rv);
        ops = (SirOperand *)arena_alloc(b->a, sizeof *ops);
        ops[0] = rhs_op;
        rv.kind = RV_USE;
        rv.ty = dst_ty;
        rv.n = 1;
        rv.ops = ops;
        if (type_needs_drop(b, dst_ty))
            emit_overwrite_drop(b, place, target);
        emit_assign_rv(b, place, rv, target);
        return;
    }

    if (b->cx && b->cx->tc && dyn_is_type(b->cx->tc, dst_ty)) {
        IntrinId opid = dyn_assign_intrin(st->op);

        if (opid != IN_COUNT) {
            SirOperand args[2];
            SirPlace newp;

            args[0] = dyn_copy_operand(place, dst_ty);
            args[1] = rhs_op;
            newp = bld_dyn_intrin(b, target, opid, args, 2, dst_ty);
            emit_assign_use(b, place, dst_ty,
                            dyn_copy_operand(newp, dst_ty), target);
            return;
        }
    }

    {
        bool copy = type_is_copy(b, dst_ty);
        bool needs_drop = type_needs_drop(b, dst_ty);
        SirOperand old;
        SirRvalue rv;

        memset(&old, 0, sizeof old);
        old.kind = copy ? SO_COPY : SO_MOVE;
        old.flags = 0;
        old.place = place;
        old.ty = dst_ty;
        old.k = NULL;
        rv = binary_rv(dst_ty, binop, old, rhs_op, b->a);
        if (!needs_drop) {
            emit_assign_rv(b, place, rv, target);
            return;
        }
        /* The old value is needed by the operation, so it is read before the
           old value is dropped: compute into a temporary, drop the old
           value, then store. */
        {
            SirLocal t = bld_temp(b, dst_ty, target);
            SirPlace tplace = sir_place_local(b->body, t);
            SirOperand moved;

            emit_assign_rv(b, tplace, rv, target);
            emit_overwrite_drop(b, place, target);
            memset(&moved, 0, sizeof moved);
            moved.kind = copy ? SO_COPY : SO_MOVE;
            moved.flags = 0;
            moved.place = tplace;
            moved.ty = dst_ty;
            moved.k = NULL;
            emit_assign_use(b, place, dst_ty, moved, target);
        }
    }
}
