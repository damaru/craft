/* M5e e16: special place rules of the conflict pass
 * (spec/borrow-checker.md §10.1, §10.4, §10.9, §10.10; spec/language.md §7.2,
 * §11.4; Q155; compiler/docs/sir.md "Diagnostic classification").
 *
 * The matrix of conflict.c handles "access conflicts with a live loan".
 * This file adds the static rules that do not depend on a particular loan:
 *
 *   - a write, an exclusive borrow or a `self: mut` call through a
 *     `ref`/`dyn_ref` (or `slice`/`str`) place is E003;
 *   - a write or exclusive borrow of a place that is not mutable (`const`
 *     binding, immutable parameter, deep-`const` `own(T)`) is E001
 *     (provisional code per R3-9);
 *   - `^g` on `gc(T)` in safe code is E001 (ISS-210 covers the pointee and
 *     projections too; inside `unsafe` it is the unchecked route);
 *   - a borrow of a field of a `pragma(packed)` struct is E001 (provisional
 *     per R3-9; inside `unsafe` the unaligned reference is allowed);
 *   - a write or exclusive borrow of a `const` top-level global (static
 *     data) outside `unsafe` is E003.
 *
 * Deref guards (Q155) need no special code here: `&g`/`^g` lower to a
 * `deref`/`deref_mut` call whose borrow argument carries the `deref-call`
 * loan flavor on `g`; while that derived loan is live, moving, dropping,
 * reassigning or writing `g` is an ordinary matrix conflict (E001).
 *
 * A rule that rejects an access marks the access's created loan in
 * `ctx->loan_rejected`, so its later activation does not report the same
 * problem twice.  Diagnostics are deduplicated by (code, position, rule). */

#include <string.h>

#include "conflict_int.h"

#include "base/codes.h"
#include "sig.h"
#include "sema/hir.h"
#include "sema/types.h"
#include "sir/tyview.h"

enum {
    CR_SHARED = 1,
    CR_STATIC,
    CR_GC,
    CR_CONST,
    CR_PACKED,
    CR_SELFMUT
};

/* ---- type and place queries ---- */

typedef struct PlaceInfo {
    SirTy root_ty;
    SirTy eff_ty;
    bool root_local;
    bool root_global;
    SirLocal root_id;
    uint32_t root_flags;
    bool global_is_var;
    bool root_shared_view;
    bool crosses_shared;
    bool crosses_excl;
    bool crosses_gc_ptr;
    bool touches_gc;
} PlaceInfo;

static bool tv_kind_of(const SirBody *b, SirTy t, SirTyKind *out) {
    if (!b || !b->tv || !b->tv->kind || !t)
        return false;
    *out = b->tv->kind(b->tv->cx, t);
    return true;
}

static bool kind_is_shared_view(SirTyKind k) {
    return k == STK_REF || k == STK_DYN_REF || k == STK_SLICE ||
           k == STK_STR || k == STK_CLOSURE_REF;
}

static bool kind_is_excl_view(SirTyKind k) {
    return k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT ||
           k == STK_HELD || k == STK_CLOSURE_MUT;
}

static bool kind_is_gc_ptr(SirTyKind k) {
    return k == STK_GC || k == STK_PTR;
}

static SirTy project_type(const SirBody *b, SirTy src, const SirProj *pr) {
    const TyView *tv = b ? b->tv : NULL;

    if (!tv || !tv->kind || !src)
        return NULL;
    switch (pr->kind) {
    case PJ_FIELD:
        if (!tv->field || !tv->nfields)
            return NULL;
        return tv->field(tv->cx, src, pr->idx);
    case PJ_INDEX:
    case PJ_DEREF:
        if (!tv->arg)
            return NULL;
        return tv->arg(tv->cx, src, 0);
    case PJ_DOWNCAST:
    default:
        return NULL;
    }
}

static void classify_place(const SirBody *b, const SirPlace *p,
                           PlaceInfo *pi) {
    SirTy cur;
    uint32_t i, n;

    memset(pi, 0, sizeof *pi);
    if (!b || !p)
        return;
    if (p->base == (uint8_t)PB_LOCAL && b->locals && p->id < b->nlocals) {
        pi->root_local = true;
        pi->root_id = p->id;
        pi->root_flags = b->locals[p->id].flags;
        cur = b->locals[p->id].ty;
    } else if (p->base == (uint8_t)PB_GLOBAL && b->globals &&
               p->id < b->nglobals) {
        pi->root_global = true;
        pi->root_id = p->id;
        pi->global_is_var = b->globals[p->id].is_var != 0;
        cur = b->globals[p->id].ty;
    } else {
        cur = NULL;
    }
    pi->root_ty = cur;
    if (cur) {
        SirTyKind k;

        if (tv_kind_of(b, cur, &k)) {
            if (kind_is_shared_view(k))
                pi->root_shared_view = true;
            if (kind_is_excl_view(k))
                pi->crosses_excl = true;
            if (k == STK_GC)
                pi->touches_gc = true;
        }
    }
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];
        SirTy src = cur ? cur : pr->ty;
        SirTyKind k;

        if (src && tv_kind_of(b, src, &k)) {
            if (kind_is_shared_view(k))
                pi->crosses_shared = true;
            if (kind_is_excl_view(k))
                pi->crosses_excl = true;
            if (kind_is_gc_ptr(k))
                pi->crosses_gc_ptr = true;
            if (k == STK_GC)
                pi->touches_gc = true;
        }
        cur = src ? project_type(b, src, pr) : NULL;
    }
    pi->eff_ty = cur;
    if (cur) {
        SirTyKind k;

        if (tv_kind_of(b, cur, &k) && k == STK_GC)
            pi->touches_gc = true;
    }
}

/* A write/exclusive place is mutable when it passes through an exclusive
 * view (`mut`, `Held`, `slice_mut`, `dyn_mut`, mut closure), is a temporary
 * or the return slot, or its root local is declared `var`.  `own(T)` is
 * deep-`const` because it is a plain local without `var`. */
static bool place_is_mutable(const PlaceInfo *pi) {
    if (!pi)
        return true;
    if (pi->root_global)
        return true;                    /* static rule handles const globals */
    if (!pi->root_local)
        return true;
    if (pi->root_flags & (LF_VAR | LF_TEMP | LF_RET))
        return true;
    if (pi->crosses_excl)
        return true;
    /* A write through a raw pointer or a gc handle is the unsafe-route
     * question (E400/E401), not a `const`-binding error. */
    if (pi->crosses_gc_ptr)
        return true;
    return false;
}

/* ---- packed-struct field borrows (provisional per R3-9) ---- */

static bool agg_is_packed(const HirDef *d) {
    if (!d)
        return false;
    if (d->kind == DK_STRUCT || d->kind == DK_UNION)
        return (d->as.agg.pragmas & PR_PACKED) != 0;
    if (d->kind == DK_ENUM)
        return (d->as.en.pragmas & PR_PACKED) != 0;
    return false;
}

/* True when SRC is an aggregate declared with `pragma(packed)`.
 * The HIR origins may point at synthetic stack nodes (e.g. from bld_coerce),
 * so the packed bit is read from the real type declaration when the session
 * has a TyCtx; mock-TyView unit tests have no pragmas and answer false. */
static bool ty_is_packed_agg(const CheckCx *cx, SirTy t) {
    const Type *ty;
    const HirDef *d;

    if (!cx || !cx->tc || !t)
        return false;
    ty = ty_prune((const Type *)t);
    if (!ty || ty->kind != TY_ADT || !ty->decl)
        return false;
    d = (const HirDef *)ty->decl;
    return agg_is_packed(d);
}

/* True when PLACE borrows a field projection whose source aggregate is a
 * `pragma(packed)` struct. */
static bool place_borrows_packed_field(const ConflictCtx *ctx,
                                       const SirPlace *p) {
    const SirBody *b = ctx ? ctx->b : NULL;
    SirTy cur;
    uint32_t i, n;

    if (!b || !p)
        return false;
    if (p->base == (uint8_t)PB_LOCAL && b->locals && p->id < b->nlocals)
        cur = b->locals[p->id].ty;
    else if (p->base == (uint8_t)PB_GLOBAL && b->globals &&
             p->id < b->nglobals)
        cur = b->globals[p->id].ty;
    else
        cur = NULL;
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];
        SirTy src = cur ? cur : pr->ty;

        if (pr->kind == (uint8_t)PJ_FIELD && ty_is_packed_agg(ctx->cx, src))
            return true;
        cur = src ? project_type(b, src, pr) : NULL;
    }
    return false;
}

/* ---- rule checks ---- */

static bool reject_loan(ConflictCtx *ctx, const Access *a, uint32_t cls,
                        unsigned code, const char *fmt, const char *pbuf) {
    bool emitted = conflict_emit_static(ctx, code, a->pos, cls, fmt, pbuf);

    if (a->loan != SIR_NONE && a->loan < ctx->nloans && ctx->loan_rejected)
        ctx->loan_rejected[a->loan] = 1;
    return emitted;
}

bool conflict_rules_access(ConflictCtx *ctx, const Access *a) {
    const SirBody *b;
    PlaceInfo pi;
    bool is_write, is_mut;
    char pbuf[256];

    if (!ctx || !a)
        return false;
    b = ctx->b;
    if (a->action == ACC_ACTIVATE) {
        if (a->loan < ctx->nloans && ctx->loan_rejected &&
            ctx->loan_rejected[a->loan])
            return true;
        return false;
    }
    is_write = a->action == ACC_WRITE;
    is_mut = a->action == ACC_BORROW_MUT ||
             a->action == ACC_BORROW_RESERVED;
    if (!is_write && !is_mut && a->action != ACC_BORROW_SHARED)
        return false;
    if (!access_place_present(b, &a->place))
        return false;
    classify_place(b, &a->place, &pi);
    conflict_place_name(b, &a->place, pbuf, sizeof pbuf);

    /* 1. Write / exclusive borrow through a shared view: E003. */
    if ((is_write || is_mut) &&
        (pi.crosses_shared || (is_mut && pi.root_shared_view))) {
        if (is_write)
            (void)reject_loan(ctx, a, CR_SHARED, E_003,
                              "cannot write through a shared borrow of `%s`", pbuf);
        else
            (void)reject_loan(ctx, a, CR_SHARED, E_003,
                              "cannot exclusively borrow through a shared borrow of `%s`", pbuf);
        return true;
    }

    /* 2. Write / exclusive borrow of a `const` top-level global outside
     *    `unsafe`: E003 (static data).  `var` globals are E401 of the
     *    unsafe-boundary pass, not a static-data borrow error. */
    if ((is_write || is_mut) && pi.root_global && !pi.global_is_var &&
        !a->in_unsafe) {
        (void)reject_loan(ctx, a, CR_STATIC, E_003,
                          "cannot write to static data `%s` outside `unsafe`", pbuf);
        return true;
    }

    /* 3. `^g` on `gc(T)` in safe code: E001; inside `unsafe` it is the
     *    unchecked route and not a mutability error either. */
    if (is_mut && pi.touches_gc) {
        if (!a->in_unsafe) {
            (void)reject_loan(ctx, a, CR_GC, E_001,
                              "cannot form an exclusive borrow of gc-managed data `%s` in safe code (use `unsafe` or a cell)", pbuf);
            return true;
        }
        return false;
    }

    /* 4. Borrow of a packed-struct field in safe code: E001. */
    if (!a->in_unsafe && place_borrows_packed_field(ctx, &a->place)) {
        (void)reject_loan(ctx, a, CR_PACKED, E_001,
                          "cannot borrow a field of a `pragma(packed)` struct through `%s` (unaligned reference; read by copy or use `unsafe`)", pbuf);
        return true;
    }

    /* 5. Write / exclusive borrow of a `const` (immutable) place: E001.
     *    SIR has no separate declaration form: initialising a whole local
     *    (`const x: T = e`) and re-binding a pattern binding on another
     *    control-flow path are whole-local ST_ASSIGNs too.  They are not
     *    writes to an existing value: the definite-initialisation state
     *    covers the first definition and a pattern binder carries the
     *    binder's position as its origin, matching the local declaration. */
    if (is_write && a->place.base == (uint8_t)PB_LOCAL &&
        a->place.id != SIR_NONE &&
        (a->place.proj == NULL || a->place.nproj == 0) &&
        a->place.id < b->nlocals) {
        if (ctx->cur_init && a->place.id < ctx->cur_init->n &&
            !bits_test(ctx->cur_init, a->place.id)) {
            bool declared = ctx->cur_init->n > b->nlocals + a->place.id &&
                            bits_test(ctx->cur_init,
                                      b->nlocals + a->place.id);
            bool later = ctx->write_counts &&
                         ctx->write_counts[a->place.id] > 1;

            if (declared || later)
                return false;
        }
        if (a->org && (a->org->pos.file != 0 || a->org->pos.off != 0) &&
            a->org->pos.file == b->locals[a->place.id].pos.file &&
            a->org->pos.off == b->locals[a->place.id].pos.off)
            return false;
        if (a->org && ctx->init_origin_set && ctx->init_origin_set[a->place.id] &&
            a->org->hir == ctx->init_origin_hir[a->place.id] &&
            a->org->pos.file == ctx->init_origin_pos[a->place.id].file &&
            a->org->pos.off == ctx->init_origin_pos[a->place.id].off &&
            (a->org->pos.file != 0 || a->org->pos.off != 0 ||
             a->org->hir != SIR_NONE))
            return false;
    }
    if ((is_write || is_mut) && !place_is_mutable(&pi)) {
        if (is_write)
            (void)reject_loan(ctx, a, CR_CONST, E_001,
                              "cannot write to `%s`: it is not declared `var` (a `const` place)", pbuf);
        else
            (void)reject_loan(ctx, a, CR_CONST, E_001,
                              "cannot exclusively borrow `%s`: it is not a mutable place", pbuf);
        return true;
    }
    return false;
}

/* `self: mut` calls through a shared receiver (or on a `const` place) are
 * E003 / E001 even when the receiver adjustment is written directly on the
 * call's argument rather than as a separate borrow statement. */
void conflict_rules_call(ConflictCtx *ctx, const SirTerm *t, bool in_unsafe) {
    const SirCallee *cal;
    const SirOperand *recv;
    PlaceInfo pi;
    const SirBody *b;
    char pbuf[256];

    if (!ctx || !t || t->kind != (uint8_t)TM_CALL)
        return;
    b = ctx->b;
    cal = &t->u.call.callee;
    if (!cal->sig || cal->sig->recv != 3)
        return;
    if (t->u.call.nargs == 0 || !t->u.call.args)
        return;
    recv = &t->u.call.args[0];
    if (recv->kind == (uint8_t)SO_CONST ||
        !access_place_present(b, &recv->place))
        return;
    classify_place(b, &recv->place, &pi);
    conflict_place_name(b, &recv->place, pbuf, sizeof pbuf);

    if (pi.crosses_shared || pi.root_shared_view) {
        (void)conflict_emit_static(ctx, E_003, t->org.pos, CR_SELFMUT,
                                   "cannot call a `self: mut` method through a shared borrow of `%s`",
                                   pbuf);
        return;
    }
    if (pi.root_global && !pi.global_is_var && !in_unsafe) {
        (void)conflict_emit_static(ctx, E_003, t->org.pos, CR_SELFMUT,
                                   "cannot call a `self: mut` method on static data `%s` outside `unsafe`",
                                   pbuf);
        return;
    }
    if (pi.touches_gc && !in_unsafe) {
        (void)conflict_emit_static(ctx, E_001, t->org.pos, CR_SELFMUT,
                                   "cannot call a `self: mut` method on gc-managed data `%s` in safe code (use `unsafe` or a cell)",
                                   pbuf);
        return;
    }
    if (!place_is_mutable(&pi)) {
        (void)conflict_emit_static(ctx, E_001, t->org.pos, CR_SELFMUT,
                                   "cannot call a `self: mut` method on `%s`: it is not a mutable place",
                                   pbuf);
    }
}
