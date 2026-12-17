/* Place rules for the ownership dataflow (spec/borrow-checker.md §10.1,
 * §10.2; Q36, Q37, Q42, Q78, SI-066; compiler/docs/sir.md "Ownership
 * dataflow").
 *
 * Whole-local moves are tracked in the Owned/Moved lattice.  There are no
 * partial-move states, so moving out of a field, an element, a dereference
 * or a place reached through a borrow is E002, except for the part moves of
 * a consuming destructure (`SOF_DESTRUCT`).  The exception is bounded:
 *
 *   - the part must be reached through fields/variant downcasts, never an
 *     index or a dereference (Q42, Q37);
 *   - no aggregate along the path may itself satisfy Drop (SI-066: a Drop
 *     type may not be destructured by value);
 *   - the part move does not change the root's state; the closing
 *     ST_CONSUME moves the whole source (and checks its type for Drop).
 *
 * `own_place_type` walks a place over the TyView so the rules see the type
 * of fields, elements, dereferences and variant payloads without touching
 * M3 type layouts. */

#include <string.h>

#include "own_int.h"

static const char *place_kind_word(const SirBody *b, SirTy t) {
    SirTyKind k;

    if (!b || !b->tv || !b->tv->kind || !t)
        return "non-own";
    k = b->tv->kind(b->tv->cx, t);
    switch (k) {
    case STK_OWN: return "own";
    case STK_GC: return "gc";
    case STK_REF: return "ref";
    case STK_MUT: return "mut";
    case STK_PTR: return "ptr";
    case STK_SLICE: return "slice";
    case STK_SLICE_MUT: return "slice_mut";
    case STK_STR: return "str";
    case STK_DYN_REF: return "dyn_ref";
    case STK_DYN_MUT: return "dyn_mut";
    case STK_DYN_OWN: return "dyn_own";
    case STK_CLOSURE_OWN: return "own closure";
    case STK_CLOSURE_GC: return "gc closure";
    case STK_CLOSURE_REF: return "ref closure";
    case STK_CLOSURE_MUT: return "mut closure";
    case STK_HELD: return "Held";
    default: return "non-own";
    }
}

static SirTyKind ty_kind(const SirBody *b, SirTy t) {
    if (!b || !b->tv || !b->tv->kind || !t)
        return STK_VOID;
    return b->tv->kind(b->tv->cx, t);
}

bool own_type_is_own(const SirBody *b, SirTy ty) {
    SirTyKind k = ty_kind(b, ty);

    return k == STK_OWN || k == STK_CLOSURE_OWN;
}

bool own_type_needs_drop(const SirBody *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->needs_drop || !ty)
        return false;
    return b->tv->needs_drop(b->tv->cx, ty);
}

bool own_type_is_drop(const SirBody *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->has_drop_sat || !ty)
        return false;
    return b->tv->has_drop_sat(b->tv->cx, ty);
}

bool own_is_tracked(const SirBody *b, SirLocal local) {
    const SirLocalDecl *d;

    if (!b || local >= b->nlocals || !b->locals)
        return false;
    d = &b->locals[local];
    if (ty_kind(b, d->ty) == STK_VOID)
        return false;
    if (d->flags & (LF_OWNER | LF_EXCL_VIEW | LF_NEEDS_DROP))
        return true;
    if (d->flags & LF_COPY)
        return false;
    if (b->tv && b->tv->is_copy && d->ty)
        return !b->tv->is_copy(b->tv->cx, d->ty);
    return false;
}

bool own_place_is_whole_local(const SirPlace *p, SirLocal local) {
    return p && p->base == PB_LOCAL && p->id == local &&
           (p->proj == NULL || p->nproj == 0);
}

SirLocal own_place_root_local(const SirBody *b, const SirPlace *p) {
    if (!b || !p || p->base != PB_LOCAL || p->id == SIR_NONE ||
        p->id >= b->nlocals)
        return SIR_NONE;
    return p->id;
}

/* Apply projection PR to CUR; VARIANT carries the active enum variant
 * through a PJ_DOWNCAST to the following PJ_FIELD. */
static bool proj_type(const SirBody *b, SirTy cur, const SirProj *pr,
                      uint32_t *variant, SirTy *out) {
    const TyView *tv = b ? b->tv : NULL;
    SirTyKind k = ty_kind(b, cur);
    SirTy next = NULL;

    if (!tv || !cur || !pr)
        return false;
    switch (pr->kind) {
    case PJ_FIELD:
        if (k == STK_TUPLE)
            next = tv->arg ? tv->arg(tv->cx, cur, pr->idx) : NULL;
        else if (variant && *variant != SIR_NONE) {
            next = tv->vfield ? tv->vfield(tv->cx, cur, *variant, pr->idx) : NULL;
            *variant = SIR_NONE;
        } else
            next = tv->field ? tv->field(tv->cx, cur, pr->idx) : NULL;
        break;
    case PJ_INDEX:
        if (k == STK_ARRAY || k == STK_SLICE || k == STK_SLICE_MUT)
            next = tv->arg ? tv->arg(tv->cx, cur, 0) : NULL;
        break;
    case PJ_DEREF:
        switch (k) {
        case STK_REF: case STK_MUT: case STK_OWN: case STK_GC:
        case STK_PTR: case STK_CLOSURE_REF: case STK_CLOSURE_MUT:
        case STK_CLOSURE_OWN: case STK_CLOSURE_GC:
            next = tv->arg ? tv->arg(tv->cx, cur, 0) : NULL;
            break;
        default:
            next = NULL;
            break;
        }
        break;
    case PJ_DOWNCAST:
        if (variant)
            *variant = pr->idx;
        next = cur;
        break;
    default:
        next = NULL;
        break;
    }
    if (!next)
        return false;
    *out = next;
    return true;
}

bool own_place_type(const SirBody *b, const SirPlace *p, SirTy *out) {
    SirTy cur = NULL;
    uint32_t i, variant = SIR_NONE;

    if (out)
        *out = NULL;
    if (!b || !p)
        return false;
    if (p->base == PB_LOCAL) {
        if (p->id >= b->nlocals || !b->locals)
            return false;
        cur = b->locals[p->id].ty;
    } else if (p->base == PB_GLOBAL) {
        if (p->id >= b->nglobals || !b->globals)
            return false;
        cur = b->globals[p->id].ty;
    } else {
        return false;
    }
    if (!cur)
        return false;
    for (i = 0; p->proj && i < p->nproj; i++) {
        SirTy next = NULL;

        if (!proj_type(b, cur, &p->proj[i], &variant, &next))
            return false;
        cur = next;
    }
    if (out)
        *out = cur;
    return true;
}

/* ---- diagnostics classification ---- */

static Pos org_pos(const SirOrigin *org) {
    return org ? org->pos : (Pos){ 0, 0 };
}

static HirId org_hir(const SirOrigin *org) {
    return org ? org->hir : SIR_NONE;
}

static bool kind_is_borrow(const SirBody *b, SirTy t) {
    SirTyKind k = ty_kind(b, t);

    return k == STK_REF || k == STK_MUT || k == STK_DYN_REF ||
           k == STK_DYN_MUT || k == STK_HELD;
}

/* True when the place path has an index or deref projection.  BORROWED is
 * set when the first forbidden projection is a dereference through a borrow
 * (ref/mut/dyn_ref/dyn_mut/Held, Q37) rather than an owner pointer (Q42). */
static bool path_forbidden_part(const SirBody *b, const SirPlace *p,
                                bool *borrowed) {
    uint32_t i;

    if (borrowed)
        *borrowed = false;
    if (!p || !p->proj)
        return false;
    /* A projected place rooted at a borrow value is reached through that
     * borrow even if the builder did not materialise a PJ_DEREF. */
    if (p->base == PB_LOCAL && b && p->id < b->nlocals && b->locals &&
        p->nproj > 0 && kind_is_borrow(b, b->locals[p->id].ty)) {
        if (borrowed)
            *borrowed = true;
        return true;
    }
    for (i = 0; i < p->nproj; i++) {
        const SirProj *pr = &p->proj[i];

        if (pr->kind == PJ_INDEX)
            return true;
        if (pr->kind == PJ_DEREF) {
            if (borrowed) {
                /* The source type of the deref is the convention used by
                 * place.c: pr.ty is the type before the projection. */
                *borrowed = kind_is_borrow(b, pr->ty);
            }
            return true;
        }
    }
    return false;
}

/* True when any aggregate along the path to the last projection satisfies
 * Drop: destructuring such a type by value would bypass its destructor. */
static bool path_through_drop(const SirBody *b, const SirPlace *p) {
    SirTy cur = NULL;
    uint32_t i, variant = SIR_NONE;

    if (!b || !p || !p->proj || p->nproj == 0)
        return false;
    if (p->base == PB_LOCAL) {
        if (p->id >= b->nlocals || !b->locals)
            return false;
        cur = b->locals[p->id].ty;
    } else if (p->base == PB_GLOBAL) {
        if (p->id >= b->nglobals || !b->globals)
            return false;
        cur = b->globals[p->id].ty;
    } else {
        return false;
    }
    for (i = 0; i < p->nproj; i++) {
        SirTy next = NULL;

        if (own_type_is_drop(b, cur))
            return true;
        if (!proj_type(b, cur, &p->proj[i], &variant, &next))
            return false;
        cur = next;
    }
    return false;
}

static void report_partial(OwnCx *oc, const SirPlace *p, const SirOrigin *org,
                           bool destructure) {
    const SirBody *b = oc ? oc->b : NULL;
    bool borrowed = false;
    bool forbidden = path_forbidden_part(b, p, &borrowed);
    bool deref = false;
    uint32_t i;

    if (p && p->proj) {
        for (i = 0; i < p->nproj; i++)
            if (p->proj[i].kind == PJ_DEREF) {
                deref = true;
                break;
            }
    }
    if (forbidden && borrowed) {
        if (destructure)
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot destructure through a borrow: moving out of a place reached through a borrow is not allowed");
        else
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot move out of a place reached through a borrow");
    } else if (forbidden && deref) {
        if (destructure)
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot destructure through a dereference: moving out of `*p` is not allowed");
        else
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot move out of a dereference (`*p`)");
    } else if (forbidden) {
        if (destructure)
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot destructure through an indexed place: moving out of `a[i]` is not allowed");
        else
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "cannot move out of an indexed place (`a[i]`)");
    } else {
        own_report_e002(oc, org_pos(org), org_hir(org),
                        "cannot move out of a field; move the whole value or use replace/take/swap");
    }
}

OwnMoveResult own_place_move_check(OwnCx *oc, const SirPlace *p, uint8_t op_flags,
                                   const SirOrigin *org) {
    bool destructure = (op_flags & SOF_DESTRUCT) != 0;
    bool has_proj = p && p->proj && p->nproj > 0;
    const SirBody *b = oc ? oc->b : NULL;

    if (!oc || !p || !b)
        return OWN_MOVE_REJECT;
    if (p->base == PB_LOCAL && p->id == SIR_NONE)
        return OWN_MOVE_REJECT;            /* absent place */
    if (p->base != PB_LOCAL && p->base != PB_GLOBAL)
        return OWN_MOVE_REJECT;
    if (!has_proj) {
        if (destructure) {
            own_report_e002(oc, org_pos(org), org_hir(org),
                            "invalid destructuring part move of a whole place");
            return OWN_MOVE_REJECT;
        }
        return p->base == PB_LOCAL ? OWN_MOVE_WHOLE : OWN_MOVE_OK;
    }
    if (p->base == PB_GLOBAL) {
        report_partial(oc, p, org, destructure);
        return OWN_MOVE_REJECT;
    }
    if (!destructure) {
        report_partial(oc, p, org, false);
        return OWN_MOVE_REJECT;
    }
    if (path_forbidden_part(b, p, NULL)) {
        report_partial(oc, p, org, true);
        return OWN_MOVE_REJECT;
    }
    if (path_through_drop(b, p)) {
        own_report_e002(oc, org_pos(org), org_hir(org),
                        "cannot destructure a type that satisfies Drop");
        return OWN_MOVE_REJECT;
    }
    return OWN_MOVE_OK;
}

bool own_place_consume_check(OwnCx *oc, const SirPlace *p, const SirOrigin *org) {
    const SirBody *b = oc ? oc->b : NULL;
    SirTy ty = NULL;

    if (!oc || !p || !b)
        return false;
    if (p->base == PB_LOCAL && p->id == SIR_NONE)
        return false;
    if (p->proj && p->nproj > 0) {
        report_partial(oc, p, org, false);
        return false;
    }
    if (p->base == PB_LOCAL) {
        if (p->id >= b->nlocals || !b->locals)
            return false;
        ty = b->locals[p->id].ty;
    } else if (p->base == PB_GLOBAL) {
        if (p->id >= b->nglobals || !b->globals)
            return false;
        ty = b->globals[p->id].ty;
    } else {
        return false;
    }
    if (own_type_is_drop(b, ty)) {
        own_report_e002(oc, org_pos(org), org_hir(org),
                        "cannot destructure a type that satisfies Drop");
        return false;
    }
    return true;
}

bool own_place_free_check(OwnCx *oc, const SirPlace *p, const SirOrigin *org) {
    const SirBody *b = oc ? oc->b : NULL;
    SirTy ty = NULL;

    if (!oc || !p || !b)
        return false;
    if (!own_place_type(b, p, &ty)) {
        if (p->base == PB_LOCAL && p->id < b->nlocals && b->locals)
            ty = b->locals[p->id].ty;
        else if (p->base == PB_GLOBAL && p->id < b->nglobals && b->globals)
            ty = b->globals[p->id].ty;
    }
    if (!own_type_is_own(b, ty)) {
        own_report_e012(oc, org_pos(org), org_hir(org),
                        "free applied to a %s value; only an own(T) value can be freed",
                        place_kind_word(b, ty));
        return false;
    }
    if (p->proj && p->nproj > 0) {
        report_partial(oc, p, org, false);
        return false;
    }
    return true;
}
