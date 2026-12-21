/* Sound bounds-check elimination for SIR.

   Only simple unsigned induction loops are analyzed:

       for i in 0..n        -> header `i < n`, counter starts at 0
       while i < n          -> header `i < n`, counter starts at 0

   where the loop has one preheader, one latch/back edge, a straight-line
   body whose entry block is the header's true target, and every runtime
   index check in the loop is either:
     - s[i] with n == len(s) (or a fixed array length n <= len), proven, or
     - s[i] with an arbitrary unsigned n, guarded once by n <= len(s), or
     - s[base + i] with a stable unsigned base, guarded once by
       base <= len(s) && n <= len(s) - base.
   A guard is emitted in the preheader and skipped when n == 0 (the loop does
   not run then); the guard subtracts only after the base <= len test, so no
   unsigned wrap is possible.  Signed counters, non-straight-line loops,
   calls, drops, trapping arithmetic and mutable slice headers are left
   untouched.  All proven projections are marked PJF_UNCHECKED in the SIR so
   the emitter selects the unchecked tail form; the checked form remains the
   default everywhere else. */

#include "sir/bounds.h"

#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "sema/types.h"
#include "syntax/ast.h"

typedef struct LocInfo {
    uint32_t assigns;
    const SirStmt *st;
    SirBlock blk;
    uint32_t si;
} LocInfo;

typedef struct Acc {
    SirBlock blk;
    uint32_t si;
    const SirStmt *st;
    const SirProj *pr;
    SirPlace prefix;
} Acc;

typedef struct AccVec {
    Acc *v;
    uint32_t n, cap;
} AccVec;

typedef struct LoopWork {
    const SirBody *b;
    uint32_t nb;
    const uint32_t *pfirst;
    const SirBlock *plist;
    const LocInfo *li;
    uint32_t nloc;
    Arena *a;
    SirBoundsPlan *plan;
    bool mark;
} LoopWork;

static void acc_push(AccVec *av, Acc a) {
    if (av->n == av->cap) {
        size_t need = av->cap ? (size_t)av->cap * 2u : 8u;

        if (need > (size_t)UINT32_MAX)
            return;
        av->v = base_realloc_n(av->v, need, sizeof *av->v, "bounds accesses");
        av->cap = (uint32_t)need;
    }
    av->v[av->n++] = a;
}

static bool proj_eq(const SirProj *a, const SirProj *b) {
    if (a->kind != b->kind)
        return false;
    switch (a->kind) {
    case PJ_FIELD:
    case PJ_DOWNCAST:
        return a->idx == b->idx;
    case PJ_INDEX:
        return a->idx == b->idx && a->key == b->key;
    case PJ_DEREF:
        return true;
    default:
        return false;
    }
}

static bool place_eq(const SirPlace *a, const SirPlace *b) {
    uint32_t i;

    if (!a || !b)
        return false;
    if (a->base != b->base || a->id != b->id || a->nproj != b->nproj)
        return false;
    for (i = 0; i < a->nproj; i++) {
        if (!a->proj || !b->proj || !proj_eq(&a->proj[i], &b->proj[i]))
            return false;
    }
    return true;
}

static bool type_unsigned_int(const Type *t) {
    const Type *ty = ty_prune(t);

    if (!ty || ty->kind != TY_PRIM)
        return false;
    switch ((PrimKind)ty->prim) {
    case P_U8: case P_U16: case P_U32: case P_U64: case P_USIZE:
    case P_C_UCHAR: case P_C_USHORT: case P_C_UINT: case P_C_ULONG:
    case P_C_ULLONG:
        return true;
    default:
        return false;
    }
}

static bool const_op_u64(const SirOperand *o, uint64_t *out) {
    const CtVal *k;

    if (!o || o->kind != SO_CONST)
        return false;
    k = o->k;
    if (!k || k->k != CV_INT)
        return false;
    if (k->sgn && k->as.i < 0)
        return false;
    if (out)
        *out = (uint64_t)k->as.i;
    return true;
}

static bool op_is_plain_local(const SirOperand *o, const SirBody *b,
                              SirLocal *out) {
    if (!o || o->kind != SO_COPY)
        return false;
    if (o->place.nproj != 0 || o->place.base != PB_LOCAL)
        return false;
    if (o->place.id == SIR_NONE || o->place.id >= b->nlocals)
        return false;
    if (out)
        *out = o->place.id;
    return true;
}

static bool op_equal(const SirOperand *a, const SirOperand *b) {
    if (a->kind != b->kind)
        return false;
    if (a->kind == SO_CONST) {
        const CtVal *ka = a->k, *kb = b->k;

        if (!ka || !kb || ka->k != kb->k)
            return a->k == b->k;
        if (ka->k == CV_INT)
            return ka->as.i == kb->as.i;
        if (ka->k == CV_BOOL)
            return ka->as.b == kb->as.b;
        return ka == kb;
    }
    if (a->kind == SO_COPY || a->kind == SO_MOVE)
        return place_eq(&a->place, &b->place);
    return false;
}

static bool guard_equal(const SirBoundsGuard *g, SirBlock at,
                        const SirPlace *slice, SirLocal base,
                        const SirOperand *count, uint8_t kind) {
    if (g->at != at || g->base != base || g->kind != kind)
        return false;
    if (!place_eq(&g->slice, slice))
        return false;
    return op_equal(&g->count, count);
}

static void plan_add_guard(LoopWork *w, SirBlock at, const SirPlace *slice,
                           SirLocal base, const SirOperand *count,
                           uint8_t kind, Pos pos) {
    SirBoundsGuard *g;

    for (g = w->plan->head; g; g = g->next)
        if (guard_equal(g, at, slice, base, count, kind))
            return;
    g = arena_alloc(w->a, sizeof *g);
    if (!g)
        return;
    memset(g, 0, sizeof *g);
    g->at = at;
    g->slice = *slice;
    g->base = base;
    g->count = *count;
    g->kind = kind;
    g->pos = pos;
    if (w->plan->tail)
        w->plan->tail->next = g;
    else
        w->plan->head = g;
    w->plan->tail = g;
    w->plan->nguards++;
}

/* ---- whole-body local definitions ---- */

static void scan_locals(const SirBody *b, LocInfo *li) {
    uint32_t blk, si;

    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];

            if (st->kind == ST_ASSIGN && st->u.assign.dst.base == PB_LOCAL &&
                st->u.assign.dst.nproj == 0 &&
                st->u.assign.dst.id < b->nlocals) {
                LocInfo *x = &li[st->u.assign.dst.id];

                x->assigns++;
                x->st = st;
                x->blk = blk;
                x->si = si;
            }
        }
        if (bd->term.kind == TM_CALL) {
            const SirPlace *d = &bd->term.u.call.dest;

            if (d->base == PB_LOCAL && d->nproj == 0 &&
                d->id != SIR_NONE && d->id < b->nlocals) {
                li[d->id].assigns++;
                li[d->id].st = NULL;
            }
        }
    }
}

/* ---- place / statement walkers ---- */

static void walk_place(LoopWork *w, AccVec *av, const SirPlace *p,
                       SirBlock blk, uint32_t si, const SirStmt *st) {
    uint32_t i, n = p ? p->nproj : 0;

    (void)w;
    if (!p || !p->proj)
        return;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];

        if (pr->kind != PJ_INDEX)
            continue;
        {
            Acc a;

            memset(&a, 0, sizeof a);
            a.blk = blk;
            a.si = si;
            a.st = st;
            a.pr = pr;
            a.prefix = *p;
            a.prefix.nproj = i;
            acc_push(av, a);
        }
    }
}

static void walk_operand(LoopWork *w, AccVec *av, const SirOperand *o,
                         SirBlock blk, uint32_t si, const SirStmt *st) {
    if (!o)
        return;
    if (o->kind == SO_COPY || o->kind == SO_MOVE)
        walk_place(w, av, &o->place, blk, si, st);
}

static void walk_rvalue(LoopWork *w, AccVec *av, const SirRvalue *rv,
                        SirBlock blk, uint32_t si, const SirStmt *st) {
    uint32_t i;

    if (!rv)
        return;
    if (rv->kind == RV_REF || rv->kind == RV_LEN || rv->kind == RV_DISCR)
        walk_place(w, av, &rv->place, blk, si, st);
    for (i = 0; i < rv->n; i++)
        walk_operand(w, av, &rv->ops[i], blk, si, st);
}

static void collect_accesses(LoopWork *w, AccVec *av, const SirBlock *blocks,
                             uint32_t nblocks) {
    uint32_t bi, si;

    for (bi = 0; bi < nblocks; bi++) {
        uint32_t blk = blocks[bi];
        const SirBlockData *bd = &w->b->blocks[blk];

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];

            if (st->kind != ST_ASSIGN)
                continue;
            walk_place(w, av, &st->u.assign.dst, blk, si, st);
            walk_rvalue(w, av, &st->u.assign.rv, blk, si, st);
        }
    }
}

/* ---- CFG helpers ---- */

static bool pred_count(const LoopWork *w, SirBlock blk, uint32_t *out) {
    if (blk == SIR_NONE || blk >= w->nb)
        return false;
    *out = w->pfirst[blk + 1] - w->pfirst[blk];
    return true;
}

/* ---- statement checks ---- */

static bool rv_hoist_safe(const SirRvalue *rv) {
    uint8_t k, op;

    if (!rv)
        return false;
    k = rv->kind;
    switch (k) {
    case RV_USE:
    case RV_REF:
    case RV_LEN:
    case RV_UNARY:
    case RV_AGG:
        return true;
    case RV_BINARY:
        op = rv->sub;
        switch (op) {
        case BIN_ADD: case BIN_SUB: case BIN_MUL:
        case BIN_BITAND: case BIN_BITXOR: case BIN_BITOR:
        case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE:
        case BIN_EQ: case BIN_NE: case BIN_LAND: case BIN_LOR:
            return true;
        default:
            return false;
        }
    default:
        return false;
    }
}

static bool stmt_allowed(const SirStmt *st, bool header) {
    if (!st)
        return false;
    switch (st->kind) {
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        return true;
    case ST_ASSIGN:
        if (!rv_hoist_safe(&st->u.assign.rv))
            return false;
        return !header || st->u.assign.dst.base == PB_LOCAL;
    default:
        return false;
    }
}

/* True when D writes the slice header P (P is a prefix of D's root path,
   with the written projections being a prefix of P's projections). */
static bool dst_modifies_prefix(const SirPlace *d, const SirPlace *p) {
    uint32_t i, n;

    if (!d || !p || d->base != p->base || d->id != p->id)
        return false;
    if (d->nproj > p->nproj)
        return false;
    n = d->nproj;
    for (i = 0; i < n; i++) {
        if (!d->proj || !p->proj || !proj_eq(&d->proj[i], &p->proj[i]))
            return false;
    }
    return true;
}

static bool loop_modifies_local(const SirBody *b, const uint8_t *in_set,
                                const SirBlock *blocks, uint32_t nblocks,
                                SirLocal l) {
    uint32_t bi, si;

    (void)in_set;
    for (bi = 0; bi < nblocks; bi++) {
        const SirBlockData *bd = &b->blocks[blocks[bi]];

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];

            if (st->kind == ST_ASSIGN && st->u.assign.dst.base == PB_LOCAL &&
                st->u.assign.dst.nproj == 0 &&
                st->u.assign.dst.id == l)
                return true;
        }
        if (bd->term.kind == TM_CALL) {
            const SirPlace *d = &bd->term.u.call.dest;

            if (d->base == PB_LOCAL && d->nproj == 0 && d->id == l)
                return true;
        }
    }
    return false;
}

static bool loop_modifies_prefix(const SirBody *b, const SirBlock *blocks,
                                 uint32_t nblocks, const SirPlace *pref) {
    uint32_t bi, si;

    for (bi = 0; bi < nblocks; bi++) {
        const SirBlockData *bd = &b->blocks[blocks[bi]];

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];

            if (st->kind == ST_ASSIGN &&
                dst_modifies_prefix(&st->u.assign.dst, pref))
                return true;
        }
    }
    return false;
}

/* ---- per-loop proof ---- */

static bool header_condition(LoopWork *w, SirBlock h, const Type **out_i_ty,
                             SirLocal *out_i, SirOperand *out_bound,
                             SirLocal *out_bound_local, SirBlock *out_body,
                             Pos *out_pos) {
    const SirBody *b = w->b;
    const SirBlockData *bd = &b->blocks[h];
    const SirTerm *t = &bd->term;
    const SirOperand *discr;
    SirLocal cond_l;
    uint32_t si, writes = 0;
    const SirStmt *cst = NULL;
    const SirRvalue *rv;
    SirLocal i, bound_l = SIR_NONE;
    const SirOperand *lhs, *rhs;
    const Type *ity;

    if (t->kind != TM_SWITCH)
        return false;
    if (t->u.sw.origin_kind != (uint8_t)SW_WHILE &&
        t->u.sw.origin_kind != (uint8_t)SW_FOR_ITER)
        return false;
    if (t->u.sw.ncase != 1 || !t->u.sw.cases)
        return false;
    if (t->u.sw.cases[0].value != 1)
        return false;
    if (t->u.sw.otherwise == SIR_NONE ||
        t->u.sw.cases[0].target == SIR_NONE ||
        t->u.sw.cases[0].target == h ||
        t->u.sw.cases[0].target == t->u.sw.otherwise)
        return false;
    discr = &t->u.sw.discr;
    if (!op_is_plain_local(discr, b, &cond_l))
        return false;
    for (si = 0; si < bd->nstmt; si++) {
        const SirStmt *st = &bd->stmt[si];

        if (st->kind != ST_ASSIGN)
            continue;
        if (st->u.assign.dst.base != PB_LOCAL ||
            st->u.assign.dst.nproj != 0 ||
            st->u.assign.dst.id >= b->nlocals ||
            st->u.assign.dst.id != cond_l)
            return false;
        writes++;
        cst = st;
    }
    if (writes != 1 || !cst)
        return false;
    rv = &cst->u.assign.rv;
    if (rv->kind != RV_BINARY || rv->sub != (uint8_t)BIN_LT || rv->n != 2)
        return false;
    lhs = &rv->ops[0];
    rhs = &rv->ops[1];
    if (!op_is_plain_local(lhs, b, &i))
        return false;
    if (i == cond_l || i == SIR_NONE)
        return false;
    ity = ty_prune((const Type *)b->locals[i].ty);
    if (!type_unsigned_int(ity))
        return false;
    if (!op_is_plain_local(rhs, b, &bound_l)) {
        uint64_t dummy = 0;

        if (!const_op_u64(rhs, &dummy))
            return false;
        if (!type_unsigned_int((const Type *)rhs->ty))
            return false;
        bound_l = SIR_NONE;
    } else {
        const Type *bty = ty_prune((const Type *)b->locals[bound_l].ty);

        if (bound_l == i || !type_unsigned_int(bty))
            return false;
    }
    *out_i_ty = ity;
    *out_i = i;
    *out_bound = *rhs;
    if (out_bound_local)
        *out_bound_local = bound_l;
    *out_body = t->u.sw.cases[0].target;
    *out_pos = cst->org.pos;
    if (!out_pos->file && !out_pos->off)
        *out_pos = t->org.pos;
    return true;
}

static bool key_plus_base(LoopWork *w, Acc *a, SirBlock body, SirLocal counter,
                          SirLocal *out_base, bool *out_base_zero) {
    const SirBody *b = w->b;
    SirLocal key = a->pr->key;
    const LocInfo *ki;
    const SirRvalue *rv;
    uint8_t op;
    SirLocal l0 = SIR_NONE, l1 = SIR_NONE;
    bool c0 = false, c1 = false;

    if (key == SIR_NONE || key == counter || key >= w->nloc)
        return false;
    ki = &w->li[key];
    if (ki->assigns != 1 || !ki->st || ki->blk != body || ki->si >= a->si)
        return false;
    if (ki->st->kind != ST_ASSIGN)
        return false;
    rv = &ki->st->u.assign.rv;
    if (rv->kind != RV_BINARY || rv->sub != (uint8_t)BIN_ADD || rv->n != 2)
        return false;
    op = 0;
    (void)op;
    if (op_is_plain_local(&rv->ops[0], b, &l0))
        ;
    else if (const_op_u64(&rv->ops[0], NULL))
        c0 = true;
    else
        return false;
    if (op_is_plain_local(&rv->ops[1], b, &l1))
        ;
    else if (const_op_u64(&rv->ops[1], NULL))
        c1 = true;
    else
        return false;
    if (c0 && l1 == counter) {
        *out_base = SIR_NONE;
        *out_base_zero = true;
        return true;
    }
    if (c1 && l0 == counter) {
        *out_base = SIR_NONE;
        *out_base_zero = true;
        return true;
    }
    if (l0 == counter && l1 != SIR_NONE && l1 != counter) {
        if (!type_unsigned_int((const Type *)b->locals[l1].ty))
            return false;
        *out_base = l1;
        *out_base_zero = false;
        return true;
    }
    if (l1 == counter && l0 != SIR_NONE && l0 != counter) {
        if (!type_unsigned_int((const Type *)b->locals[l0].ty))
            return false;
        *out_base = l0;
        *out_base_zero = false;
        return true;
    }
    return false;
}

static bool bound_is_const(LoopWork *w, const SirOperand *bound,
                           SirBlock pre, uint64_t *out) {
    const LocInfo *li;
    const SirRvalue *rv;

    if (bound->kind == SO_CONST)
        return const_op_u64(bound, out);
    if (bound->kind != SO_COPY || bound->place.base != PB_LOCAL ||
        bound->place.nproj != 0 || bound->place.id >= w->nloc)
        return false;
    li = &w->li[bound->place.id];
    if (li->assigns != 1 || !li->st || li->blk != pre)
        return false;
    if (li->st->kind != ST_ASSIGN)
        return false;
    rv = &li->st->u.assign.rv;
    if (rv->kind != RV_USE || rv->n != 1)
        return false;
    return const_op_u64(&rv->ops[0], out);
}

static bool bound_equals_slice_len(LoopWork *w, const SirOperand *bound,
                                   const SirPlace *slice, SirBlock pre) {
    const LocInfo *li;
    const SirRvalue *rv;

    if (bound->kind != SO_COPY || bound->place.base != PB_LOCAL ||
        bound->place.nproj != 0 || bound->place.id >= w->nloc)
        return false;
    li = &w->li[bound->place.id];
    if (li->assigns != 1 || !li->st || li->blk != pre)
        return false;
    if (li->st->kind != ST_ASSIGN)
        return false;
    rv = &li->st->u.assign.rv;
    if (rv->kind != RV_LEN)
        return false;
    return place_eq(&rv->place, slice);
}

/* Returns true when the check at A is covered without a guard (proved). */
static bool access_covered_proved(LoopWork *w, const Acc *a,
                                  const SirOperand *bound, SirBlock pre,
                                  const Type *src) {
    const Type *ty = ty_prune(src);
    uint64_t n = 0;

    if (!ty)
        return false;
    if (bound_equals_slice_len(w, bound, &a->prefix, pre))
        return ty->kind == TY_SLICE || ty->kind == TY_SLICE_MUT ||
               ty->kind == TY_STR || ty->kind == TY_ARRAY;
    if (ty->kind == TY_ARRAY && ty->len && ty->len->k == CONST_VAL &&
        bound_is_const(w, bound, pre, &n) && n <= ty->len->val)
        return true;
    return false;
}

static bool loop_is_straight(const LoopWork *w, SirBlock h, SirBlock body,
                             uint32_t **out_blocks, uint32_t *out_n) {
    const SirBody *b = w->b;
    uint32_t nb = w->nb, sp = 0, cnt = 0, i;
    uint8_t *seen;
    SirBlock *stack;
    SirBlock *blocks;
    SirBlock latch = SIR_NONE;
    uint32_t preds_h = 0, oc = 0, pc;
    const SirBlockData *hbd = &b->blocks[h];
    const SirTerm *ht = &hbd->term;

    if (hbd->flags & BF_LOOP_HEADER) {
        /* marked, expected */
    }
    if (!pred_count(w, body, &pc) || pc != 1 ||
        w->plist[w->pfirst[body]] != h)
        return false;
    seen = base_calloc_n(nb, 1, "bounds loop seen");
    stack = base_calloc_n(nb, sizeof *stack, "bounds loop stack");
    blocks = base_calloc_n(nb + 1, sizeof *blocks, "bounds loop blocks");
    seen[body] = 1;
    stack[sp++] = body;
    blocks[cnt++] = body;
    while (sp > 0) {
        SirBlock cur = stack[--sp];
        const SirTerm *t = &b->blocks[cur].term;

        if (t->kind != TM_GOTO) {
            free(seen);
            free(stack);
            free(blocks);
            return false;
        }
        if (t->u.go == SIR_NONE || t->u.go >= nb) {
            free(seen);
            free(stack);
            free(blocks);
            return false;
        }
        if (t->u.go == h) {
            if (latch != SIR_NONE && latch != cur) {
                free(seen);
                free(stack);
                free(blocks);
                return false;
            }
            latch = cur;
            continue;
        }
        if (!seen[t->u.go]) {
            seen[t->u.go] = 1;
            stack[sp++] = t->u.go;
            blocks[cnt++] = t->u.go;
        }
    }
    if (latch == SIR_NONE) {
        free(seen);
        free(stack);
        free(blocks);
        return false;
    }
    /* Every block must reach the latch: since each has one goto successor,
       walk from each block up to nb steps. */
    for (i = 0; i < cnt; i++) {
        SirBlock cur = blocks[i];
        uint32_t steps = 0;
        bool ok = false;

        while (steps++ <= nb) {
            const SirTerm *t = &b->blocks[cur].term;

            if (t->kind != TM_GOTO)
                break;
            cur = t->u.go;
            if (cur == h) {
                ok = true;
                break;
            }
            if (cur == SIR_NONE || cur >= nb || !seen[cur])
                break;
        }
        if (!ok) {
            free(seen);
            free(stack);
            free(blocks);
            return false;
        }
    }
    /* Header predecessors: exactly one outside P (a goto) and the latch. */
    preds_h = w->pfirst[h + 1] - w->pfirst[h];
    if (preds_h != 2) {
        free(seen);
        free(stack);
        free(blocks);
        return false;
    }
    for (i = 0; i < preds_h; i++) {
        SirBlock p = w->plist[w->pfirst[h] + i];

        if (p == latch)
            continue;
        if (seen[p]) {
            free(seen);
            free(stack);
            free(blocks);
            return false;
        }
        oc++;
        if (b->blocks[p].term.kind != TM_GOTO ||
            b->blocks[p].term.u.go != h) {
            free(seen);
            free(stack);
            free(blocks);
            return false;
        }
    }
    if (oc != 1) {
        free(seen);
        free(stack);
        free(blocks);
        return false;
    }
    (void)ht;
    blocks[cnt] = h;
    *out_blocks = blocks;   /* first `cnt` are body S blocks; blocks[cnt] is h */
    *out_n = cnt;
    free(seen);
    free(stack);
    return true;
}

static bool counter_starts_zero(const LoopWork *w, SirBlock pre,
                                SirLocal i) {
    const SirBody *b = w->b;
    const SirBlockData *bd = &b->blocks[pre];
    uint32_t si = bd->nstmt;

    while (si > 0) {
        const SirStmt *st = &bd->stmt[--si];

        if (st->kind == ST_ASSIGN && st->u.assign.dst.base == PB_LOCAL &&
            st->u.assign.dst.nproj == 0 && st->u.assign.dst.id == i) {
            const SirRvalue *rv = &st->u.assign.rv;
            uint64_t v = 1;

            if (rv->kind == RV_USE && rv->n == 1 &&
                const_op_u64(&rv->ops[0], &v))
                return v == 0;
            return false;
        }
    }
    return false;
}

static void analyze_loop(LoopWork *w, SirBlock h) {
    const SirBody *b = w->b;
    const Type *i_ty = NULL;
    SirLocal i = SIR_NONE, bound_l = SIR_NONE;
    SirOperand bound;
    SirBlock body = SIR_NONE;
    Pos cond_pos;
    uint32_t nbody = 0, bi, si;
    uint32_t *body_blocks = NULL;
    AccVec av;
    uint8_t *in_loop = NULL;
    uint32_t nloop;
    SirBlock *loop_blocks = NULL;
    const SirBlockData *hbd = &b->blocks[h];
    bool reject = false;
    bool *guard_needed = NULL;
    uint8_t *is_proved = NULL;
    SirLocal *base_for = NULL;
    uint8_t *kind_for = NULL;

    memset(&av, 0, sizeof av);
    memset(&bound, 0, sizeof bound);
    if (!header_condition(w, h, &i_ty, &i, &bound, &bound_l, &body,
                          &cond_pos))
        return;
    if (!loop_is_straight(w, h, body, &body_blocks, &nbody))
        return;
    nloop = nbody + 1;
    loop_blocks = base_calloc_n(nloop, sizeof *loop_blocks, "bounds loop set");
    for (bi = 0; bi < nbody; bi++)
        loop_blocks[bi] = body_blocks[bi];
    loop_blocks[nbody] = h;
    in_loop = base_calloc_n(w->nb, 1, "bounds loop mask");
    for (bi = 0; bi < nbody; bi++)
        in_loop[body_blocks[bi]] = 1;
    in_loop[h] = 1;
    /* Header statements are restricted to storage markers and the single
       condition assignment; other assignments in it are not analyzed. */
    for (si = 0; si < hbd->nstmt && !reject; si++) {
        const SirStmt *st = &hbd->stmt[si];

        if (!stmt_allowed(st, true)) {
            reject = true;
            break;
        }
        if (st->kind == ST_ASSIGN) {
            if (st->u.assign.dst.base != PB_LOCAL ||
                st->u.assign.dst.nproj != 0 ||
                st->u.assign.dst.id == i || st->u.assign.dst.id == bound_l)
                reject = true;
        }
    }
    /* Body blocks: straight-line assignments/storage only. */
    for (bi = 0; bi < nbody && !reject; bi++) {
        const SirBlockData *bd = &b->blocks[body_blocks[bi]];

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *st = &bd->stmt[si];

            if (!stmt_allowed(st, false)) {
                reject = true;
                break;
            }
        }
    }
    if (reject)
        goto done;
    if (!counter_starts_zero(w, w->plist[w->pfirst[h]], i))
        goto done;
    if (bound_l != SIR_NONE &&
        loop_modifies_local(b, in_loop, loop_blocks, nloop, bound_l))
        goto done;
    /* Collect every index projection in the loop and require all of them to
       be in the entry body block. */
    collect_accesses(w, &av, loop_blocks, nloop);
    for (bi = 0; bi < av.n; bi++) {
        if (av.v[bi].blk != body) {
            reject = true;
            break;
        }
    }
    if (reject || av.n == 0)
        goto done;
    /* Per-access decisions. */
    {
        const SirBlockData *bbd = &b->blocks[body];
        uint32_t first_write = SIR_NONE;

        for (si = 0; si < bbd->nstmt; si++) {
            const SirStmt *st = &bbd->stmt[si];

            if (st->kind == ST_ASSIGN && st->u.assign.dst.base == PB_LOCAL &&
                st->u.assign.dst.nproj == 0 && st->u.assign.dst.id == i) {
                first_write = si;
                break;
            }
        }
        for (bi = 0; bi < av.n; bi++) {
            if (first_write != SIR_NONE && av.v[bi].si > first_write) {
                reject = true;
                break;
            }
        }
        if (reject)
            goto done;
    }
    guard_needed = xcalloc(av.n, sizeof *guard_needed);
    is_proved = xcalloc(av.n, sizeof *is_proved);
    base_for = xmalloc(av.n * sizeof *base_for);
    kind_for = xcalloc(av.n, sizeof *kind_for);
    for (bi = 0; bi < av.n; bi++) {
        Acc *a = &av.v[bi];
        const SirProj *pr = a->pr;
        const Type *src = ty_prune((const Type *)pr->ty);
        uint32_t pj;
        bool previous_index = false;
        SirLocal base = SIR_NONE;
        bool base_zero = false;
        uint8_t kind;

        base_for[bi] = SIR_NONE;
        if (!src) {
            reject = true;
            break;
        }
        if (src->kind == TY_PTR)
            continue;             /* raw pointer: unsized, never checked */
        if (src->kind != TY_SLICE && src->kind != TY_SLICE_MUT &&
            src->kind != TY_STR && src->kind != TY_ARRAY) {
            reject = true;
            break;
        }
        for (pj = 0; pj < a->prefix.nproj; pj++) {
            if (a->prefix.proj[pj].kind == PJ_INDEX) {
                previous_index = true;
                break;
            }
        }
        if (previous_index) {
            reject = true;
            break;
        }
        if (pr->key == SIR_NONE) {
            uint64_t k = (uint64_t)pr->idx;

            if (src->kind == TY_ARRAY && src->len &&
                src->len->k == CONST_VAL && k < src->len->val)
                continue;         /* constant in-range array index: no check */
            reject = true;
            break;
        }
        if (pr->key == i) {
            base_zero = true;
            base = SIR_NONE;
        } else if (!key_plus_base(w, a, body, i, &base, &base_zero)) {
            reject = true;
            break;
        }
        if (!base_zero) {
            if (base == SIR_NONE || base >= w->nloc ||
                loop_modifies_local(b, in_loop, loop_blocks, nloop, base)) {
                reject = true;
                break;
            }
        }
        /* Every slice prefix used must have a stable header in the loop. */
        if (loop_modifies_prefix(b, loop_blocks, nloop, &a->prefix)) {
            reject = true;
            break;
        }
        if (base_zero) {
            if (access_covered_proved(w, a, &bound,
                                      w->plist[w->pfirst[h]], src)) {
                is_proved[bi] = 1;
                base_for[bi] = SIR_NONE;
                kind_for[bi] = SIR_BOUNDS_COUNT;
                continue;
            }
            kind = SIR_BOUNDS_COUNT;
        } else {
            kind = SIR_BOUNDS_EXTENT;
        }
        base_for[bi] = base;
        kind_for[bi] = kind;
        guard_needed[bi] = true;
    }
    if (reject)
        goto done;
    /* Commit marks and guards only after the whole loop validated. */
    for (bi = 0; bi < av.n; bi++) {
        Acc *a = &av.v[bi];

        if (a->pr->kind != PJ_INDEX)
            continue;
        if (!is_proved[bi] && !guard_needed[bi])
            continue;             /* raw pointer or constant in-range */
        w->plan->elided++;
        if (w->mark) {
            SirProj *mpr = (SirProj *)(uintptr_t)a->pr;

            mpr->flags |= (uint8_t)PJF_UNCHECKED;
        }
        if (guard_needed[bi]) {
            plan_add_guard(w, w->plist[w->pfirst[h]], &a->prefix,
                           base_for[bi], &bound, kind_for[bi], cond_pos);
        }
    }

done:
    free(guard_needed);
    free(is_proved);
    free(base_for);
    free(kind_for);
    free(in_loop);
    free(loop_blocks);
    free(body_blocks);
    free(av.v);
}

SirBoundsPlan *sir_bounds_analyze(SirBody *b, Arena *a, bool mark) {
    SirBoundsPlan *plan;
    LocInfo *li;
    uint32_t *pfirst = NULL;
    SirBlock *plist = NULL;
    LoopWork w;
    uint32_t h;

    if (!a || !b)
        return NULL;
    plan = arena_alloc(a, sizeof *plan);
    memset(plan, 0, sizeof *plan);
    if (!b->blocks || b->nblocks == 0 || b->nlocals == 0)
        return plan;
    li = base_calloc_n(b->nlocals, sizeof *li, "bounds locals");
    scan_locals(b, li);
    sir_preds(b, &pfirst, &plist);
    memset(&w, 0, sizeof w);
    w.b = b;
    w.nb = b->nblocks;
    w.pfirst = pfirst;
    w.plist = plist;
    w.li = li;
    w.nloc = b->nlocals;
    w.a = a;
    w.plan = plan;
    w.mark = mark;
    for (h = 0; h < b->nblocks; h++) {
        if (b->blocks[h].flags & BF_LOOP_HEADER)
            analyze_loop(&w, h);
    }
    free(li);
    return plan;
}
