/* borrowck e19: shared borrow-conflict diagnostic text
 * (spec/borrow-checker.md §10.4 "Diagnostics"; compiler/docs/sir.md
 * "Diagnostic classification"; plan Design "Diagnostic classification" and
 * e19).
 *
 * The conflict pass (and the growth refinement, e20) calls
 * `diag_borrow_conflict` for one matrix conflict. The diagnostic names the
 * accessed place and its root, the conflicting loan (kind, place, root),
 * gives the loan's creation line, its next use (or the last point at which
 * its region is still live), the CFG block path from the loan's creation to
 * the conflict, and the constraint explanation through `region_explain`.
 *
 * The helper is location-insensitive: it reads only the final SIR numbering,
 * the solved `RegionCx` value table and the recorded constraints, so the
 * text is deterministic and independent of solver iteration order. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "diag_borrow.h"

#include "access.h"
#include "base/codes.h"
#include "check/region.h"
#include "diag.h"
#include "intern.h"
#include "sir/bits.h"
#include "sir/sir.h"

/* ---- positions and place formatting ---- */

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

static SirBlock block_of_point(const SirBody *b, SirPt pt) {
    uint32_t blk;

    if (!b || pt == SIR_NONE)
        return SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (bd->first == SIR_NONE)
            continue;
        if (pt >= bd->first && pt <= bd->first + bd->nstmt)
            return blk;
    }
    return SIR_NONE;
}

static void place_name(const SirBody *b, const SirPlace *p, char *buf,
                       size_t cap) {
    size_t len;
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

/* ---- loan creation and borrow variable ---- */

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

static SirPt loan_create_point(const SirBody *b, SirLoan loan) {
    uint32_t blk;

    if (!b || !b->loans || loan >= b->nloans)
        return SIR_NONE;
    if (b->loans[loan].reserve != SIR_NONE)
        return b->loans[loan].reserve;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];

            if (s->kind == (uint8_t)ST_ASSIGN &&
                s->u.assign.rv.kind == (uint8_t)RV_REF &&
                s->u.assign.rv.loan == loan)
                return bd->first == SIR_NONE ? SIR_NONE : bd->first + si;
        }
    }
    return SIR_NONE;
}

/* The destination local of the loan's creating RV_REF (the borrow variable
 * that holds the loan), or SIR_NONE. */
static SirLocal loan_borrow_local(const SirBody *b, SirLoan loan) {
    uint32_t blk;

    if (!b || !b->loans || loan >= b->nloans)
        return SIR_NONE;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];

            if (s->kind != (uint8_t)ST_ASSIGN)
                continue;
            if (s->u.assign.rv.kind != (uint8_t)RV_REF ||
                s->u.assign.rv.loan != loan)
                continue;
            if (s->u.assign.dst.base == (uint8_t)PB_LOCAL &&
                s->u.assign.dst.id != SIR_NONE &&
                s->u.assign.dst.id < b->nlocals &&
                (s->u.assign.dst.proj == NULL ||
                 s->u.assign.dst.nproj == 0))
                return s->u.assign.dst.id;
            return SIR_NONE;
        }
    }
    return SIR_NONE;
}

/* ---- next-use scan ---- */

static bool place_mentions_local(const SirPlace *p, SirLocal local) {
    uint32_t i, n;

    if (!p || local == SIR_NONE)
        return false;
    if (p->base == (uint8_t)PB_LOCAL && p->id == local)
        return true;
    n = p->proj ? p->nproj : 0;
    for (i = 0; i < n; i++)
        if (p->proj[i].key == local)
            return true;
    return false;
}

static bool op_mentions_local(const SirOperand *op, SirLocal local) {
    if (!op || op->kind == (uint8_t)SO_CONST)
        return false;
    return place_mentions_local(&op->place, local);
}

static bool rv_mentions_local(const SirRvalue *rv, SirLocal local) {
    uint32_t i;

    if (!rv)
        return false;
    if (rv->kind == (uint8_t)RV_REF || rv->kind == (uint8_t)RV_LEN ||
        rv->kind == (uint8_t)RV_DISCR) {
        if (place_mentions_local(&rv->place, local))
            return true;
    }
    for (i = 0; rv->ops && i < rv->n; i++)
        if (op_mentions_local(&rv->ops[i], local))
            return true;
    return false;
}

static bool stmt_uses_local(const SirStmt *s, SirLocal local) {
    if (!s)
        return false;
    switch (s->kind) {
    case ST_ASSIGN:
        if (place_mentions_local(&s->u.assign.dst, local))
            return true;
        return rv_mentions_local(&s->u.assign.rv, local);
    case ST_DROP:
    case ST_FREE:
    case ST_CONSUME:
        return place_mentions_local(&s->u.place, local);
    default:
        return false;
    }
}

static bool term_uses_local(const SirTerm *t, SirLocal local) {
    uint32_t i;

    if (!t || t->kind != (uint8_t)TM_CALL)
        return false;
    if (op_mentions_local(&t->u.call.callee.fnval, local))
        return true;
    for (i = 0; t->u.call.args && i < t->u.call.nargs; i++)
        if (op_mentions_local(&t->u.call.args[i], local))
            return true;
    return false;
}

static bool point_uses_local(const SirBody *b, SirPt pt, SirLocal local,
                             Pos *out) {
    uint32_t blk;

    if (!b || local == SIR_NONE || pt == SIR_NONE)
        return false;
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];

        if (bd->first == SIR_NONE || pt < bd->first)
            continue;
        if (pt - bd->first < bd->nstmt) {
            const SirStmt *s = &bd->stmt[pt - bd->first];

            if (stmt_uses_local(s, local)) {
                if (out)
                    *out = s->org.pos;
                return true;
            }
            return false;
        }
        if (pt - bd->first == bd->nstmt) {
            if (term_uses_local(&bd->term, local)) {
                if (out)
                    *out = bd->term.org.pos;
                return true;
            }
            return false;
        }
    }
    return false;
}

/* Next use of LOCAL after PT, or false. */
static bool next_use_after(const SirBody *b, SirLocal local, SirPt pt,
                           Pos *out) {
    uint32_t p;

    if (!b || local == SIR_NONE)
        return false;
    for (p = pt + 1; p < b->npoints; p++) {
        Pos at;

        if (point_uses_local(b, p, local, &at)) {
            if (out)
                *out = at;
            return true;
        }
    }
    return false;
}

/* Last point after PT in which LVAR's solved region is still live. */
static bool last_live_after(const SirBody *b, const RegionCx *rcx, RVar lvar,
                            SirPt pt, Pos *out) {
    uint32_t p;
    bool found = false;
    Pos last = { 0, 0 };

    if (!b || !rcx || rcx->body != b || !rcx->val || lvar == SIR_NONE ||
        lvar >= rcx->nvars || !rcx->val[lvar].w)
        return false;
    for (p = pt + 1; p < b->npoints && p < rcx->nelem; p++) {
        Pos at;

        if (!bits_test(&rcx->val[lvar], p))
            continue;
        if (point_pos(b, p, &at)) {
            last = at;
            found = true;
        }
    }
    if (found && out)
        *out = last;
    return found;
}

/* ---- CFG path ---- */

static bool block_path(const SirBody *b, SirBlock from, SirBlock to,
                       char *buf, size_t cap) {
    SirBlock *prev = NULL, *queue = NULL, *succ = NULL;
    uint8_t *seen = NULL;
    uint32_t nb, head = 0, tail = 0, maxsucc = 1, i, npath = 0;
    SirBlock *path = NULL;

    if (!buf || !cap)
        return false;
    buf[0] = '\0';
    if (!b || !b->blocks || from >= b->nblocks || to >= b->nblocks)
        return false;
    nb = b->nblocks;
    prev = (SirBlock *)xmalloc((size_t)nb * sizeof *prev);
    queue = (SirBlock *)xmalloc((size_t)nb * sizeof *queue);
    seen = (uint8_t *)xcalloc(nb, 1);
    for (i = 0; i < nb; i++)
        prev[i] = SIR_NONE;
    for (i = 0; i < nb; i++) {
        const SirTerm *t = &b->blocks[i].term;

        if (t->kind == (uint8_t)TM_SWITCH) {
            uint32_t n = t->u.sw.ncase + 2u;

            if (n > maxsucc)
                maxsucc = n;
        }
    }
    succ = (SirBlock *)xmalloc((size_t)maxsucc * sizeof *succ);
    seen[from] = 1;
    queue[tail++] = from;
    while (head < tail && !seen[to]) {
        SirBlock cur = queue[head++];
        uint32_t ns = sir_succs(b, cur, succ), j;

        for (j = 0; j < ns && j < maxsucc; j++) {
            SirBlock s = succ[j];

            if (s == SIR_NONE || s >= nb || seen[s])
                continue;
            seen[s] = 1;
            prev[s] = cur;
            queue[tail++] = s;
            if (s == to)
                break;
        }
    }
    if (!seen[to]) {
        free(prev);
        free(queue);
        free(seen);
        free(succ);
        return false;
    }
    path = (SirBlock *)xmalloc((size_t)nb * sizeof *path);
    for (i = to; i != SIR_NONE;) {
        path[npath++] = i;
        if (i == from)
            break;
        i = prev[i];
    }
    {
        size_t len = 0;

        for (i = npath; i > 0 && len + 1 < cap; i--) {
            int k = snprintf(buf + len, cap - len, "%sB%u",
                             len ? " -> " : "", (unsigned)path[i - 1u]);

            if (k < 0)
                break;
            len += (size_t)k;
        }
    }
    free(path);
    free(prev);
    free(queue);
    free(seen);
    free(succ);
    return true;
}

/* ---- main diagnostic ---- */

static const char *kind_words(const BorrowDiag *d) {
    if (d->mut_eff)
        return "mutable";
    if (d->loan_two_phase)
        return "reserved mutable";
    return "shared";
}

static const char *verb_fmt(uint8_t action) {
    switch (action) {
    case ACC_READ:
        return "cannot read `%s` while a %s loan of `%s` is live";
    case ACC_WRITE:
        return "cannot write `%s` while a %s loan of `%s` is live";
    case ACC_MOVE:
        return "cannot move `%s` while a %s loan of `%s` is live";
    case ACC_FREE:
        return "cannot free `%s` while a %s loan of `%s` is live";
    case ACC_DROP:
        return "cannot drop `%s` while a %s loan of `%s` is live";
    case ACC_BORROW_SHARED:
        return "cannot borrow `%s` as shared while a %s loan of `%s` is live";
    case ACC_BORROW_MUT:
        return "cannot borrow `%s` as exclusive while a %s loan of `%s` is live";
    case ACC_BORROW_RESERVED:
        return "cannot reserve an exclusive borrow of `%s` while a %s loan of `%s` is live";
    case ACC_ACTIVATE:
        return "cannot activate the exclusive borrow of `%s` while a %s loan of `%s` is live";
    default:
        return "cannot access `%s` while a %s loan of `%s` is live";
    }
}

DiagId diag_borrow_conflict(const BorrowDiag *d) {
    const SirBody *b;
    const SirLoanInfo *li;
    char pbuf[256], lbuf[256], prbuf[256], lrbuf[256];
    char base[1120], msg[4096], path[512];
    const char *kind;
    SirPlace rp, rl;
    Pos lpos;
    DiagId id;

    if (!d || !d->cx || !d->cx->diags || !d->b || !d->accessed)
        return DIAG_NONE;
    b = d->b;
    li = (b->loans && d->loan < b->nloans) ? &b->loans[d->loan] : NULL;
    if (!li)
        return DIAG_NONE;
    place_name(b, d->accessed, pbuf, sizeof pbuf);
    place_name(b, &li->place, lbuf, sizeof lbuf);
    rp = *d->accessed;
    rp.proj = NULL;
    rp.nproj = 0;
    rl = li->place;
    rl.proj = NULL;
    rl.nproj = 0;
    place_name(b, &rp, prbuf, sizeof prbuf);
    place_name(b, &rl, lrbuf, sizeof lrbuf);
    kind = kind_words(d);
    (void)snprintf(base, sizeof base, verb_fmt(d->action), pbuf, kind, lbuf);
    if (d->code == E_015 && d->growth_name && d->growth_name[0])
        (void)snprintf(msg, sizeof msg,
                       "%s (root place `%s`, loan root `%s`; element borrow held across growth call `%s`)",
                       base, prbuf, lrbuf, d->growth_name);
    else
        (void)snprintf(msg, sizeof msg,
                       "%s (root place `%s`, loan root `%s`)", base, prbuf,
                       lrbuf);
    id = diag_add(d->cx->diags, SEV_ERROR, d->code, d->at, "%s", msg);
    if (id == DIAG_NONE)
        return id;

    /* Creation and activation lines. */
    lpos = loan_create_pos(b, d->loan);
    if (d->loan_two_phase && li->reserve != SIR_NONE &&
        li->activate == SIR_NONE)
        diag_note(d->cx->diags, id, lpos,
                  "the exclusive borrow of `%s` is reserved here", lbuf);
    else
        diag_note(d->cx->diags, id, lpos,
                  "the conflicting %s loan of `%s` is created here", kind,
                  lbuf);
    if (d->loan_two_phase && li->activate != SIR_NONE) {
        Pos apos;

        if (point_pos(b, li->activate, &apos))
            diag_note(d->cx->diags, id, apos,
                      "the exclusive borrow of `%s` is activated here", lbuf);
    }

    /* Next use (or last live point) of the conflicting loan. */
    {
        SirLocal bl = loan_borrow_local(b, d->loan);
        Pos upos;

        if (next_use_after(b, bl, d->pt, &upos))
            diag_note(d->cx->diags, id, upos,
                      "the conflicting borrow of `%s` is used again here",
                      lbuf);
        else if (last_live_after(b, d->rcx, d->loan_var, d->pt, &upos))
            diag_note(d->cx->diags, id, upos,
                      "the conflicting borrow of `%s` is still live here",
                      lbuf);
    }

    /* CFG path from the loan's creation to the conflict point. */
    if (d->pt != SIR_NONE) {
        SirPt cpt = loan_create_point(b, d->loan);
        SirBlock from = block_of_point(b, cpt);
        SirBlock to = block_of_point(b, d->pt);

        if (from != SIR_NONE && to != SIR_NONE &&
            block_path(b, from, to, path, sizeof path) && path[0])
            diag_note(d->cx->diags, id, d->at,
                      "the conflicting loan reaches this point along the CFG path %s",
                      path);
    }

    /* Constraint chain explanation. */
    if (d->rcx && d->rcx->body == b && d->rcx->val &&
        d->loan_var != SIR_NONE && d->pt != SIR_NONE)
        region_explain(d->rcx, d->loan_var, (uint32_t)d->pt, id,
                       d->cx->diags);
    return id;
}
