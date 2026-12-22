/* borrowck e20: growth/reallocation call refinement
 * (spec/language.md §11.6; spec/borrow-checker.md §10.4 "Diagnostics";
 * compiler/docs/sir.md "Conflicts", "Diagnostic classification"; plan
 * Open question 5).
 *
 * A conflict is reported as E015 instead of E001 when the conflicting access
 * belongs to a call whose qualified `unit.Type.method` name is a row of
 * `tab/growth.def`, and the conflicting loan is an element borrow of the
 * container.
 *
 * Qualified names are composed from the callee's HIR declaration: the unit
 * spelling (`std/vec`, `std/map`, or the `map_stubs/std/...` spelling used by
 * the generics test stubs), the type-head name (`Vec`), and the method name
 * (`push`). The unit spelling keeps the last `std/<name>` path component and
 * drops a trailing `.craft`, so the graph's test stubs match the same rows as
 * the library units.
 *
 * A loan is an element borrow when its place projects an index (a built-in
 * array/slice element place) or when it is a receiver/argument borrow of a
 * call that returns a borrow or slice view (a container accessor such as
 * `Vec.get_ref`, `Vec.as_slice` or `Map.get`). A plain shared borrow of the
 * whole container variable (`&v`) is not an element borrow. */

#include <stdio.h>
#include <string.h>

#include "growth.h"

#include "access.h"
#include "check/sig.h"
#include "base.h"
#include "intern.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sir/tyview.h"

/* ---- growth.def membership ---- */

static bool growth_row_matches(const char *q) {
    if (!q)
        return false;
#define GROWTH(name) if (strcmp(q, name) == 0) return true;
#include "tab/growth.def"
#undef GROWTH
    return false;
}

/* ---- qualified callee name ---- */

static const char *gr_sym(CheckCx *cx, Sym s) {
    const Interner *in = NULL;
    const char *p;

    if (!s)
        return "";
    if (cx && cx->sema)
        in = cx->sema->in;
    else if (cx && cx->s)
        in = cx->s->in;
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p || !p[0])
        p = intern_str_any(s);
    return p ? p : "";
}

/* Unit spelling of the callee's unit: `std/vec` for a toolchain or stub
 * `std/vec.craft` unit. */
static void growth_unit_name(CheckCx *cx, const HirDef *d, char *buf,
                             size_t cap) {
    const char *src = NULL;
    const char *p;
    size_t n;

    if (!buf || !cap)
        return;
    buf[0] = '\0';
    if (!d || !d->unit || !d->unit->mod)
        return;
    if (d->unit->mod->rel && d->unit->mod->rel[0])
        src = d->unit->mod->rel;
    else if (d->unit->mod->path && d->unit->mod->path[0])
        src = d->unit->mod->path;
    if (!src)
        return;
    for (p = src; (p = strstr(p, "std/")) != NULL; p++) {
        if (p == src || p[-1] == '/') {
            src = p;
            break;
        }
    }
    (void)cx;
    n = strlen(src);
    if (n > 6 && strcmp(src + n - 6, ".craft") == 0)
        n -= 6;
    if (n >= cap)
        n = cap - 1;
    memcpy(buf, src, n);
    buf[n] = '\0';
}

bool growth_call_name(CheckCx *cx, const SirBody *b, const SirTerm *call,
                      char *name, size_t cap) {
    const SirCallee *cal;
    const HirDef *d;
    const char *method = NULL, *head = NULL;
    char unit[96], q[256];

    (void)b;
    if (!call || call->kind != (uint8_t)TM_CALL)
        return false;
    cal = &call->u.call.callee;
    if (!cal->def)
        return false;
    d = cal->def;
    method = gr_sym(cx, d->name);
    if (!method || !method[0])
        return false;
    if (d->parent && d->parent->name &&
        (d->parent->kind == DK_STRUCT || d->parent->kind == DK_UNION ||
         d->parent->kind == DK_ENUM))
        head = gr_sym(cx, d->parent->name);
    else if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
             d->ast->a->kind == NK_TYPE_HEAD && d->ast->a->name)
        head = gr_sym(cx, d->ast->a->name);
    if (!head || !head[0])
        return false;
    growth_unit_name(cx, d, unit, sizeof unit);
    if (!unit[0])
        return false;
    (void)snprintf(q, sizeof q, "%s.%s.%s", unit, head, method);
    if (!growth_row_matches(q))
        return false;
    if (name && cap) {
        size_t n = strlen(q);

        if (n >= cap)
            n = cap - 1;
        memcpy(name, q, n);
        name[n] = '\0';
    }
    return true;
}

/* ---- element borrows ---- */

static bool kind_is_view(SirTyKind k) {
    return k == STK_REF || k == STK_MUT || k == STK_SLICE ||
           k == STK_SLICE_MUT || k == STK_STR || k == STK_DYN_REF ||
           k == STK_DYN_MUT;
}

/* Root local of the creating RV_REF destination for LOAN, or SIR_NONE. */
static SirLocal growth_loan_tmp(const SirBody *b, SirLoan loan) {
    uint32_t blk;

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
                 s->u.assign.dst.nproj == 0))
                return s->u.assign.dst.id;
            return SIR_NONE;
        }
    }
    return SIR_NONE;
}

/* True when an operand's place has root LOCAL. */
static bool op_roots_local(const SirOperand *op, SirLocal local) {
    if (!op || op->kind == (uint8_t)SO_CONST)
        return false;
    if (op->place.base != (uint8_t)PB_LOCAL)
        return false;
    return op->place.id == local;
}

/* True when a call returns a borrow or slice view (a container accessor). */
static bool call_returns_borrow(const SirBody *b, const SirTerm *t) {
    const SirCallee *cal = &t->u.call.callee;
    const TyView *tv = b ? b->tv : NULL;

    if (!tv || !tv->kind)
        return false;
    if (cal->sig && cal->sig->ret && kind_is_view(tv->kind(tv->cx, cal->sig->ret)))
        return true;
    if (t->u.call.dest.base == (uint8_t)PB_LOCAL &&
        t->u.call.dest.id != SIR_NONE && t->u.call.dest.id < b->nlocals &&
        (t->u.call.dest.proj == NULL || t->u.call.dest.nproj == 0)) {
        SirTy dty = b->locals[t->u.call.dest.id].ty;

        if (dty && kind_is_view(tv->kind(tv->cx, dty)))
            return true;
    }
    return false;
}

bool growth_loan_is_element(const SirBody *b, SirLoan loan) {
    const SirLoanInfo *li;
    SirLocal tmp;
    uint32_t blk, proj;

    if (!b || !b->loans || loan >= b->nloans)
        return false;
    li = &b->loans[loan];
    proj = li->place.proj ? li->place.nproj : 0;
    /* A built-in element place such as `a[i]` or `s[K]`. */
    for (uint32_t i = 0; i < proj; i++)
        if (li->place.proj[i].kind == (uint8_t)PJ_INDEX)
            return true;
    tmp = growth_loan_tmp(b, loan);
    if (tmp == SIR_NONE)
        return false;
    /* Receiver/argument borrow of an accessor returning a borrow view. */
    for (blk = 0; blk < b->nblocks; blk++) {
        const SirBlockData *bd = &b->blocks[blk];
        uint32_t si;

        for (si = 0; si < bd->nstmt; si++) {
            const SirStmt *s = &bd->stmt[si];
            uint32_t i;

            if (s->kind != (uint8_t)ST_ASSIGN)
                continue;
            if (s->u.assign.rv.kind == (uint8_t)RV_REF &&
                s->u.assign.rv.loan == loan) {
                const SirRvalue *rv = &s->u.assign.rv;

                /* A borrow whose own place is an indexed place/projection of
                 * a container is an element borrow. */
                if (rv->place.proj && rv->place.nproj > 0)
                    for (i = 0; i < rv->place.nproj; i++)
                        if (rv->place.proj[i].kind == (uint8_t)PJ_INDEX)
                            return true;
            }
        }
        if (bd->term.kind == (uint8_t)TM_CALL &&
            call_returns_borrow(b, &bd->term)) {
            const SirTerm *t = &bd->term;
            uint32_t i;

            if (op_roots_local(&t->u.call.callee.fnval, tmp))
                return true;
            for (i = 0; t->u.call.args && i < t->u.call.nargs; i++)
                if (op_roots_local(&t->u.call.args[i], tmp))
                    return true;
        }
    }
    return false;
}

bool growth_access_conflicts(const SirBody *b, const SirTerm *call,
                             const Access *act) {
    uint32_t i;

    if (!b || !call || !act || call->kind != (uint8_t)TM_CALL)
        return false;
    /* The growth call's exclusive access is its two-phase activation or an
     * exclusive borrow at the call instruction. */
    if (act->action != (uint8_t)ACC_ACTIVATE &&
        act->action != (uint8_t)ACC_BORROW_MUT &&
        act->action != (uint8_t)ACC_BORROW_RESERVED)
        return false;
    /* Activation of any two-phase loan on a receiver/argument of this call
     * counts; the conflict with an element borrow is then the growth
     * case. */
    for (i = 0; i < call->u.call.nact; i++) {
        if (call->u.call.act && call->u.call.act[i] == act->loan)
            return true;
    }
    /* A written exclusive borrow (or a reserved receiver borrow) of the
     * receiver place (`args[0]`) is also the growth access. */
    if (call->u.call.nargs > 0 && call->u.call.args) {
        const SirOperand *recv = &call->u.call.args[0];

        if (recv->place.base == act->place.base &&
            recv->place.id == act->place.id)
            return true;
    }
    (void)b;
    return false;
}
