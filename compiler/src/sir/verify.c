/*
 * Structural verification for SIR bodies (see docs/sir.md).
 *
 * Checks the body, CFG, terminators, statements, places, operands, locals,
 * drops and loans for structural validity.  It does not check state-dependent
 * properties (ownership, liveness of loans, drops after elaboration): the
 * raw SIR produced by the builder is accepted here too.  Every problem is
 * printed on ERR (when non-NULL); the return value is 0 when the body and all
 * of its closure bodies are valid, 1 otherwise.
 */

#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#include "vec.h"
#include "intrin.h"
#include "sir.h"

typedef struct {
    FILE *err;
    int nerr;
    VEC(const SirBody *) todo;
} Verifier;

typedef struct {
    Verifier *v;
    const SirBody *b;
    uint8_t *loan_def;
    uint8_t *loan_act;
} BodyCheck;

static void vmsg(Verifier *v, const char *fmt, ...) {
    va_list ap;

    v->nerr++;
    if (!v->err)
        return;
    fputs("sir_verify: ", v->err);
    va_start(ap, fmt);
    vfprintf(v->err, fmt, ap);
    va_end(ap);
    fputc('\n', v->err);
}

static bool place_is_absent(const SirPlace *p) {
    return p->base == PB_LOCAL && p->id == SIR_NONE && p->nproj == 0;
}

static void check_place(Verifier *v, const SirBody *b, const SirPlace *p,
                        const char *where, bool allow_absent) {
    uint32_t i;

    if (allow_absent && place_is_absent(p))
        return;
    if (p->base == PB_LOCAL) {
        if (p->id >= b->nlocals)
            vmsg(v, "%s: local _%u out of range (%u locals)", where, p->id, b->nlocals);
    } else if (p->base == PB_GLOBAL) {
        if (p->id >= b->nglobals)
            vmsg(v, "%s: global g%u out of range (%u globals)", where, p->id, b->nglobals);
    } else {
        vmsg(v, "%s: invalid place base %u", where, (unsigned)p->base);
    }
    if (p->nproj && !p->proj) {
        vmsg(v, "%s: place has %u projections but no projection array", where, p->nproj);
        return;
    }
    for (i = 0; i < p->nproj; i++) {
        const SirProj *pr = &p->proj[i];

        if (pr->kind > PJ_DOWNCAST) {
            vmsg(v, "%s: projection %u has invalid kind %u", where, i, (unsigned)pr->kind);
            continue;
        }
        if (pr->kind == PJ_INDEX && pr->key != SIR_NONE && pr->key >= b->nlocals)
            vmsg(v, "%s: projection %u index local _%u out of range (%u locals)",
                 where, i, pr->key, b->nlocals);
    }
}

static void check_operand(BodyCheck *c, const SirOperand *o, const char *where,
                          bool allow_absent) {
    Verifier *v = c->v;

    if (allow_absent && (!o->ty || place_is_absent(&o->place)))
        return;
    if (o->kind > SO_CONST) {
        vmsg(v, "%s: invalid operand kind %u", where, (unsigned)o->kind);
        return;
    }
    if (o->flags & (uint8_t)~(SOF_DESTRUCT | SOF_REBORROW))
        vmsg(v, "%s: invalid operand flags 0x%x", where, (unsigned)o->flags);
    if (o->kind == SO_CONST) {
        if (o->flags)
            vmsg(v, "%s: constant operand carries flags 0x%x", where, (unsigned)o->flags);
        if (!o->ty)
            vmsg(v, "%s: constant operand has no type", where);
        return;
    }
    if (o->flags && o->kind != SO_MOVE)
        vmsg(v, "%s: operand flags 0x%x require a move operand", where, (unsigned)o->flags);
    if (!o->ty)
        vmsg(v, "%s: %s operand has no type", where,
             o->kind == SO_COPY ? "copy" : "move");
    check_place(v, c->b, &o->place, where, false);
}

static const SirOperand *check_ops(BodyCheck *c, const SirRvalue *rv,
                                   uint32_t need, const char *where) {
    Verifier *v = c->v;

    if (rv->n != need) {
        vmsg(v, "%s: rvalue kind %u needs %u operand%s, has %u", where,
             (unsigned)rv->kind, need, need == 1 ? "" : "s", rv->n);
        return NULL;
    }
    if (need && !rv->ops) {
        vmsg(v, "%s: rvalue has %u operands but no operand array", where, rv->n);
        return NULL;
    }
    return rv->ops;
}

static void check_loan_ref(BodyCheck *c, SirLoan loan, const char *where,
                           bool definition, bool activation) {
    Verifier *v = c->v;

    if (loan >= c->b->nloans) {
        vmsg(v, "%s: loan l%u out of range (%u loans)", where, loan, c->b->nloans);
        return;
    }
    if (definition && c->loan_def) {
        if (c->loan_def[loan])
            vmsg(v, "%s: loan l%u defined more than once", where, loan);
        else
            c->loan_def[loan] = 1;
    }
    if (activation && c->loan_act) {
        if (c->loan_act[loan])
            vmsg(v, "%s: loan l%u activated more than once", where, loan);
        else
            c->loan_act[loan] = 1;
        if (c->b->loans) {
            const SirLoanInfo *li = &c->b->loans[loan];

            if (!li->two_phase && li->kind != SB_MUT_2PHASE)
                vmsg(v, "%s: activated loan l%u is not two-phase", where, loan);
        }
    }
}

static void check_rvalue(BodyCheck *c, const SirRvalue *rv, const char *where) {
    Verifier *v = c->v;
    const SirOperand *ops;
    uint32_t i;

    if (rv->kind > RV_CLOSURE) {
        vmsg(v, "%s: invalid rvalue kind %u", where, (unsigned)rv->kind);
        return;
    }
    if (!rv->ty)
        vmsg(v, "%s: rvalue kind %u has no type", where, (unsigned)rv->kind);

    switch (rv->kind) {
    case RV_USE:
        ops = check_ops(c, rv, 1, where);
        if (ops)
            check_operand(c, &ops[0], where, false);
        break;
    case RV_REF:
        if (rv->sub > SB_MUT_2PHASE)
            vmsg(v, "%s: invalid borrow kind %u", where, (unsigned)rv->sub);
        check_place(v, c->b, &rv->place, where, false);
        check_loan_ref(c, rv->loan, where, true, false);
        break;
    case RV_UNARY:
        ops = check_ops(c, rv, 1, where);
        if (ops)
            check_operand(c, &ops[0], where, false);
        break;
    case RV_BINARY:
        ops = check_ops(c, rv, 2, where);
        if (ops) {
            check_operand(c, &ops[0], where, false);
            check_operand(c, &ops[1], where, false);
        }
        break;
    case RV_CAST:
        if (rv->sub > SCK_OTHER)
            vmsg(v, "%s: invalid cast kind %u", where, (unsigned)rv->sub);
        ops = check_ops(c, rv, 1, where);
        if (ops)
            check_operand(c, &ops[0], where, false);
        break;
    case RV_AGG:
        if (rv->sub > SAG_VARIANT)
            vmsg(v, "%s: invalid aggregate kind %u", where, (unsigned)rv->sub);
        if (rv->n && !rv->ops) {
            vmsg(v, "%s: aggregate has %u operands but no operand array", where, rv->n);
            break;
        }
        for (i = 0; i < rv->n; i++)
            check_operand(c, &rv->ops[i], where, false);
        break;
    case RV_BOX:
        if (rv->traced > 1)
            vmsg(v, "%s: invalid box traced flag %u", where, (unsigned)rv->traced);
        ops = check_ops(c, rv, 1, where);
        if (ops)
            check_operand(c, &ops[0], where, false);
        break;
    case RV_LEN:
        check_place(v, c->b, &rv->place, where, false);
        break;
    case RV_DISCR:
        check_place(v, c->b, &rv->place, where, false);
        break;
    case RV_CLOSURE:
        if (rv->closure >= c->b->nclosures)
            vmsg(v, "%s: closure c%u out of range (%u closures)", where,
                 rv->closure, c->b->nclosures);
        else if (c->b->closures && !c->b->closures[rv->closure])
            vmsg(v, "%s: closure c%u has a null body", where, rv->closure);
        if (rv->n && !rv->ops) {
            vmsg(v, "%s: closure has %u operands but no operand array", where, rv->n);
            break;
        }
        for (i = 0; i < rv->n; i++)
            check_operand(c, &rv->ops[i], where, false);
        break;
    default:
        break;
    }
}

static bool callee_ok(const SirCallee *cal) {
    if (cal->kind > CL_INTRINSIC)
        return false;
    if (cal->kind == CL_INTRINSIC && cal->intrinsic >= (uint16_t)IN_COUNT)
        return false;
    return true;
}

static bool callee_diverges(const SirCallee *cal) {
    if (cal->kind == CL_INTRINSIC && cal->intrinsic < (uint16_t)IN_COUNT &&
        (intrin_flags((IntrinId)cal->intrinsic) & IF_DIVERGES))
        return true;
    return cal->diverges != 0;
}

static void check_callee(BodyCheck *c, const SirCallee *cal, const char *where) {
    Verifier *v = c->v;

    if (cal->kind > CL_INTRINSIC) {
        vmsg(v, "%s: invalid callee kind %u", where, (unsigned)cal->kind);
        return;
    }
    if (cal->is_unsafe > 1)
        vmsg(v, "%s: invalid callee unsafe flag %u", where, (unsigned)cal->is_unsafe);
    if (cal->diverges > 1)
        vmsg(v, "%s: invalid callee diverges flag %u", where, (unsigned)cal->diverges);
    if (cal->kind == CL_INDIRECT)
        check_operand(c, &cal->fnval, where, false);
    if (cal->kind == CL_INTRINSIC && cal->intrinsic >= (uint16_t)IN_COUNT)
        vmsg(v, "%s: intrinsic id %u out of range", where, (unsigned)cal->intrinsic);
}

static void check_term(BodyCheck *c, const SirTerm *t, const char *where) {
    Verifier *v = c->v;
    const SirBody *b = c->b;
    uint32_t i;

    if (t->kind > TM_TRAP) {
        vmsg(v, "%s: invalid terminator kind %u", where, (unsigned)t->kind);
        return;
    }
    if (t->flags & (uint8_t)~SF_UNSAFE)
        vmsg(v, "%s: invalid terminator flags 0x%x", where, (unsigned)t->flags);

    switch (t->kind) {
    case TM_GOTO:
        if (t->u.go >= b->nblocks)
            vmsg(v, "%s: goto target B%u out of range (%u blocks)", where,
                 t->u.go, b->nblocks);
        break;
    case TM_SWITCH:
        check_operand(c, &t->u.sw.discr, where, false);
        if (t->u.sw.origin_kind > SW_OTHER)
            vmsg(v, "%s: invalid switch origin kind %u", where,
                 (unsigned)t->u.sw.origin_kind);
        if (t->u.sw.ncase && !t->u.sw.cases) {
            vmsg(v, "%s: switch has %u cases but no case array", where, t->u.sw.ncase);
            break;
        }
        for (i = 0; i < t->u.sw.ncase; i++) {
            if (t->u.sw.cases[i].target >= b->nblocks)
                vmsg(v, "%s: switch case %u target B%u out of range (%u blocks)",
                     where, i, t->u.sw.cases[i].target, b->nblocks);
        }
        if (t->u.sw.otherwise >= b->nblocks)
            vmsg(v, "%s: switch otherwise target B%u out of range (%u blocks)",
                 where, t->u.sw.otherwise, b->nblocks);
        break;
    case TM_CALL: {
        const SirTerm *ct = t;
        bool ok = callee_ok(&ct->u.call.callee);
        bool diverging;

        check_callee(c, &ct->u.call.callee, where);
        if (ct->u.call.nargs && !ct->u.call.args)
            vmsg(v, "%s: call has %u arguments but no argument array", where,
                 ct->u.call.nargs);
        else
            for (i = 0; i < ct->u.call.nargs; i++)
                check_operand(c, &ct->u.call.args[i], where, false);
        check_place(v, b, &ct->u.call.dest, where, true);
        if (ct->u.call.nact && !ct->u.call.act) {
            vmsg(v, "%s: call has %u activations but no activation array", where,
                 ct->u.call.nact);
        } else {
            for (i = 0; i < ct->u.call.nact; i++)
                check_loan_ref(c, ct->u.call.act[i], where, false, true);
        }
        diverging = ok && callee_diverges(&ct->u.call.callee);
        if (ok) {
            if (diverging && ct->u.call.target != SIR_NONE)
                vmsg(v, "%s: diverging call has successor B%u", where,
                     ct->u.call.target);
            if (!diverging && ct->u.call.target == SIR_NONE)
                vmsg(v, "%s: non-diverging call has no target", where);
        }
        if (ct->u.call.target != SIR_NONE && ct->u.call.target >= b->nblocks)
            vmsg(v, "%s: call target B%u out of range (%u blocks)", where,
                 ct->u.call.target, b->nblocks);
        break;
    }
    case TM_RETURN:
        break;
    case TM_TRAP:
        check_operand(c, &t->u.trap.msg, where, true);
        break;
    default:
        break;
    }
}

static void check_stmt(BodyCheck *c, const SirStmt *s, const char *where) {
    Verifier *v = c->v;
    const SirBody *b = c->b;

    if (s->kind > ST_UNSAFE_END) {
        vmsg(v, "%s: invalid statement kind %u", where, (unsigned)s->kind);
        return;
    }
    if (s->flags & (uint8_t)~SF_UNSAFE)
        vmsg(v, "%s: invalid statement flags 0x%x", where, (unsigned)s->flags);

    switch (s->kind) {
    case ST_ASSIGN:
        check_place(v, b, &s->u.assign.dst, where, false);
        check_rvalue(c, &s->u.assign.rv, where);
        break;
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        if (s->u.local >= b->nlocals)
            vmsg(v, "%s: storage local _%u out of range (%u locals)", where,
                 s->u.local, b->nlocals);
        break;
    case ST_DROP:
        if (s->u.drop.dk > DROP_UNBOUND)
            vmsg(v, "%s: invalid drop kind %u", where, (unsigned)s->u.drop.dk);
        /* ST_DROP names the place whose value is released: a whole local for
           scope/temp/inserted drops, and a field/element/deref place for
           overwrite assignment (Q43, docs/sir.md D4) and unbound parts of a
           by-value destructure (Q124, DROP_UNBOUND). */
        check_place(v, b, &s->u.drop.place, where, false);
        break;
    case ST_FREE:
    case ST_CONSUME:
        check_place(v, b, &s->u.place, where, false);
        break;
    case ST_DEFER_ARM:
        break;
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
        break;
    default:
        break;
    }
}

/* ---- StorageLive / StorageDead nesting over the CFG ---- */

static void storage_step(Verifier *v, const SirBody *b, uint32_t bi, uint8_t *live) {
    const SirBlockData *blk = &b->blocks[bi];
    uint32_t si;

    for (si = 0; si < blk->nstmt; si++) {
        const SirStmt *s = &blk->stmt[si];
        uint32_t l;

        if (s->kind != ST_STORAGE_LIVE && s->kind != ST_STORAGE_DEAD)
            continue;
        l = s->u.local;
        if (l >= b->nlocals)
            continue;                    /* already reported by the shape pass */
        if (s->kind == ST_STORAGE_LIVE) {
            if (live[l])
                vmsg(v, "B%u P%u: storage-live of already live local _%u",
                     bi, blk->first + si, l);
            live[l] = 1;
        } else {
            if (!live[l])
                vmsg(v, "B%u P%u: storage-dead of local _%u that is not live",
                     bi, blk->first + si, l);
            live[l] = 0;
        }
    }
}

static void visit_succ(Verifier *v, const SirBody *b, uint8_t *entry,
                       uint8_t *has, uint8_t *queued, SirBlock *queue,
                       uint32_t *qtail, SirBlock from, SirBlock to,
                       const uint8_t *out) {
    uint32_t n = b->nlocals;

    if (to >= b->nblocks)
        return;                          /* already reported by the shape pass */
    if (!has[to]) {
        if (n)
            memcpy(entry + (size_t)to * n, out, n);
        has[to] = 1;
        if (!queued[to]) {
            queued[to] = 1;
            if (*qtail < b->nblocks)
                queue[(*qtail)++] = to;
        }
        return;
    }
    if (n && memcmp(entry + (size_t)to * n, out, n) != 0)
        vmsg(v, "B%u -> B%u: inconsistent storage state at block entry", from, to);
}

static void check_storage(Verifier *v, const SirBody *b) {
    uint32_t nblk = b->nblocks, nloc = b->nlocals;
    uint32_t bi, head, tail = 0;
    uint8_t *entry, *out, *has, *queued;
    SirBlock *queue;

    if (!b->blocks || nblk == 0 || nloc == 0)
        return;
    entry = base_calloc_n((size_t)nblk, nloc, "sir_verify");
    out = base_calloc_n(nloc, 1, "sir_verify");
    has = base_calloc_n(nblk, 1, "sir_verify");
    queued = base_calloc_n(nblk, 1, "sir_verify");
    queue = base_calloc_n(nblk, sizeof *queue, "sir_verify");

    if (b->entry < nblk) {
        has[b->entry] = 1;
        queued[b->entry] = 1;
        queue[tail++] = b->entry;
    }
    head = 0;
    while (head < tail) {
        const SirBlockData *blk;
        uint32_t succ;

        bi = queue[head++];
        blk = &b->blocks[bi];
        memcpy(out, entry + (size_t)bi * nloc, nloc);
        storage_step(v, b, bi, out);
        switch (blk->term.kind) {
        case TM_GOTO:
            visit_succ(v, b, entry, has, queued, queue, &tail, bi,
                       blk->term.u.go, out);
            break;
        case TM_SWITCH:
            if (blk->term.u.sw.cases) {
                for (succ = 0; succ < blk->term.u.sw.ncase; succ++)
                    visit_succ(v, b, entry, has, queued, queue, &tail, bi,
                               blk->term.u.sw.cases[succ].target, out);
            }
            visit_succ(v, b, entry, has, queued, queue, &tail, bi,
                       blk->term.u.sw.otherwise, out);
            break;
        case TM_CALL:
            if (blk->term.u.call.target != SIR_NONE)
                visit_succ(v, b, entry, has, queued, queue, &tail, bi,
                           blk->term.u.call.target, out);
            break;
        default:
            break;
        }
    }
    /* Unreachable blocks have no entry state; their shape is still checked. */
    free(queue);
    free(queued);
    free(has);
    free(out);
    free(entry);
}

/* ---- Body and closure checks ---- */

static void verify_body(Verifier *v, const SirBody *b) {
    BodyCheck c;
    uint32_t i;
    uint64_t expected = 0;
    bool points_ok;

    if (!b) {
        vmsg(v, "null body");
        return;
    }
    if (b->flags & ~(uint32_t)(BODY_UNSAFE_FN | BODY_DIVERGES | BODY_GENERIC | BODY_CLOSURE))
        vmsg(v, "body has invalid flags 0x%x", b->flags);
    if (b->nlocals && !b->locals)
        vmsg(v, "body has %u locals but no local array", b->nlocals);
    if (b->nargs > b->nlocals)
        vmsg(v, "body has %u arguments but only %u locals", b->nargs, b->nlocals);
    if (b->locals) {
        const uint32_t lfall = LF_ARG | LF_RET | LF_VAR | LF_TEMP | LF_OWNER |
                               LF_NEEDS_DROP | LF_COPY | LF_EXCL_VIEW |
                               LF_GC_CARRYING | LF_UPVAR;

        for (i = 0; i < b->nlocals; i++) {
            if (b->locals[i].flags & (uint16_t)~lfall)
                vmsg(v, "local _%u has invalid flags 0x%x", i,
                     (unsigned)b->locals[i].flags);
        }
    }
    if (b->nglobals && !b->globals)
        vmsg(v, "body has %u globals but no global array", b->nglobals);
    if (b->globals) {
        for (i = 0; i < b->nglobals; i++) {
            if (b->globals[i].is_var > 1)
                vmsg(v, "global g%u has invalid var flag %u", i,
                     (unsigned)b->globals[i].is_var);
        }
    }
    if (b->nblocks == 0)
        vmsg(v, "body has no blocks");
    if (b->nblocks && !b->blocks)
        vmsg(v, "body has %u blocks but no block array", b->nblocks);
    if (b->entry >= b->nblocks)
        vmsg(v, "entry block B%u out of range (%u blocks)", b->entry, b->nblocks);
    if (b->nloans && !b->loans)
        vmsg(v, "body has %u loans but no loan array", b->nloans);
    if (b->nclosures && !b->closures)
        vmsg(v, "body has %u closures but no closure array", b->nclosures);
    if (b->ndefers && !b->defers)
        vmsg(v, "body has %u defers but no defer array", b->ndefers);

    c.v = v;
    c.b = b;
    c.loan_def = b->nloans ? base_calloc_n(b->nloans, 1, "sir_verify") : NULL;
    c.loan_act = b->nloans ? base_calloc_n(b->nloans, 1, "sir_verify") : NULL;

    if (b->loans) {
        for (i = 0; i < b->nloans; i++) {
            const SirLoanInfo *li = &b->loans[i];
            char where[64];

            snprintf(where, sizeof where, "loan l%u", i);
            if (li->kind > SB_MUT_2PHASE)
                vmsg(v, "%s: invalid loan kind %u", where, (unsigned)li->kind);
            if (li->flavor > LV_TEMP_BORROW)
                vmsg(v, "%s: invalid loan flavor %u", where, (unsigned)li->flavor);
            if (li->two_phase > 1)
                vmsg(v, "%s: invalid loan two_phase flag %u", where,
                     (unsigned)li->two_phase);
            check_place(v, b, &li->place, where, false);
            if (li->reserve != SIR_NONE && li->reserve >= b->npoints)
                vmsg(v, "%s: reserve point P%u out of range (%u points)", where,
                     li->reserve, b->npoints);
            if (li->activate != SIR_NONE && li->activate >= b->npoints)
                vmsg(v, "%s: activate point P%u out of range (%u points)", where,
                     li->activate, b->npoints);
        }
    }

    points_ok = b->blocks != NULL && b->nblocks > 0;
    if (b->blocks) {
        for (i = 0; i < b->nblocks; i++) {
            const SirBlockData *blk = &b->blocks[i];
            char where[64];
            uint32_t si;

            if (blk->flags & (uint8_t)~(BF_LOOP_HEADER | BF_INSERTED))
                vmsg(v, "B%u: invalid block flags 0x%x", i, (unsigned)blk->flags);
            if (blk->nstmt && !blk->stmt)
                vmsg(v, "B%u: block has %u statements but no statement array", i,
                     blk->nstmt);
            if (blk->stmt) {
                for (si = 0; si < blk->nstmt; si++) {
                    snprintf(where, sizeof where, "B%u S%u", i, si);
                    check_stmt(&c, &blk->stmt[si], where);
                }
            }
            snprintf(where, sizeof where, "B%u terminator", i);
            check_term(&c, &blk->term, where);

            if (points_ok) {
                if ((uint64_t)blk->first != expected || expected > UINT32_MAX)
                    vmsg(v, "B%u: first point P%u, expected P%llu", i, blk->first,
                         (unsigned long long)expected);
                expected += (uint64_t)blk->nstmt + 1;
            }
        }
    }
    if (points_ok) {
        if (expected > UINT32_MAX || (uint64_t)b->npoints != expected)
            vmsg(v, "body has %u points, expected %llu", b->npoints,
                 (unsigned long long)expected);
    }
    if (b->loans && c.loan_def) {
        for (i = 0; i < b->nloans; i++) {
            if (!c.loan_def[i])
                vmsg(v, "loan l%u is never defined by a borrow", i);
        }
    }

    check_storage(v, b);

    if (c.loan_def)
        free(c.loan_def);
    if (c.loan_act)
        free(c.loan_act);

    if (b->closures) {
        for (i = 0; i < b->nclosures; i++) {
            const SirBody *child = b->closures[i];
            uint32_t k;
            bool seen = false;

            if (!child) {
                vmsg(v, "closure c%u has a null body", i);
                continue;
            }
            for (k = 0; k < v->todo.n; k++) {
                if (v->todo.v[k] == child) {
                    seen = true;
                    break;
                }
            }
            if (!seen)
                vec_push(&v->todo, child);
        }
    }
}

int sir_verify(const SirBody *body, FILE *err) {
    Verifier v;
    uint32_t i;

    memset(&v, 0, sizeof v);
    v.err = err;
    if (!body) {
        vmsg(&v, "null body");
        return 1;
    }
    vec_push(&v.todo, body);
    for (i = 0; i < v.todo.n; i++)
        verify_body(&v, v.todo.v[i]);
    vec_free(&v.todo);
    return v.nerr ? 1 : 0;
}
