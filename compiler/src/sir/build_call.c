/* build_call.c: HIR calls, intrinsic calls, two-phase activation and
 * the implicit reborrow of exclusive-view arguments (spec/language.md §7.5,
 * Q81; spec/borrow-checker.md §10.2, §10.4; compiler/docs/sir.md
 * "Terminators", "Intrinsics").
 *
 * Evaluation order is the one of language.md §7.5: the callee expression
 * (for an indirect call), then the receiver and its adjustment (already
 * prepended to the argument list by typeck for method calls, or the member
 * base for a built-in vec/mask method), then the arguments left to right,
 * then the call terminator. Non-value explicit arguments (HX_TYPE nodes)
 * are moved to SirCallee.targs; a direct generic call's leading explicit
 * type/const arguments are skipped using the declaration's value-parameter
 * count.
 *
 * Callee forms:
 *   - direct: sema/typeck HX_DEF/HX_QUAL naming a function, method, foreign
 *     function or protocol operation -> CL_FN. A compiler-provided (or
 *     DF_INTRINSIC) declaration whose qualified prelude/std spelling is a
 *     row of intrin.def becomes CL_INTRINSIC through intrin_by_name; the
 *     IF_UNSAFE/IF_DIVERGES flags come from intrin_flags.
 *   - indirect: any other callee expression is evaluated as a value and
 *     passed as CL_INDIRECT.fnval.
 *   - vec/mask methods: typeck leaves `vec.m(...)`/`mask.m(...)` as HX_CALL
 *     with an HX_MEMBER callee (there is no HirDef). They become
 *     IN_VEC_METHOD with operand 0 the typeck method table index followed by
 *     the receiver, or IN_VEC_LOAD_UNCHECKED/IN_VEC_STORE_UNCHECKED with
 *     operands (receiver, args...). The ids 0..15 are the order of the type checker's
 *     vec_ops.c method table (splat, select, load, store, load_unchecked,
 *     store_unchecked, shuffle, to_array, reduce_add, reduce_add_ordered,
 *     fma, abs, min, max, all, any); typeck does not expose a numeric id.
 *   - HK_REQCALL is a CL_FN to the protocol operation's HirDef. Its
 *     tyargs are copied to targs, and RQ_NEGATE is applied as a single
 *     unary `!` to the destination after the call (the type checker's `!=` desugaring).
 *     A call carrying RQ_USER_WRITTEN forms no two-phase activation for
 *     compiler-inserted borrow arguments.
 *
 * Diverging calls: a callee marked diverges or an intrinsic with
 * IF_DIVERGES gets target SIR_NONE; no continuation block and no exit
 * sequence are emitted (Q133, Q149).
 *
 * Two-phase activation: the loans created while evaluating a call's
 * arguments that are two-phase (SB_MUT_2PHASE / two_phase) and carry a
 * call-formed flavor (LV_RECV, LV_INDEX, LV_ARG_REBORROW) are listed in the
 * call terminator's activate[] in argument order. The loan is found from
 * the body's loan table snapshot around the argument evaluation, so a
 * nested call's already-activated loan is not re-activated.
 *
 * Implicit reborrow of an exclusive-view argument (Q77): typeck wraps a direct
 * exclusive-view argument in HK_COERCE CO_REBORROW. build_operand lowers
 * the inner place to a move operand with SOF_REBORROW and forms no loan, so
 * this builder forms the two-phase LV_ARG_REBORROW loan on the view's
 * pointee, materialises the reborrow in a temporary with an RV_REF
 * statement (every loan must be defined by a borrow), passes that
 * temporary as the argument so the loan is live at the call, and lists the
 * loan in activate[].
 *
 * Known header gap (not redesigned here): Bld has no unsafe-region bit, so
 * the SF_UNSAFE flag of the emitted call terminator/statements is left 0;
 * build_ctrl.c emits ST_UNSAFE_BEGIN/END. The intrinsic table accessors
 * intrin_flags/intrin_name/intrin_by_name live in intrin.c; this builder
 * calls them as the interface requires.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sirbuild.h"
#include "check/check.h"
#include "sema/gen_hir.h"
#include "sema/hir_core.h"
#include "sema/reqs.h"
#include "sema/tc.h"
#include "sema/tyops.h"
#include "ct/value.h"
#include "syntax/ast.h"
#include "intrin.h"

/* ---- small helpers ---- */

typedef struct CallState {
    Bld *b;
    VEC(SirOperand) args;
    VEC(SirLoan) acts;
    VEC(SirTy) targs;
    VEC(const ConstTerm *) cargs;
    bool dead;
} CallState;

static Arena *call_arena(const Bld *b) {
    if (!b)
        return NULL;
    if (b->body && b->body->arena)
        return b->body->arena;
    return b->a;
}

static bool place_present(SirPlace p) {
    return !(p.base == PB_LOCAL && p.id == SIR_NONE && p.nproj == 0);
}

static const char *call_sym_text(Sym s) {
    return s ? intern_str_any(s) : NULL;
}

static bool def_param_is_ghost(const HirDef *def, uint32_t val_idx) {
    uint32_t k = 0;

    if (!def || (def->kind != DK_FN && def->kind != DK_METHOD))
        return false;
    for (uint32_t i = 0; i < def->as.fn.params.n; i++) {
        const HirDef *p = def->as.fn.params.v[i];
        if (!p || p->kind != DK_PARAM)
            continue;
        if (k == val_idx)
            return (p->flags & DF_GHOST) != 0;
        k++;
    }
    return false;
}

static bool def_is_fn_like(const HirDef *d) {
    if (!d)
        return false;
    switch (d->kind) {
    case DK_FN:
    case DK_METHOD:
    case DK_FOREIGN_FN:
    case DK_REQ_OP:
        return true;
    default:
        return false;
    }
}

/* The number of value (DK_PARAM) parameters of a function-like declaration;
 * generic type/lifetime/const parameters live in as.fn.params too and are
 * not value arguments. */
static uint32_t def_value_params(const HirDef *d) {
    uint32_t i, n = 0;

    if (!d)
        return 0;
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *p = d->as.fn.params.v[i];

        if (p && p->kind == DK_PARAM)
            n++;
    }
    return n;
}

static bool def_is_variadic(const HirDef *d) {
    return d && d->ast && d->ast->kind == NK_FN &&
           (d->ast->flags & NF_VARIADIC) != 0;
}

/* The prelude/std spelling of a declaration: `Task.join`/`gc.new` for a
 * type-head method or associated function, otherwise the bare name. */
static bool def_qualified_name(const HirDef *d, char *buf, size_t cap) {
    const char *name, *head = NULL;
    int rc;

    if (!d || !cap)
        return false;
    name = call_sym_text(d->name);
    if (!name)
        return false;
    if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
        d->ast->a->kind == NK_TYPE_HEAD && d->ast->a->name)
        head = call_sym_text(d->ast->a->name);
    else if (d->parent && d->parent->name &&
             (d->parent->kind == DK_STRUCT || d->parent->kind == DK_UNION ||
              d->parent->kind == DK_ENUM || d->parent->kind == DK_REQ))
        head = call_sym_text(d->parent->name);
    if (head && head[0] && strcmp(head, name) != 0)
        rc = snprintf(buf, cap, "%s.%s", head, name);
    else
        rc = snprintf(buf, cap, "%s", name);
    return rc >= 0 && (size_t)rc < cap;
}

static bool def_is_unsafe(const HirDef *d) {
    if (!d)
        return false;
    if (d->flags & (DF_UNSAFE | DF_FOREIGN))
        return true;
    return d->kind == DK_FOREIGN_FN;
}

static bool def_name_is_trap(const HirDef *d) {
    const char *n;

    if (!d || !((d->unit && d->unit->provided) || (d->flags & DF_INTRINSIC)))
        return false;
    n = call_sym_text(d->name);
    return n && (strcmp(n, "trap") == 0 || strcmp(n, "unreachable") == 0 ||
                 strcmp(n, "longjmp") == 0);
}

static bool def_diverges(const HirDef *d) {
    if (!d)
        return false;
    return (d->flags & DF_DIVERGES) != 0 || def_name_is_trap(d) ||
           (d->ast && d->ast->kind == NK_FN && (d->ast->flags & NF_DIVERGES) != 0);
}

/* The intrinsic row for a direct compiler-provided callee, or IN_COUNT. */
static IntrinId def_intrin(const HirDef *d) {
    char qname[256];
    IntrinId id;

    if (!d || !def_is_fn_like(d))
        return IN_COUNT;
    if (!((d->unit && d->unit->provided) || (d->flags & DF_INTRINSIC)))
        return IN_COUNT;
    /* Toolchain std units are `provided` too, and carry bodiless intrinsic
       declarations (`std/num`'s `parse_int`, `std/setjmp`). A normal std
       function that happens to share a builtin name (`std/iter`'s `take`)
       has a body and is not an intrinsic. */
    if (!(d->flags & DF_INTRINSIC) && d->as.fn.body)
        return IN_COUNT;
    if (!def_qualified_name(d, qname, sizeof qname))
        return IN_COUNT;
    id = intrin_by_name(qname);
    return id < IN_COUNT ? id : IN_COUNT;
}

/* ---- built-in vec/mask methods (typeck vec_ops.c, Q202) ---- */

static const char *const vec_method_names[] = {
    "splat", "select", "load", "store", "load_unchecked", "store_unchecked",
    "shuffle", "to_array", "reduce_add", "reduce_add_ordered", "fma",
    "abs", "min", "max", "all", "any"
};

static int vec_method_id(const Bld *b, const HirExpr *callee) {
    const char *nm;
    uint32_t i;
    SirTyKind k;

    if (!callee || callee->kind != HX_MEMBER || !callee->name || !callee->a)
        return -1;
    if (callee->def && callee->def->kind == DK_FIELD)
        return -1;
    /* A field of function type (`obj.f`) is not a built-in method: typeck
     * leaves its callee HX_MEMBER with the function type. A vec/mask
     * method callee carries the call's result type instead. */
    if (b && b->tv && b->tv->kind && callee->ty) {
        k = b->tv->kind(b->tv->cx, callee->ty);
        if (k == STK_FN)
            return -1;
    }
    nm = call_sym_text(callee->name);
    if (!nm)
        return -1;
    for (i = 0; i < sizeof vec_method_names / sizeof vec_method_names[0]; i++)
        if (strcmp(nm, vec_method_names[i]) == 0)
            return (int)i;
    return -1;
}

static IntrinId vec_intrin_of(int mid) {
    if (mid == 4)               /* load_unchecked */
        return IN_VEC_LOAD_UNCHECKED;
    if (mid == 5)               /* store_unchecked */
        return IN_VEC_STORE_UNCHECKED;
    return IN_VEC_METHOD;
}

/* ---- call-state operations ---- */

static bool sym_already_added(const CallState *cs, SirLoan l) {
    size_t i;

    for (i = 0; i < cs->acts.n; i++)
        if (cs->acts.v[i] == l)
            return true;
    return false;
}

static void add_activation(CallState *cs, SirLoan l) {
    if (l == SIR_NONE || sym_already_added(cs, l))
        return;
    vec_push(&cs->acts, l);
}

static void add_targ(CallState *cs, SirTy t) {
    if (t)
        vec_push(&cs->targs, t);
}

static void add_carg(CallState *cs, const ConstTerm *c) {
    if (c)
        vec_push(&cs->cargs, c);
}

static SirTy hir_type_arg(const HirExpr *a) {
    if (!a)
        return NULL;
    if (a->kind == HX_TYPE) {
        if (a->ty)
            return a->ty;
        if (a->tyarg && a->tyarg->ty)
            return a->tyarg->ty;
        return NULL;
    }
    if ((a->kind == HX_DEF || a->kind == HX_QUAL) && a->def && a->ty) {
        switch (a->def->kind) {
        case DK_PRIM:
        case DK_STRUCT:
        case DK_ENUM:
        case DK_UNION:
        case DK_ALIAS:
        case DK_TPARAM:
        case DK_FOREIGN_TYPE:
        case DK_CTOR:
            return a->ty;
        default:
            break;
        }
    }
    return NULL;
}

/* A type designator in receiver position: `T.method(...)` on a type
   parameter or type name, as opposed to a value receiver. Mirrors
   gen_hooks.c's hk_is_type_expr for the name forms the HIR keeps on an
   HX_MEMBER base. */
static bool is_type_designator(const HirExpr *a) {
    if (!a)
        return false;
    if (a->kind == HX_TYPE)
        return true;
    if ((a->kind == HX_DEF || a->kind == HX_QUAL) && a->def) {
        switch (a->def->kind) {
        case DK_PRIM:
        case DK_CTOR:
        case DK_STRUCT:
        case DK_ENUM:
        case DK_UNION:
        case DK_ALIAS:
        case DK_FOREIGN_TYPE:
        case DK_TPARAM:
            return true;
        default:
            return false;
        }
    }
    return false;
}

/* The type a receiver designator names. A type parameter used as a method
   receiver in a generic body carries TY_ERR in its expression slot (it is
   not a value), so rebuild the TY_PARAM from its declaration and the typeck
   parameter index; other type names use the declaration's elaborated type. */
static SirTy designator_type(Bld *b, const HirExpr *a) {
    Tc *tc;
    const HirDef *d;

    if (!b || !a)
        return NULL;
    if (a->kind == HX_TYPE) {
        if (a->ty && a->ty->kind != TY_ERR)
            return (SirTy)a->ty;
        if (a->tyarg && a->tyarg->ty && a->tyarg->ty->kind != TY_ERR)
            return (SirTy)a->tyarg->ty;
        return NULL;
    }
    d = a->def;
    if (!d)
        return NULL;
    if (d->kind == DK_TPARAM) {
        if (a->ty && a->ty->kind == TY_PARAM)
            return (SirTy)a->ty;
        tc = (b->cx && b->cx->sema) ? tc_for_sema(b->cx->sema) : NULL;
        if (!tc || !b->cx->tc)
            return NULL;
        return (SirTy)ty_param(b->cx->tc, d, ty_param_index(tc, d, DK_TPARAM));
    }
    if (d->ty && d->ty->kind != TY_ERR)
        return (SirTy)d->ty;
    return NULL;
}

static void call_state_free(CallState *cs) {
    vec_free(&cs->args);
    vec_free(&cs->acts);
    vec_free(&cs->targs);
    vec_free(&cs->cargs);
}

static const SirOperand *copy_operands(CallState *cs) {
    Arena *a = call_arena(cs->b);
    size_t n = cs->args.n, bytes;
    SirOperand *p;

    if (!n)
        return NULL;
    if (!a || n > UINT32_MAX)
        return NULL;
    bytes = n * sizeof *p;
    if (bytes / sizeof *p != n)
        base_alloc_too_large("SIR call arguments");
    p = (SirOperand *)arena_alloc(a, bytes);
    memcpy(p, cs->args.v, bytes);
    return p;
}

static const SirLoan *copy_acts(CallState *cs) {
    Arena *a = call_arena(cs->b);
    size_t n = cs->acts.n, bytes;
    SirLoan *p;

    if (!n)
        return NULL;
    if (!a || n > UINT32_MAX)
        return NULL;
    bytes = n * sizeof *p;
    if (bytes / sizeof *p != n)
        base_alloc_too_large("SIR call activations");
    p = (SirLoan *)arena_alloc(a, bytes);
    memcpy(p, cs->acts.v, bytes);
    return p;
}

static const SirTy *copy_targs(CallState *cs) {
    Arena *a = call_arena(cs->b);
    size_t n = cs->targs.n, bytes;
    SirTy *p;

    if (!n)
        return NULL;
    if (!a || n > UINT32_MAX)
        return NULL;
    bytes = n * sizeof *p;
    if (bytes / sizeof *p != n)
        base_alloc_too_large("SIR call type arguments");
    p = (SirTy *)arena_alloc(a, bytes);
    memcpy(p, cs->targs.v, bytes);
    return p;
}

static const ConstTerm *const *copy_cargs(CallState *cs) {
    Arena *a = call_arena(cs->b);
    size_t n = cs->cargs.n, bytes;
    const ConstTerm **p;

    if (!n)
        return NULL;
    if (!a || n > UINT32_MAX)
        return NULL;
    bytes = n * sizeof *p;
    if (bytes / sizeof *p != n)
        base_alloc_too_large("SIR call const arguments");
    p = (const ConstTerm **)arena_alloc(a, bytes);
    memcpy(p, cs->cargs.v, bytes);
    return p;
}

static void set_targs(CallState *cs, SirCallee *cal) {
    cal->ntargs = (uint32_t)cs->targs.n;
    cal->targs = copy_targs(cs);
    if (!cal->targs)
        cal->ntargs = 0;
    cal->ncargs = (uint32_t)cs->cargs.n;
    cal->cargs = copy_cargs(cs);
    if (!cal->cargs)
        cal->ncargs = 0;
}

static SirCallee intrinsic_callee(CallState *cs, IntrinId id) {
    SirCallee c;
    uint32_t fl = intrin_flags(id);

    memset(&c, 0, sizeof c);
    c.kind = CL_INTRINSIC;
    c.decl = SIR_NONE;
    c.intrinsic = (uint16_t)id;
    c.is_unsafe = (fl & (uint32_t)IF_UNSAFE) ? 1 : 0;
    c.diverges = (fl & (uint32_t)IF_DIVERGES) ? 1 : 0;
    set_targs(cs, &c);
    return c;
}

static SirCallee fn_callee(const HirDef *d) {
    SirCallee c;

    memset(&c, 0, sizeof c);
    c.kind = CL_FN;
    c.decl = (d && d->ast) ? d->ast->id : SIR_NONE;
    c.def = d;
    c.is_unsafe = def_is_unsafe(d) ? 1 : 0;
    c.diverges = def_diverges(d) ? 1 : 0;
    return c;
}

/* Emit the call terminator and, when the call returns, continue in a fresh
 * block. NEGATE applies the one RQ_NEGATE of `!=` to DEST. */
static void finish_call(CallState *cs, SirCallee cal, SirPlace dest,
                        const HirExpr *at, bool negate) {
    Bld *b = cs->b;
    SirTerm t;
    SirBlock cont;
    bool diverges;

    if (!b || !b->body || cs->dead || b->cur == SIR_NONE)
        return;
    diverges = cal.diverges != 0;
    memset(&t, 0, sizeof t);
    t.kind = TM_CALL;
    t.org = bld_origin(b, at);
    t.u.call.callee = cal;
    t.u.call.nargs = (uint32_t)cs->args.n;
    t.u.call.args = copy_operands(cs);
    if (!t.u.call.args)
        t.u.call.nargs = 0;
    t.u.call.dest = dest;
    t.u.call.nact = (uint32_t)cs->acts.n;
    t.u.call.act = copy_acts(cs);
    if (!t.u.call.act)
        t.u.call.nact = 0;
    cont = diverges ? SIR_NONE : bld_new_block(b);
    t.u.call.target = cont;
    bld_term(b, t);
    if (diverges || cont == SIR_NONE)
        return;
    bld_set_cur(b, cont);
    if (negate && place_present(dest) && at && at->ty) {
        SirOperand *ops = (SirOperand *)arena_alloc(call_arena(b), sizeof *ops);
        SirStmt st;

        memset(ops, 0, sizeof *ops);
        ops->kind = SO_COPY;
        ops->place = dest;
        ops->ty = at->ty;
        memset(&st, 0, sizeof st);
        st.kind = ST_ASSIGN;
        st.org = bld_origin(b, at);
        st.u.assign.dst = dest;
        st.u.assign.rv.kind = RV_UNARY;
        st.u.assign.rv.sub = (uint8_t)UN_NOT;
        st.u.assign.rv.ty = at->ty;
        st.u.assign.rv.n = 1;
        st.u.assign.rv.ops = ops;
        bld_emit(b, st);
    }
}

/* ---- argument evaluation and activation ---- */

/* Unwrap HK_COERCE nodes (except CO_REBORROW, which has its own path) to
 * find a direct borrow argument and the loan flavor a call-formed two-phase
 * borrow would carry. */
static bool arg_twophase_flavor(const HirExpr *e, uint8_t *flavor) {
    while (e && e->kind == HK_COERCE) {
        const HirCore *co = hir_core(e);

        if (!co || co->kind != HK_COERCE)
            break;
        if (co->u.coerce.co_kind == CO_REBORROW)
            return false;
        e = co->u.coerce.operand ? co->u.coerce.operand : e->a;
    }
    if (!e || e->kind != HK_BORROW_CORE)
        return false;
    {
        const HirCore *c = hir_core(e);

        if (!c || c->kind != HK_BORROW_CORE || !c->u.borrow.excl)
            return false;
        switch (c->u.borrow.origin) {
        case BO_RECV:
            *flavor = LV_RECV;
            return true;
        case BO_INDEX:
            *flavor = LV_INDEX;
            return true;
        case BO_ARG_REBORROW:
            *flavor = LV_ARG_REBORROW;
            return true;
        default:
            return false;
        }
    }
}

static const HirExpr *reborrow_inner(const HirExpr *e) {
    const HirCore *c;

    if (!e || e->kind != HK_COERCE)
        return NULL;
    c = hir_core(e);
    if (!c || c->kind != HK_COERCE || c->u.coerce.co_kind != CO_REBORROW)
        return NULL;
    return c->u.coerce.operand ? c->u.coerce.operand : e->a;
}

static void collect_activation(CallState *cs, uint32_t before, uint8_t flavor) {
    Bld *b = cs->b;
    uint32_t i;

    if (!b || !b->body || !b->body->loans)
        return;
    for (i = b->body->nloans; i-- > before;) {
        const SirLoanInfo *li = &b->body->loans[i];

        if (!li->two_phase && li->kind != SB_MUT_2PHASE)
            continue;
        if (li->flavor != flavor)
            continue;
        add_activation(cs, i);
        return;
    }
}

/* `m` is an exclusive view passed directly as an argument (Q77). The
 * operand produced by build_operand names the source place with
 * SOF_REBORROW. Form the reserved loan on the view's pointee, materialise
 * the reborrow in a temporary whose RV_REF defines that loan, and return
 * the temporary as the call argument so the loan is live at the call. */
static SirOperand eval_reborrow_arg(CallState *cs, const HirExpr *arg) {
    Bld *b = cs->b;
    const HirExpr *inner = reborrow_inner(arg);
    SirOperand op = bld_operand(b, arg);
    SirOperand out;
    SirPlace src, bplace;
    SirTy src_ty, dst_ty;
    SirTyKind k = STK_VOID;
    SirProj pr;
    SirLocal res;
    SirLoanInfo li;
    SirLoan loan;
    SirRvalue rv;
    SirStmt st;
    bool deref;

    if (b->cur == SIR_NONE) {
        cs->dead = true;
        return op;
    }
    dst_ty = arg->ty;
    src_ty = (inner && inner->ty) ? inner->ty : op.ty;
    if (op.kind != SO_MOVE || op.place.id == SIR_NONE) {
        /* Not a place reborrow after all: keep the operand as lowered. */
        return op;
    }
    src = op.place;
    if (src_ty && b->tv && b->tv->kind)
        k = b->tv->kind(b->tv->cx, src_ty);
    /* `mut`/closure `mut` reborrows borrow `*p` (one PJ_DEREF), mirroring
     * build_borrow.c. A slice_mut/dyn_mut view is frozen through its own
     * place so that element/pointee accesses through it overlap the loan. */
    deref = (k == STK_MUT || k == STK_CLOSURE_MUT || k == STK_HELD);
    bplace = src;
    if (deref) {
        memset(&pr, 0, sizeof pr);
        pr.kind = PJ_DEREF;
        pr.idx = 0;
        pr.key = SIR_NONE;
        pr.ty = src_ty;
        bplace = sir_place_proj(b->body, src, pr);
    }

    res = bld_temp(b, dst_ty, arg);
    if (res == SIR_NONE) {
        cs->dead = true;
        return op;
    }
    memset(&li, 0, sizeof li);
    li.kind = SB_MUT_2PHASE;
    li.flavor = LV_ARG_REBORROW;
    li.two_phase = 1;
    li.place = bplace;
    li.org = bld_origin(b, arg);
    loan = sir_new_loan(b->body, li);
    if (loan == SIR_NONE) {
        cs->dead = true;
        return op;
    }

    memset(&rv, 0, sizeof rv);
    rv.kind = RV_REF;
    rv.sub = SB_MUT_2PHASE;
    rv.ty = dst_ty;
    rv.place = bplace;
    rv.loan = loan;
    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = bld_origin(b, arg);
    st.u.assign.dst = sir_place_local(b->body, res);
    st.u.assign.rv = rv;
    bld_emit(b, st);
    add_activation(cs, loan);

    memset(&out, 0, sizeof out);
    out.kind = SO_MOVE;
    out.flags = SOF_REBORROW;
    out.place = sir_place_local(b->body, res);
    out.ty = dst_ty;
    return out;
}

static SirOperand eval_arg(CallState *cs, const HirExpr *arg, bool allow_act) {
    Bld *b = cs->b;
    SirOperand op;
    uint8_t flavor = 0;
    bool two_phase;
    uint32_t before = b->body->nloans;

    memset(&op, 0, sizeof op);
    if (!arg)
        return op;
    if (reborrow_inner(arg))
        return eval_reborrow_arg(cs, arg);
    two_phase = allow_act && arg_twophase_flavor(arg, &flavor);
    op = bld_operand(b, arg);
    if (b->cur == SIR_NONE) {
        cs->dead = true;
        return op;
    }
    if (two_phase)
        collect_activation(cs, before, flavor);
    return op;
}

/* ---- callee construction and lowering ---- */

static SirOperand vec_method_id_operand(Bld *b, int mid, SirTy ty) {
    SirOperand o;
    CtVal *v;

    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    if (!b || !b->a || !b->body)
        return o;
    v = (CtVal *)arena_alloc(call_arena(b), sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = CV_INT;
    v->bits = 32;
    v->sgn = false;
    v->as.i = mid;
    o.k = v;
    return o;
}

static void lower_vec_call(CallState *cs, const HirExpr *call, const HirExpr *callee,
                           int mid, SirPlace dest) {
    Bld *b = cs->b;
    IntrinId id = vec_intrin_of(mid);
    SirCallee cal;
    SirOperand recv;
    uint32_t i;

    /* IN_VEC_METHOD carries the type checker's method id in operand 0; the unchecked rows
     * name the operation themselves and take (receiver, args...). */
    if (id == IN_VEC_METHOD) {
        SirTy rt = callee->a && callee->a->ty ? callee->a->ty : call->ty;

        vec_push(&cs->args, vec_method_id_operand(b, mid, rt));
    }
    recv = bld_operand(b, callee->a);
    if (b->cur == SIR_NONE) {
        cs->dead = true;
        return;
    }
    vec_push(&cs->args, recv);
    for (i = 0; i < call->list.n; i++) {
        const HirExpr *arg = call->list.v[i];
        SirOperand op;

        if (!arg)
            continue;
        if (arg->kind == HX_TYPE) {
            add_targ(cs, hir_type_arg(arg));
            continue;
        }
        op = eval_arg(cs, arg, true);
        if (cs->dead)
            return;
        vec_push(&cs->args, op);
    }
    cal = intrinsic_callee(cs, id);
    finish_call(cs, cal, dest, call, false);
}

/* The AST of protocol operation OP in REQ, when the protocol carries
 * its source AST (sema leaves as.req.ops empty for a source protocol; the generics stage's
 * collected operation declarations are not visible here). The operation's
 * own NodeId is the callee `decl` the dump records. */
static const Node *req_op_ast(const HirDef *req, Sym op) {
    uint32_t i;

    if (!req || !req->ast || req->ast->kind != NK_REQUIREMENT)
        return NULL;
    for (i = 0; i < req->ast->list.n; i++) {
        const Node *m = req->ast->list.v[i];

        if (m && m->kind == NK_FN && m->name == op)
            return m;
    }
    return NULL;
}

/* The operation declaration `op` of protocol `req`, from the source
   protocol's own operation list or from the collected protocol table
   (interface stubs and source requirements share names through the canonical
   definition). */
static const HirDef *req_op_lookup(CallState *cs, const HirDef *req, Sym op) {
    GenCtx *g = (cs && cs->b && cs->b->cx) ? cs->b->cx->gen : NULL;
    const HirDef *rdef = genh_canon_def(req);
    const Req *r = NULL;
    ReqId rid;
    uint32_t i, n;

    if (!rdef || rdef->kind != DK_REQ)
        return NULL;
    for (i = 0; i < rdef->as.req.ops.n; i++) {
        const HirDef *od = rdef->as.req.ops.v[i];

        if (od && od->name == op)
            return od;
    }
    if (!g)
        return NULL;
    rid = req_by_decl(g, rdef);
    r = rid ? req_get(g, rid) : NULL;
    if (!r) {
        n = req_count(g);
        for (rid = 1; rid <= n; rid++) {
            const Req *cand = req_get(g, rid);
            const HirDef *cd;

            if (!cand || !cand->def)
                continue;
            cd = genh_canon_def((const HirDef *)cand->def);
            if (cd == rdef || (req->ast && cd->ast == req->ast) ||
                (rdef->name && cand->name == rdef->name &&
                 cand->unit == rdef->unit)) {
                r = cand;
                break;
            }
        }
    }
    if (!r)
        return NULL;
    for (i = 0; i < r->nops; i++)
        if (r->ops[i].name == op && r->ops[i].def)
            return (const HirDef *)r->ops[i].def;
    return NULL;
}

static void lower_reqcall(CallState *cs, const HirExpr *call, SirPlace dest) {
    const HirCore *c = hir_core(call);
    const HirCoreReqCall *rc;
    const HirDef *req, *opdef = NULL;
    SirCallee cal;
    bool allow_act;
    uint32_t i;

    if (!c || c->kind != HK_REQCALL)
        return;
    rc = &c->u.reqcall;
    req = genh_canon_def((const HirDef *)rc->req);
    if (req && req->kind == DK_REQ)
        opdef = req_op_lookup(cs, req, rc->op);
    for (i = 0; i < rc->tyargs.n; i++) {
        const HirTy *ht = rc->tyargs.v[i];

        if (ht && ht->kind != HT_VALUE && ht->ty)
            add_targ(cs, ht->ty);
    }
    allow_act = (rc->flags & RQ_USER_WRITTEN) == 0;
    for (i = 0; i < rc->args.n; i++) {
        const HirExpr *arg = rc->args.v[i];
        SirOperand op;

        if (!arg)
            continue;
        if (arg->kind == HX_TYPE) {
            add_targ(cs, hir_type_arg(arg));
            continue;
        }
        op = eval_arg(cs, arg, allow_act);
        if (cs->dead)
            return;
        vec_push(&cs->args, op);
    }
    memset(&cal, 0, sizeof cal);
    if (opdef)
        cal = fn_callee(opdef);
    else {
        const Node *opast = req_op_ast(req, rc->op);

        cal.kind = CL_FN;
        cal.decl = opast ? (HirId)opast->id : SIR_NONE;
    }
    set_targs(cs, &cal);
    finish_call(cs, cal, dest, call, (rc->flags & RQ_NEGATE) != 0);
}

static bool find_param_owner(const Type *t, Decl *out) {
    uint32_t i;

    t = t ? ty_prune(t) : NULL;
    if (!t)
        return false;
    if (t->kind == TY_PARAM) {
        if (out)
            *out = t->decl;
        return true;
    }
    if (t->elem && find_param_owner(t->elem, out))
        return true;
    for (i = 0; i < t->n; i++)
        if (t->kids && find_param_owner(t->kids[i], out))
            return true;
    return false;
}

static void infer_call_targs(CallState *cs, const HirDef *def) {
    Bld *b = cs->b;
    TyCtx *tc = (b && b->cx) ? b->cx->tc : NULL;
    Arena *a = call_arena(b);
    uint32_t i, pi = 0, nparams = 0, nt = 0;
    Subst sb;
    Decl owner = NULL;
    bool have_owner = false;

    if (!tc || !a || !def || cs->targs.n > 0)
        return;
    for (i = 0; i < def->as.fn.params.n; i++) {
        const HirDef *p = def->as.fn.params.v[i];

        if (p && p->kind == DK_TPARAM)
            nt++;
        else if (p && p->kind == DK_PARAM)
            nparams++;
    }
    if (!nt) {
        for (i = 0; i < def->as.fn.gen.params.n; i++)
            if (def->as.fn.gen.params.v[i] &&
                def->as.fn.gen.params.v[i]->kind == DK_TPARAM)
                nt++;
    }
    if (!nt || !nparams)
        return;
    subst_init(&sb, a);
    for (i = 0; i < def->as.fn.params.n && pi < cs->args.n; i++) {
        const HirDef *p = def->as.fn.params.v[i];
        const Type *pty, *aty;

        if (!p || p->kind != DK_PARAM)
            continue;
        pty = p->ty ? p->ty : (p->as.local.ty ? p->as.local.ty->ty : NULL);
        aty = cs->args.v[pi].ty;
        pi++;
        if (!pty || !aty)
            continue;
        if (!have_owner)
            have_owner = find_param_owner(pty, &owner);
        if (have_owner)
            (void)ty_match(tc, pty, aty, owner, &sb);
    }
    if (!have_owner)
        return;
    for (i = 0; i < nt; i++) {
        const TyArg *ta = subst_get(&sb, owner, i);

        if (ta && ta->k == TA_TYPE && ta->ty)
            add_targ(cs, ta->ty);
        else {
            cs->targs.n = 0;
            return;
        }
    }
}

/* Resolve an abstract method call `x.m(...)` where x has type parameter
   type: the operation comes from a protocol fact in the enclosing body's
   environment (`where R(T)`), whose first argument is that parameter. */
static const HirDef *req_op_by_param(CallState *cs, const Type *recvty, Sym name) {
    Bld *b = cs ? cs->b : NULL;
    GenCtx *g = (b && b->cx) ? b->cx->gen : NULL;
    const Env *env;
    const Type *want;
    uint32_t i, k;

    if (!g || !name || !recvty)
        return NULL;
    want = ty_prune(recvty);
    while (want && (want->kind == TY_REF || want->kind == TY_MUT ||
                    want->kind == TY_OWN || want->kind == TY_GC ||
                    want->kind == TY_SLICE || want->kind == TY_SLICE_MUT))
        want = ty_prune(want->elem);
    if (!want || want->kind != TY_PARAM)
        return NULL;
    if (b->fn && b->cx && b->cx->sema)
        env = gen_body_env(g, genh_decl(b->fn));
    else
        env = gen_env(g);
    if (!env)
        return NULL;
    for (i = 0; i < env->nfacts; i++) {
        const Pred *f = &env->facts[i];
        const Req *r = f ? req_get(g, f->req) : NULL;
        int oi;
        const Type *a0;

        if (!r || f->nargs < 1 || !f->args || !f->args[0])
            continue;
        oi = req_op_index(r, name);
        if (oi < 0 || (uint32_t)oi >= r->nops || !r->ops[oi].def)
            continue;
        a0 = ty_prune(f->args[0]);
        if (a0 == want ||
            (a0 && a0->kind == TY_PARAM && a0->decl == want->decl &&
             a0->idx == want->idx)) {
            for (k = 0; k < r->nops; k++)
                if ((int)k == oi)
                    return (const HirDef *)r->ops[k].def;
        }
    }
    return NULL;
}

static void lower_hx_call(CallState *cs, const HirExpr *call, SirPlace dest) {
    Bld *b = cs->b;
    const HirExpr *callee = call->a;
    const HirDef *def = NULL;
    bool direct = false;
    bool allow_act = true;
    SirCallee cal;
    uint32_t i, start = 0, extra = 0, nlist = call->list.n;

    if (!callee) {
        cs->dead = true;
        return;
    }
    if (callee->kind == HX_MEMBER) {
        int mid = vec_method_id(b, callee);

        if (mid >= 0) {
            lower_vec_call(cs, call, callee, mid, dest);
            return;
        }
        if (callee->name && !callee->def &&
            strcmp(intern_str_any(callee->name), "from_bytes") == 0 &&
            nlist == 1) {
            SirOperand op = eval_arg(cs, call->list.v[0], true);
            if (!cs->dead && dest.id != SIR_NONE) {
                SirOperand *ops = (SirOperand *)arena_alloc(call_arena(b), sizeof *ops);
                SirStmt st;
                ops[0] = op;
                memset(&st, 0, sizeof st);
                st.kind = ST_ASSIGN;
                st.org = bld_origin(b, call);
                st.u.assign.dst = dest;
                st.u.assign.rv.kind = RV_USE;
                st.u.assign.rv.ty = call->ty;
                st.u.assign.rv.n = 1;
                st.u.assign.rv.ops = ops;
                bld_emit(b, st);
            }
            return;
        }
    }
    if ((callee->kind == HX_DEF || callee->kind == HX_QUAL || callee->kind == HX_MEMBER) &&
        callee->def && def_is_fn_like(callee->def)) {
        def = callee->def;
        direct = true;
    } else if ((callee->kind == HX_MEMBER || callee->kind == HX_QUAL) && callee->name) {
        const HirDef *rq = (callee->def && callee->def->kind == DK_REQ) ? callee->def
                         : (callee->a && callee->a->def && callee->a->def->kind == DK_REQ) ? callee->a->def
                         : NULL;
        if (rq) {
            uint32_t j;

            for (j = 0; j < rq->as.req.ops.n; j++) {
                const HirDef *opd = rq->as.req.ops.v[j];

                if (opd && opd->name == callee->name) {
                    def = opd;
                    direct = true;
                    break;
                }
            }
            /* A prelude or interface protocol stub has no parsed
               operation list on its HirDef; the collected Req is the
               authority and names the operation declaration for lowering. */
            if (!def && b && b->cx && b->cx->gen) {
                GenCtx *g = b->cx->gen;
                ReqId rid = req_by_decl(g, rq);
                const Req *r;

                if (!rid)
                    rid = gen_collect_req(g, rq);
                r = rid ? req_get(g, rid) : NULL;
                if (r) {
                    for (j = 0; j < r->nops; j++) {
                        if (r->ops[j].name == callee->name && r->ops[j].def) {
                            def = (const HirDef *)r->ops[j].def;
                            direct = true;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (direct) {
        IntrinId iid = def_intrin(def);

        /* Intrinsic calls and ordinary direct calls share the explicit
         * type/const argument handling below. */
        /* Leading explicit type/const arguments of a generic call: the
         * compiler decides by count (Q109); skip them and collect type args.
         * A method's member call has its receiver at index 0, an
         * associated/qualified call does not. */
        if (def->kind != DK_REQ_OP && !def_is_variadic(def)) {
            uint32_t vc = def_value_params(def);

            if (nlist > vc)
                extra = nlist - vc;
        }
        if (extra && def->kind == DK_METHOD && nlist > 0) {
            const HirExpr *first = call->list.v[0];
            bool first_is_ty = first &&
                (first->kind == HX_TYPE ||
                 (first->def && (first->def->kind == DK_PRIM ||
                                 first->def->kind == DK_STRUCT ||
                                 first->def->kind == DK_ENUM ||
                                 first->def->kind == DK_UNION ||
                                 first->def->kind == DK_ALIAS ||
                                 first->def->kind == DK_TPARAM)));

            if (first && !first_is_ty)
                start = 1;
        }
        if (callee->kind == HX_MEMBER && def->kind == DK_REQ_OP &&
            callee->a && is_type_designator(callee->a)) {
            /* `T.op(...)` on a type parameter: the designator supplies the
               protocol's type argument, not a value receiver. */
            if (cs->targs.n == 0)
                add_targ(cs, designator_type(b, callee->a));
        } else if (callee->kind == HX_MEMBER && def->kind == DK_REQ_OP &&
                   callee->a &&
                   !(callee->a->def && (callee->a->def->kind == DK_REQ ||
                                        callee->a->def->kind == DK_MODULE ||
                                        callee->a->def->kind == DK_TPARAM))) {
            SirOperand recv = eval_arg(cs, callee->a, allow_act);
            if (cs->dead)
                return;
            if (recv.kind == SO_MOVE && recv.ty && recv.ty->kind == TY_MUT)
                recv.flags |= SOF_REBORROW;
            vec_push(&cs->args, recv);
        }
        {
        uint32_t val_idx = 0;
        for (i = 0; i < nlist; i++) {
            const HirExpr *arg = call->list.v[i];
            SirOperand op;

            if (extra && i >= start && i < start + extra) {
                const Type *ta = arg ? hir_type_arg(arg) : NULL;

                if (ta)
                    add_targ(cs, ta);
                else if (arg && arg->cterm)
                    add_carg(cs, arg->cterm);
                continue;
            }
            if (!arg)
                continue;
            if (arg->kind == HX_TYPE ||
                (def->kind == DK_REQ_OP && hir_type_arg(arg))) {
                add_targ(cs, hir_type_arg(arg));
                continue;
            }
            if (def_param_is_ghost(def, val_idx++))
                continue;
            op = eval_arg(cs, arg, allow_act);
            if (cs->dead)
                return;
            vec_push(&cs->args, op);
        }
        }
        if (cs->targs.n == 0 && call->tyargs.n > 0) {
            uint32_t ti;

            for (ti = 0; ti < call->tyargs.n; ti++) {
                const HirTy *ht = call->tyargs.v[ti];

                if (ht && ht->ty)
                    add_targ(cs, ht->ty);
            }
        }
        if (iid < IN_COUNT) {
            cal = intrinsic_callee(cs, iid);
        } else {
            if (cs->cargs.n == 0 && call->nctargs > 0) {
                uint32_t ci;

                for (ci = 0; ci < call->nctargs; ci++)
                    add_carg(cs, call->ctargs[ci]);
            }
            if (cs->targs.n == 0)
                infer_call_targs(cs, def);
            cal = fn_callee(def);
            set_targs(cs, &cal);
        }
        finish_call(cs, cal, dest, call, false);
        return;
    }

    /* Abstract protocol-op call: either `Req.op(args...)` (HX_QUAL/HX_MEMBER
     * whose def was not attached or is DK_REQ) or `x.op(args...)` on a TY_PARAM
     * receiver (HX_MEMBER with !callee->def). Lower as CL_FN (same as
     * lower_reqcall) instead of falling through to CL_INDIRECT with SIR_NONE. */
    {
        bool req_like = false;

        if (callee->kind == HX_QUAL)
            req_like = true;
        else if (callee->kind == HX_MEMBER && callee->a) {
            const HirDef *ad = callee->a->def;
            const Type *rt = callee->a->ty ? ty_prune(callee->a->ty) : NULL;

            /* `E.from_int(x)` is the builtin plain-enum associated call:
               it has no procedure declaration and is not an indirect call
               through a member value; leave it on the pre-existing generic
               call path (the legacy emitter lowers the builtin) instead of
               misbuilding it as an indirect call with an absent callee. */
            if (ad && (ad->kind == DK_TPARAM || ad->kind == DK_REQ ||
                       ad->kind == DK_ENUM))
                req_like = true;
            else if (rt && rt->kind == TY_PARAM)
                req_like = true;
        }
        /* Only a protocol operation reached through a type parameter or
           protocol name is this abstract form; a method/value call such as
           `(*p).callback(args)` on a struct field with no attached def is an
           ordinary indirect call of the member value. */
        if (!direct && !callee->def && req_like &&
            (callee->kind == HX_MEMBER || callee->kind == HX_QUAL)) {
            const HirDef *opdef = NULL;

            if (callee->kind == HX_MEMBER && callee->a && callee->a->def &&
                callee->a->def->kind == DK_REQ && callee->name)
                opdef = req_op_lookup(cs, callee->a->def, callee->name);
            else if (callee->kind == HX_QUAL && callee->def &&
                     callee->def->kind == DK_REQ_OP)
                opdef = callee->def;
            if (callee->kind == HX_MEMBER && callee->a &&
                is_type_designator(callee->a)) {
                if (cs->targs.n == 0)
                    add_targ(cs, designator_type(b, callee->a));
            } else if (callee->kind == HX_MEMBER && callee->a &&
                       !(callee->a->def && (callee->a->def->kind == DK_REQ ||
                                            callee->a->def->kind == DK_MODULE ||
                                            callee->a->def->kind == DK_TPARAM))) {
            SirOperand recv = eval_arg(cs, callee->a, allow_act);
            if (cs->dead)
                return;
            if (recv.kind == SO_MOVE && recv.ty && recv.ty->kind == TY_MUT)
                recv.flags |= SOF_REBORROW;
            vec_push(&cs->args, recv);
        }
        for (i = 0; i < nlist; i++) {
            const HirExpr *arg = call->list.v[i];
            SirOperand op;
            SirTy ta;

            if (!arg)
                continue;
            /* Explicit operation type arguments arrive as HX_TYPE, or as a
               qualified type name (`Hash.hash(ByteLog,...)`) that the
               parser kept as HX_QUAL; both are type arguments, not values. */
            ta = hir_type_arg(arg);
            if (arg->kind == HX_TYPE || ta) {
                add_targ(cs, ta);
                continue;
            }
            op = eval_arg(cs, arg, allow_act);
            if (cs->dead)
                return;
            if (op.kind == SO_MOVE && op.ty && op.ty->kind == TY_MUT)
                op.flags |= SOF_REBORROW;
            vec_push(&cs->args, op);
        }
        if (!opdef && callee->kind == HX_MEMBER && callee->name &&
            cs->args.n > 0 && !is_type_designator(callee->a))
            opdef = req_op_by_param(cs, cs->args.v[0].ty, callee->name);
        memset(&cal, 0, sizeof cal);
        if (opdef)
            cal = fn_callee(opdef);
        else {
            cal.kind = CL_FN;
            cal.decl = SIR_NONE;
        }
        set_targs(cs, &cal);
        finish_call(cs, cal, dest, call, false);
        return;
    }
    }

    /* Indirect call: the callee expression is evaluated first (Q81). */
    {
        SirOperand fnval = bld_operand(b, callee);

        if (b->cur == SIR_NONE) {
            cs->dead = true;
            return;
        }
        for (i = 0; i < nlist; i++) {
            const HirExpr *arg = call->list.v[i];
            SirOperand op;

            if (!arg)
                continue;
            if (arg->kind == HX_TYPE) {
                add_targ(cs, hir_type_arg(arg));
                continue;
            }
            op = eval_arg(cs, arg, true);
            if (cs->dead)
                return;
            vec_push(&cs->args, op);
        }
        memset(&cal, 0, sizeof cal);
        cal.kind = CL_INDIRECT;
        cal.decl = SIR_NONE;
        cal.fnval = fnval;
        set_targs(cs, &cal);
        finish_call(cs, cal, dest, call, false);
    }
}

void bld_call(Bld *b, const struct HirExpr *call, SirPlace dest) {
    CallState cs;

    if (!b || !b->body || !call || b->cur == SIR_NONE)
        return;
    memset(&cs, 0, sizeof cs);
    cs.b = b;
    if (call->kind == HK_REQCALL)
        lower_reqcall(&cs, call, dest);
    else if (call->kind == HX_CALL)
        lower_hx_call(&cs, call, dest);
    call_state_free(&cs);
}
