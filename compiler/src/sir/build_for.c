/* Built-in range and element `for` lowering (spec/language.md §8.5,
   compiler/docs/sir.md "Builder rules").

   HIR keeps the built-in `for x in e` forms as HS_FOR with the AST node
   NK_FOR_IN; the iterable stays in st->e and the binder in st->def.  The
   built-in forms are the ranges `lo..hi`/`lo..=hi` and iteration over an
   array, slice, slice_mut or str (directly, or through a `ref`/`mut` borrow).
   Iteration over a user Iterator/IntoIter type is not a built-in form and is
   left to the protocol lowering; this file only lowers the forms the type
   checker resolves without a satisfaction (sugar_for.c).

   Both forms lower to a header test with a SW_FOR_ITER switch, a body block,
   a continue/increment block and an exit block.  The loop header is marked
   BF_LOOP_HEADER.  The binder belongs to the loop scope, so a break leaves
   only the body scopes and reaches the exit block, where the common loop
   scope cleanup (storage dead and any iterable-bound temporaries) runs. */

#include <stddef.h>
#include <string.h>

#include "base.h"
#include "check/check.h"
#include "sirbuild.h"
#include "sema/types.h"
#include "ct/value.h"
#include "syntax/ast.h"

/* Primitive types the builder introduces for an index, a length and a
   boolean condition.  The body's TyView is an adapter over the same TyCtx;
   the types are used opaquely as SirTy from here on. */
static const Type *for_prim(Bld *b, PrimKind p) {
    if (!b || !b->cx || !b->cx->tc)
        return NULL;
    return ty_prim(b->cx->tc, p);
}

static bool for_place_present(const SirPlace *p) {
    return p && !(p->base == PB_LOCAL && p->id == SIR_NONE && p->nproj == 0);
}

static SirPlace for_local_place(Bld *b, SirLocal l) {
    return sir_place_local(b->body, l);
}

static SirOperand for_copy_operand(Bld *b, SirLocal l, SirTy ty) {
    SirOperand o;

    (void)b;
    memset(&o, 0, sizeof o);
    o.kind = SO_COPY;
    o.place = sir_place_local(b->body, l);
    o.ty = ty;
    return o;
}

static SirOperand for_const_operand(const struct CtVal *v, SirTy ty) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    o.k = v;
    return o;
}

/* A positive small integer constant for the hidden increment or initial
   index.  The value is 0 or 1, so it fits every integer kind; the sign and
   C99 minimum width describe the SIR constant to the dumps and M6. */
static const struct CtVal *for_int_const(Bld *b, uint64_t value, SirTy ty) {
    struct CtVal *v = arena_alloc(b->a, sizeof *v);
    int bits = 64;
    bool sgn = true;

    memset(v, 0, sizeof *v);
    v->k = CV_INT;
    if (ty && ty->kind == TY_PRIM) {
        bits = (int)prim_bits_min((PrimKind)ty->prim);
        sgn = prim_is_signed((PrimKind)ty->prim);
        if (bits <= 0)
            bits = 64;
    }
    v->bits = (int8_t)bits;
    v->sgn = sgn;
    v->as.i = (int64_t)value;
    return v;
}

static void for_emit_assign_place(Bld *b, SirPlace dst, const SirRvalue *rv,
                                  const HirExpr *at) {
    SirStmt st;

    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = bld_origin(b, at);
    st.u.assign.dst = dst;
    st.u.assign.rv = *rv;
    bld_emit(b, st);
}

static void for_emit_use(Bld *b, SirLocal dst, SirTy ty, SirOperand op,
                         const HirExpr *at) {
    SirOperand *ops = arena_alloc(b->a, sizeof *ops);
    SirRvalue rv;

    *ops = op;
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_USE;
    rv.ty = ty;
    rv.n = 1;
    rv.ops = ops;
    for_emit_assign_place(b, for_local_place(b, dst), &rv, at);
}

static void for_emit_binary(Bld *b, SirLocal dst, SirTy dst_ty, uint32_t op,
                            SirOperand lhs, SirOperand rhs, const HirExpr *at) {
    SirOperand *ops = arena_alloc(b->a, 2 * sizeof *ops);
    SirRvalue rv;

    ops[0] = lhs;
    ops[1] = rhs;
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_BINARY;
    rv.sub = (uint8_t)op;
    rv.ty = dst_ty;
    rv.n = 2;
    rv.ops = ops;
    for_emit_assign_place(b, for_local_place(b, dst), &rv, at);
}

static void for_emit_len(Bld *b, SirLocal dst, SirTy len_ty, SirPlace base,
                         const HirExpr *at) {
    SirRvalue rv;

    memset(&rv, 0, sizeof rv);
    rv.kind = RV_LEN;
    rv.ty = len_ty;
    rv.place = base;
    for_emit_assign_place(b, for_local_place(b, dst), &rv, at);
}

/* Emit a bool test `cond` terminator.  The true edge is the single case 1;
   `otherwise` is the false edge.  A for-in test is synthesized, so the
   iterable expression names the tested source and the loop node names the
   loop for condition provenance. */
static void for_emit_test(Bld *b, SirLocal cond, SirTy bool_ty, SirBlock taken,
                          SirBlock other, const HirExpr *iter, const HirStmt *s) {
    SirCase *cs = arena_alloc(b->a, sizeof *cs);
    SirOperand discr = for_copy_operand(b, cond, bool_ty);
    HirId cond_id = (iter && iter->ast) ? (HirId)iter->ast->id : SIR_NONE;
    HirId loop_id = (s && s->ast) ? (HirId)s->ast->id : SIR_NONE;

    if (cond_id == SIR_NONE)
        cond_id = loop_id;
    cs[0].value = 1;
    cs[0].target = taken;
    bld_switch(b, discr, cs, 1, other, (uint8_t)SW_FOR_ITER, cond_id, cond_id,
               loop_id);
}

static void for_mark_header(Bld *b, SirBlock header) {
    if (b && b->body && header != SIR_NONE && header < b->body->nblocks)
        b->body->blocks[header].flags |= (uint8_t)BF_LOOP_HEADER;
}

/* ---- range `for i in lo..hi` / `lo..=hi` ---- */

static bool for_is_range(const HirExpr *e) {
    if (!e)
        return false;
    if (e->kind == HX_OTHER && e->other == (uint32_t)NK_RANGE)
        return true;
    return e->ast && e->ast->kind == NK_RANGE && e->kind == HX_OTHER;
}

static bool for_range_inclusive(const HirExpr *range) {
    return range && range->ast && (range->ast->flags & NF_INCL) != 0;
}

static void for_range(Bld *b, const HirStmt *s) {
    const HirExpr *range = s->e;
    const HirExpr *lo = range ? range->a : NULL;
    const HirExpr *hi = range ? range->b : NULL;
    SirTy elem_ty = (s->def && s->def->ty) ? s->def->ty : (range ? range->ty : NULL);
    const Type *bool_ty = for_prim(b, P_BOOL);
    bool inclusive = for_range_inclusive(range);
    BldScope *sc;
    SirLocal counter, hi_local, cond;
    SirBlock header, body, cont, inc = SIR_NONE, exit;
    SirPlace cp;

    if (!range || !lo || !hi || !elem_ty || !bool_ty || !b || !b->body)
        return;

    bld_scope_push(b, BS_LOOP, SIR_NONE);
    sc = bld_scope_top(b);
    header = bld_new_block(b);
    body = bld_new_block(b);
    cont = bld_new_block(b);
    if (inclusive)
        inc = bld_new_block(b);
    exit = bld_new_block(b);
    if (sc) {
        sc->brk = exit;
        sc->cont = cont;
    }
    for_mark_header(b, header);

    /* The binder (or a hidden counter when the pattern binds no name) is the
       induction variable; it lives in the loop scope. */
    if (s->def)
        counter = bld_local_of(b, s->def);
    else
        counter = bld_temp(b, elem_ty, range);
    hi_local = bld_temp(b, elem_ty, hi);
    cond = bld_temp(b, (SirTy)bool_ty, range);

    /* Each bound is evaluated once, left to right, before the first test. */
    cp = for_local_place(b, counter);
    bld_expr(b, lo, &cp);
    cp = for_local_place(b, hi_local);
    bld_expr(b, hi, &cp);

    bld_goto(b, header);

    /* Header: counter < hi (or <= hi when inclusive), then branch to body. */
    bld_set_cur(b, header);
    for_emit_binary(b, cond, (SirTy)bool_ty, inclusive ? BIN_LE : BIN_LT,
                    for_copy_operand(b, counter, elem_ty),
                    for_copy_operand(b, hi_local, elem_ty), range);
    for_emit_test(b, cond, (SirTy)bool_ty, body, exit, range, s);

    /* Body; fall-through exits the body scope and advances at cont. */
    bld_set_cur(b, body);
    bld_block(b, s->then, NULL);
    bld_goto(b, cont);

    /* Continue / step.  Exclusive ranges increment and retest.  An inclusive
       range checks equality with hi first so the increment never runs at the
       maximum value of the integer type. */
    bld_set_cur(b, cont);
    if (!inclusive) {
        for_emit_binary(b, counter, elem_ty, BIN_ADD,
                        for_copy_operand(b, counter, elem_ty),
                        for_const_operand(for_int_const(b, 1, elem_ty), elem_ty),
                        range);
        bld_goto(b, header);
    } else {
        for_emit_binary(b, cond, (SirTy)bool_ty, BIN_EQ,
                        for_copy_operand(b, counter, elem_ty),
                        for_copy_operand(b, hi_local, elem_ty), range);
        for_emit_test(b, cond, (SirTy)bool_ty, exit, inc, range, s);

        bld_set_cur(b, inc);
        for_emit_binary(b, counter, elem_ty, BIN_ADD,
                        for_copy_operand(b, counter, elem_ty),
                        for_const_operand(for_int_const(b, 1, elem_ty), elem_ty),
                        range);
        bld_goto(b, header);
    }

    /* Common exit: the loop scope's storage-dead and iterable temporaries. */
    bld_set_cur(b, exit);
    bld_scope_pop(b);
}

/* ---- element `for x in s` / `for x in ^s` ---- */

static bool for_elem_kind(SirTyKind k) {
    return k == STK_ARRAY || k == STK_SLICE || k == STK_SLICE_MUT || k == STK_STR;
}

/* Classifies the iterable type: strips one ref/mut view (whose dereference
   projection is added to the place), and reports the base kind and whether
   the iteration is exclusive (`mut` iterable). */
static bool for_elem_base(Bld *b, const HirExpr *iter, SirPlace *place,
                          SirTy *base_ty, SirTyKind *base_kind, bool *excl) {
    const TyView *tv = b->tv;
    SirTy it_ty = iter ? iter->ty : NULL;
    SirTyKind k;
    SirPlace p;
    BldAccess acc;

    if (!tv || !tv->kind || !it_ty)
        return false;
    k = tv->kind(tv->cx, it_ty);
    *excl = k == STK_MUT;
    acc = *excl ? BA_EXCL : BA_SHARED;
    p = bld_place(b, iter, acc);
    if (!for_place_present(&p)) {
        /* A non-place iterable (a call result, an aggregate view, or the
           result of a range/slice view) is evaluated once into a temporary
           in the loop scope, which lives for the whole loop. */
        SirLocal t = bld_temp(b, it_ty, iter);
        SirPlace tp = for_local_place(b, t);

        bld_expr(b, iter, &tp);
        p = tp;
    }
    if (k == STK_REF || k == STK_MUT) {
        SirProj pr;
        SirTy inner = tv->arg ? tv->arg(tv->cx, it_ty, 0) : NULL;

        if (!inner)
            return false;
        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_DEREF;
        pr.idx = 0;
        pr.key = SIR_NONE;
        pr.ty = it_ty;
        p = sir_place_proj(b->body, p, pr);
        it_ty = inner;
        k = tv->kind(tv->cx, it_ty);
    }
    if (!for_elem_kind(k))
        return false;
    *place = p;
    *base_ty = it_ty;
    *base_kind = k;
    return true;
}

static bool for_elem_is_copy(Bld *b, SirTy base_ty, SirTyKind base_kind) {
    const TyView *tv = b->tv;
    SirTy elem;

    if (base_kind == STK_STR)
        return true;                    /* str yields u8 bytes */
    if (!tv || !tv->arg || !tv->is_copy)
        return true;
    elem = tv->arg(tv->cx, base_ty, 0);
    return elem ? tv->is_copy(tv->cx, elem) : true;
}

/* Emit the per-iteration binding of `x` from the element place. */
static void for_elem_bind(Bld *b, const HirStmt *s, const HirExpr *iter,
                          SirLocal binder, SirPlace elem_place, SirTy binder_ty,
                          bool excl, bool elem_copy) {
    SirOrigin org = bld_origin(b, iter);
    SirPlace dst = for_local_place(b, binder);

    if (!s->def)
        return;
    if (excl) {
        SirLoanInfo li;
        SirRvalue rv;
        SirLoan loan;
        SirBorrowKind bk = SB_MUT;

        memset(&li, 0, sizeof li);
        li.kind = (uint8_t)bk;
        li.flavor = (uint8_t)LV_INDEX;
        li.two_phase = 0;
        li.place = elem_place;
        li.org = org;
        loan = sir_new_loan(b->body, li);
        memset(&rv, 0, sizeof rv);
        rv.kind = RV_REF;
        rv.sub = (uint8_t)bk;
        rv.ty = binder_ty;
        rv.place = elem_place;
        rv.loan = loan;
        for_emit_assign_place(b, dst, &rv, iter);
        return;
    }
    if (elem_copy) {
        SirOperand op;

        memset(&op, 0, sizeof op);
        op.kind = SO_COPY;
        op.place = elem_place;
        op.ty = binder_ty;
        for_emit_use(b, binder, binder_ty, op, iter);
        return;
    }
    {
        SirLoanInfo li;
        SirRvalue rv;
        SirLoan loan;
        SirBorrowKind bk = SB_SHARED;

        memset(&li, 0, sizeof li);
        li.kind = (uint8_t)bk;
        li.flavor = (uint8_t)LV_INDEX;
        li.two_phase = 0;
        li.place = elem_place;
        li.org = org;
        loan = sir_new_loan(b->body, li);
        memset(&rv, 0, sizeof rv);
        rv.kind = RV_REF;
        rv.sub = (uint8_t)bk;
        rv.ty = binder_ty;
        rv.place = elem_place;
        rv.loan = loan;
        for_emit_assign_place(b, dst, &rv, iter);
    }
}

static void for_elem(Bld *b, const HirStmt *s) {
    const HirExpr *iter = s->e;
    const TyView *tv = b->tv;
    const Type *bool_ty = for_prim(b, P_BOOL);
    const Type *usize_ty = for_prim(b, P_USIZE);
    SirTy it_ty;
    SirTyKind it_kind, base_kind;
    SirTy base_ty = NULL;
    bool excl = false, elem_copy = true;
    SirPlace base_place;
    BldScope *sc;
    SirLocal idx, len, cond, binder = SIR_NONE;
    SirBlock header, body, cont, exit;
    SirTy binder_ty = NULL;
    SirPlace elem_place;

    if (!b || !b->body || !iter || !iter->ty || !tv || !tv->kind ||
        !bool_ty || !usize_ty)
        return;
    it_ty = iter->ty;
    it_kind = tv->kind(tv->cx, it_ty);
    base_kind = (it_kind == STK_REF || it_kind == STK_MUT) && tv->arg
                    ? tv->kind(tv->cx, tv->arg(tv->cx, it_ty, 0))
                    : it_kind;
    if (!for_elem_kind(base_kind)) {
        /* User Iterator/IntoIter protocol: HIR keeps the raw `for` statement
           (no desugared `into_iter`/`next` calls), and the builder's TyView
           exposes no satisfaction-to-operation binding.  Lowering needs the
           protocol desugaring from M3/M4 (operation defs and `Option`
           matching) so this loop cannot be built correctly here yet. */
        return;
    }

    bld_scope_push(b, BS_LOOP, SIR_NONE);
    sc = bld_scope_top(b);

    /* The iterable is evaluated once before the first test; its place is a
       binder/borrow root for the whole loop. */
    if (!for_elem_base(b, iter, &base_place, &base_ty, &base_kind, &excl)) {
        bld_scope_pop(b);
        return;
    }
    header = bld_new_block(b);
    body = bld_new_block(b);
    cont = bld_new_block(b);
    exit = bld_new_block(b);
    if (sc) {
        sc->brk = exit;
        sc->cont = cont;
    }
    for_mark_header(b, header);
    elem_copy = for_elem_is_copy(b, base_ty, base_kind);

    if (s->def) {
        binder = bld_local_of(b, s->def);
        binder_ty = s->def->ty;
        if (!binder_ty)
            binder_ty = base_ty;
    }
    idx = bld_temp(b, (SirTy)usize_ty, iter);
    len = bld_temp(b, (SirTy)usize_ty, iter);
    cond = bld_temp(b, (SirTy)bool_ty, iter);

    /* Index starts at zero and the length is read once. */
    for_emit_use(b, idx, (SirTy)usize_ty,
                 for_const_operand(for_int_const(b, 0, (SirTy)usize_ty),
                                   (SirTy)usize_ty),
                 iter);
    for_emit_len(b, len, (SirTy)usize_ty, base_place, iter);

    if (binder != SIR_NONE) {
        SirProj pr;

        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_INDEX;
        pr.idx = 0;
        pr.key = idx;
        pr.ty = base_ty;
        elem_place = sir_place_proj(b->body, base_place, pr);
    } else {
        memset(&elem_place, 0, sizeof elem_place);
    }

    bld_goto(b, header);

    /* Header: idx < len. */
    bld_set_cur(b, header);
    for_emit_binary(b, cond, (SirTy)bool_ty, BIN_LT,
                    for_copy_operand(b, idx, (SirTy)usize_ty),
                    for_copy_operand(b, len, (SirTy)usize_ty), iter);
    for_emit_test(b, cond, (SirTy)bool_ty, body, exit, iter, s);

    /* Body: bind the element (copy or borrow), then the user block. */
    bld_set_cur(b, body);
    if (binder != SIR_NONE)
        for_elem_bind(b, s, iter, binder, elem_place, binder_ty, excl,
                      elem_copy);
    bld_block(b, s->then, NULL);
    bld_goto(b, cont);

    /* Continue / step: idx += 1, then retest. */
    bld_set_cur(b, cont);
    for_emit_binary(b, idx, (SirTy)usize_ty, BIN_ADD,
                    for_copy_operand(b, idx, (SirTy)usize_ty),
                    for_const_operand(for_int_const(b, 1, (SirTy)usize_ty),
                                      (SirTy)usize_ty),
                    iter);
    bld_goto(b, header);

    /* Common exit: loop-scope cleanup and iterable temporaries. */
    bld_set_cur(b, exit);
    bld_scope_pop(b);
}

void bld_for(Bld *b, const struct HirStmt *s) {
    bool for_in;

    if (!b || !s || !b->body)
        return;
    for_in = s->ast ? s->ast->kind == NK_FOR_IN
                    : (s->def != NULL || for_is_range(s->e));
    if (!for_in)
        return;
    if (for_is_range(s->e))
        for_range(b, s);
    else
        for_elem(b, s);
}
