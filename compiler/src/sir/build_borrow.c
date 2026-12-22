/* build_borrow.c: `&e` and `^e` (spec/language.md §7.2, Q122, Q155;
 * spec/borrow-checker.md §10.4; compiler/docs/sir.md "Rvalues").
 *
 * One typeck `HK_BORROW_CORE` node lowers to a `RV_REF` statement into a fresh
 * result temporary, and the caller receives a copy/move operand of that
 * temporary. The type typeck gave the node (`borrow->ty`) is the result type:
 * Q122 fixes it from the place type alone and the builder never consults an
 * expected type. The place type decides the shape:
 *
 *   ref / dyn_ref / closure ref
 *       `&p` is p itself (a copy of the shared borrow, Q122); no loan and no
 *       rvalue are formed. `^p` is E003 in typeck; the node is lowered as a
 *       plain exclusive borrow so the body stays structurally valid.
 *   own / gc / dyn_own / closure own, gc
 *       deref-borrow of the pointee: the loan is on the owner place p
 *       itself (§10.4, "creating a loan on p") and the result is `ref`/`mut`
 *       of the pointee.
 *   mut / Held / dyn_mut / closure mut
 *       reborrow: the borrowed place is `*p` (one `PJ_DEREF` appended), the
 *       loan is on `*p`, the result is `ref`/`mut`. `Held(a, T)` is treated
 *       as `mut(a, T)` (Q205); the `b <= a` relation is the checker's.
 *   anything else (value types, structs, arrays, slices, str, ptr, abstract
 *   `T`)
 *       plain borrow of p itself. In a generic body the place has abstract
 *       type `T`, so `&p` is `ref(_, T)` whatever `T` is instantiated with.
 *
 * A non-place operand (explicit `&e`/`^e` of a non-place owner, the receiver
 * adjustment of a method call on a temporary, a comparison operand) becomes
 * an owner temporary of the current temp scope (Q140, §7.5): the value is
 * computed first and the loan is then on that temporary.
 *
 * Loan flavor follows the typeck origin: `BO_RECV` -> `LV_RECV`, `BO_INDEX` ->
 * `LV_INDEX`, `BO_ARG_REBORROW` -> `LV_ARG_REBORROW`, `BO_DEREF_CALL` ->
 * `LV_DEREF_CALL` (the explicit borrow argument of the `deref`/`deref_mut`
 * call that Q155 forms for a `Deref` type), and `BO_USER` ->
 * `LV_TEMP_BORROW` when the operand was a temporary and `LV_USER` otherwise.
 * `LV_CAPTURE` and `LV_TASK_CAPTURE` belong to the closure and task capture
 * builders. No typeck borrow node produces a `LV_GUARD` loan.
 *
 * Two-phase borrows (§10.4, Q81): an exclusive borrow the compiler forms for
 * a call (`BO_RECV`, `BO_INDEX`, `BO_ARG_REBORROW`) is reserved where formed
 * (`SB_MUT_2PHASE`, `two_phase = 1`) and activated at the call terminator by
 * `build_call`. A written `^x` (`BO_USER`) and the explicit borrow of
 * a deref call (`BO_DEREF_CALL`) are active at once (`SB_MUT`). Every
 * shared borrow is `SB_SHARED`.
 *
 * After a terminator (`cur == SIR_NONE`) no loan is created: `bld_emit`
 * would drop the `RV_REF` statement and `sir_verify` rejects a loan that no
 * borrow defines. The result operand is still well formed.
 *
 * Not handled here: the `SF_UNSAFE` bit of the emitted statement. `Bld`
 * carries no unsafe-region state (see the header gap noted in the 
 * report); `unsafe` blocks emit `ST_UNSAFE_BEGIN/END` in build_ctrl.c. */

#include <string.h>

#include "sirbuild.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"

/* Q122 shape of a borrow, fixed by the place type and the operator alone. */
typedef enum {
    BSH_COPY,       /* &p on a shared view: p itself, no loan */
    BSH_PLAIN,      /* borrow of p itself */
    BSH_DEREF,      /* deref-borrow of own/gc: loan on the owner place p */
    BSH_REBORROW    /* reborrow of mut/Held: loan on *p */
} BorrowShape;

static BorrowShape borrow_shape_of(SirTyKind k, bool excl) {
    switch (k) {
    case STK_REF:
    case STK_CLOSURE_REF:
    case STK_DYN_REF:
        /* `&p` is p itself (Q122). `^p` is E003, already reported by typeck;
         * lower it as a plain exclusive borrow so the SIR stays valid. */
        return excl ? BSH_PLAIN : BSH_COPY;
    case STK_OWN:
    case STK_CLOSURE_OWN:
    case STK_GC:
    case STK_CLOSURE_GC:
    case STK_DYN_OWN:
        return BSH_DEREF;
    case STK_MUT:
    case STK_CLOSURE_MUT:
    case STK_HELD:
        return BSH_REBORROW;
    case STK_DYN_MUT:
        /* A trait object is a two-word value struct, not a pointer to T:
           reborrowing copies its data and vtable pointers (emit_rv_ref.c)
           rather than dereferencing a pointee projection. */
        return BSH_PLAIN;
    default:
        return BSH_PLAIN;
    }
}

/* Mirror of typeck check_borrow's is_place: an operand is a place unless it is a
 * value produced by an expression. HK_TEMP is a place in typeck but the builder
 * materialises it as the owner temporary it stands for. */
static bool borrow_is_place(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def && (e->def->kind == DK_VAR || e->def->kind == DK_CONST);
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD);
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

static bool borrow_is_two_phase(BorrowOrigin origin, bool excl) {
    if (!excl)
        return false;
    switch (origin) {
    case BO_RECV:
    case BO_INDEX:
    case BO_ARG_REBORROW:
        return true;
    default:
        return false;
    }
}

static uint8_t borrow_flavor_of(BorrowOrigin origin, bool temp) {
    switch (origin) {
    case BO_RECV:
        return LV_RECV;
    case BO_INDEX:
        return LV_INDEX;
    case BO_ARG_REBORROW:
        return LV_ARG_REBORROW;
    case BO_DEREF_CALL:
        return LV_DEREF_CALL;
    case BO_USER:
    default:
        return temp ? LV_TEMP_BORROW : LV_USER;
    }
}

static uint8_t borrow_kind_of(bool excl, bool two_phase) {
    if (!excl)
        return SB_SHARED;
    return two_phase ? SB_MUT_2PHASE : SB_MUT;
}

/* Borrow results are Copy for the shared views and non-Copy for the
 * exclusive ones (Q77). The TyView answers; the fallback covers a missing
 * adapter in a unit test. */
static uint8_t borrow_result_op_kind(Bld *b, SirTy rt, uint8_t kind) {
    if (rt && b->tv && b->tv->is_copy)
        return b->tv->is_copy(b->tv->cx, rt) ? SO_COPY : SO_MOVE;
    if (kind == SB_MUT || kind == SB_MUT_2PHASE) {
        SirTyKind k = (rt && b->tv && b->tv->kind) ? b->tv->kind(b->tv->cx, rt)
                                                   : STK_VOID;

        return (k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT ||
                k == STK_CLOSURE_MUT || k == STK_OWN || k == STK_DYN_OWN ||
                k == STK_GC || k == STK_CLOSURE_OWN || k == STK_CLOSURE_GC)
                   ? SO_MOVE : SO_COPY;
    }
    return SO_COPY;
}

SirOperand bld_borrow(Bld *b, const struct HirExpr *borrow) {
    SirOperand out;
    const HirCore *core;
    const HirExpr *opnd, *inner;
    BorrowOrigin origin = BO_USER;
    bool excl = false, temp = false, two_phase, materialized = false;
    SirTy pt, rt;
    SirTyKind pkind = STK_VOID;
    BorrowShape shape;
    SirPlace place, bplace;
    SirLocal res;
    SirOrigin org;
    uint8_t kind, flavor;

    memset(&out, 0, sizeof out);
    out.kind = SO_COPY;
    if (!b || !b->body || !borrow)
        return out;
    out.ty = borrow->ty;
    core = hir_core(borrow);
    opnd = borrow->a;
    if (!core || core->kind != HK_BORROW_CORE || !opnd)
        return out;

    excl = core->u.borrow.excl;
    temp = core->u.borrow.temp;
    origin = core->u.borrow.origin;

    pt = opnd->ty;
    rt = borrow->ty ? borrow->ty : pt;
    org = bld_origin(b, borrow);

    /* A non-place owner is evaluated into a temporary first (Q140, §7.5):
     * explicit `&e`/`^e` of `e` produced by a call, a receiver adjustment on
     * a temporary, a comparison operand. An HK_TEMP node already wraps the
     * owner expression typeck chose for the temporary. */
    if (temp || !borrow_is_place(opnd)) {
        inner = (opnd->kind == HK_TEMP && opnd->a) ? opnd->a : opnd;
        {
            SirTy ot = opnd->ty ? opnd->ty : inner->ty;

            place = sir_place_local(b->body, bld_temp(b, ot, opnd));
            bld_expr_into(b, inner, place);
        }
        materialized = true;
        pt = opnd->ty ? opnd->ty : inner->ty;
    } else {
        place = bld_place(b, opnd, excl ? BA_EXCL : BA_SHARED);
    }

    if (pt && b->tv && b->tv->kind)
        pkind = b->tv->kind(b->tv->cx, pt);
    shape = borrow_shape_of(pkind, excl);

    /* `&p` on a shared view is the shared borrow itself (a copy of p). */
    if (shape == BSH_COPY) {
        out.kind = SO_COPY;
        out.place = place;
        out.ty = rt;
        return out;
    }

    /* A reborrow borrows `*p`: one PJ_DEREF on the view place. For a
     * deref-borrow of an owner (BSH_DEREF) the loan is on the owner place
     * itself (§10.4). */
    bplace = place;
    if (shape == BSH_REBORROW) {
        SirProj pr;

        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_DEREF;
        pr.idx = 0;
        pr.key = SIR_NONE;
        pr.ty = pt;
        bplace = sir_place_proj(b->body, place, pr);
    }

    two_phase = borrow_is_two_phase(origin, excl);
    kind = borrow_kind_of(excl, two_phase);
    flavor = borrow_flavor_of(origin, materialized && origin == BO_USER);

    /* Result temporary. The operand is a copy for the shared views and a
     * move for an exclusive view (Q77). */
    res = bld_temp(b, rt, borrow);
    out.place = sir_place_local(b->body, res);
    out.ty = rt;
    out.kind = borrow_result_op_kind(b, rt, kind);

    /* Unreachable code (`cur == SIR_NONE`): forming a loan would leave a
     * loan that no RV_REF defines (bld_emit drops the statement). */
    if (b->cur != SIR_NONE) {
        SirLoanInfo li;
        SirLoan loan;
        SirRvalue rv;
        SirStmt st;

        memset(&li, 0, sizeof li);
        li.kind = kind;
        li.flavor = flavor;
        li.two_phase = two_phase ? 1 : 0;
        li.place = bplace;
        li.org = org;
        loan = sir_new_loan(b->body, li);

        memset(&rv, 0, sizeof rv);
        rv.kind = RV_REF;
        rv.sub = kind;
        rv.ty = rt;
        rv.place = bplace;
        rv.loan = loan;

        memset(&st, 0, sizeof st);
        st.kind = ST_ASSIGN;
        st.org = org;
        st.u.assign.dst = out.place;
        st.u.assign.rv = rv;
        bld_emit(b, st);
    }
    return out;
}
