/*
 * Pattern bindings for the HIR -> SIR builder (M5a a29).
 *
 * Implements `bld_pat_bind` (sirbuild.h).  It lowers one typed HIR pattern
 * against a scrutinee place under one binding mode:
 *
 *   BA_VALUE   by-value binding and whole-struct destructuring
 *              (spec/borrow-checker.md §10.2, Q124, ISS-706 / SI-066):
 *              every binder becomes a fresh local initialised by a copy
 *              (Copy parts) or a part move flagged SOF_DESTRUCT (the only
 *              place a field/element part may move), every owner part the
 *              pattern does not bind is dropped with drop kind DROP_UNBOUND
 *              in reverse field order (a projected part is moved into an
 *              unregistered temp and that whole temp is dropped, because SIR
 *              drops are of whole places), and the source place is consumed
 *              with ST_CONSUME at the end of the destructure.
 *   BA_SHARED  shared borrow binding: each binder becomes a shared borrow
 *              (RV_REF SB_SHARED with a fresh Shared loan) of its part.  For
 *              `match &s ...` the binder type is already the `ref(_, F)` type
 *              M3 assigned to the binder; for a by-value pattern under a
 *              guard the part is read-only and, when Copy, bound by a plain
 *              copy.  A by-value `match` guard binds its by-value binders as
 *              shared borrows of the scrutinee parts (Q124) by calling this
 *              mode; the guard's control flow (switch to the next arm on
 *              false, moves only after success) belongs to build_match.c.
 *   BA_EXCL    exclusive borrow binding (`match ^s`): each binder becomes
 *              RV_REF SB_MUT with a fresh Mut loan of its part.
 *
 * Scrutinee places: a pattern always peels one leading borrow from the
 * scrutinee type (M3 `pat_check`), so a cell whose current type is a borrow
 * (`ref`/`mut`/`dyn_ref`/`dyn_mut`) is dereferenced with PJ_DEREF before
 * projecting pattern fields.  This works whether build_match passes the
 * borrow temp produced by evaluating `&s`/`^s` or the underlying place.
 *
 * Pattern forms: HP_BIND, HP_WILD, HP_TUPLE, HP_STRUCT (including omitted
 * fields with `..`), HP_VARIANT (erased void payloads skipped by comparing
 * the subpattern type against STK_VOID) and HP_OR (the first alternative is
 * walked; the typed HIR shares one HirDef between the alternatives).
 * Refutable leaves (HP_LIT/HP_RANGE/HP_CONST) bind nothing and, in value
 * mode, count as unbound parts for the drop pass.  HP_ERR/HP_OTHER/HP_REF
 * are no-ops (M3 types them as errors).
 *
 * Known interface gaps (reported with this task):
 *   - `TyView` has no borrow-type constructor, so a by-value binder in a
 *     guard cannot be given a fresh `ref(_, T)` type when M3 typed it by
 *     value; BA_SHARED falls back to a copy for Copy parts and to a
 *     LV_GUARD Shared loan otherwise.
 *   - `Bld` has no current-defer-copy or in-unsafe field; statement origins
 *     take their defer id from `bld_origin(b, NULL)` and statements are
 *     emitted with flags 0.
 */

#include <string.h>

#include "sirbuild.h"
#include "syntax/ast.h"

typedef struct PatCtx {
    Bld *b;
    BldAccess mode;
    const TyView *tv;
} PatCtx;

/* ---- TyView helpers (SIR never reads M3 type layouts) ---- */

static SirTy place_ty(const Bld *b, SirPlace p);

static SirTyKind ty_kind(const Bld *b, SirTy t) {
    const TyView *tv = b ? b->tv : NULL;

    if (!t || !tv || !tv->kind)
        return STK_VOID;
    return tv->kind(tv->cx, t);
}

static bool ty_copy(const Bld *b, SirTy t) {
    const TyView *tv = b ? b->tv : NULL;

    if (!t || !tv || !tv->is_copy)
        return false;
    return tv->is_copy(tv->cx, t);
}

static bool ty_needs_drop(const Bld *b, SirTy t) {
    const TyView *tv = b ? b->tv : NULL;

    if (!t || !tv || !tv->needs_drop)
        return false;
    return tv->needs_drop(tv->cx, t);
}

static bool is_borrow_ty(SirTyKind k) {
    return k == STK_REF || k == STK_MUT || k == STK_DYN_REF || k == STK_DYN_MUT;
}

static bool is_shared_view(SirTyKind k) {
    return k == STK_REF || k == STK_SLICE || k == STK_STR ||
           k == STK_DYN_REF || k == STK_CLOSURE_REF;
}

static bool is_excl_view(SirTyKind k) {
    return k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT ||
           k == STK_HELD || k == STK_CLOSURE_MUT;
}

/* Type of a place, walking its projections over the TyView.  PJ_FIELD
 * covers struct fields, union fields and tuple elements; after a
 * PJ_DOWNCAST the next PJ_FIELD reads the variant payload (vfield). */
static SirTy proj_ty(const TyView *tv, SirTy t, const SirProj *pr, uint32_t *variant) {
    SirTyKind k;

    if (!t || !tv || !tv->kind)
        return NULL;
    k = tv->kind(tv->cx, t);
    switch (pr->kind) {
    case PJ_FIELD:
        if (k == STK_TUPLE)
            return tv->arg ? tv->arg(tv->cx, t, pr->idx) : NULL;
        if (*variant != SIR_NONE) {
            SirTy r = tv->vfield ? tv->vfield(tv->cx, t, *variant, pr->idx) : NULL;

            *variant = SIR_NONE;
            return r;
        }
        return tv->field ? tv->field(tv->cx, t, pr->idx) : NULL;
    case PJ_INDEX:
        if (k == STK_ARRAY || k == STK_SLICE || k == STK_SLICE_MUT)
            return tv->arg ? tv->arg(tv->cx, t, 0) : NULL;
        return NULL;
    case PJ_DEREF:
        switch (k) {
        case STK_REF: case STK_MUT: case STK_OWN: case STK_GC: case STK_PTR:
            return tv->arg ? tv->arg(tv->cx, t, 0) : NULL;
        default:
            return NULL;
        }
    case PJ_DOWNCAST:
        *variant = pr->idx;
        return t;
    default:
        return NULL;
    }
}

static SirTy place_ty(const Bld *b, SirPlace p) {
    const TyView *tv = b ? b->tv : NULL;
    SirTy t;
    uint32_t i, variant = SIR_NONE;

    if (!b || !b->body || !tv)
        return NULL;
    if (p.base == PB_LOCAL) {
        if (p.id >= b->body->nlocals || !b->body->locals)
            return NULL;
        t = b->body->locals[p.id].ty;
    } else if (p.base == PB_GLOBAL) {
        if (p.id >= b->body->nglobals || !b->body->globals)
            return NULL;
        t = b->body->globals[p.id].ty;
    } else {
        return NULL;
    }
    for (i = 0; i < p.nproj && p.proj; i++) {
        t = proj_ty(tv, t, &p.proj[i], &variant);
        if (!t)
            return NULL;
    }
    return t;
}

static uint32_t agg_nfields(const Bld *b, SirTy t) {
    const TyView *tv = b ? b->tv : NULL;
    SirTyKind k;

    if (!t || !tv)
        return 0;
    k = ty_kind(b, t);
    if (k == STK_TUPLE)
        return tv->nargs ? tv->nargs(tv->cx, t) : 0;
    if (k == STK_STRUCT || k == STK_UNION)
        return tv->nfields ? tv->nfields(tv->cx, t) : 0;
    return 0;
}

/* ---- origins, places, loans ---- */

static SirOrigin pat_origin(Bld *b, const HirPat *pat) {
    SirOrigin o;

    o = bld_origin(b, NULL);
    if (pat) {
        o.pos = pat->pos;
        o.hir = pat->ast ? pat->ast->id : 0;
        o.hexpr = NULL;
    }
    return o;
}

static SirPlace child_place(Bld *b, SirPlace place, SirTy src_ty, uint32_t idx) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = (uint8_t)PJ_FIELD;
    pr.idx = idx;
    pr.key = SIR_NONE;
    pr.ty = src_ty;
    return sir_place_proj(b->body, place, pr);
}

static SirPlace variant_place(Bld *b, SirPlace place, SirTy enum_ty, uint32_t v) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = (uint8_t)PJ_DOWNCAST;
    pr.idx = v;
    pr.key = SIR_NONE;
    pr.ty = enum_ty;
    return sir_place_proj(b->body, place, pr);
}

static SirLoan pat_loan(Bld *b, SirBorrowKind bk, uint8_t flavor, SirPlace place,
                        const HirPat *pat) {
    SirLoanInfo li;

    memset(&li, 0, sizeof li);
    li.kind = (uint8_t)bk;
    li.flavor = flavor;
    li.two_phase = 0;
    li.place = place;
    li.reserve = SIR_NONE;
    li.activate = SIR_NONE;
    li.org = pat_origin(b, pat);
    return sir_new_loan(b->body, li);
}

static void emit_stmt(Bld *b, SirStmtKind kind, SirOrigin org, SirPlace place,
                      uint8_t dk) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = (uint8_t)kind;
    s.org = org;
    if (kind == ST_DROP) {
        s.u.drop.place = place;
        s.u.drop.dk = dk;
    } else {
        s.u.place = place;
    }
    bld_emit(b, s);
}

/* ---- struct and variant child resolution ---- */

static uint32_t struct_kid(const HirPat *pat, uint32_t fi, uint32_t nf) {
    const HirDef *sd = pat->def;
    Sym fname;
    uint32_t i;

    if (!pat->fnames) {
        if (pat->n == nf && fi < pat->n)
            return fi;                 /* positional (defensive) */
        return SIR_NONE;
    }
    if (!sd || (sd->kind != DK_STRUCT && sd->kind != DK_UNION) ||
        fi >= sd->as.agg.fields.n || !sd->as.agg.fields.v[fi])
        return SIR_NONE;
    fname = sd->as.agg.fields.v[fi]->name;
    for (i = 0; i < pat->n; i++)
        if (pat->fnames[i] && pat->fnames[i] == fname)
            return i;
    return SIR_NONE;
}

static uint32_t variant_index(const HirDef *en, const HirDef *v) {
    uint32_t i;

    if (!en || en->kind != DK_ENUM || !v)
        return SIR_NONE;
    for (i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] == v)
            return i;
    for (i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] && en->as.en.variants.v[i]->name == v->name)
            return i;
    return SIR_NONE;
}

/* Maps every erased payload field to the index of its subpattern.  A void
 * payload written in the total form has a STK_VOID subpattern type and is
 * skipped; a shorter pattern leaves the trailing fields unbound. */
static uint32_t *variant_kid_map(PatCtx *c, const HirPat *pat, uint32_t nf) {
    uint32_t *map;
    uint32_t i, j = 0;

    map = (uint32_t *)arena_alloc(c->b->body->arena,
                                  (size_t)(nf ? nf : 1) * sizeof *map);
    for (i = 0; i < nf; i++)
        map[i] = SIR_NONE;
    for (i = 0; i < pat->n; i++) {
        const HirPat *kid = pat->kids ? pat->kids[i] : NULL;

        if (pat->n != nf && kid && kid->ty && ty_kind(c->b, kid->ty) == STK_VOID)
            continue;
        if (j < nf)
            map[j++] = i;
    }
    return map;
}

static uint32_t variant_of(const HirPat *pat, const HirDef **en_out) {
    const HirDef *vd = genh_canon_def(pat->def);
    const HirDef *en = vd ? genh_canon_def(vd->parent) : NULL;

    if (en_out)
        *en_out = en;
    return variant_index(en, vd);
}

/* ---- by-value temp drop of a projected unbound part ---- */

/* bld_temp registers the temp in the current temp scope so scope exit would
 * drop it a second time; the unbound drop below is its only release. */
static void forget_temp(Bld *b, SirLocal tmp) {
    size_t i;

    for (i = b->scopes.n; i > 0; i--) {
        BldScope *sc = &b->scopes.v[i - 1];

        if (sc->temps.n && sc->temps.v[sc->temps.n - 1] == tmp) {
            sc->temps.n--;
            return;
        }
    }
}

static void emit_unbound(PatCtx *c, const HirPat *pat, SirPlace place) {
    Bld *b = c->b;
    SirTy ty = place_ty(b, place);
    SirOrigin org;
    SirStmt s;
    SirLocal tmp;
    SirOperand *op;
    SirRvalue rv;

    if (!ty || !ty_needs_drop(b, ty))
        return;
    org = pat_origin(b, pat);
    if (place.nproj == 0 || !b->body) {
        emit_stmt(b, ST_DROP, org, place, (uint8_t)DROP_UNBOUND);
        return;
    }
    tmp = bld_temp(b, ty, NULL);
    if (tmp == SIR_NONE) {
        emit_stmt(b, ST_DROP, org, place, (uint8_t)DROP_UNBOUND);
        return;
    }
    forget_temp(b, tmp);
    op = (SirOperand *)arena_alloc(b->body->arena, sizeof *op);
    memset(op, 0, sizeof *op);
    op->kind = (uint8_t)SO_MOVE;
    op->flags = (uint8_t)SOF_DESTRUCT;
    op->place = place;
    op->ty = ty;
    memset(&rv, 0, sizeof rv);
    rv.kind = (uint8_t)RV_USE;
    rv.ty = ty;
    rv.n = 1;
    rv.ops = op;
    memset(&s, 0, sizeof s);
    s.kind = (uint8_t)ST_ASSIGN;
    s.org = org;
    s.u.assign.dst = sir_place_local(b->body, tmp);
    s.u.assign.rv = rv;
    bld_emit(b, s);
    emit_stmt(b, ST_DROP, org, sir_place_local(b->body, tmp), (uint8_t)DROP_UNBOUND);
}

/* ---- binding pass ---- */

static void bind_one(PatCtx *c, const HirPat *pat, SirPlace part) {
    Bld *b = c->b;
    const HirDef *def = pat->def;
    SirLocal local;
    SirTy pty = place_ty(b, part);
    SirOrigin org;
    SirStmt s;
    SirRvalue rv;

    if (!def)
        return;
    local = bld_local_of(b, def);
    if (local == SIR_NONE)
        return;
    if (local < b->body->nlocals &&
        (b->body->locals[local].bind == SIR_NONE ||
         b->body->locals[local].bind == 0) && pat->ast)
        b->body->locals[local].bind = (HirId)pat->ast->id;
    /* The binding's StorageLive belongs before the ST_ASSIGN that stores the
     * bound value, not at the next unrelated scope sync. */
    bld_local_live(b, local);
    org = pat_origin(b, pat);
    memset(&rv, 0, sizeof rv);
    memset(&s, 0, sizeof s);

    if (c->mode == BA_VALUE) {
        SirOperand *op = (SirOperand *)arena_alloc(b->body->arena, sizeof *op);

        memset(op, 0, sizeof *op);
        op->ty = pty ? pty : pat->ty;
        op->place = part;
        if (ty_copy(b, pty)) {
            op->kind = (uint8_t)SO_COPY;
        } else {
            op->kind = (uint8_t)SO_MOVE;
            if (part.nproj)
                op->flags = (uint8_t)SOF_DESTRUCT;
        }
        rv.kind = (uint8_t)RV_USE;
        rv.ty = op->ty;
        rv.n = 1;
        rv.ops = op;
        if (pty && ty_needs_drop(b, pty))
            bld_reg_owner(b, local);
    } else {
        SirBorrowKind bk = c->mode == BA_SHARED ? SB_SHARED : SB_MUT;
        SirTyKind vk = ty_kind(b, pat->ty ? pat->ty : pty);
        uint8_t flavor = (uint8_t)LV_USER;

        if (c->mode == BA_SHARED && !is_shared_view(vk) && ty_copy(b, pty)) {
            /* Guard view of a Copy part: a read-only copy, no loan. */
            SirOperand *op = (SirOperand *)arena_alloc(b->body->arena, sizeof *op);

            memset(op, 0, sizeof *op);
            op->kind = (uint8_t)SO_COPY;
            op->place = part;
            op->ty = pat->ty ? pat->ty : pty;
            rv.kind = (uint8_t)RV_USE;
            rv.ty = op->ty;
            rv.n = 1;
            rv.ops = op;
        } else {
            if (c->mode == BA_SHARED ? !is_shared_view(vk) : !is_excl_view(vk))
                flavor = (uint8_t)LV_GUARD;
            rv.kind = (uint8_t)RV_REF;
            rv.sub = (uint8_t)bk;
            rv.ty = pat->ty ? pat->ty : pty;
            rv.place = part;
            rv.loan = pat_loan(b, bk, flavor, part, pat);
        }
    }
    s.kind = (uint8_t)ST_ASSIGN;
    s.org = org;
    s.u.assign.dst = sir_place_local(b->body, local);
    s.u.assign.rv = rv;
    bld_emit(b, s);
}

static void walk_bind(PatCtx *c, const HirPat *pat, SirPlace place) {
    Bld *b = c->b;
    SirTy ty;
    uint32_t nf, fi;

    if (!pat || b->cur == SIR_NONE)
        return;
    switch (pat->kind) {
    case HP_BIND:
        bind_one(c, pat, place);
        return;
    case HP_TUPLE:
        ty = place_ty(b, place);
        nf = agg_nfields(b, ty);
        for (fi = 0; fi < nf && fi < pat->n; fi++) {
            const HirPat *kid = pat->kids ? pat->kids[fi] : NULL;

            if (kid)
                walk_bind(c, kid, child_place(b, place, ty, fi));
        }
        return;
    case HP_STRUCT:
        ty = place_ty(b, place);
        nf = agg_nfields(b, ty);
        for (fi = 0; fi < nf; fi++) {
            uint32_t ki = struct_kid(pat, fi, nf);

            if (ki != SIR_NONE && ki < pat->n && pat->kids && pat->kids[ki])
                walk_bind(c, pat->kids[ki], child_place(b, place, ty, fi));
        }
        return;
    case HP_VARIANT: {
        const HirDef *en = NULL;
        uint32_t v = variant_of(pat, &en);
        uint32_t *map;

        (void)en;
        ty = place_ty(b, place);
        nf = (v != SIR_NONE && b->tv && b->tv->nvfields && ty)
                 ? b->tv->nvfields(b->tv->cx, ty, v)
                 : 0;
        if (nf == 0)
            return;
        map = variant_kid_map(c, pat, nf);
        for (fi = 0; fi < nf; fi++) {
            uint32_t ki = map[fi];

            if (ki == SIR_NONE || ki >= pat->n || !pat->kids || !pat->kids[ki])
                continue;
            {
                SirPlace vp = variant_place(b, place, ty, v);

                walk_bind(c, pat->kids[ki], child_place(b, vp, ty, fi));
            }
        }
        return;
    }
    case HP_OR:
        if (pat->n && pat->kids && pat->kids[0])
            walk_bind(c, pat->kids[0], place);
        return;
    case HP_WILD:
    case HP_LIT:
    case HP_RANGE:
    case HP_CONST:
    case HP_ERR:
    case HP_OTHER:
    case HP_REF:
    default:
        return;
    }
}

/* ---- unbound-part drop pass (reverse field order) ---- */

static void walk_unbound(PatCtx *c, const HirPat *pat, SirPlace place) {
    Bld *b = c->b;
    SirTy ty;
    uint32_t nf, fi;

    if (!pat || b->cur == SIR_NONE)
        return;
    switch (pat->kind) {
    case HP_BIND:
        return;
    case HP_TUPLE:
        ty = place_ty(b, place);
        nf = agg_nfields(b, ty);
        if (nf < pat->n)
            nf = pat->n;
        for (fi = nf; fi > 0; fi--) {
            uint32_t i = fi - 1;
            const HirPat *kid = (i < pat->n && pat->kids) ? pat->kids[i] : NULL;

            if (kid)
                walk_unbound(c, kid, child_place(b, place, ty, i));
            else
                emit_unbound(c, pat, child_place(b, place, ty, i));
        }
        return;
    case HP_STRUCT:
        ty = place_ty(b, place);
        nf = agg_nfields(b, ty);
        for (fi = nf; fi > 0; fi--) {
            uint32_t i = fi - 1;
            uint32_t ki = struct_kid(pat, i, nf);
            SirPlace fp = child_place(b, place, ty, i);

            if (ki != SIR_NONE && ki < pat->n && pat->kids && pat->kids[ki])
                walk_unbound(c, pat->kids[ki], fp);
            else
                emit_unbound(c, pat, fp);
        }
        return;
    case HP_VARIANT: {
        const HirDef *en = NULL;
        uint32_t v = variant_of(pat, &en);
        uint32_t *map;

        (void)en;
        ty = place_ty(b, place);
        nf = (v != SIR_NONE && b->tv && b->tv->nvfields && ty)
                 ? b->tv->nvfields(b->tv->cx, ty, v)
                 : 0;
        if (nf == 0)
            return;
        map = variant_kid_map(c, pat, nf);
        for (fi = nf; fi > 0; fi--) {
            uint32_t i = fi - 1;
            uint32_t ki = map[i];
            SirPlace vp = variant_place(b, place, ty, v);
            SirPlace fp = child_place(b, vp, ty, i);

            if (ki != SIR_NONE && ki < pat->n && pat->kids && pat->kids[ki])
                walk_unbound(c, pat->kids[ki], fp);
            else
                emit_unbound(c, pat, fp);
        }
        return;
    }
    case HP_OR:
        if (pat->n && pat->kids && pat->kids[0])
            walk_unbound(c, pat->kids[0], place);
        return;
    case HP_WILD:
    case HP_LIT:
    case HP_RANGE:
    case HP_CONST:
    case HP_ERR:
    case HP_OTHER:
    case HP_REF:
    default:
        emit_unbound(c, pat, place);
        return;
    }
}

/* ---- entry point ---- */

void bld_pat_bind(Bld *b, const HirPat *pat, SirPlace scrut, BldAccess mode) {
    PatCtx c;
    SirTy sty;
    SirTyKind sk;
    bool consume;

    if (!b || !b->body || !pat)
        return;
    if (b->cur == SIR_NONE)
        return;                        /* unreachable: do not add dead code */

    c.b = b;
    c.mode = mode;
    c.tv = b->tv;

    sty = place_ty(b, scrut);
    sk = ty_kind(b, sty);
    if (sty && is_borrow_ty(sk)) {
        SirProj pr;

        memset(&pr, 0, sizeof pr);
        pr.kind = (uint8_t)PJ_DEREF;
        pr.key = SIR_NONE;
        pr.ty = sty;
        scrut = sir_place_proj(b->body, scrut, pr);
        sty = place_ty(b, scrut);
    }

    walk_bind(&c, pat, scrut);
    if (mode != BA_VALUE)
        return;

    walk_unbound(&c, pat, scrut);

    /* End of a by-value destructure: consume the source place unless the
     * pattern is a plain whole-value binder (its own move already moved it)
     * or the scrutinee is Copy (nothing to consume). */
    consume = !(pat->kind == HP_BIND && scrut.nproj == 0);
    if (consume && b->cur != SIR_NONE && sty && !ty_copy(b, sty))
        emit_stmt(b, ST_CONSUME, pat_origin(b, pat), scrut, 0);
}
