/* `defer` registration and per-exit copies (M5a a30; spec/control-flow.md
 * §1, spec/borrow-checker.md §10.3 and §10.12 phase 1, §10.4 Q81, Q79, Q86).
 *
 * `defer { ... }` registers its body on the enclosing scope and changes
 * nothing where it is written: no loan, no move, no use.  `bld_exit`
 * (build_scope.c) lowers the registered body afresh on every exit edge that
 * leaves the scope after the registration, in reverse registration order,
 * interleaved LIFO with the scope's owner drops; it pushes a `BS_DEFER_COPY`
 * scope whose `label` is the edge's copy id and then calls
 * `bld_defer_copy`.  `bld_origin` (build_core.c) takes the innermost open
 * `BS_DEFER_COPY` label as `SirOrigin.defer`, so every statement and
 * terminator emitted while a copy is lowered carries that copy's id and a
 * diagnostic raised inside a copy is reported once, at the `defer`, naming
 * the exit edge (Q79).
 *
 * `defer (e) { ... }` runs only on a `return`/`?` exit whose returned value
 * is `Err` at run time (spec/control-flow.md §1).  Its copy is guarded by a
 * run-time tag switch (`SW_DEFER_ERR`) on the discriminant of the return
 * slot `_0`: the `Err` tag falls into the copied body, every other tag
 * reaches the continuation and skips the body.  In the `Err` branch the
 * body's binder `e` is bound to a shared borrow of the `Err` payload place
 * of `_0` (`RV_REF` with `SB_SHARED`), formed inside the copy so its loan
 * lives only during the body (Q79: no loan at the `defer` statement).
 *
 * Unique active defer stack (Q86, ISS-707 / SI-065): a forward `goto` over
 * a `defer` of the label's block is E403 (enforced by `bld_goto_stmt`, M5d),
 * so whether a `defer` statement has executed is statically determined at
 * every CFG point and exit edges are never split per conditional path.  This
 * file relies on that rule: registration is a push on the enclosing scope's
 * `defers`, and the copies are unconditional.
 *
 * Interface gaps of the a02 `sirbuild.h` worked around here (reported to the
 * stage review; the shared header is not edited):
 *
 *   1. `BldScope.defers` holds only `const HirBlock *`, so a `defer (e)`
 *      bit and its binder have no per-defer slot.  `bld_defer` registers a
 *      private `ErrDeferBlock` (first member the `HirBlock`) whose block
 *      scope is a copy marked with the sentinel kind `DEFER_ERR_SCOPE_KIND`
 *      (real M2 scope kinds are small non-negative integers; the SIR builder
 *      never reads `HirBlock.scope`).  `bld_defer_copy` recognizes it and
 *      lowers the wrapped block.  A plain `defer` registers `s->then`.
 *   2. `bld_defer_copy` is not told which exit edge it is lowering for, and
 *      `sirbuild.h` has no `bld_defer_is_err` predicate.  The tag switch is
 *      therefore emitted on every `bld_defer_copy` call of a `defer (e)`.
 *      Per spec/control-flow.md §1 it must run only on `return` / `?` edges
 *      (`BX_RETURN`, `BX_TRY`); `build_scope.c`'s `bld_exit` must skip a
 *      `defer (e)` body on fall-through, `break`, `continue` and `goto`
 *      edges (or the header must pass the `BldExitKind`/an error-defer
 *      predicate to the builder).  On a non-return edge `_0` is not the
 *      value being returned.
 *   3. `TyView` has neither a discriminant/tag type accessor nor a borrow
 *      type constructor.  `sir_verify` requires a non-NULL `ty` on every
 *      rvalue and operand, so the discriminant read and the switch operand
 *      use an existing no-drop scalar local's type when the body has one,
 *      otherwise the result enum type (as `build_match.c` does for its
 *      scratch); the discriminant temporary itself falls back to a NULL
 *      local type rather than the enum's (an enum that needs a drop must not
 *      make the scratch a drop owner).  `build_match.c` (a28) needs the same
 *      tag type for enum decisions; a `TyView` tag-type hook resolves both.
 *   4. The front end does not declare the `defer (e)` binder `e` in the body
 *      scope (M2/M3 reports E200 on a use of `e`), so `bld_defer_copy` emits
 *      the binding only when the front end has put a `DK_LOCAL` named `e` in
 *      the block's scope (its M3 type `HirDef.ty` is the `ref(_, E)` type).
 *      The tag switch itself does not depend on it. */

#include <string.h>

#include "sirbuild.h"
#include "syntax/ast.h"

/* `Result(T, E)` is the prelude enum `{ Ok(T), Err(E) }`
 * (spec/language.md §4.3c, compiler/prelude/core.craft).  The default
 * discriminant of a variant is its declaration index (sema/enum_repr.c), so
 * `Ok` is 0 and `Err` is 1.  The switch tests the `Err` tag as a case and
 * sends every other tag to the continuation, so an unexpected tag skips the
 * body instead of running it. */
enum { DEFER_ERR_TAG = 1 };

/* Sentinel `HirScope.kind` of the copied scope of an error-`defer` wrapper
 * (gap 1). */
enum { DEFER_ERR_SCOPE_KIND = -12345 };

/* Wrapper around the body block of `defer (e)`: `blk` is the first member,
 * so the `const HirBlock *` stored in `BldScope.defers` is a pointer to the
 * wrapper and can be cast back once the scope kind identifies it. */
typedef struct ErrDeferBlock {
    HirBlock blk;
    Sym binder;          /* `e` of `defer (e)` (0 when unnamed) */
    Pos site;            /* position of the `defer` statement */
    HirId site_hir;     /* NodeId of the NK_DEFER node */
} ErrDeferBlock;

static bool is_err_defer(const HirBlock *body) {
    return body && body->scope && body->scope->kind == DEFER_ERR_SCOPE_KIND;
}

/* Arena that owns builder allocations of this body (as build_core's
 * bld_arena). */
static Arena *defer_arena(const Bld *b) {
    if (!b)
        return NULL;
    if (b->body && b->body->arena)
        return b->body->arena;
    return b->a;
}

/* An origin for a statement or terminator this file synthesises at the
 * `defer` site: `bld_origin` supplies the current defer-copy id (the
 * enclosing `BS_DEFER_COPY` scope label) and an empty rest, which is filled
 * with the site's position and HIR id. */
static SirOrigin site_origin(Bld *b, Pos pos, HirId hir) {
    SirOrigin org = bld_origin(b, NULL);

    org.pos = pos;
    org.hir = hir;
    org.hexpr = NULL;
    return org;
}

/* The error payload place of `_0`: variant `Err` (index 1), then its first
 * payload field when that payload is not `void`.  `res` is the type of `_0`
 * (the function's declared result type).  False when `res` is not a usable
 * enum through the `TyView`. */
static bool err_payload_place(Bld *b, SirTy res, SirPlace *out) {
    const TyView *tv = b->tv ? b->tv : (b->body ? b->body->tv : NULL);
    SirPlace pl;
    SirProj pd;

    if (!tv || !res || !tv->kind || !tv->nvariants)
        return false;
    if (tv->kind(tv->cx, res) != STK_ENUM || tv->nvariants(tv->cx, res) <= DEFER_ERR_TAG)
        return false;
    pl = sir_place_local(b->body, 0);
    memset(&pd, 0, sizeof pd);
    pd.kind = PJ_DOWNCAST;
    pd.idx = DEFER_ERR_TAG;
    pd.key = SIR_NONE;
    pd.ty = res;
    pl = sir_place_proj(b->body, pl, pd);
    if (tv->nvfields && tv->nvfields(tv->cx, res, DEFER_ERR_TAG) > 0) {
        SirProj pf;

        memset(&pf, 0, sizeof pf);
        pf.kind = PJ_FIELD;
        pf.idx = 0;
        pf.key = SIR_NONE;
        pf.ty = (tv->arg ? tv->arg(tv->cx, res, 1) : NULL);
        pl = sir_place_proj(b->body, pl, pf);
    }
    *out = pl;
    return true;
}

/* A no-drop scalar type already present in the body for the discriminant
 * temporary (gap 3): the scratch is a tag value, not an owner.  NULL when
 * the body has no scalar local yet; the caller then keeps the temporary's
 * declared type NULL so `sir_classify_locals` marks it no owner. */
static SirTy pick_tag_ty(Bld *b) {
    const TyView *tv = b->tv ? b->tv : (b->body ? b->body->tv : NULL);
    uint32_t i;

    if (!b || !b->body || !b->body->locals || !tv || !tv->kind)
        return NULL;
    for (i = 0; i < b->body->nlocals; i++) {
        SirTy t = b->body->locals[i].ty;
        SirTyKind k;

        if (!t)
            continue;
        k = tv->kind(tv->cx, t);
        if (k == STK_INT || k == STK_CHAR || k == STK_BOOL || k == STK_FLOAT)
            return t;
    }
    return NULL;
}

/* `e` of `defer (e)`: form the shared borrow of the error payload in the
 * `Err` branch, before the copied body runs (gap 4: only when the front end
 * declares `e` as a `DK_LOCAL` in the defer body's scope).  Pushes a block
 * scope for the binding so the temporary `e: ref(_, E)` local is
 * StorageLive'd before the borrow store and retired before the edge joins
 * the continuation; returns true when that scope was pushed. */
static bool bind_err_binder(Bld *b, const ErrDeferBlock *w, SirTy res) {
    const HirDef *d = NULL;
    const HirScope *sc = w->blk.scope;
    SirPlace errplace;
    SirLoanInfo li;
    SirLoan loan;
    SirLocal el;
    SirStmt st;
    uint32_t i;

    if (!w->binder || !sc || !sc->v || !err_payload_place(b, res, &errplace))
        return false;
    for (i = 0; i < sc->n; i++) {
        const HirDef *cand = sc->v[i];

        if (cand && cand->kind == DK_LOCAL && cand->name == w->binder) {
            d = cand;
            break;
        }
    }
    /* `DK_LOCAL.ty` is the M3 resolved type (sir.h maps a HIR def's
     * `const Type *` straight onto `SirTy`); the M2 `as.local.ty` is the
     * elaborated `HirTy`, not a SIR type. */
    if (!d || !d->ty)
        return false;

    memset(&li, 0, sizeof li);
    li.kind = SB_SHARED;
    li.flavor = LV_USER;            /* no defer-specific loan flavor exists */
    li.two_phase = 0;
    li.place = errplace;
    li.org = site_origin(b, w->site, w->site_hir);
    loan = sir_new_loan(b->body, li);
    if (loan == SIR_NONE)
        return false;
    /* Push a binding scope, create `e` in it, then push an inner scope:
     * build_scope's local sync runs before a push, so the inner push tags
     * `e` to the binding scope and emits its StorageLive here in the Err
     * branch, before the borrow store.  The binding scope is left after the
     * body and before the edge joins the continuation, so both incoming
     * edges of the continuation carry the same storage state. */
    bld_scope_push(b, BS_BLOCK, SIR_NONE);
    el = bld_local_of(b, d);
    if (el == SIR_NONE) {
        bld_scope_pop(b);
        return false;
    }
    bld_scope_push(b, BS_BLOCK, SIR_NONE);

    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = site_origin(b, w->site, w->site_hir);
    st.u.assign.dst = sir_place_local(b->body, el);
    st.u.assign.rv.kind = RV_REF;
    st.u.assign.rv.sub = SB_SHARED;
    st.u.assign.rv.ty = d->ty;                   /* ref(_, E) as typed by M3 */
    st.u.assign.rv.place = errplace;
    st.u.assign.rv.loan = loan;
    bld_emit(b, st);
    return true;
}

/* Emits the run-time tag test on `_0` for one `defer (e)` copy, reads the
 * discriminant into a temporary, and switches on the `Err` tag; leaves the
 * `Err` block current so the copied body lowers into it.  Returns the
 * continuation block every path joins (the caller continues there), or
 * SIR_NONE when the result type gives no usable enum (the body is then
 * lowered unconditionally on the edge). */
static SirBlock err_tag_switch(Bld *b, const ErrDeferBlock *w, SirTy res, SirLocal *tmp_out) {
    SirBody *sb = b->body;
    SirBlock start = b->cur, errb, cont;
    SirTy tag_ty = pick_tag_ty(b);
    SirTy op_ty = tag_ty ? tag_ty : res;
    SirLocal t;
    SirCase *cs;
    SirStmt st;
    SirOperand discr;
    const TyView *tv = b->tv ? b->tv : sb->tv;

    if (!tv || !res || sb->nlocals == 0)
        return SIR_NONE;
    if (!tv->kind || tv->kind(tv->cx, res) != STK_ENUM ||
        !tv->nvariants || tv->nvariants(tv->cx, res) <= DEFER_ERR_TAG)
        return SIR_NONE;

    errb = bld_new_block(b);
    cont = bld_new_block(b);
    if (errb == SIR_NONE || cont == SIR_NONE)
        return SIR_NONE;

    /* The discriminant temporary is created through `bld_temp` so the
     * defer-copy scope owns its StorageLive here (before the switch) and its
     * StorageDead in `cont`, after both paths merge: the join sees the same
     * storage state on the `Err` edge and the direct edge. */
    t = bld_temp(b, tag_ty, NULL);
    if (t == SIR_NONE)
        return SIR_NONE;
    *tmp_out = t;

    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = site_origin(b, w->site, w->site_hir);
    st.u.assign.dst = sir_place_local(sb, t);
    st.u.assign.rv.kind = RV_DISCR;
    st.u.assign.rv.ty = op_ty;                   /* gap 3: tag/scratch type */
    st.u.assign.rv.place = sir_place_local(sb, 0);
    st.u.assign.rv.loan = SIR_NONE;
    bld_emit(b, st);

    cs = arena_alloc(defer_arena(b), sizeof *cs);
    cs->value = DEFER_ERR_TAG;
    cs->target = errb;
    memset(&discr, 0, sizeof discr);
    discr.kind = SO_COPY;
    discr.place = sir_place_local(sb, t);
    discr.ty = op_ty;
    bld_switch(b, discr, cs, 1, cont, SW_DEFER_ERR, w->site_hir, w->site_hir, SIR_NONE);
    if (start < sb->nblocks && sb->blocks[start].term.kind == TM_SWITCH) {
        sb->blocks[start].term.org.pos = w->site;
        sb->blocks[start].term.org.hir = w->site_hir;
        sb->blocks[start].term.org.hexpr = NULL;
    }
    /* `bld_switch` terminates the block and bld_term sets cur to SIR_NONE. */
    bld_set_cur(b, errb);
    return cont;
}

/* ---- builder entry points ---- */

void bld_defer(Bld *b, const HirStmt *s) {
    const Node *n;
    const HirBlock *body;
    HirId id;

    if (!b || !s || !s->then)
        return;
    /* An unreachable `defer` never executes on any path: it is not armed or
     * registered, so no exit edge runs it.  (A `goto` that would jump into
     * its scope or forward over it is E403, SI-065.) */
    if (b->cur == SIR_NONE)
        return;
    n = (s->ast && s->ast->kind == NK_DEFER) ? s->ast : NULL;
    id = s->ast ? (HirId)s->ast->id : 0;
    body = s->then;
    if (n && ((n->flags & NF_ERR_DEFER) != 0 || n->name != 0)) {
        Arena *a = defer_arena(b);
        ErrDeferBlock *w = arena_alloc(a, sizeof *w);
        HirScope *sc = arena_alloc(a, sizeof *sc);

        memset(w, 0, sizeof *w);
        w->blk = *s->then;
        if (s->then->scope)
            *sc = *s->then->scope;
        else
            memset(sc, 0, sizeof *sc);
        sc->kind = DEFER_ERR_SCOPE_KIND;
        w->blk.scope = sc;
        w->binder = n->name;
        w->site = s->pos;
        w->site_hir = id;
        body = &w->blk;
    }
    /* `bld_reg_defer` (build_scope.c) pushes `body` on the enclosing scope's
     * defer stack and emits the ST_DEFER_ARM marker at the registration
     * site; it creates no loan and moves nothing. */
    bld_reg_defer(b, body, id);
}

void bld_defer_copy(Bld *b, const HirBlock *body, uint32_t copy) {
    const ErrDeferBlock *w = NULL;
    const HirBlock *blk = body;
    SirBody *sb;
    SirBlock cont = SIR_NONE;
    SirLocal tmp = SIR_NONE;
    SirTy res = NULL;
    bool err, bind_scope = false;

    if (!b || !body || !b->body)
        return;
    sb = b->body;
    /* An unreachable exit edge (cur is SIR_NONE after a terminator) runs no
     * copy: nothing can follow it. */
    if (b->cur == SIR_NONE)
        return;

    if (is_err_defer(body)) {
        w = (const ErrDeferBlock *)body;
        blk = &w->blk;
        res = (sb->nlocals > 0 && sb->locals) ? sb->locals[0].ty : NULL;
    }
    /* The copy's origin stamp: bld_origin reads the innermost open
     * BS_DEFER_COPY scope's label.  bld_exit already pushes one labelled
     * `copy` around this call; pushing our own keeps the function
     * self-contained (it also owns a discriminant temporary when there is
     * one) and nested copies keep the inner, innermost id. */
    bld_scope_push(b, BS_DEFER_COPY, (HirId)copy);

    err = w != NULL;
    if (err) {
        cont = err_tag_switch(b, w, res, &tmp);
        if (cont == SIR_NONE)
            err = false;                 /* no usable Result type: plain copy */
    }

    if (err)
        bind_scope = bind_err_binder(b, w, res);

    /* One fresh lowering of the body per exit edge (Q79).  `bld_block`
     * pushes and pops the body block's own scope, so its locals, drops and
     * nested `defer`s belong to this copy. */
    bld_block(b, blk, NULL);

    if (err) {
        /* The `e` binding's two scopes are left in the Err branch, before
         * the join, so both incoming edges arrive with the same storage
         * state (the inner scope was the sync trigger; the outer owns `e`). */
        if (bind_scope) {
            bld_scope_pop(b);
            bld_scope_pop(b);
        }
        if (b->cur != SIR_NONE)
            bld_goto(b, cont);
        bld_set_cur(b, cont);
    }
    /* Leaving the copy scope emits the discriminant temporary's
     * StorageDead in `cont` (or in the current edge block for a plain copy)
     * and restores the caller's scope stack. */
    bld_scope_pop(b);
}
