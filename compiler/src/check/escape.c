/* M5e e17: universal-region and escape checks
 * (spec/borrow-checker.md §10.5-§10.6, §10.12; compiler/docs/sir.md
 * "Region inference" item 6, "Diagnostic classification"; plan Design items
 * 16, 18, 20, Open questions 1-2).
 *
 * After the region solve, the universal check runs over the solved values:
 *
 *   E010  for every universal lifetime `U` (1..nuniv), a flow that requires
 *         `U` to outlive `static` (a constraint `U: static`), or an end
 *         marker `end(V)` in region(`U`) that the declared/implied bounds do
 *         not justify (`univ_justified`) means a value would need `U: V`;
 *         the diagnostic names the lifetimes, suggests the bound (or names
 *         `static`), and for end markers prints the constraint chain through
 *         `region_explain`.  A direct `U: static` flow is reported once and
 *         suppresses the end-marker diagnostics for `U`, whose inflated value
 *         (`static` propagated into `U`) would otherwise name unrelated
 *         lifetimes;
 *
 *   E014  a loan with flavor `LV_CAPTURE` whose region reaches a universal
 *         end marker (a stack closure outlives its captured borrow), or a
 *         capture loan that is an operand of an `own`/`gc` closure;
 *
 *   E001  a local borrow whose first universal-reaching flow is a store
 *         through a `mut` parameter (a `mut`-parameter place assignment);
 *
 *   E017  a loan of a body-local place whose region reaches a universal end
 *         marker (the borrow reaches the result or another outliving place),
 *         or a loan still in scope at the `ST_STORAGE_DEAD` of its
 *         non-dropping local source.
 *
 * A loan of an `LF_TEMP` temporary is left to `temps_run` (e18), which
 * reports the temporary-scope escape as E010 with a binding note.  Loans
 * through a borrowed view (`ref`/`mut`/slice/`gc`/`ptr`) point at external
 * storage and are not local-source escapes. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "escape.h"

#include "base/codes.h"
#include "check/region.h"
#include "check/univ.h"
#include "diag.h"
#include "intern.h"
#include "sir/bits.h"
#include "sir/tyview.h"

/* ---- small helpers ---- */

static bool point_pos(const SirBody *b, SirPt pt, Pos *out) {
    uint32_t blk;

    if (!b || pt == SIR_NONE)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (bd->first == SIR_NONE)
            continue;
        if (pt >= bd->first && pt < bd->first + bd->nstmt) {
            if (out)
                *out = bd->stmt[pt - bd->first].org.pos;
            return true;
        }
        if (pt == bd->first + bd->nstmt) {
            if (out)
                *out = bd->term.org.pos;
            return true;
        }
    }
    return false;
}

static void place_name(const SirBody *b, const SirPlace *p, char *buf,
                       size_t cap) {
    size_t len = 0;
    uint32_t i, n;

    if (!buf || !cap)
        return;
    buf[0] = '\0';
    if (!p) {
        snprintf(buf, cap, "?");
        return;
    }
    if (p->base == (uint8_t)PB_LOCAL) {
        const char *nm = NULL;

        if (b && b->locals && p->id < b->nlocals)
            nm = intern_str_any(b->locals[p->id].name);
        if (nm && nm[0])
            snprintf(buf, cap, "%s", nm);
        else
            snprintf(buf, cap, "_%u", (unsigned)p->id);
    } else if (p->base == (uint8_t)PB_GLOBAL) {
        const char *nm = NULL;

        if (b && b->globals && p->id < b->nglobals)
            nm = intern_str_any(b->globals[p->id].name);
        if (nm && nm[0])
            snprintf(buf, cap, "%s", nm);
        else
            snprintf(buf, cap, "g%u", (unsigned)p->id);
    } else {
        snprintf(buf, cap, "?");
        return;
    }
    len = strlen(buf);
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n && len + 1 < cap; i++) {
        const SirProj *pr = &p->proj[i];
        int k;

        switch (pr->kind) {
        case PJ_FIELD:
            k = snprintf(buf + len, cap - len, ".%u", (unsigned)pr->idx);
            break;
        case PJ_INDEX:
            if (pr->key == SIR_NONE)
                k = snprintf(buf + len, cap - len, "[%u]", (unsigned)pr->idx);
            else
                k = snprintf(buf + len, cap - len, "[*]");
            break;
        case PJ_DEREF:
            k = snprintf(buf + len, cap - len, ".*");
            break;
        case PJ_DOWNCAST:
            k = snprintf(buf + len, cap - len, "#v%u", (unsigned)pr->idx);
            break;
        default:
            k = snprintf(buf + len, cap - len, "?");
            break;
        }
        if (k < 0)
            break;
        len += (size_t)k;
    }
}

static const char *life_name(const RegionCx *rcx, RVar var, char *buf,
                             size_t cap) {
    const SirSig *sig = rcx && rcx->body ? rcx->body->sig : NULL;
    const char *s;

    if (buf && cap)
        buf[0] = '\0';
    if (sig && sig->life_name && var >= 1 && var <= rcx->nuniv &&
        var - 1u < sig->nlife) {
        s = intern_str_any(sig->life_name[var - 1u]);
        if (s && s[0]) {
            if (buf && cap) {
                snprintf(buf, cap, "%s", s);
                return buf;
            }
            return s;
        }
    }
    if (buf && cap)
        snprintf(buf, cap, "r%u", var);
    return buf ? buf : "?";
}

static bool region_has_end(const RegionCx *rcx, RVar var, uint32_t *elem_out) {
    const SirBody *b;
    uint32_t k;

    if (!rcx || !rcx->body || !rcx->val || var == SIR_NONE ||
        var >= rcx->nvars)
        return false;
    b = rcx->body;
    if (!rcx->val[var].w)
        return false;
    for (k = 0; k < rcx->nuniv; k++) {
        uint32_t elem = b->npoints + k;

        if (elem < rcx->nelem && bits_test(&rcx->val[var], elem)) {
            if (elem_out)
                *elem_out = elem;
            return true;
        }
    }
    return false;
}

/* True when VAR's solved value contains ELEM. */
static bool region_contains_elem(const RegionCx *rcx, RVar var,
                                 uint32_t elem) {
    if (!rcx || !rcx->val || var == SIR_NONE || var >= rcx->nvars ||
        elem >= rcx->nelem)
        return false;
    if (!rcx->val[var].w)
        return false;
    return bits_test(&rcx->val[var], elem);
}

/* Slot-0 region variable of LOCAL (the same mapping as loanscope.c). */
static RVar slot0_var(const RegionCx *rcx, SirLocal local) {
    const SirBody *b = rcx ? rcx->body : NULL;

    if (!b || local >= b->nlocals || !rcx->local_var0 ||
        !rcx->local_nslots || rcx->local_nslots[local] == 0)
        return SIR_NONE;
    if (b->tv && b->tv->slots) {
        SirSlot sl;
        uint32_t n = b->tv->slots(b->tv->cx, b->locals[local].ty, &sl, 1);

        if (n > 0) {
            if (sl.kind == (uint8_t)SRK_STATIC)
                return 0;
            if (sl.kind == (uint8_t)SRK_PARAM && sl.id < rcx->nuniv)
                return sl.id + 1u;
        }
    }
    return rcx->local_var0[local];
}

/* The loan's region variable and the destination local of its creating
 * RV_REF.  Returns SIR_NONE when the loan has no single destination local. */
static RVar loan_region_var(const RegionCx *rcx, SirLoan loan,
                            SirLocal *tmp_out) {
    const SirBody *b = rcx ? rcx->body : NULL;
    uint32_t blk;

    if (tmp_out)
        *tmp_out = SIR_NONE;
    if (!b || !b->loans || loan >= b->nloans)
        return SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != (uint8_t)ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != (uint8_t)RV_REF || rv->loan != loan)
                continue;
            if (s->u.assign.dst.base == (uint8_t)PB_LOCAL &&
                s->u.assign.dst.id != SIR_NONE &&
                s->u.assign.dst.id < b->nlocals &&
                (s->u.assign.dst.proj == NULL ||
                 s->u.assign.dst.nproj == 0)) {
                if (tmp_out)
                    *tmp_out = s->u.assign.dst.id;
                return slot0_var(rcx, s->u.assign.dst.id);
            }
            return SIR_NONE;
        }
    }
    return SIR_NONE;
}

/* True when the borrowed place's data is stored in a body-local place
 * rather than behind a view (`ref`/`mut`/slice/`str`/`dyn_*`/`gc`/`ptr`). */
static bool place_is_local_source(const SirBody *b, const SirPlace *p) {
    uint32_t nproj;

    if (!b || !p || p->base != (uint8_t)PB_LOCAL || p->id == SIR_NONE ||
        p->id >= b->nlocals)
        return false;
    nproj = p->proj ? p->nproj : 0;
    if (nproj == 0)
        return true;
    if (b->tv && b->tv->kind) {
        SirTyKind k = b->tv->kind(b->tv->cx, b->locals[p->id].ty);

        if (k == STK_REF || k == STK_MUT || k == STK_SLICE ||
            k == STK_SLICE_MUT || k == STK_STR || k == STK_DYN_REF ||
            k == STK_DYN_MUT || k == STK_HELD || k == STK_CLOSURE_REF ||
            k == STK_CLOSURE_MUT || k == STK_GC || k == STK_PTR)
            return false;
    }
    return true;
}

/* First constraint from LVAR whose shorter region contains a universal end
 * marker; fills *ELEM with that end marker. */
static const Outlives *first_universal_flow(const RegionCx *rcx, RVar lvar,
                                            uint32_t *elem_out) {
    const SirBody *b;
    size_t i;

    if (!rcx || !rcx->body || !rcx->cons.v || !rcx->val)
        return NULL;
    b = rcx->body;
    for (i = 0; i < rcx->cons.n; i++) {
        const Outlives *c = &rcx->cons.v[i];
        uint32_t k;

        if (c->longer != lvar || c->shorter >= rcx->nvars)
            continue;
        for (k = 0; k < rcx->nuniv; k++) {
            uint32_t elem = b->npoints + k;

            if (region_contains_elem(rcx, c->shorter, elem)) {
                if (elem_out)
                    *elem_out = elem;
                return c;
            }
        }
    }
    return NULL;
}

/* True when the statement at point PT is a store into a place reached
 * through a `mut` parameter (root argument with an exclusive-view type). */
static bool store_through_mut_at(const SirBody *b, SirPt pt) {
    uint32_t blk;

    if (!b || pt == SIR_NONE)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        if (bd->first == SIR_NONE || pt < bd->first)
            continue;
        if (pt - bd->first >= bd->nstmt)
            continue;
        si = pt - bd->first;
        {
            const SirStmt *s = &bd->stmt[si];
            const SirPlace *dst;

            if (s->kind != (uint8_t)ST_ASSIGN)
                continue;
            dst = &s->u.assign.dst;
            if (dst->base != (uint8_t)PB_LOCAL || dst->id == SIR_NONE ||
                dst->id >= b->nlocals)
                continue;
            if (!(b->locals[dst->id].flags & LF_ARG))
                continue;
            if (b->tv && b->tv->kind) {
                SirTyKind k = b->tv->kind(b->tv->cx, b->locals[dst->id].ty);

                if (k == STK_MUT || k == STK_SLICE_MUT || k == STK_DYN_MUT ||
                    k == STK_HELD || k == STK_CLOSURE_MUT)
                    return true;
            }
        }
    }
    return false;
}

/* Kind of closure that takes the capture temporary of LOAN as an operand:
 * 0 none, 1 stack (`ref`/`mut`), 2 owning (`own`/`gc`). */
static int loan_capture_kind(const SirBody *b, SirLoan loan, SirLocal tmp) {
    uint32_t blk;

    if (!b || !b->tv || !b->tv->kind || tmp == SIR_NONE)
        return 0;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;
            uint32_t i;
            bool uses = false;
            SirTyKind ck;

            if (s->kind != (uint8_t)ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != (uint8_t)RV_CLOSURE || !rv->ops)
                continue;
            for (i = 0; i < rv->n; i++) {
                const SirOperand *op = &rv->ops[i];

                if (op->kind == (uint8_t)SO_CONST)
                    continue;
                if (op->place.base == (uint8_t)PB_LOCAL &&
                    op->place.id == tmp &&
                    (op->place.proj == NULL || op->place.nproj == 0)) {
                    uses = true;
                    break;
                }
            }
            if (!uses || !rv->ty)
                continue;
            ck = b->tv->kind(b->tv->cx, rv->ty);
            if (ck == STK_CLOSURE_OWN || ck == STK_CLOSURE_GC)
                return 2;
            if (ck == STK_CLOSURE_REF || ck == STK_CLOSURE_MUT)
                return 1;
        }
    }
    (void)loan;
    return 0;
}

static Pos loan_create_pos(const SirBody *b, SirLoan l) {
    Pos at = b ? b->pos : (Pos){ 0, 0 };

    if (b && b->loans && l < b->nloans) {
        const SirLoanInfo *li = &b->loans[l];

        if (li->org.pos.file != 0 || li->org.pos.off != 0)
            return li->org.pos;
        if (li->reserve != SIR_NONE && point_pos(b, li->reserve, &at))
            return at;
    }
    return at;
}

/* ---- pass ---- */

int escape_run(CheckCx *cx, SirBody *b, const RegionCx *rcx,
               const LoanFlow *lf) {
    uint32_t u, l;
    int errs = 0;
    uint8_t *reported = NULL;

    if (!cx || !cx->diags || !b || !rcx || rcx->body != b ||
        !rcx->val || rcx->nvars == 0)
        return 0;

    /* 1a. Flow of a named lifetime into `static`: covariance into a
     * destination slot whose region is `static` constrains U: static, which
     * no universal lifetime satisfies.  `static` is variable 0; its solved
     * value contains every element, so propagating it into U (the solver)
     * would also make U contain every other lifetime's end marker.  Report
     * the flow directly and skip the end-marker pass for U.
     *
     * A flow can go through a body-local variable first (for example an
     * aggregate temporary whose type has an elided lifetime); walk the
     * constraint graph back from that variable to the universal lifetime(s)
     * whose value reaches it.  A flow with no universal ancestor comes from a
     * local loan and is diagnosed as E017 by the loan pass below. */
    if (rcx->nuniv) {
        uint8_t *static_flow = (uint8_t *)xcalloc(rcx->nuniv + 1u, 1);
        uint8_t *seen = (uint8_t *)xcalloc(rcx->nvars, 1);
        RVar *stack = (RVar *)xcalloc(rcx->nvars, sizeof *stack);
        size_t ci;

        for (ci = 0; ci < rcx->cons.n; ci++) {
            const Outlives *flow = &rcx->cons.v[ci];
            uint32_t sp = 0;

            if (flow->shorter != 0 || flow->longer == 0 ||
                flow->longer >= rcx->nvars)
                continue;
            memset(seen, 0, rcx->nvars);
            stack[sp++] = flow->longer;
            seen[flow->longer] = 1;
            while (sp > 0) {
                RVar v = stack[--sp];
                size_t k;

                if (v >= 1 && v <= rcx->nuniv) {
                    char nu[64];
                    Pos at = b->pos;

                    if (static_flow[v])
                        continue;
                    static_flow[v] = 1;
                    (void)point_pos(b, flow->at, &at);
                    life_name(rcx, v, nu, sizeof nu);
                    (void)diag_add(cx->diags, SEV_ERROR, E_010, at,
                                   "lifetime `%s` does not outlive the `static` lifetime: a borrow of lifetime `%s` cannot be used where `static` is required",
                                   nu, nu);
                    errs++;
                    continue;
                }
                for (k = 0; k < rcx->cons.n; k++) {
                    const Outlives *c = &rcx->cons.v[k];

                    if (c->shorter != v || c->longer >= rcx->nvars ||
                        seen[c->longer])
                        continue;
                    seen[c->longer] = 1;
                    stack[sp++] = c->longer;
                }
            }
        }
        free(seen);
        free(stack);

        /* 1b. Missing universal outlives relation: end(V) in region(U). */
        for (u = 1; u <= rcx->nuniv && u < rcx->nvars; u++) {
            uint32_t k;

            if (static_flow[u])
                continue;
            for (k = 0; k < rcx->nuniv; k++) {
                uint32_t elem = b->npoints + k;
                RVar evar = k + 1u;
                char nu[64], nv[64];
                Pos at = b->pos;
                const Outlives *cause = NULL;
                DiagId id;
                size_t i;

                if (u == evar)
                    continue;
                if (!region_contains_elem(rcx, u, elem))
                    continue;
                if (univ_justified(rcx, u, elem))
                    continue;
                /* Find the first direct constraint from U whose shorter
                 * region carries this end marker; its point is the offending
                 * flow. */
                for (i = 0; i < rcx->cons.n; i++) {
                    const Outlives *c = &rcx->cons.v[i];

                    if (c->longer == u &&
                        region_contains_elem(rcx, c->shorter, elem)) {
                        cause = c;
                        break;
                    }
                }
                if (cause)
                    (void)point_pos(b, cause->at, &at);
                life_name(rcx, u, nu, sizeof nu);
                life_name(rcx, evar, nv, sizeof nv);
                id = diag_add(cx->diags, SEV_ERROR, E_010, at,
                              "lifetime `%s` does not outlive lifetime `%s`: a borrow needs the bound `%s: %s`",
                              nu, nv, nu, nv);
                region_explain(rcx, u, elem, id, cx->diags);
                errs++;
            }
        }
        free(static_flow);
    }

    if (b->nloans)
        reported = (uint8_t *)xcalloc(b->nloans, 1);
    if (!reported)
        return errs;

    /* 2. Loans: closure capture escape, local borrow reaching a universal
     *    region, and store through a `mut` parameter. */
    for (l = 0; l < b->nloans; l++) {
        const SirLoanInfo *li = &b->loans[l];
        SirLocal tmp = SIR_NONE, root = SIR_NONE;
        RVar lvar;
        uint32_t elem = SIR_NONE;
        bool has_end, is_local;
        int ckind;

        if (li->flavor == (uint8_t)LV_GUARD)
            continue;               /* guard borrows are checked by the builder */
        lvar = loan_region_var(rcx, l, &tmp);
        if (lvar == SIR_NONE)
            continue;
        has_end = region_has_end(rcx, lvar, &elem);
        if (li->place.base == (uint8_t)PB_LOCAL &&
            li->place.id != SIR_NONE && li->place.id < b->nlocals)
            root = li->place.id;
        is_local = place_is_local_source(b, &li->place);
        ckind = loan_capture_kind(b, l, tmp);

        if (li->flavor == (uint8_t)LV_CAPTURE && (ckind == 2 || has_end)) {
            Pos at = loan_create_pos(b, l);
            char pbuf[256];
            DiagId id;

            place_name(b, &li->place, pbuf, sizeof pbuf);
            if (ckind == 2) {
                id = diag_add(cx->diags, SEV_ERROR, E_014, at,
                              "borrow of `%s` is captured by an `own` or `gc` closure: the closure outlives the captured borrow",
                              pbuf);
            } else {
                id = diag_add(cx->diags, SEV_ERROR, E_014, at,
                              "closure outlives the captured borrow of `%s`",
                              pbuf);
            }
            if (has_end && elem < rcx->nelem)
                region_explain(rcx, lvar, elem, id, cx->diags);
            reported[l] = 1;
            errs++;
            continue;
        }

        if (has_end && is_local && root != SIR_NONE &&
            !(b->locals[root].flags & LF_TEMP)) {
            uint32_t cause_elem = SIR_NONE;
            const Outlives *cause = first_universal_flow(rcx, lvar,
                                                         &cause_elem);
            bool store = false;
            Pos at = loan_create_pos(b, l);
            char pbuf[256];
            DiagId id;

            if (cause) {
                (void)point_pos(b, cause->at, &at);
                if (cause->reason == (uint8_t)RS_STORE)
                    store = true;
                else if (store_through_mut_at(b, cause->at))
                    store = true;
            }
            place_name(b, &li->place, pbuf, sizeof pbuf);
            if (store) {
                id = diag_add(cx->diags, SEV_ERROR, E_001, at,
                              "cannot store a borrow of local `%s` through a `mut` parameter: the borrowed value does not live as long as the parameter's storage",
                              pbuf);
            } else {
                id = diag_add(cx->diags, SEV_ERROR, E_017, at,
                              "borrow of local `%s` outlives its source: the loan reaches a lifetime that outlives the body",
                              pbuf);
            }
            if (has_end && elem < rcx->nelem)
                region_explain(rcx, lvar, elem, id, cx->diags);
            reported[l] = 1;
            errs++;
        }
    }

    /* 3. Loan live at the StorageDead of its non-dropping local source. */
    if (lf && lf->in_scope_entry) {
        uint32_t blk;

        for (blk = 0; blk < b->nblocks; blk++) {
            const SirBlockData *bd = &b->blocks[blk];
            uint32_t si;

            for (si = 0; si < bd->nstmt; si++) {
                const SirStmt *s = &bd->stmt[si];
                SirLocal src;
                SirPt pt;

                if (s->kind != (uint8_t)ST_STORAGE_DEAD)
                    continue;
                src = s->u.local;
                if (src == SIR_NONE || src >= b->nlocals)
                    continue;
                if (b->locals[src].flags & (LF_TEMP | LF_OWNER | LF_NEEDS_DROP))
                    continue;
                pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + si;
                if (pt == SIR_NONE)
                    continue;
                for (l = 0; l < b->nloans; l++) {
                    const SirLoanInfo *li = &b->loans[l];
                    Pos at = b->pos;
                    char pbuf[256];
                    DiagId id;

                    if (reported[l])
                        continue;
                    if (li->flavor == (uint8_t)LV_GUARD)
                        continue;
                    if (li->place.base != (uint8_t)PB_LOCAL ||
                        li->place.id != src)
                        continue;
                    if (!place_is_local_source(b, &li->place))
                        continue;
                    if (!loan_in_scope(rcx, lf, l, pt))
                        continue;
                    if (!point_pos(b, pt, &at))
                        at = loan_create_pos(b, l);
                    place_name(b, &li->place, pbuf, sizeof pbuf);
                    id = diag_add(cx->diags, SEV_ERROR, E_017, at,
                                  "borrow of local `%s` is still live when the source's storage ends",
                                  pbuf);
                    diag_note(cx->diags, id, loan_create_pos(b, l),
                              "the borrow of `%s` is created here", pbuf);
                    reported[l] = 1;
                    errs++;
                }
            }
        }
    }

    free(reported);
    return errs;
}
