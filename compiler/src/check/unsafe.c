/* M5d d14: the unsafe-boundary pass (spec/language.md §12.2-§12.4,
 * §6.4; spec/borrow-checker.md §10.9; spec/errors.md §5; Q202/Q204,
 * Requirement 33; compiler/docs/sir.md "Unsafe boundary").
 *
 * `unsafe_run` scans the final SIR of one body and reports:
 *
 *   E400  an unsafe operation outside an `unsafe` block: a raw-pointer
 *         dereference (also raw-pointer indexing, which lowers to one), raw
 *         pointer arithmetic, an ordered raw-pointer comparison, a cast
 *         from a raw pointer to a borrow/owner (SCK_RAW_TO_BORROW) or a
 *         reinterpreting pointer cast, a read of an untagged union field,
 *         an intrinsic with IF_UNSAFE (volatile_*, get_unchecked[_mut],
 *         IN_VEC_LOAD/STORE_UNCHECKED, asm, setjmp, longjmp), a call of an
 *         `unsafe` or foreign function, or a call of a `target_features`
 *         function whose required features neither the selected target nor
 *         the caller guarantees;
 *   E401  a read, write or borrow of a top-level `var` global outside
 *         `unsafe`;
 *   E407  delegated to unsafe_setjmp.c (`setjmp` positions and the
 *         owner/`defer` rule).
 *
 * The operation classes and their codes/messages are rows of
 * `tab/unsafe_ops.def`.  The body of an `unsafe fn` is not an unsafe region
 * (§12.2): only `ST_UNSAFE_BEGIN`/`END` markers and the builder's SF_UNSAFE
 * node flags put a point inside one.  The pass walks the CFG with a
 * two-state (outside/inside) block-entry lattice so marker-only hand-built
 * SIR behaves like builder SIR, and ORs each node's own SF_UNSAFE bit.
 *
 * `target_features(...)` is an item attribute on a function declaration
 * (Q204, HirDef.attrs).  Its call requires `unsafe` unless the target's
 * feature list (Sema.opts.tcfg->features) contains every named feature or
 * the caller itself declares a superset. */

#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "unsafe_setjmp.h"

#include "base/codes.h"
#include "intern.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "sir/intrin.h"
#include "sir/tyview.h"
#include "syntax/ast.h"

/* ---- operation classes (tab/unsafe_ops.def) ---- */

typedef enum {
#define UNSAFE_OP(id, code, title, detail) id,
#include "tab/unsafe_ops.def"
#undef UNSAFE_OP
    UO_COUNT
} UnsafeClass;

typedef struct {
    unsigned code;
    const char *title;
    const char *detail;
} UoInfo;

static const UoInfo uo_info[UO_COUNT] = {
#define UNSAFE_OP(id, code, title, detail) { code, title, detail },
#include "tab/unsafe_ops.def"
#undef UNSAFE_OP
};

/* ---- diagnostic context and dedup ---- */

typedef struct UDiagKey {
    unsigned code;
    FileId file;
    uint32_t off;
    uint16_t cls;
} UDiagKey;

typedef struct UCtx {
    CheckCx *cx;
    const SirBody *b;
    UDiagKey *seen;
    size_t nseen, capseen;
    int errs;
} UCtx;

static void u_seen_add(UCtx *uc, unsigned code, Pos pos, uint16_t cls) {
    if (!uc)
        return;
    if (uc->nseen == uc->capseen) {
        size_t cap = uc->capseen ? uc->capseen * 2 : 16;

        uc->seen = (UDiagKey *)base_realloc_n(uc->seen, cap, sizeof *uc->seen,
                                              "unsafe diagnostics");
        uc->capseen = cap;
    }
    uc->seen[uc->nseen].code = code;
    uc->seen[uc->nseen].file = pos.file;
    uc->seen[uc->nseen].off = pos.off;
    uc->seen[uc->nseen].cls = cls;
    uc->nseen++;
}

static bool u_emit(UCtx *uc, uint16_t cls, Pos pos) {
    size_t i;
    unsigned code;

    if (!uc || !uc->cx || !uc->cx->diags || cls >= UO_COUNT)
        return false;
    code = uo_info[cls].code;
    for (i = 0; i < uc->nseen; i++) {
        const UDiagKey *k = &uc->seen[i];

        if (k->code == code && k->file == pos.file && k->off == pos.off &&
            k->cls == cls)
            return false;
    }
    u_seen_add(uc, code, pos, cls);
    diag_add(uc->cx->diags, SEV_ERROR, code, pos,
             "%s requires `unsafe`", uo_info[cls].detail);
    uc->errs++;
    return true;
}

static Pos u_pos(const SirOrigin *org, const SirBody *b) {
    if (org && (org->pos.file != 0 || org->pos.off != 0))
        return org->pos;
    return b ? b->pos : (Pos){ 0, 0 };
}

static SirTyKind u_kind(const UCtx *uc, SirTy ty) {
    const TyView *tv;

    if (!uc || !uc->b || !ty)
        return STK_VOID;
    tv = uc->b->tv;
    if (!tv || !tv->kind)
        return STK_VOID;
    return tv->kind(tv->cx, ty);
}

/* ---- symbol and target-feature helpers ---- */

static const char *u_sym_text(const CheckCx *cx, Sym s) {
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

static bool u_feature_in_target(const TargetCfg *cfg, const char *name) {
    uint32_t i;

    if (!cfg || !cfg->features || !name || !name[0])
        return false;
    for (i = 0; i < cfg->nfeatures; i++)
        if (cfg->features[i] && strcmp(cfg->features[i], name) == 0)
            return true;
    return false;
}

static bool u_attrs_have(const CheckCx *cx, const HirAttrs *attrs,
                         const char *name) {
    uint32_t i;

    if (!attrs || !attrs->features || !name || !name[0])
        return false;
    for (i = 0; i < attrs->nfeatures; i++)
        if (strcmp(u_sym_text(cx, attrs->features[i]), name) == 0)
            return true;
    return false;
}

/* Every feature named by ATTRS is guaranteed by CFG?  On failure *MISSING is
 * the first feature the target lacks. */
static bool u_attrs_in_target(const CheckCx *cx, const HirAttrs *attrs,
                              const TargetCfg *cfg, const char **missing) {
    uint32_t i;

    if (missing)
        *missing = NULL;
    if (!attrs || attrs->nfeatures == 0)
        return true;
    for (i = 0; i < attrs->nfeatures; i++) {
        const char *name = u_sym_text(cx, attrs->features[i]);

        if (!name[0] || !u_feature_in_target(cfg, name)) {
            if (missing)
                *missing = name[0] ? name : "?";
            return false;
        }
    }
    return true;
}

static bool u_attrs_subset(const CheckCx *cx, const HirAttrs *required,
                           const HirAttrs *have) {
    uint32_t i;

    if (!required || required->nfeatures == 0)
        return true;
    if (!have || !have->features)
        return false;
    for (i = 0; i < required->nfeatures; i++) {
        const char *name = u_sym_text(cx, required->features[i]);

        if (!u_attrs_have(cx, have, name))
            return false;
    }
    return true;
}

/* The caller of BODY, found through Sema's units by the body's HIR id. */
static const HirDef *u_caller_def(const CheckCx *cx, const SirBody *b) {
    uint32_t ui, i;

    if (!cx || !cx->sema || !b || b->decl == SIR_NONE)
        return NULL;
    for (ui = 0; ui < cx->sema->nunits; ui++) {
        const HirUnit *u = cx->sema->units ? cx->sema->units[ui] : NULL;

        if (!u)
            continue;
        for (i = 0; i < u->items.n; i++) {
            const HirDef *d = u->items.v ? u->items.v[i] : NULL;

            if (d && d->ast && (HirId)d->ast->id == b->decl)
                return d;
        }
        for (i = 0; i < u->hidden.n; i++) {
            const HirDef *d = u->hidden.v ? u->hidden.v[i] : NULL;

            if (d && d->ast && (HirId)d->ast->id == b->decl)
                return d;
        }
    }
    return NULL;
}

static bool u_target_features_ok(const CheckCx *cx, const SirBody *b,
                                 const HirDef *callee, const char **missing) {
    const TargetCfg *cfg = NULL;
    const HirDef *caller;

    if (missing)
        *missing = NULL;
    if (!callee || callee->attrs.nfeatures == 0)
        return true;
    if (cx && cx->sema)
        cfg = cx->sema->opts.tcfg;
    if (u_attrs_in_target(cx, &callee->attrs, cfg, missing))
        return true;
    caller = u_caller_def(cx, b);
    if (caller && u_attrs_subset(cx, &callee->attrs, &caller->attrs))
        return true;
    return false;
}

/* ---- place/operand/rvalue walkers ---- */

static bool u_place_present(const SirPlace *p, const SirBody *b) {
    if (!p)
        return false;
    if (p->base == (uint8_t)PB_LOCAL)
        return p->id < (b ? b->nlocals : SIR_NONE) || p->id != SIR_NONE;
    if (p->base == (uint8_t)PB_GLOBAL)
        return p->id < (b ? b->nglobals : SIR_NONE) || p->id != SIR_NONE;
    return false;
}

static void u_place(UCtx *uc, const SirPlace *p, Pos pos, bool in_unsafe,
                    bool read_ctx) {
    const SirBody *b = uc ? uc->b : NULL;
    uint32_t i, n;

    if (!p || !u_place_present(p, b))
        return;
    if (p->base == (uint8_t)PB_GLOBAL && b && b->globals &&
        p->id < b->nglobals && b->globals[p->id].is_var && !in_unsafe)
        (void)u_emit(uc, UO_VAR_GLOBAL, pos);
    if (!p->proj)
        return;
    n = p->nproj;
    for (i = 0; i < n; i++) {
        const SirProj *pr = &p->proj[i];

        if (pr->kind == (uint8_t)PJ_DEREF && !in_unsafe &&
            u_kind(uc, pr->ty) == STK_PTR)
            (void)u_emit(uc, UO_PTR_DEREF, pos);
        else if (pr->kind == (uint8_t)PJ_FIELD && read_ctx && !in_unsafe &&
                 u_kind(uc, pr->ty) == STK_UNION)
            (void)u_emit(uc, UO_UNION_READ, pos);
    }
}

static void u_operand(UCtx *uc, const SirOperand *op, Pos pos,
                      bool in_unsafe, bool read_ctx) {
    if (!op)
        return;
    if (op->kind == (uint8_t)SO_COPY || op->kind == (uint8_t)SO_MOVE)
        u_place(uc, &op->place, pos, in_unsafe, read_ctx);
}

static void u_ops(UCtx *uc, const SirRvalue *rv, Pos pos, bool in_unsafe) {
    uint32_t i;

    for (i = 0; rv && rv->ops && i < rv->n; i++)
        u_operand(uc, &rv->ops[i], pos, in_unsafe, true);
}

static bool u_is_cmp_op(uint8_t op) {
    switch ((BinOp)op) {
    case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE:
        return true;
    default:
        return false;
    }
}

static void u_rvalue(UCtx *uc, const SirRvalue *rv, Pos pos, bool in_unsafe) {
    if (!rv)
        return;
    switch (rv->kind) {
    case RV_USE:
    case RV_UNARY:
    case RV_AGG:
    case RV_BOX:
    case RV_CLOSURE:
        u_ops(uc, rv, pos, in_unsafe);
        break;
    case RV_BINARY: {
        SirTyKind rk = u_kind(uc, rv->ty);
        bool ptr_operand = false;

        u_ops(uc, rv, pos, in_unsafe);
        if (rv->ops) {
            uint32_t i;

            for (i = 0; i < rv->n; i++)
                if (u_kind(uc, rv->ops[i].ty) == STK_PTR)
                    ptr_operand = true;
        }
        if (!in_unsafe && ptr_operand) {
            if ((rv->sub == (uint8_t)BIN_ADD ||
                 rv->sub == (uint8_t)BIN_SUB) && rk == STK_PTR)
                (void)u_emit(uc, UO_PTR_ARITH, pos);
            else if (u_is_cmp_op(rv->sub))
                (void)u_emit(uc, UO_PTR_COMPARE, pos);
        }
        break;
    }
    case RV_CAST: {
        SirTyKind fk = STK_VOID, tk = STK_VOID;
        uint16_t cls = UO_COUNT;

        u_ops(uc, rv, pos, in_unsafe);
        if (rv->ops && rv->n > 0)
            fk = u_kind(uc, rv->ops[0].ty);
        tk = u_kind(uc, rv->ty);
        if (rv->sub == (uint8_t)SCK_RAW_TO_BORROW)
            cls = UO_PTR_TO_BORROW;
        else if (rv->sub == (uint8_t)SCK_BORROW_TO_RAW &&
                 (fk == STK_OWN || fk == STK_CLOSURE_OWN))
            cls = UO_PTR_CAST;
        else if (rv->sub == (uint8_t)SCK_OTHER &&
                 ((fk == STK_PTR && tk != STK_PTR) ||
                  (tk == STK_PTR && fk != STK_PTR) ||
                  (fk == STK_GC && tk == STK_OWN)))
            cls = UO_PTR_CAST;
        if (cls != UO_COUNT && !in_unsafe)
            (void)u_emit(uc, cls, pos);
        break;
    }
    case RV_REF:
    case RV_LEN:
    case RV_DISCR:
        u_place(uc, &rv->place, pos, in_unsafe, true);
        break;
    default:
        u_ops(uc, rv, pos, in_unsafe);
        break;
    }
}

/* ---- statements and terminators ---- */

static void u_stmt(UCtx *uc, const SirStmt *s, Pos pos, bool in_unsafe) {
    if (!s)
        return;
    switch (s->kind) {
    case ST_ASSIGN:
        u_place(uc, &s->u.assign.dst, pos, in_unsafe, false);
        u_rvalue(uc, &s->u.assign.rv, pos, in_unsafe);
        break;
    case ST_DROP:
        u_place(uc, &s->u.drop.place, pos, in_unsafe, false);
        break;
    case ST_FREE:
    case ST_CONSUME:
        u_place(uc, &s->u.place, pos, in_unsafe, true);
        break;
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
    case ST_DEFER_ARM:
    case ST_UNSAFE_BEGIN:
    case ST_UNSAFE_END:
    default:
        break;
    }
}

static uint16_t u_intrin_class(IntrinId id) {
    switch (id) {
    case IN_VOLATILE_READ:
    case IN_VOLATILE_WRITE:
        return (uint16_t)UO_VOLATILE;
    case IN_GET_UNCHECKED:
    case IN_GET_UNCHECKED_MUT:
        return (uint16_t)UO_GET_UNCHECKED;
    case IN_VEC_LOAD_UNCHECKED:
    case IN_VEC_STORE_UNCHECKED:
        return (uint16_t)UO_VEC_UNCHECKED;
    case IN_ASM:
        return (uint16_t)UO_ASM;
    default:
        return (uint16_t)UO_CALL_UNSAFE;
    }
}

static void u_call_callee(UCtx *uc, const SirTerm *t, Pos pos,
                          bool in_unsafe) {
    const SirCallee *cal = &t->u.call.callee;
    const HirDef *def = cal->def;
    bool unsafe_call;

    if (in_unsafe)
        return;
    if (cal->kind == (uint8_t)CL_INTRINSIC) {
        IntrinId id = (IntrinId)cal->intrinsic;
        uint32_t fl;

        if ((uint32_t)id >= (uint32_t)IN_COUNT)
            return;
        fl = intrin_flags(id);
        if (fl & (uint32_t)IF_UNSAFE)
            (void)u_emit(uc, u_intrin_class(id), pos);
        return;
    }
    if (cal->kind != (uint8_t)CL_FN && cal->kind != (uint8_t)CL_INDIRECT)
        return;
    unsafe_call = cal->is_unsafe != 0;
    if (def) {
        if (def->flags & (DF_UNSAFE | DF_FOREIGN))
            unsafe_call = true;
        if (def->kind == DK_FOREIGN_FN)
            unsafe_call = true;
    }
    if (def && def->attrs.nfeatures > 0) {
        const char *missing = NULL;

        if (!u_target_features_ok(uc->cx, uc->b, def, &missing)) {
            (void)u_emit(uc, UO_CALL_TARGET_FEATURES, pos);
            return;
        }
        if (unsafe_call)
            (void)u_emit(uc, UO_CALL_UNSAFE, pos);
        return;
    }
    if (unsafe_call)
        (void)u_emit(uc, UO_CALL_UNSAFE, pos);
    if (cal->kind == (uint8_t)CL_INDIRECT)
        u_operand(uc, &cal->fnval, pos, in_unsafe, true);
}

static void u_term(UCtx *uc, const SirTerm *t, Pos pos, bool in_unsafe) {
    uint32_t i;

    if (!t)
        return;
    switch (t->kind) {
    case TM_CALL:
        if (t->u.call.callee.kind == (uint8_t)CL_INDIRECT)
            u_operand(uc, &t->u.call.callee.fnval, pos, in_unsafe, true);
        for (i = 0; t->u.call.args && i < t->u.call.nargs; i++)
            u_operand(uc, &t->u.call.args[i], pos, in_unsafe, true);
        u_place(uc, &t->u.call.dest, pos, in_unsafe, false);
        u_call_callee(uc, t, pos, in_unsafe);
        break;
    case TM_SWITCH:
        u_operand(uc, &t->u.sw.discr, pos, in_unsafe, true);
        break;
    case TM_TRAP:
        u_operand(uc, &t->u.trap.msg, pos, in_unsafe, true);
        break;
    case TM_GOTO:
    case TM_RETURN:
    default:
        break;
    }
}

/* ---- block entry unsafe state (outside=1, inside=2) ---- */

static uint8_t u_apply_marker(uint8_t m, uint8_t kind) {
    if (kind == (uint8_t)ST_UNSAFE_BEGIN)
        return 2;
    if (kind == (uint8_t)ST_UNSAFE_END)
        return 1;
    return m;
}

static void u_push_state(uint8_t *mask, uint32_t nblocks, SirBlock to,
                         uint8_t m, bool *changed) {
    if (to >= nblocks || m == 0)
        return;
    if ((mask[to] | m) != mask[to]) {
        mask[to] |= m;
        if (changed)
            *changed = true;
    }
}

static void u_propagate(const SirBody *b, uint8_t *mask) {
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
                m = u_apply_marker(m, bd->stmt[si].kind);
            switch (bd->term.kind) {
            case TM_GOTO:
                u_push_state(mask, b->nblocks, bd->term.u.go, m, &changed);
                break;
            case TM_SWITCH:
                for (si = 0; si < bd->term.u.sw.ncase; si++)
                    u_push_state(mask, b->nblocks,
                                 bd->term.u.sw.cases[si].target, m, &changed);
                u_push_state(mask, b->nblocks, bd->term.u.sw.otherwise, m,
                             &changed);
                break;
            case TM_CALL:
                u_push_state(mask, b->nblocks, bd->term.u.call.target, m,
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

static void u_scan_body(UCtx *uc) {
    const SirBody *b = uc->b;
    uint8_t *mask;
    uint32_t i, j;

    if (!b || !b->blocks || !b->nblocks)
        return;
    mask = (uint8_t *)xcalloc(b->nblocks, 1);
    u_propagate(b, mask);
    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];
        uint8_t m = mask[i] ? mask[i] : 1;

        for (j = 0; j < bd->nstmt; j++) {
            const SirStmt *s = &bd->stmt[j];
            bool in_unsafe;

            if (s->kind == (uint8_t)ST_UNSAFE_BEGIN ||
                s->kind == (uint8_t)ST_UNSAFE_END) {
                m = u_apply_marker(m, s->kind);
                continue;
            }
            in_unsafe = (s->flags & (uint8_t)SF_UNSAFE) != 0 || m == 2;
            u_stmt(uc, s, u_pos(&s->org, b), in_unsafe);
        }
        {
            bool in_unsafe = (bd->term.flags & (uint8_t)SF_UNSAFE) != 0 ||
                             m == 2;

            u_term(uc, &bd->term, u_pos(&bd->term.org, b), in_unsafe);
        }
    }
    free(mask);
}

int unsafe_run(CheckCx *cx, const SirBody *b) {
    UCtx uc;
    uint32_t r407;

    if (!cx || !b)
        return 0;
    memset(&uc, 0, sizeof uc);
    uc.cx = cx;
    uc.b = b;
    u_scan_body(&uc);
    r407 = unsafe_setjmp_check(cx, b);
    uc.errs += (int)r407;
    free(uc.seen);
    return uc.errs;
}
