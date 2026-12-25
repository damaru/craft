/* Statement and terminator transfer for the ownership dataflow
 * (spec/borrow-checker.md §10.1-§10.3, §10.7; Q36, Q37, Q42, Q43, Q78,
 * Q124; compiler/docs/sir.md "Ownership dataflow").
 *
 * One pass over a block's statements and terminator applies the lattice
 * updates of `OwnInfo`:
 *
 *   SO_MOVE of a whole local Owned -> Moved (move site recorded)
 *   ST_FREE / explicit drop Owned -> Freed (E012 for a non-own type)
 *   ST_ASSIGN to a whole local -> Owned (reinitialisation, Q43)
 *   ST_CONSUME Owned -> Moved (end of a destructure)
 *   ST_DROP (scope/temp/overwrite/inserted/unbound)
 *                                  no state change; elaboration decides
 *   IN_FREE / IN_DROP calls as ST_FREE / explicit drop on their
 *                                  argument (the builder lowers the builtins
 *                                  as intrinsic calls)
 *
 * Every read, borrow, move, free, drop, consume or projected write of a
 * Moved/Freed local is E002, naming the move/release site; duplicate E002
 * diagnostics for one (local, move site) pair are suppressed. Partial
 * moves, Drop-type destructuring and free type errors are delegated to
 * moves_place.c. During the fixed-point iterations `oc->report` is false:
 * states are updated but no diagnostics are emitted or counted. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "own_int.h"

#include "sir/intrin.h"

/* ---- context and small helpers ---- */

bool own_ctx_init(OwnCx *oc, CheckCx *cx, const SirBody *b, OwnInfo *own) {
    size_t n;

    if (!oc)
        return false;
    memset(oc, 0, sizeof *oc);
    oc->cur_block = SIR_NONE;
    oc->cur_pt = SIR_NONE;
    oc->cx = cx;
    oc->b = b;
    oc->own = own;
    oc->arena = b ? b->arena : NULL;
    oc->report = true;
    if (!b || !own)
        return false;
    if (b->nblocks && b->nlocals) {
        size_t i;

        if ((size_t)b->nblocks > SIZE_MAX / (size_t)b->nlocals)
            return false;
        n = (size_t)b->nblocks * (size_t)b->nlocals;
        oc->out = (OwnState *)xcalloc(n, sizeof *oc->out);
        oc->out_site = (SirPt *)xmalloc(n * sizeof *oc->out_site);
        for (i = 0; i < n; i++)
            oc->out_site[i] = SIR_NONE;
    }
    if (b->nblocks)
        oc->reach = (uint8_t *)xcalloc(b->nblocks, 1);
    return true;
}

void own_ctx_free(OwnCx *oc) {
    if (!oc)
        return;
    free(oc->out);
    free(oc->out_site);
    free(oc->reach);
    free(oc->dedupe);
    free(oc->diag_keys);
    oc->out = NULL;
    oc->out_site = NULL;
    oc->reach = NULL;
    oc->dedupe = NULL;
    oc->ndedupe = 0;
    oc->capdedupe = 0;
    oc->diag_keys = NULL;
    oc->ndiag_keys = 0;
    oc->capdiag_keys = 0;
}

void own_state_init(const OwnCx *oc, OwnState *state, SirPt *site) {
    const SirBody *b = oc ? oc->b : NULL;
    uint32_t i, n;

    if (!state)
        return;
    n = b ? b->nlocals : 0;
    for (i = 0; i < n; i++) {
        state[i] = OS_NONE;
        if (site)
            site[i] = SIR_NONE;
    }
    if (!b)
        return;
    for (i = 0; i < n; i++) {
        if ((b->locals[i].flags & LF_ARG) && own_is_tracked(b, i))
            state[i] = OS_OWNED;
    }
}

bool own_point_origin(const SirBody *b, SirPt pt, Pos *pos, HirId *hir) {
    uint32_t i;

    if (!b || pt == SIR_NONE)
        return false;
    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];
        uint32_t j;

        if (bd->first == SIR_NONE)
            continue;
        for (j = 0; j < bd->nstmt; j++) {
            if (bd->first + j == pt) {
                if (pos)
                    *pos = bd->stmt[j].org.pos;
                if (hir)
                    *hir = bd->stmt[j].org.hir;
                return true;
            }
        }
        if (bd->first + bd->nstmt == pt) {
            if (pos)
                *pos = bd->term.org.pos;
            if (hir)
                *hir = bd->term.org.hir;
            return true;
        }
    }
    return false;
}

/* Same absence test as sir/dump.c: a zeroed or SIR_NONE place with no type
 * is an omitted operand (a trap message, a discarded call result,...). */
static bool operand_absent(const SirOperand *op) {
    if (!op)
        return true;
    if (op->kind == SO_CONST)
        return op->k == NULL && op->ty == NULL;
    if (op->ty == NULL && op->place.nproj == 0 && op->place.proj == NULL)
        return true;
    return op->place.base == PB_LOCAL && op->place.id == SIR_NONE &&
           op->place.nproj == 0;
}

/* ---- state updates ---- */

static void set_state(OwnCx *oc, OwnState *state, SirPt *site, SirLocal local,
                      OwnState ns, SirPt at) {
    if (!oc || !oc->b || local >= oc->b->nlocals || !state)
        return;
    if (!own_is_tracked(oc->b, local))
        return;
    state[local] = ns;
    if (site)
        site[local] = (ns == OS_OWNED || ns == OS_NONE) ? SIR_NONE : at;
}

static bool root_usable(OwnCx *oc, const SirPlace *p, const SirOrigin *org,
                        const char *what, const OwnState *state,
                        const SirPt *site) {
    SirLocal root;

    if (!oc || !oc->b || !p || !state)
        return false;
    root = own_place_root_local(oc->b, p);
    if (root == SIR_NONE)
        return true;                    /* global or absent */
    if (!own_is_tracked(oc->b, root))
        return true;
    if (state[root] == OS_MOVED || state[root] == OS_FREED) {
        own_report_moved_org(oc, root, state[root],
                             site ? site[root] : SIR_NONE, org,
                             what ? what : "use");
        return false;
    }
    return true;
}

/* ---- place access helpers ---- */

static bool operand_type_copy(const OwnCx *oc, const SirOperand *op) {
    const SirBody *b = oc ? oc->b : NULL;

    if (!b || !b->tv || !b->tv->is_copy || !op || !op->ty)
        return false;
    return b->tv->is_copy(b->tv->cx, op->ty);
}

static void xfer_move_place(OwnCx *oc, const SirPlace *p, uint8_t flags,
                            const SirOrigin *org, SirPt pt,
                            OwnState *state, SirPt *site) {
    OwnMoveResult r;

    if (!root_usable(oc, p, org, "move", state, site))
        return;
    r = own_place_move_check(oc, p, flags, org);
    if (r == OWN_MOVE_WHOLE) {
        SirLocal root = own_place_root_local(oc->b, p);

        if (root != SIR_NONE)
            set_state(oc, state, site, root, OS_MOVED, pt);
    }
}

static void xfer_operand(OwnCx *oc, const SirOperand *op, const SirOrigin *org,
                         SirPt pt, OwnState *state, SirPt *site,
                         bool force_move, const char *what) {
    bool move, reborrow;

    if (!op || op->kind == SO_CONST)
        return;
    if (operand_absent(op))
        return;                         /* absent operand */
    if (op->kind > SO_CONST)
        return;
    reborrow = (op->flags & SOF_REBORROW) != 0;
    move = op->kind == SO_MOVE ||
           (force_move && op->kind == SO_COPY && !operand_type_copy(oc, op));
    if (reborrow) {
        (void)root_usable(oc, &op->place, org, "borrow", state, site);
        return;
    }
    if (move)
        xfer_move_place(oc, &op->place, op->flags, org, pt, state, site);
    else
        (void)root_usable(oc, &op->place, org, what ? what : "use",
                          state, site);
}

static void xfer_rvalue(OwnCx *oc, const SirRvalue *rv, const SirOrigin *org,
                        SirPt pt, OwnState *state, SirPt *site) {
    uint32_t i;

    if (!rv)
        return;
    switch (rv->kind) {
    case RV_USE:
        xfer_operand(oc, rv->n && rv->ops ? &rv->ops[0] : NULL, org, pt,
                     state, site, false, "use");
        break;
    case RV_REF:
        (void)root_usable(oc, &rv->place, org, "borrow", state, site);
        break;
    case RV_UNARY:
        xfer_operand(oc, rv->n && rv->ops ? &rv->ops[0] : NULL, org, pt,
                     state, site, false, "use");
        break;
    case RV_BINARY:
        for (i = 0; rv->ops && i < rv->n; i++)
            xfer_operand(oc, &rv->ops[i], org, pt, state, site, false, "use");
        break;
    case RV_CAST:
        xfer_operand(oc, rv->n && rv->ops ? &rv->ops[0] : NULL, org, pt,
                     state, site, false, "use");
        break;
    case RV_AGG:
        for (i = 0; rv->ops && i < rv->n; i++)
            xfer_operand(oc, &rv->ops[i], org, pt, state, site, false, "use");
        break;
    case RV_BOX:
        xfer_operand(oc, rv->n && rv->ops ? &rv->ops[0] : NULL, org, pt,
                     state, site, false, "move");
        break;
    case RV_LEN:
    case RV_DISCR:
        (void)root_usable(oc, &rv->place, org, "use", state, site);
        break;
    case RV_CLOSURE:
        for (i = 0; rv->ops && i < rv->n; i++)
            xfer_operand(oc, &rv->ops[i], org, pt, state, site, true, "move");
        break;
    default:
        break;
    }
}

/* ---- explicit free / drop / consume / assignment ---- */

static bool local_needs_drop(const OwnCx *oc, SirLocal root, SirTy ty) {
    const SirBody *b = oc->b;

    if (own_type_needs_drop(b, ty))
        return true;
    if (b && root < b->nlocals &&
        (b->locals[root].flags & (LF_OWNER | LF_NEEDS_DROP)))
        return true;
    return false;
}

static void xfer_free_place(OwnCx *oc, const SirPlace *p, const SirOrigin *org,
                            SirPt pt, OwnState *state, SirPt *site) {
    SirLocal root;
    OwnState s;

    if (!own_place_free_check(oc, p, org))
        return;
    root = own_place_root_local(oc->b, p);
    if (root == SIR_NONE)
        return;                         /* global: no local state */
    if (!own_is_tracked(oc->b, root))
        return;
    s = state[root];
    if (s == OS_MOVED || s == OS_FREED) {
        own_report_moved_org(oc, root, s, site ? site[root] : SIR_NONE,
                             org, "free");
        return;
    }
    if (s != OS_OWNED) {
        own_report_e002_org(oc, org, "free of a value that is not owned");
        return;
    }
    set_state(oc, state, site, root, OS_FREED, pt);
}

static void xfer_explicit_drop(OwnCx *oc, const SirPlace *p,
                               const SirOrigin *org, SirPt pt,
                               OwnState *state, SirPt *site) {
    SirLocal root;
    SirTy ty = NULL;
    bool has_proj, needs, copy;
    OwnState s;

    if (!p)
        return;
    if (!root_usable(oc, p, org, "drop", state, site))
        return;
    has_proj = p->proj && p->nproj > 0;
    (void)own_place_type(oc->b, p, &ty);
    copy = ty && oc->b && oc->b->tv && oc->b->tv->is_copy &&
           oc->b->tv->is_copy(oc->b->tv->cx, ty);
    if (has_proj) {
        if (!copy)
            (void)own_place_move_check(oc, p, 0, org);
        return;
    }
    root = own_place_root_local(oc->b, p);
    if (root == SIR_NONE)
        return;                         /* global */
    if (!own_is_tracked(oc->b, root))
        return;
    s = state[root];
    if (s == OS_MOVED || s == OS_FREED) {
        own_report_moved_org(oc, root, s, site ? site[root] : SIR_NONE,
                             org, "drop");
        return;
    }
    needs = local_needs_drop(oc, root, ty);
    if (needs) {
        if (s != OS_OWNED) {
            own_report_e002_org(oc, org, "drop of a value that is not owned");
            return;
        }
        set_state(oc, state, site, root, OS_FREED, pt);
    } else if (!(oc->b->locals[root].flags & LF_COPY)) {
        /* drop of a value that needs no drop is a no-op move */
        set_state(oc, state, site, root, OS_MOVED, pt);
    }
}

static void xfer_consume_place(OwnCx *oc, const SirPlace *p,
                               const SirOrigin *org, SirPt pt,
                               OwnState *state, SirPt *site) {
    SirLocal root;

    if (!p)
        return;
    if (!root_usable(oc, p, org, "consume", state, site))
        return;
    if (!own_place_consume_check(oc, p, org))
        return;
    root = own_place_root_local(oc->b, p);
    if (root != SIR_NONE)
        set_state(oc, state, site, root, OS_MOVED, pt);
}

static void xfer_assign_dst(OwnCx *oc, const SirPlace *p, const SirOrigin *org,
                            SirPt pt, OwnState *state, SirPt *site) {
    SirLocal root;
    bool has_proj;

    if (!p || (p->base == PB_LOCAL && p->id == SIR_NONE))
        return;
    root = own_place_root_local(oc->b, p);
    if (root == SIR_NONE)
        return;                         /* global */
    has_proj = p->proj && p->nproj > 0;
    if (has_proj) {
        (void)root_usable(oc, p, org, "write", state, site);
        return;
    }
    set_state(oc, state, site, root, OS_OWNED, pt);
}

/* ---- intrinsic free/drop arguments ---- */

static void xfer_free_operand(OwnCx *oc, const SirOperand *op,
                              const SirOrigin *org, SirPt pt,
                              OwnState *state, SirPt *site) {
    SirLocal root;
    OwnState s;

    if (!op || op->kind == SO_CONST || operand_absent(op)) {
        own_report_e012_org(oc, org,
                            "free applied to a non-own value; only an own(T) value can be freed");
        return;
    }
    if (!own_place_free_check(oc, &op->place, org))
        return;
    root = own_place_root_local(oc->b, &op->place);
    if (root == SIR_NONE)
        return;
    if (!own_is_tracked(oc->b, root))
        return;
    s = state[root];
    if (s == OS_MOVED || s == OS_FREED) {
        own_report_moved_org(oc, root, s, site ? site[root] : SIR_NONE,
                             org, "free");
        return;
    }
    if (s != OS_OWNED) {
        own_report_e002_org(oc, org, "free of a value that is not owned");
        return;
    }
    set_state(oc, state, site, root, OS_FREED, pt);
}

/* `drop(*p)` on a raw pointer drops the pointee in place: the dereference
   expression is lowered as a place with one PJ_DEREF over a `ptr(T)` local
   (raw-pointer indexing materialises such a temporary), and the pointee is
   left uninitialised. A borrow dereference still reports E002. */
static bool drop_place_is_raw_deref(OwnCx *oc, const SirPlace *p) {
    const SirBody *b;
    const SirLocalDecl *ld;
    SirTyKind k;

    if (!oc || !oc->b || !p || !p->proj || p->nproj != 1)
        return false;
    if (p->proj[0].kind != PJ_DEREF)
        return false;
    if (p->base != PB_LOCAL)
        return false;
    b = oc->b;
    if (!b->locals || p->id >= b->nlocals || !b->tv || !b->tv->kind)
        return false;
    ld = &b->locals[p->id];
    k = b->tv->kind(b->tv->cx, ld->ty);
    return k == STK_PTR;
}

static void xfer_drop_operand(OwnCx *oc, const SirOperand *op,
                              const SirOrigin *org, SirPt pt,
                              OwnState *state, SirPt *site) {
    SirLocal root;
    SirTy ty = NULL;
    bool has_proj, needs, copy;
    OwnState s;

    if (!op || op->kind == SO_CONST || operand_absent(op))
        return;
    if (!root_usable(oc, &op->place, org, "drop", state, site))
        return;
    has_proj = op->place.proj && op->place.nproj > 0;
    (void)own_place_type(oc->b, &op->place, &ty);
    copy = ty && oc->b && oc->b->tv && oc->b->tv->is_copy &&
           oc->b->tv->is_copy(oc->b->tv->cx, ty);
    if (has_proj) {
        if (!copy && !drop_place_is_raw_deref(oc, &op->place))
            (void)own_place_move_check(oc, &op->place, 0, org);
        return;
    }
    root = own_place_root_local(oc->b, &op->place);
    if (root == SIR_NONE)
        return;
    if (!own_is_tracked(oc->b, root))
        return;
    s = state[root];
    if (s == OS_MOVED || s == OS_FREED) {
        own_report_moved_org(oc, root, s, site ? site[root] : SIR_NONE,
                             org, "drop");
        return;
    }
    needs = local_needs_drop(oc, root, ty);
    if (needs) {
        if (s != OS_OWNED) {
            own_report_e002_org(oc, org, "drop of a value that is not owned");
            return;
        }
        set_state(oc, state, site, root, OS_FREED, pt);
    } else if (!(oc->b->locals[root].flags & LF_COPY)) {
        set_state(oc, state, site, root, OS_MOVED, pt);
    }
}

/* ---- statement and terminator transfer ---- */

void own_xfer_stmt(OwnCx *oc, const SirStmt *s, SirPt pt,
                   OwnState *state, SirPt *site) {
    if (!oc || !oc->b || !s || !state)
        return;
    switch (s->kind) {
    case ST_ASSIGN:
        xfer_rvalue(oc, &s->u.assign.rv, &s->org, pt, state, site);
        xfer_assign_dst(oc, &s->u.assign.dst, &s->org, pt, state, site);
        break;
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        break;
    case ST_DROP:
        if (s->u.drop.dk == DROP_EXPLICIT)
            xfer_explicit_drop(oc, &s->u.drop.place, &s->org, pt, state, site);
        /* Scope, temp, overwrite, inserted and unbound drops do not change
           the lattice; elaboration decides which are real. */
        break;
    case ST_FREE:
        xfer_free_place(oc, &s->u.place, &s->org, pt, state, site);
        break;
    case ST_CONSUME:
        xfer_consume_place(oc, &s->u.place, &s->org, pt, state, site);
        break;
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
    default:
        break;
    }
}

static void xfer_call(OwnCx *oc, const SirTerm *t, SirPt pt,
                      OwnState *state, SirPt *site) {
    const SirCallee *cal = &t->u.call.callee;
    const SirOrigin *org = &t->org;
    bool is_free = cal->kind == CL_INTRINSIC && cal->intrinsic == (uint16_t)IN_FREE;
    bool is_drop = cal->kind == CL_INTRINSIC && cal->intrinsic == (uint16_t)IN_DROP;
    uint32_t i;

    if (cal->kind == CL_INDIRECT)
        xfer_operand(oc, &cal->fnval, org, pt, state, site, false, "use");
    for (i = 0; t->u.call.args && i < t->u.call.nargs; i++) {
        const SirOperand *arg = &t->u.call.args[i];

        if (i == 0 && is_free)
            xfer_free_operand(oc, arg, org, pt, state, site);
        else if (i == 0 && is_drop)
            xfer_drop_operand(oc, arg, org, pt, state, site);
        else
            xfer_operand(oc, arg, org, pt, state, site, false, "use");
    }
    if (t->u.call.dest.base == PB_LOCAL && t->u.call.dest.id != SIR_NONE) {
        SirLocal root = own_place_root_local(oc->b, &t->u.call.dest);
        bool has_proj = t->u.call.dest.proj && t->u.call.dest.nproj > 0;

        if (root != SIR_NONE) {
            if (has_proj)
                (void)root_usable(oc, &t->u.call.dest, org, "write",
                                  state, site);
            else
                set_state(oc, state, site, root, OS_OWNED, pt);
        }
    }
    if (cal->kind == CL_INTRINSIC && cal->intrinsic == (uint16_t)IN_ASM && cal->asm_outs) {
        for (i = 0; i < cal->nasm_outs; i++)
            if (cal->asm_outs[i] != SIR_NONE)
                set_state(oc, state, site, cal->asm_outs[i], OS_OWNED, pt);
    }
}

void own_xfer_term(OwnCx *oc, const SirTerm *t, SirPt pt,
                   OwnState *state, SirPt *site) {
    if (!oc || !oc->b || !t || !state)
        return;
    switch (t->kind) {
    case TM_GOTO:
        break;
    case TM_SWITCH:
        xfer_operand(oc, &t->u.sw.discr, &t->org, pt, state, site, false, "use");
        break;
    case TM_CALL:
        xfer_call(oc, t, pt, state, site);
        break;
    case TM_RETURN:
        break;
    case TM_TRAP:
        xfer_operand(oc, &t->u.trap.msg, &t->org, pt, state, site, false, "use");
        break;
    default:
        break;
    }
}

void own_xfer_block(OwnCx *oc, SirBlock blk, const OwnState *in,
                    const SirPt *in_site, OwnState *out, SirPt *out_site) {
    const SirBody *b;
    const SirBlockData *bd;
    uint32_t i, n;

    if (!oc || !oc->b || !out)
        return;
    b = oc->b;
    n = b->nlocals;
    if (n) {
        if (in == out)
            ;
        else if (in)
            memcpy(out, in, (size_t)n * sizeof *out);
        else
            memset(out, 0, (size_t)n * sizeof *out);
        if (out_site) {
            if (in_site == out_site)
                ;
            else if (in_site)
                memcpy(out_site, in_site, (size_t)n * sizeof *out_site);
            else {
                for (i = 0; i < n; i++)
                    out_site[i] = SIR_NONE;
            }
        }
    }
    if (blk >= b->nblocks)
        return;
    bd = &b->blocks[blk];
    oc->cur_block = blk;
    for (i = 0; i < bd->nstmt; i++) {
        SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + i;

        oc->cur_pt = pt;
        own_xfer_stmt(oc, &bd->stmt[i], pt, out, out_site);
    }
    {
        SirPt pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + bd->nstmt;

        oc->cur_pt = pt;
        own_xfer_term(oc, &bd->term, pt, out, out_site);
    }
}
