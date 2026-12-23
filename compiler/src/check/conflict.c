/* borrowck e15: the loan-conflict pass
 * (spec/borrow-checker.md §10.4, §10.7, §10.12 phase 4; compiler/docs/sir.md
 * "Region inference" item 8, "Diagnostic classification").
 *
 * `conflict_run` walks every basic block of one SIR body and checks the
 * place accesses of each statement and terminator against the loans in scope
 * at that point, using the 6x2 conflict matrix of §10.4. A two-phase loan
 * is reserved where it is formed (checked as Shared) and activated at the
 * call terminator that lists it in `activate[]`; activation is checked as an
 * exclusive borrow of the loan's place against every other live loan, with
 * the loan itself excluded. A loan's own formation never conflicts with
 * itself (the loan enters the in-scope state after its point).
 *
 * The live-loan state is replayed block by block from `LoanFlow`'s block
 * entry bitsets (`in_scope_entry`, `active_entry`), applying the same
 * statement transfer and region filter as `loanscope.c`. When the region
 * pass has not populated `LoanFlow` (null or empty, as with the current
 * stub), the pass still runs the static place rules of `conflict_rules.c`
 * and reports no matrix conflicts.
 *
 * E001 diagnostics carry the root/accessed place, the conflicting loan's
 * place and creation/activation lines, and the region explanation chain
 * when `RegionCx` is populated. E003 and the static E001 rules live in
 * `conflict_rules.c`; E015 growth refinement and the shared E001 wording of
 * e19 are later tasks. */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conflict_int.h"

#include "diag_borrow.h"
#include "escape.h"
#include "growth.h"
#include "temps.h"

#include "base/codes.h"
#include "intern.h"
#include "liveness.h"
#include "sir/bits.h"
#include "sir/tyview.h"

/* ---- diagnostics and dedupe ---- */

static bool cf_seen(ConflictCtx *ctx, unsigned code, Pos at, uint32_t cls,
                    SirLoan loan, SirPt site) {
    size_t i;

    if (!ctx)
        return true;
    for (i = 0; i < ctx->nseen; i++) {
        const ConflictDiagKey *k = &ctx->seen[i];

        if (k->code == code && k->file == at.file && k->off == at.off &&
            k->cls == cls && k->loan == loan && k->site == site)
            return true;
    }
    if (ctx->nseen == ctx->capseen) {
        size_t cap = ctx->capseen ? ctx->capseen * 2 : 16;

        ctx->seen = (ConflictDiagKey *)base_realloc_n(ctx->seen, cap,
                                                      sizeof *ctx->seen,
                                                      "conflict diagnostics");
        ctx->capseen = cap;
    }
    ctx->seen[ctx->nseen].code = code;
    ctx->seen[ctx->nseen].file = at.file;
    ctx->seen[ctx->nseen].off = at.off;
    ctx->seen[ctx->nseen].cls = cls;
    ctx->seen[ctx->nseen].loan = loan;
    ctx->seen[ctx->nseen].site = site;
    ctx->nseen++;
    return false;
}

static bool cf_emit_va(ConflictCtx *ctx, unsigned code, Pos at, uint32_t cls,
                       SirLoan loan, const char *fmt, va_list ap) {
    char msg[1024];
    va_list cp;
    int n;

    if (!ctx || !ctx->diags || !fmt)
        return false;
    if (cf_seen(ctx, code, at, cls, loan, ctx->cur_pt))
        return false;
    va_copy(cp, ap);
    n = vsnprintf(msg, sizeof msg, fmt, cp);
    va_end(cp);
    if (n < 0)
        msg[0] = '\0';
    (void)diag_add(ctx->diags, SEV_ERROR, code, at, "%s", msg);
    ctx->errs++;
    return true;
}

bool conflict_emit(ConflictCtx *ctx, unsigned code, Pos at, uint32_t cls,
                   SirLoan loan, const char *fmt, ...) {
    va_list ap;
    bool r;

    va_start(ap, fmt);
    r = cf_emit_va(ctx, code, at, cls, loan, fmt, ap);
    va_end(ap);
    return r;
}

bool conflict_emit_static(ConflictCtx *ctx, unsigned code, Pos at,
                          uint32_t cls, const char *fmt, ...) {
    va_list ap;
    bool r;

    va_start(ap, fmt);
    r = cf_emit_va(ctx, code, at, cls, SIR_NONE, fmt, ap);
    va_end(ap);
    return r;
}

/* ---- place formatting and point lookup ---- */

static void cf_appendf(char *buf, size_t cap, size_t *len, const char *fmt,
                       ...) {
    va_list ap;
    int n;

    if (!buf || !cap || !len || *len >= cap - 1)
        return;
    va_start(ap, fmt);
    n = vsnprintf(buf + *len, cap - *len, fmt, ap);
    va_end(ap);
    if (n < 0)
        return;
    if ((size_t)n >= cap - *len)
        *len = cap - 1;
    else
        *len += (size_t)n;
}

static const char *cf_sym_text(Sym s) {
    const char *p;

    if (!s)
        return NULL;
    p = intern_str_any(s);
    return p && p[0] ? p : NULL;
}

void conflict_place_name(const SirBody *b, const SirPlace *p, char *buf,
                         size_t cap) {
    size_t len = 0;
    uint32_t i, n;

    if (!buf || !cap)
        return;
    buf[0] = '\0';
    if (!p) {
        cf_appendf(buf, cap, &len, "?");
        return;
    }
    if (p->base == (uint8_t)PB_LOCAL) {
        const char *nm = NULL;

        if (b && b->locals && p->id < b->nlocals)
            nm = cf_sym_text(b->locals[p->id].name);
        if (nm)
            cf_appendf(buf, cap, &len, "%s", nm);
        else
            cf_appendf(buf, cap, &len, "_%u", (unsigned)p->id);
    } else if (p->base == (uint8_t)PB_GLOBAL) {
        const char *nm = NULL;

        if (b && b->globals && p->id < b->nglobals)
            nm = cf_sym_text(b->globals[p->id].name);
        if (nm)
            cf_appendf(buf, cap, &len, "%s", nm);
        else
            cf_appendf(buf, cap, &len, "g%u", (unsigned)p->id);
    } else {
        cf_appendf(buf, cap, &len, "?");
        return;
    }
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];

        switch (pr->kind) {
        case PJ_FIELD:
            cf_appendf(buf, cap, &len, ".%u", (unsigned)pr->idx);
            break;
        case PJ_INDEX:
            if (pr->key == SIR_NONE)
                cf_appendf(buf, cap, &len, "[%u]", (unsigned)pr->idx);
            else
                cf_appendf(buf, cap, &len, "[*]");
            break;
        case PJ_DEREF:
            cf_appendf(buf, cap, &len, ".*");
            break;
        case PJ_DOWNCAST:
            cf_appendf(buf, cap, &len, "#v%u", (unsigned)pr->idx);
            break;
        default:
            cf_appendf(buf, cap, &len, "?");
            break;
        }
    }
}

bool conflict_point_pos(const SirBody *b, SirPt pt, Pos *out) {
    uint32_t i;

    if (!b || pt == SIR_NONE)
        return false;
    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];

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

/* ---- loan region variables and replay (mirror of loanscope.c) ---- */

static RVar cf_slot0_var(const RegionCx *rcx, SirLocal local) {
    const SirBody *b = rcx && rcx->body ? rcx->body : NULL;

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

static RVar cf_dst_place_var(const RegionCx *rcx, const SirPlace *dst) {
    if (!rcx || !rcx->body || !dst || dst->base != (uint8_t)PB_LOCAL ||
        dst->id == SIR_NONE || dst->id >= rcx->body->nlocals)
        return SIR_NONE;
    return cf_slot0_var(rcx, dst->id);
}

static void cf_build_loan_vars(ConflictCtx *ctx) {
    const RegionCx *rcx = ctx ? ctx->rcx : NULL;
    const SirBody *b = rcx && rcx->body ? rcx->body : NULL;
    uint32_t l, blk;

    if (!ctx || ctx->nloans == 0)
        return;
    ctx->loan_var = (RVar *)xmalloc((size_t)ctx->nloans * sizeof *ctx->loan_var);
    for (l = 0; l < ctx->nloans; l++)
        ctx->loan_var[l] = SIR_NONE;
    if (!b || !rcx->local_var0 || !rcx->local_nslots)
        return;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != RV_REF || rv->loan == SIR_NONE ||
                rv->loan >= ctx->nloans)
                continue;
            if (ctx->loan_var[rv->loan] == SIR_NONE)
                ctx->loan_var[rv->loan] = cf_dst_place_var(rcx, &s->u.assign.dst);
        }
    }
}

/* True when PT is in the region LV. With no region table (or an unknown
 * loan variable) the loan is treated as live at every point, as in
 * loanscope.c. */
static bool cf_region_has(const RegionCx *rcx, RVar lv, SirPt pt) {
    const Bits *b;

    if (!rcx || !rcx->val || rcx->nvars == 0 || rcx->nelem == 0)
        return true;
    if (lv == SIR_NONE || lv >= rcx->nvars)
        return true;
    b = &rcx->val[lv];
    if (!b->w || b->n == 0)
        return true;
    if (pt == SIR_NONE || pt >= b->n)
        return false;
    return bits_test(b, pt);
}

static void cf_filter(const RegionCx *rcx, const RVar *lvar, Bits *scope,
                      Bits *active, SirPt pt) {
    uint32_t l;

    if (!rcx || !rcx->val || rcx->nvars == 0 || rcx->nelem == 0 ||
        pt == SIR_NONE)
        return;
    for (l = bits_next(scope, 0); l < scope->n; l = bits_next(scope, l + 1)) {
        RVar lv = lvar ? lvar[l] : SIR_NONE;

        if (cf_region_has(rcx, lv, pt))
            continue;
        bits_clear(scope, l);
        if (active)
            bits_clear(active, l);
    }
}

/* ---- unsafe-region state per block (same lattice as unsafe.c) ---- */

static uint8_t cf_apply_marker(uint8_t m, uint8_t kind) {
    if (kind == (uint8_t)ST_UNSAFE_BEGIN)
        return 2;
    if (kind == (uint8_t)ST_UNSAFE_END)
        return 1;
    return m;
}

static void cf_push_state(uint8_t *mask, uint32_t nblocks, SirBlock to,
                          uint8_t m, bool *changed) {
    if (to >= nblocks || m == 0)
        return;
    if ((mask[to] | m) != mask[to]) {
        mask[to] |= m;
        if (changed)
            *changed = true;
    }
}

static void cf_unsafe_propagate(const SirBody *b, uint8_t *mask) {
    uint32_t iter, i, limit;

    if (!b || !b->blocks || !b->nblocks || b->entry >= b->nblocks)
        return;
    mask[b->entry] = 1;
    limit = b->nblocks * 4u + 16u;
    for (iter = 0; iter < limit; iter++) {
        bool changed = false;

        for (i = 0; i < b->nblocks; i++) {
            const SirBlockData *bd = &b->blocks[i];
            uint8_t m = mask[i];
            uint32_t si;

            if (m == 0)
                continue;
            for (si = 0; si < bd->nstmt; si++)
                m = cf_apply_marker(m, bd->stmt[si].kind);
            switch (bd->term.kind) {
            case TM_GOTO:
                cf_push_state(mask, b->nblocks, bd->term.u.go, m, &changed);
                break;
            case TM_SWITCH:
                for (si = 0; si < bd->term.u.sw.ncase; si++)
                    cf_push_state(mask, b->nblocks,
                                  bd->term.u.sw.cases[si].target, m,
                                  &changed);
                cf_push_state(mask, b->nblocks, bd->term.u.sw.otherwise, m,
                              &changed);
                break;
            case TM_CALL:
                cf_push_state(mask, b->nblocks, bd->term.u.call.target, m,
                              &changed);
                break;
            default:
                break;
            }
        }
        if (!changed)
            break;
    }
}

/* ---- conflict matrix ---- */

static bool cf_loan_is_mut_effective(const SirBody *b, SirLoan l,
                                     const Bits *active) {
    const SirLoanInfo *li;

    if (!b || !b->loans || l >= b->nloans)
        return false;
    li = &b->loans[l];
    if (li->kind == (uint8_t)SB_SHARED)
        return false;
    if (access_loan_two_phase(b, l))
        return active ? bits_test(active, l) : false;
    return true;
}

/* The 6x2 matrix of spec/borrow-checker.md §10.4 plus the two two-phase
 * actions. A reserved loan is checked as Shared (its formation needs only
 * that no live Mut loan overlaps); activation is an exclusive borrow of its
 * place against every other live loan. */
static bool cf_matrix_conflict(uint8_t action, bool loan_mut) {
    if (action == (uint8_t)ACC_BORROW_RESERVED)
        return loan_mut;
    if (action == (uint8_t)ACC_ACTIVATE)
        return true;
    if (loan_mut)
        return true;
    switch (action) {
    case ACC_READ:
    case ACC_BORROW_SHARED:
        return false;
    default:
        return true;
    }
}

static const char *cf_loan_kind_words(const SirBody *b, SirLoan l,
                                      bool mut_eff) {
    if (mut_eff)
        return "mutable";
    if (access_loan_two_phase(b, l))
        return "reserved mutable";
    return "shared";
}

static void cf_report_conflict(ConflictCtx *ctx, const Access *a, SirLoan l,
                               bool mut_eff, SirPt pt) {
    const SirBody *b = ctx->b;
    char pbuf[256], lbuf[256], gname[256];
    const char *kind = cf_loan_kind_words(b, l, mut_eff);
    Pos at = a->pos;
    unsigned code = E_001;
    const char *gn = NULL;
    BorrowDiag bd;

    conflict_place_name(b, &a->place, pbuf, sizeof pbuf);
    conflict_place_name(b, &b->loans[l].place, lbuf, sizeof lbuf);
    if (a->pos.file == 0 && a->pos.off == 0 && b->pos.file != 0)
        at = b->pos;
    if (growth_loan_is_element(b, l)) {
        const SirTerm *gt = NULL;

        if (ctx->cur_term &&
            growth_call_name(ctx->cx, b, ctx->cur_term, gname,
                             sizeof gname) &&
            growth_access_conflicts(b, ctx->cur_term, a)) {
            gt = ctx->cur_term;
        } else if (a->loan != SIR_NONE) {
            /* A reserved receiver borrow conflicts at its RV_REF statement,
             * before the call terminator that activates it and makes the
             * growth call explicit. Find that call. */
            uint32_t bi;

            for (bi = 0; bi < b->nblocks && !gt; bi++) {
                const SirTerm *t = &b->blocks[bi].term;
                uint32_t k;

                if (t->kind != (uint8_t)TM_CALL)
                    continue;
                for (k = 0; k < t->u.call.nact; k++) {
                    if (t->u.call.act &&
                        t->u.call.act[k] == a->loan &&
                        growth_call_name(ctx->cx, b, t, gname,
                                         sizeof gname) &&
                        growth_access_conflicts(b, t, a)) {
                        gt = t;
                        break;
                    }
                }
            }
        }
        if (gt) {
            code = E_015;
            gn = gname;
        }
    }
    if (cf_seen(ctx, code, at, (uint32_t)a->action + 1u, l, pt))
        return;
    memset(&bd, 0, sizeof bd);
    bd.cx = ctx->cx;
    bd.b = b;
    bd.rcx = ctx->rcx;
    bd.lf = ctx->lf;
    bd.accessed = &a->place;
    bd.action = a->action;
    bd.loan_kind = b->loans[l].kind;
    bd.mut_eff = mut_eff;
    bd.loan_two_phase = access_loan_two_phase(b, l);
    bd.at = at;
    bd.loan = l;
    bd.loan_var = (ctx->loan_var && l < ctx->nloans) ? ctx->loan_var[l]
                                                     : SIR_NONE;
    bd.pt = pt;
    bd.code = code;
    bd.growth_name = gn;
    if (diag_borrow_conflict(&bd) != DIAG_NONE)
        ctx->errs++;
    else
        ctx->errs++;
    (void)kind;
}

/* A place rooted at a `var` global is never in the loan table
 * (spec/borrow-checker.md §10.9): inside `unsafe` exclusivity of a global is
 * the programmer's responsibility, so these loans do not conflict. */
static bool cf_loan_is_var_global(const SirBody *b, SirLoan l) {
    if (!b || !b->loans || l >= b->nloans)
        return false;
    if (b->loans[l].place.base != (uint8_t)PB_GLOBAL ||
        !b->globals || b->loans[l].place.id >= b->nglobals)
        return false;
    return b->globals[b->loans[l].place.id].is_var != 0;
}

static void cf_check_accesses(ConflictCtx *ctx, const AccessList *list,
                              SirPt pt, Bits *scope, Bits *active,
                              bool check_matrix) {
    const SirBody *b = ctx->b;
    size_t ai;

    if (!list)
        return;
    for (ai = 0; ai < list->n; ai++) {
        const Access *a = &list->v[ai];
        uint32_t l;

        if (conflict_rules_access(ctx, a))
            continue;
        if (!check_matrix || !b->loans || b->nloans == 0)
            continue;
        if (a->action == (uint8_t)ACC_ACTIVATE) {
            SirLoan self = a->loan;

            if (self == SIR_NONE || self >= b->nloans ||
                !bits_test(scope, self))
                continue;
            for (l = bits_next(scope, 0); l < scope->n;
                 l = bits_next(scope, l + 1)) {
                bool mut_eff;

                if (l == self)
                    continue;
                if (cf_loan_is_var_global(b, l))
                    continue;
                if (temps_loan_escapes(b, ctx->rcx, ctx->lf, l))
                    continue;
                if (!place_overlaps(&a->place, &b->loans[l].place))
                    continue;
                /* A two-phase loan that is still only reserved (not yet
                   activated) has not acquired exclusive access yet.  An inner
                   call argument such as `s.foo()` in `s.bar(s.foo())` may use
                   the place exclusively and finish before this outer call
                   activates its receiver loan; if the inner loan is still
                   live at activation it is caught below/successor checks. */
                if (access_loan_two_phase(b, l) &&
                    (!active || !bits_test(active, l)))
                    continue;
                mut_eff = cf_loan_is_mut_effective(b, l, active);
                if (!cf_matrix_conflict(a->action, mut_eff))
                    continue;
                cf_report_conflict(ctx, a, l, mut_eff, pt);
            }
            /* The loan becomes active at the call instruction; its result
             * store is checked after that. */
            if (active)
                bits_set(active, self);
        } else {
            for (l = bits_next(scope, 0); l < scope->n;
                 l = bits_next(scope, l + 1)) {
                bool mut_eff;

                if (a->loan != SIR_NONE && l == a->loan)
                    continue;               /* self-exclusion */
                if (cf_loan_is_var_global(b, l))
                    continue;
                if (temps_loan_escapes(b, ctx->rcx, ctx->lf, l))
                    continue;
                if (!place_overlaps(&a->place, &b->loans[l].place))
                    continue;
                mut_eff = cf_loan_is_mut_effective(b, l, active);
                if (!cf_matrix_conflict(a->action, mut_eff))
                    continue;
                cf_report_conflict(ctx, a, l, mut_eff, pt);
            }
        }
    }
}

static void cf_init_bits(Bits *dst, const Bits *src) {
    if (!dst)
        return;
    if (src && src->w) {
        bits_copy(dst, src);
    } else {
        uint32_t nw = (dst->n + 63u) / 64u;

        if (dst->w && nw)
            memset(dst->w, 0, (size_t)nw * sizeof *dst->w);
    }
}

static void cf_init_transfer_term(const SirBody *b, const SirTerm *t,
                                  Bits *state) {
    if (!b || !t || !state || t->kind != TM_CALL)
        return;
    if (t->u.call.dest.base == (uint8_t)PB_LOCAL &&
        t->u.call.dest.id != SIR_NONE &&
        (t->u.call.dest.proj == NULL || t->u.call.dest.nproj == 0) &&
        t->u.call.dest.id < b->nlocals)
        bits_set(state, t->u.call.dest.id);
}

/* ---- definite initialization of locals (for the const-write rule) ---- */

static void cf_bits_and(Bits *dst, const Bits *src) {
    uint32_t nw = (dst->n + 63u) / 64u;
    uint32_t sw = (src->n + 63u) / 64u;
    uint32_t i;

    for (i = 0; i < nw; i++) {
        uint64_t s = i < sw ? src->w[i] : 0;

        dst->w[i] &= s;
    }
}

static void cf_bits_zero(Bits *b) {
    uint32_t nw = (b->n + 63u) / 64u;

    if (b->w && nw)
        memset(b->w, 0, (size_t)nw * sizeof *b->w);
}

static void cf_init_transfer_stmt(const SirBody *b, const SirStmt *s,
                                  Bits *state) {
    if (!b || !s || !state)
        return;
    if (s->kind == (uint8_t)ST_STORAGE_LIVE && s->u.local < b->nlocals) {
        SirLocal l = s->u.local;

        if (!(b->locals[l].flags & (LF_ARG | LF_UPVAR))) {
            bits_clear(state, l);
            if (state->n > b->nlocals + l)
                bits_set(state, b->nlocals + l);
        }
        return;
    }
    if (s->kind != ST_ASSIGN)
        return;
    if (s->u.assign.dst.base == (uint8_t)PB_LOCAL &&
        s->u.assign.dst.id != SIR_NONE &&
        (s->u.assign.dst.proj == NULL || s->u.assign.dst.nproj == 0) &&
        s->u.assign.dst.id < b->nlocals)
        bits_set(state, s->u.assign.dst.id);
}

static uint32_t *cf_write_counts(const SirBody *b, Arena *ar) {
    uint32_t *counts = (uint32_t *)arena_alloc(ar, (size_t)b->nlocals *
                                                    sizeof *counts);
    uint32_t blk;

    if (!counts)
        return NULL;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];

            if (s->kind != ST_ASSIGN)
                continue;
            if (s->u.assign.dst.base == (uint8_t)PB_LOCAL &&
                s->u.assign.dst.id != SIR_NONE &&
                (s->u.assign.dst.proj == NULL ||
                 s->u.assign.dst.nproj == 0) &&
                s->u.assign.dst.id < b->nlocals)
                counts[s->u.assign.dst.id]++;
        }
    }
    return counts;
}

/* Definite-initialization forward dataflow: IN[B] is the intersection of
 * the OUT states of B's reachable predecessors; the entry block starts with
 * the argument/upvar locals initialized and every other local not. A whole
 * local assignment sets its bit. Returns the IN bitsets (arena-owned),
 * with *REACH_OUT the reachable-block mask. */
static Bits **cf_init_in(const SirBody *b, Arena *ar, uint8_t **reach_out) {
    Bits **in, **out;
    uint8_t *reach;
    uint32_t *pred_off = NULL;
    SirBlock *pred_list = NULL;
    SirBlock *queue;
    uint32_t nb = b->nblocks, nl = b->nlocals, i, head = 0, tail = 0;
    uint64_t iter, limit;
    bool changed;

    if (reach_out)
        *reach_out = NULL;
    if (!b || !ar || nb == 0)
        return NULL;
    in = (Bits **)arena_alloc(ar, (size_t)nb * sizeof *in);
    out = (Bits **)arena_alloc(ar, (size_t)nb * sizeof *out);
    reach = (uint8_t *)xcalloc(nb, 1);
    queue = (SirBlock *)xmalloc((size_t)nb * sizeof *queue);
    for (i = 0; i < nb; i++) {
        in[i] = bits_new(ar, nl * 2u);
        out[i] = bits_new(ar, nl * 2u);
    }
    /* Reachability from the entry block. */
    if (b->entry < nb) {
        reach[b->entry] = 1;
        queue[tail++] = b->entry;
        while (head < tail) {
            SirBlock cur = queue[head++];
            SirBlock succ[64];
            uint32_t ns = 0, j;

            if (cur >= nb)
                continue;
            /* A switch may have more than 64 successors; use a heap buffer
             * for that rare case. */
            {
                uint32_t cap = b->blocks[cur].term.kind == TM_SWITCH
                                   ? b->blocks[cur].term.u.sw.ncase + 2u
                                   : 1u;

                if (cap <= 64) {
                    ns = sir_succs(b, cur, succ);
                } else {
                    SirBlock *big = (SirBlock *)xmalloc((size_t)cap *
                                                        sizeof *big);

                    ns = sir_succs(b, cur, big);
                    for (j = 0; j < ns; j++) {
                        if (big[j] < nb && !reach[big[j]]) {
                            reach[big[j]] = 1;
                            if (tail < nb)
                                queue[tail++] = big[j];
                        }
                    }
                    free(big);
                    continue;
                }
            }
            for (j = 0; j < ns; j++) {
                if (succ[j] < nb && !reach[succ[j]]) {
                    reach[succ[j]] = 1;
                    if (tail < nb)
                        queue[tail++] = succ[j];
                }
            }
        }
    }
    free(queue);
    sir_preds(b, &pred_off, &pred_list);

    limit = (uint64_t)nb * ((uint64_t)nl + 1u) + 16u;
    {
        Bits *cand = bits_new(ar, nl * 2u);

    for (iter = 0; iter < limit; iter++) {
        changed = false;
        for (i = 0; i < nb; i++) {
            const SirBlockData *bd = &b->blocks[i];
            Bits *st;
            uint32_t si;
            bool first = true;

            if (!reach[i])
                continue;
            st = in[i];
            if (i == b->entry) {
                cf_bits_zero(st);
                for (si = 0; si < nl; si++)
                    if (b->locals[si].flags & (LF_ARG | LF_UPVAR))
                        bits_set(st, si);
            } else {
                uint32_t p;

                cf_bits_zero(st);
                if (pred_off && pred_list) {
                    for (p = pred_off[i]; p < pred_off[i + 1]; p++) {
                        SirBlock pb = pred_list[p];

                        if (pb >= nb || !reach[pb])
                            continue;
                        if (first) {
                            bits_copy(st, out[pb]);
                            first = false;
                        } else {
                            cf_bits_and(st, out[pb]);
                        }
                    }
                }
                if (first) {
                    /* Reachable block without reachable predecessors: treat
                     * its locals as uninitialized. */
                }
            }
            bits_copy(cand, st);
            for (si = 0; si < bd->nstmt; si++)
                cf_init_transfer_stmt(b, &bd->stmt[si], cand);
            cf_init_transfer_term(b, &bd->term, cand);
            if (!bits_eq(cand, out[i])) {
                bits_copy(out[i], cand);
                changed = true;
            }
        }
        if (!changed)
            break;
    }
    }
    if (reach_out)
        *reach_out = reach;
    else
        free(reach);
    return in;
}

static void cf_note_write_origin(ConflictCtx *ctx, const SirPlace *p,
                                 const SirOrigin *org) {
    uint32_t id;

    if (!ctx || !ctx->b || !p || !org || !ctx->init_origin_set)
        return;
    if (p->base != (uint8_t)PB_LOCAL || p->id == SIR_NONE ||
        p->id >= ctx->b->nlocals)
        return;
    if (p->proj && p->nproj != 0)
        return;
    id = p->id;
    if (ctx->init_origin_set[id])
        return;
    ctx->init_origin_set[id] = 1;
    ctx->init_origin_pos[id] = org->pos;
    ctx->init_origin_hir[id] = org->hir;
}

static void cf_note_stmt_write(ConflictCtx *ctx, const SirStmt *s) {
    if (!ctx || !s || s->kind != ST_ASSIGN)
        return;
    cf_note_write_origin(ctx, &s->u.assign.dst, &s->org);
}

static void cf_note_term_write(ConflictCtx *ctx, const SirTerm *t) {
    if (!ctx || !t || t->kind != TM_CALL)
        return;
    cf_note_write_origin(ctx, &t->u.call.dest, &t->org);
}

/* ---- Q124 guard loans ----
 *
 * A by-value match guard binds a non-Copy part as an `RV_REF SB_SHARED`
 * loan of flavor LV_GUARD stored into the by-value binding local (:
 * the local has the value type, so region inference allocates no slot
 * variable for it and `loanscope.c` treats the loan as live at every
 * point). The guard borrow is only the read-only view the guard sees until
 * the guard finishes or the arm body re-binds the local; the builder
 * enforces the Q124 read-only rule in the guard blocks, and here the loan's
 * live points are bounded by the use-liveness of its binding local so the
 * guard borrow does not conflict with the arm body's bindings and moves. */

static SirLocal *cf_guard_locals(const SirBody *b, bool *any_out) {
    SirLocal *gl;
    uint32_t blk;

    if (any_out)
        *any_out = false;
    if (!b || b->nloans == 0 || !b->loans)
        return NULL;
    gl = (SirLocal *)xmalloc((size_t)b->nloans * sizeof *gl);
    for (uint32_t l = 0; l < b->nloans; l++)
        gl[l] = SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            const SirRvalue *rv;

            if (s->kind != ST_ASSIGN)
                continue;
            rv = &s->u.assign.rv;
            if (rv->kind != RV_REF || rv->loan == SIR_NONE ||
                rv->loan >= b->nloans)
                continue;
            if (b->loans[rv->loan].flavor != (uint8_t)LV_GUARD)
                continue;
            if (s->u.assign.dst.base == (uint8_t)PB_LOCAL &&
                s->u.assign.dst.id != SIR_NONE &&
                s->u.assign.dst.id < b->nlocals &&
                (s->u.assign.dst.proj == NULL ||
                 s->u.assign.dst.nproj == 0)) {
                gl[rv->loan] = s->u.assign.dst.id;
                if (any_out)
                    *any_out = true;
            }
        }
    }
    return gl;
}

static void cf_filter_guard(const SirBody *b, const SirLocal *gl,
                            const Live *live, Bits *scope, Bits *active,
                            SirPt pt) {
    uint32_t l;

    if (!b || !gl || !live || pt == SIR_NONE || !scope)
        return;
    for (l = bits_next(scope, 0); l < scope->n; l = bits_next(scope, l + 1)) {
        SirLocal local;

        if (l >= b->nloans)
            continue;
        local = gl[l];
        if (local == SIR_NONE)
            continue;
        if (live_use_at(live, pt, local))
            continue;
        bits_clear(scope, l);
        if (active)
            bits_clear(active, l);
    }
}

/* ---- entry point ---- */

int conflict_run(CheckCx *cx, SirBody *b, const RegionCx *rcx,
                 const LoanFlow *lf) {
    ConflictCtx ctx;
    uint8_t *umask = NULL;
    Arena *scratch = NULL;
    Bits *scope = NULL, *active = NULL;
    Bits **init_in = NULL;
    Bits *cur_init = NULL;
    SirLocal *guard_locals = NULL;
    Live *guard_live = NULL;
    AccessList list;
    bool use_flow;
    uint32_t bi;

    if (!cx || !b)
        return 0;
    memset(&ctx, 0, sizeof ctx);
    memset(&list, 0, sizeof list);
    ctx.cx = cx;
    ctx.b = b;
    ctx.rcx = rcx;
    ctx.lf = lf;
    ctx.diags = cx->diags;
    ctx.nloans = b->nloans;
    if (b->nloans) {
        ctx.loan_rejected = (uint8_t *)base_calloc_n(b->nloans, 1,
                                                     "conflict loan flags");
        cf_build_loan_vars(&ctx);
    }
    if (!b->blocks || !b->nblocks) {
        free(ctx.loan_rejected);
        free(ctx.loan_var);
        free(ctx.seen);
        return 0;
    }
    use_flow = lf != NULL &&
               (lf->in_scope_entry != NULL || lf->active_entry != NULL) &&
               (!rcx || !rcx->body || rcx->body == b);
    umask = (uint8_t *)xcalloc(b->nblocks, 1);
    cf_unsafe_propagate(b, umask);
    scratch = arena_new();
    scope = bits_new(scratch, b->nloans);
    active = bits_new(scratch, b->nloans);
    init_in = cf_init_in(b, scratch, NULL);
    cur_init = bits_new(scratch, b->nlocals * 2u);
    ctx.write_counts = cf_write_counts(b, scratch);
    {
        bool any_guard = false;

        guard_locals = cf_guard_locals(b, &any_guard);
        if (any_guard)
            guard_live = live_compute(b);
    }
    if (b->nlocals) {
        ctx.init_origin_set = (uint8_t *)base_calloc_n(b->nlocals, 1,
                                                       "conflict init origins");
        ctx.init_origin_pos = (Pos *)base_calloc_n(b->nlocals,
                                                   sizeof *ctx.init_origin_pos,
                                                   "conflict init positions");
        ctx.init_origin_hir = (HirId *)base_calloc_n(b->nlocals,
                                                     sizeof *ctx.init_origin_hir,
                                                     "conflict init hirs");
    }

    for (bi = 0; bi < b->nblocks; bi++) {
        const SirBlockData *bd = &b->blocks[bi];
        uint8_t um = umask[bi] ? umask[bi] : 1;
        uint32_t si;

        if (init_in) {
            cf_bits_zero(cur_init);
            bits_copy(cur_init, init_in[bi]);
        }
        ctx.cur_init = cur_init;
        if (use_flow) {
            cf_init_bits(scope, lf->in_scope_entry
                                    ? &lf->in_scope_entry[bi]
                                    : NULL);
            cf_init_bits(active, lf->active_entry
                                     ? &lf->active_entry[bi]
                                     : NULL);
        } else {
            cf_init_bits(scope, NULL);
            cf_init_bits(active, NULL);
        }
        if (use_flow && guard_live)
            cf_filter_guard(b, guard_locals, guard_live, scope, active,
                            bd->first);
        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            bool in_unsafe;
            SirPt pt, next_pt;

            if (s->kind == (uint8_t)ST_UNSAFE_BEGIN ||
                s->kind == (uint8_t)ST_UNSAFE_END) {
                um = cf_apply_marker(um, s->kind);
                continue;
            }
            in_unsafe = (s->flags & (uint8_t)SF_UNSAFE) != 0 || um == 2;
            pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + si;
            next_pt = bd->first == SIR_NONE ? SIR_NONE : bd->first + si + 1;
            vec_clear(&list);
            access_stmt(b, s, in_unsafe, &list);
            ctx.cur_pt = pt;
            cf_check_accesses(&ctx, &list, pt, scope, active, use_flow);
            cf_note_stmt_write(&ctx, s);
            cf_init_transfer_stmt(b, s, cur_init);
            if (use_flow) {
                access_apply_stmt_loans(b, s, scope, active);
                cf_filter(rcx, ctx.loan_var, scope, active, next_pt);
                if (guard_live)
                    cf_filter_guard(b, guard_locals, guard_live, scope,
                                    active, next_pt);
            }
        }
        {
            const SirTerm *t = &bd->term;
            bool in_unsafe = (t->flags & (uint8_t)SF_UNSAFE) != 0 || um == 2;
            SirPt tpt = bd->first == SIR_NONE ? SIR_NONE
                                              : bd->first + bd->nstmt;

            vec_clear(&list);
            access_term(b, t, in_unsafe, &list);
            ctx.cur_pt = tpt;
            ctx.cur_term = t;
            conflict_rules_call(&ctx, t, in_unsafe);
            cf_check_accesses(&ctx, &list, tpt, scope, active, use_flow);
            ctx.cur_term = NULL;
            cf_note_term_write(&ctx, t);
        }
    }

    /* The universal-region/escape checks (e17) and the temporary-scope
     * check (e18) run as part of the conflict pass. */
    if (rcx && rcx->body == b && rcx->val && rcx->nvars > 0) {
        ctx.errs += escape_run(cx, b, rcx, lf);
        ctx.errs += temps_run(cx, b, rcx, lf);
    }

    access_list_free(&list);
    arena_free(scratch);
    free(umask);
    free(ctx.loan_rejected);
    free(ctx.loan_var);
    free(ctx.init_origin_set);
    free(ctx.init_origin_pos);
    free(ctx.init_origin_hir);
    free(guard_locals);
    free(ctx.seen);
    return ctx.errs;
}
