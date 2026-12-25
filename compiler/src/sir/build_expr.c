/* The HIR -> SIR dispatcher (compiler/docs/sir.md "Builder rules";
 * spec/borrow-checker.md §10.1; spec/language.md §7.5, §8.2).
 *
 * `bld_expr`, `bld_stmt` and `bld_block` are the one place that looks at a
 * typed HIR node's kind and routes it to the builder that owns that
 * construct. Every other builder file implements one entry point and is
 * called only from here (except `bld_defer_copy`, called from `bld_exit`).
 *
 * Expression dispatch:
 *   - literals, compile-time values, places and borrows are read as
 *     operands (`bld_operand`/`bld_expr_into`); a discarded place value is
 *     materialised in a temporary so its copy/move and drop are visible;
 *   - unary/binary/operators, casts, aggregates, sizeof/alignof and the
 *     `box`/`box_zeroed` builtins go to `bld_agg`;
 *   - calls and protocol calls go to `bld_call`, except the two builtins
 *     that are not ordinary calls: `trap`/`unreachable` lower as `TM_TRAP`
 *     in `bld_ctrl`, and `box`/`box_zeroed` are `RV_BOX` in `bld_agg`;
 *   - `if`, `match`, value blocks/`?`, closures and borrows go to their
 *     builders (`bld_if`, `bld_match`, `bld_ctrl`, `bld_closure`,
 *     `bld_borrow`);
 *   - typeck core kinds are lowered here: `HK_COERCE` is transparent for a
 *     reborrow and an `RV_CAST` for every other coercion, `HK_TEMP` forwards
 *     to its owner expression, `HK_DEREF_BI`/`HK_INDEX_BI`/`HK_FIELD_TUPLE`
 *     are places, and `HK_REQCALL`/`HK_VARIANT`/`HK_CLOSURE_CORE` go to the
 *     call/aggregate/closure builders;
 *   - a HIR extension kind (>= HK_EXT_BASE) is looked up in the table filled
 *     by `bld_register_ext`; an unregistered extension kind is an internal
 *     error (`bld_ice`, aborting with E399, like the typeck verifier);
 *   - the remaining kinds (`HX_TYPE`, `HX_ERR`, `HX_QUOTE`, sugar that typeck
 *     must have eliminated, `HX_OTHER`) are not values; an error node is a
 *     no-op, an annotation-only `HX_TYPE` is skipped, and a kind that cannot
 *     reach a well-typed runtime body is an internal error.
 *
 * Statement dispatch:
 *   - `HS_EXPR`, `HS_ASSIGN`, `HS_IF`, `HS_BLOCK`, `HS_UNSAFE` and
 *     `HS_RETURN` open a `BS_STMT_TEMP` scope for the statement's
 *     temporaries (spec/language.md §7.5, Q140);
 *   - `HS_LET` owns its own temporary scoping: the binding's locals are
 *     registered in the enclosing block scope, never in the statement
 *     temporary scope, so they live to the end of the block;
 *   - `HS_WHILE`, the C `for`, `HS_FOR` (range/element form), `HS_MATCH`
 *     and `HS_LABEL` open their own scopes in the loop/match builders;
 *   - `HS_DEFER` registers its body on the enclosing scope and must not be
 *     wrapped in a temporary scope;
 *   - `HS_GOTO` and `HS_LABEL` go to the borrowck goto builder (build_goto.c),
 *     which defines label targets and delegates a labelled loop to
 *     `bld_loop`. An `HS_LABEL` is dispatched even when the fall-through
 *     path is unreachable, because a forward `goto` can target it.
 *
 * An `HS_IF` statement keeps its branches as `HirBlock *` while `bld_if`
 * takes an `HX_IF` whose branches are expressions. The dispatcher presents
 * the statement as an `HX_IF` over two stack `HX_BLOCK` nodes, so the one
 * `if` lowering serves both forms.
 *
 * `bld_block` pushes one `BS_BLOCK` scope around the statement list and the
 * tail. A tail value is written straight into `dst` (the caller's result
 * temporary or `_0`), then the block scope exits; because no temporary scope
 * is opened here, tail temporaries belong to the enclosing statement.
 *
 * Known interface gaps (reported with this task, not worked around by
 * editing the shared header):
 *   - `HK_VIEW` (a range-index slice/str view) has no SIR rvalue or builder
 *     and no place representation. The dispatcher evaluates the base place
 *     and the two bounds for their side effects and records an opaque
 *     constant of the view type, preserving the `HK_VIEW` node in
 *     `SirOrigin.hexpr` for lower; a closer lowering needs a header/SIR kind.
 *   - A non-place item designator (a function or method used as a value)
 *     has no SIR rvalue; it lowers to an opaque constant of the function
 *     type with the designator in the origin, like `sizeof`.
 *   - `bld_closure`, `bld_goto_stmt` and the intrinsic table
 *     accessors (intrin.c) are implemented in their own files; the
 *     dispatcher calls them as the interfaces require.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sirbuild.h"
#include "sir/intrin.h"

#include "check/check.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "syntax/ast.h"

/* ---- extension table ---- */

typedef struct BldExtRow {
    uint32_t kind;
    BldExtFn fn;
} BldExtRow;

/* Insertion-ordered; lookup is by exact kind. The table is process-wide
 * because `bld_register_ext` takes no builder/session argument and conc/dyn
 * install their rows once at session init. The storage is reachable from a
 * static root for the whole process, so the leak checker treats it as live. */
static BldExtRow *bld_ext_rows;
static size_t bld_ext_n, bld_ext_cap;

static BldExtFn bld_ext_find(uint32_t kind) {
    size_t i;

    for (i = 0; i < bld_ext_n; i++)
        if (bld_ext_rows[i].kind == kind)
            return bld_ext_rows[i].fn;
    return NULL;
}

void bld_register_ext(uint32_t hir_kind, BldExtFn fn) {
    size_t i, need, cap;
    BldExtRow *rows;

    if (hir_kind < (uint32_t)HK_EXT_BASE)
        return;                         /* only the extension range */
    for (i = 0; i < bld_ext_n; i++) {
        if (bld_ext_rows[i].kind != hir_kind)
            continue;
        if (!fn) {                      /* NULL unregisters the kind */
            bld_ext_rows[i] = bld_ext_rows[bld_ext_n - 1u];
            bld_ext_n--;
        } else {
            bld_ext_rows[i].fn = fn;    /* re-registration: last one wins */
        }
        return;
    }
    if (!fn)
        return;
    need = bld_ext_n + 1u;
    if (need > bld_ext_cap) {
        cap = base_cap_grow(bld_ext_cap, need, sizeof *bld_ext_rows,
                            "SIR extension table");
        rows = base_realloc_n(bld_ext_rows, cap, sizeof *rows,
                              "SIR extension table");
        bld_ext_rows = rows;
        bld_ext_cap = cap;
    }
    bld_ext_rows[bld_ext_n].kind = hir_kind;
    bld_ext_rows[bld_ext_n].fn = fn;
    bld_ext_n = need;
}

/* ---- internal error ---- */

_Noreturn static void bld_ice(const Bld *b, const HirExpr *e, const char *what,
                              uint32_t kind) {
    Pos at = e ? e->pos : (Pos){ 0u, 0u };

    (void)b;
    fprintf(stderr,
            "sir builder: internal error [E399] at file %u offset %u: "
            "unhandled %s kind %u\n",
            (unsigned)at.file, (unsigned)at.off, what, (unsigned)kind);
    abort();
}

/* ---- small helpers ---- */

static Arena *bld_arena(const Bld *b) {
    if (b && b->body && b->body->arena)
        return b->body->arena;
    return b ? b->a : NULL;
}

static bool bld_ty_void(const Bld *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->kind || !ty)
        return false;
    return b->tv->kind(b->tv->cx, ty) == STK_VOID;
}

static bool bld_ty_needs_drop(const Bld *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->needs_drop || !ty)
        return false;
    return b->tv->needs_drop(b->tv->cx, ty);
}

static SirPlace bld_absent_place(void) {
    SirPlace p;

    memset(&p, 0, sizeof p);
    p.base = PB_LOCAL;
    p.id = SIR_NONE;
    return p;
}

/* A statement temporary scope. Control-flow builders pop the scopes they
 * leave (`bld_exit`), so the matching pop must check that our scope is still
 * open rather than popping an enclosing one. */
static size_t bld_temp_begin(Bld *b) {
    bld_scope_push(b, BS_STMT_TEMP, SIR_NONE);
    return b->scopes.n;
}

static void bld_temp_end(Bld *b, size_t open_depth) {
    if (b && b->scopes.n == open_depth)
        bld_scope_pop(b);
}

/* `dst` is the place that receives the value; a discarded non-void call
 * writes its result into a temporary of the current temp scope so the
 * value's drop is visible (an absent destination has no owner). */
static void bld_call_into(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirPlace dest = bld_absent_place();

    if (dst) {
        dest = *dst;
    } else if (e->ty && !bld_ty_void(b, e->ty)) {
        SirLocal t = bld_temp(b, e->ty, e);

        if (t != SIR_NONE)
            dest = sir_place_local(b->body, t);
    }
    bld_call(b, e, dest);
}

/* Assign an opaque constant of E's type to *dst (or a fresh temp when the
 * value is discarded). The HIR node stays in the statement origin for the
 * emitter; this is the same representation build_agg.c uses for `sizeof` and
 * omitted zero fields. */
static void bld_opaque_value(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirPlace place;
    SirOperand *ops;
    SirStmt st;
    Arena *a;

    if (!b || !b->body || !e)
        return;
    if (dst) {
        place = *dst;
    } else {
        SirLocal t = bld_temp(b, e->ty, e);

        if (t == SIR_NONE)
            return;
        place = sir_place_local(b->body, t);
    }
    a = bld_arena(b);
    if (!a)
        return;
    ops = (SirOperand *)arena_alloc(a, sizeof *ops);
    if (!ops)
        return;
    memset(ops, 0, sizeof *ops);
    ops[0].kind = SO_CONST;
    ops[0].ty = e->ty;
    ops[0].k = NULL;                    /* opaque; the origin names the node */
    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = bld_origin(b, e);
    st.u.assign.dst = place;
    st.u.assign.rv.kind = RV_USE;
    st.u.assign.rv.ty = e->ty;
    st.u.assign.rv.n = 1;
    st.u.assign.rv.ops = ops;
    bld_emit(b, st);
}

/* ---- expression classification ---- */

static bool bld_is_const_kind(uint32_t k) {
    switch (k) {
    case HX_INT:
    case HX_FLOAT:
    case HX_STR:
    case HX_CHAR:
    case HX_BOOL:
    case HX_NULL:
    case HX_DURATION:
    case HX_CTVAL:
    case HX_CTBYTES:
        return true;
    default:
        return false;
    }
}

static bool bld_is_borrow_kind(uint32_t k) {
    return k == HX_BORROW || k == HK_BORROW_CORE;
}

/* The predicate build_operand.c uses for a direct operand (its static
 * is_direct_operand): constant, borrow, place, or a reborrow coercion. The
 * dispatcher must agree with it exactly, because `bld_expr_into` sends every
 * other kind back to `bld_expr`. */
static bool bld_is_direct_operand(Bld *b, const HirExpr *e) {
    const HirCore *c;

    if (!e)
        return false;
    if (bld_is_const_kind(e->kind) || bld_is_borrow_kind(e->kind))
        return true;
    if (e->kind == HX_MEMBER && bld_is_len_member(b, e))
        return false;
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def &&
               (e->def->kind == DK_VAR || e->def->kind == DK_CONST ||
                e->def->kind == DK_CPARAM);
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD);
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return true;
    case HX_UNARY:
        return e->op == (uint32_t)UN_DEREF;
    case HK_COERCE:
        c = hir_core(e);
        return c && c->kind == HK_COERCE &&
               c->u.coerce.co_kind == CO_REBORROW &&
               (c->u.coerce.operand ? 1 : e->a != NULL);
    default:
        return false;
    }
}

/* A place expression whose operand read is lowered through `bld_place`; used
 * by the range-view fallback to walk the base without moving it. */
static bool bld_is_place_hir(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
    case HK_TEMP:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def &&
               (e->def->kind == DK_VAR || e->def->kind == DK_CONST ||
                e->def->kind == DK_LOCAL || e->def->kind == DK_PARAM ||
                e->def->kind == DK_FIELD);
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD);
    case HX_UNARY:
        return e->op == (uint32_t)UN_DEREF;
    default:
        return false;
    }
}

/* Evaluate a direct operand with a discarded result. Constants have no
 * effect; a borrow must still form its loan/temp; a place value read is
 * materialised in a temp so a non-Copy move and its drop are recorded. */
static void bld_discard_direct(Bld *b, const HirExpr *e) {
    SirPlace tp;
    SirLocal t;

    if (!b || !e)
        return;
    if (bld_is_const_kind(e->kind))
        return;
    if (bld_is_borrow_kind(e->kind)) {
        (void)bld_borrow(b, e);
        return;
    }
    if (!b->body)
        return;
    t = bld_temp(b, e->ty, e);
    if (t == SIR_NONE)
        return;
    tp = sir_place_local(b->body, t);
    bld_expr_into(b, e, tp);
}

/* ---- calls: the three special callees ---- */

static const HirDef *bld_call_def(const HirExpr *e) {
    const HirDef *d = NULL;
    const HirExpr *cal;

    if (!e || e->kind != HX_CALL)
        return NULL;
    cal = e->a;
    if (cal) {
        switch (cal->kind) {
        case HX_DEF:
        case HX_QUAL:
        case HX_MEMBER:
            d = cal->def;
            break;
        default:
            break;
        }
    }
    if (!d)
        d = e->def;
    return d;
}

/* Same test as build_ctrl.c's ctrl_trap_kind: only the compiled prelude
 * declaration of that name is the builtin call. */
static int bld_trap_kind(const HirExpr *e) {
    const HirDef *d;
    const char *nm;

    if (!e || e->kind != HX_CALL)
        return -1;
    d = bld_call_def(e);
    if (!d || d->kind != DK_FN || !d->unit || !d->unit->provided || !d->name)
        return -1;
    nm = intern_str_any(d->name);
    if (!nm)
        return -1;
    if (strcmp(nm, "trap") == 0)
        return 1;
    if (strcmp(nm, "unreachable") == 0)
        return 0;
    return -1;
}

/* Same test as build_agg.c's agg_box_kind. */
static bool bld_box_call(const Bld *b, const HirExpr *e, bool *zeroed) {
    const HirExpr *cal;
    const HirDef *d;
    const char *nm;

    if (!e || e->kind != HX_CALL || !e->a)
        return false;
    cal = e->a;
    if (cal->kind != HX_DEF && cal->kind != HX_QUAL)
        return false;
    d = cal->def;
    if (!d || !d->name || !b || !b->cx || !b->cx->sema || !b->cx->sema->in)
        return false;
    nm = intern_str(b->cx->sema->in, d->name, NULL);
    if (!nm)
        return false;
    if (strcmp(nm, "box") == 0) {
        *zeroed = false;
        return true;
    }
    if (strcmp(nm, "box_zeroed") == 0) {
        *zeroed = true;
        return true;
    }
    return false;
}

/* ---- typeck core kinds ---- */

/* `HK_COERCE`: a reborrow is an operand property (build_operand.c reads it);
 * every other coercion is a cast rvalue. A synthesized HX_CAST over the
 * coercion's operand reuses build_agg.c's cast lowering: the target type is
 * the coercion's type, so CO_DYN becomes SCK_DYN and the rest SCK_OTHER
 * (numeric/borrow conversions already have their own HX_CAST node). */
static void bld_coerce(Bld *b, const HirExpr *e, SirPlace *dst) {
    const HirCore *c = hir_core(e);
    const HirExpr *operand;

    if (!c || c->kind != HK_COERCE) {
        if (bld_is_direct_operand(b, e)) {
            if (dst)
                bld_expr_into(b, e, *dst);
            else
                bld_discard_direct(b, e);
            return;
        }
        bld_ice(b, e, "coercion expression", e->kind);
    }
    operand = c->u.coerce.operand ? c->u.coerce.operand : e->a;
    if (c->u.coerce.co_kind == CO_REBORROW) {
        if (dst) {
            bld_expr_into(b, e, *dst);
        } else {
            SirLocal t = bld_temp(b, e->ty, e);

            if (t != SIR_NONE)
                bld_expr_into(b, e, sir_place_local(b->body, t));
        }
        return;
    }
    if (!operand) {
        /* No operand: nothing to read. Keep total for an error node. */
        return;
    }
    {
        HirExpr cast = *e;

        cast.kind = (uint32_t)HX_CAST;
        cast.a = (HirExpr *)operand;
        bld_agg(b, &cast, dst);
    }
}

/* `HK_VIEW`: no SIR rvalue exists for a range-index view (header gap). Walk
 * the base place and both bounds for their effects, then store an opaque
 * constant of the view type with the HK_VIEW node in the origin. */
static void bld_view(Bld *b, const HirExpr *e, SirPlace *dst) {
    const HirCore *c = hir_core(e);
    bool excl = false;

    if (c && c->kind == HK_VIEW) {
        excl = c->u.view.excl;
        if (c->u.view.lo)
            (void)bld_operand(b, c->u.view.lo);
        if (c->u.view.hi)
            (void)bld_operand(b, c->u.view.hi);
    }
    if (e->a) {
        if (bld_is_place_hir(e->a))
            (void)bld_place(b, e->a, excl ? BA_EXCL : BA_SHARED);
        else
            bld_expr(b, e->a, NULL);
    }
    bld_opaque_value(b, e, dst);
}

/* ---- expression entry point ---- */

void bld_expr(Bld *b, const struct HirExpr *e, SirPlace *dst) {
    uint32_t k;

    if (!b || !e)
        return;
    if (b->cur == SIR_NONE)
        return;                         /* unreachable code is not lowered */
    k = e->kind;

    /* Extension kinds are looked up before the built-in switch: the range
     * starts at HK_EXT_BASE, above every sema/typeck kind. */
    if (k >= (uint32_t)HK_EXT_BASE) {
        BldExtFn fn = bld_ext_find(k);

        if (!fn)
            bld_ice(b, e, "extension expression", k);
        fn(b, e, dst);
        return;
    }

    if (bld_is_direct_operand(b, e)) {
        if (dst) {
            bld_expr_into(b, e, *dst);
        } else if (bld_is_const_kind(e->kind)) {
            /* A discarded constant has no side effect. */
        } else {
            bld_discard_direct(b, e);
        }
        return;
    }

    switch (k) {
    case HX_LOCAL:
        /* Normally caught by the direct-operand branch above; kept total for
         * a node reached with a missing definition (an error-program body is
         * not built, so this is only a defensive no-op). */
        if (!e->def)
            return;
        if (dst)
            bld_expr_into(b, e, *dst);
        else
            bld_discard_direct(b, e);
        return;
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *d = e->def;

        if (d && (d->kind == DK_LOCAL || d->kind == DK_PARAM)) {
            /* A resolved local kept in an item-shaped node: present it as
             * the place node build_place/build_operand know. */
            HirExpr local = *e;

            local.kind = (uint32_t)HX_LOCAL;
            if (dst)
                bld_expr_into(b, &local, *dst);
            else
                bld_discard_direct(b, &local);
            return;
        }
        if (k == (uint32_t)HX_QUAL &&
            ((d && d->kind == DK_FIELD) ||
             (!d && e->a && e->name))) {
            /* `base.field` kept as a qualified name: a field place. */
            HirExpr mem = *e;

            mem.kind = (uint32_t)HX_MEMBER;
            if (dst)
                bld_expr_into(b, &mem, *dst);
            else
                bld_discard_direct(b, &mem);
            return;
        }
        /* A non-place item designator (function, method, foreign name):
         * no SIR rvalue carries the symbol; keep it in the origin. */
        bld_opaque_value(b, e, dst);
        return;
    }
    case HX_MEMBER:
        /* A built-in `.len` is a length rvalue, not a field place. */
        if (bld_is_len_member(b, e)) {
            bld_agg(b, e, dst);
            return;
        }
        /* A method designator is a function value, not a field place. */
        if (e->def && e->def->kind == DK_METHOD) {
            bld_opaque_value(b, e, dst);
            return;
        }
        if (dst)
            bld_expr_into(b, e, *dst);
        else
            bld_discard_direct(b, e);
        return;
    case HX_TYPE:
        /* A type used as an argument (the call builder skips HX_TYPE
         * arguments and moves them to targs); it has no run-time value. */
        return;
    case HX_ERR:
        return;                         /* error recovery placeholder */
    case HX_UNARY:
        /* `*p` (and the operator borrow forms typeck rewrites) are places; the
         * remaining unary operators are arithmetic/logic rvalues. */
        if (e->op == (uint32_t)UN_DEREF) {
            if (dst)
                bld_expr_into(b, e, *dst);
            else
                bld_discard_direct(b, e);
            return;
        }
        bld_agg(b, e, dst);
        return;
    case HX_BINARY:
    case HX_CAST:
    case HX_ARRAY:
    case HX_TUPLE:
    case HX_STRUCTLIT:
    case HX_SIZEOF:
    case HX_ALIGNOF:
    case HK_VARIANT:
        bld_agg(b, e, dst);
        return;
    case HX_CALL:
        if (bld_trap_kind(e) >= 0) {
            bld_ctrl(b, NULL, e, dst);
            return;
        }
        {
            bool zeroed = false;

            if (bld_box_call(b, e, &zeroed)) {
                bld_agg(b, e, dst);
                return;
            }
        }
        bld_call_into(b, e, dst);
        return;
    case HK_REQCALL:
        bld_call_into(b, e, dst);
        return;
    case HX_IF:
        bld_if(b, e, dst);
        return;
    case HX_MATCH:
        bld_match(b, e, dst);
        return;
    case HX_BLOCK:
    case HX_TRY:
        /* Value blocks, `unsafe {... }` in expression position and a
         * residual `?` all belong to build_ctrl.c. */
        bld_ctrl(b, NULL, e, dst);
        return;
    case HX_CLOSURE:
    case HK_CLOSURE_CORE:
        bld_closure(b, e, dst);
        return;
    case HK_COERCE:
        bld_coerce(b, e, dst);
        return;
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        /* The direct-operand branch above handles these when they are
         * operands; a call into a builder that bypasses bld_operand still
         * reaches them here as places. */
        if (dst)
            bld_expr_into(b, e, *dst);
        else
            bld_discard_direct(b, e);
        return;
    case HK_VIEW:
        bld_view(b, e, dst);
        return;
    case HK_TEMP: {
        /* An owner temporary wrapper: the temporary's owner expression is
         * the value. Borrow paths materialise the temp themselves
         * (build_borrow.c); as an ordinary value the owner is forwarded. */
        if (e->a)
            bld_expr(b, e->a, dst);
        return;
    }
    case HX_OTHER:
    case HX_QUOTE:
    case HX_OR:
    case HX_ORELSE:
    case HX_SLICEOP:
        /* typeck eliminates the sugar (`or`, `or else`, range-index) and
         * comptime-only forms cannot occur in a lowered run-time body. */
        bld_ice(b, e, "expression", k);
        return;
    default:
        bld_ice(b, e, "expression", k);
        return;
    }
}

/* ---- statements ---- */

/* Present an `HS_IF` (branches as HirBlock *) as the `HX_IF` shape build_if.c
 * takes (branches as HX_BLOCK/HX_IF expressions). */
static void bld_if_stmt(Bld *b, const HirStmt *s) {
    HirExpr then_e, else_e, e;
    size_t d;

    if (!b || !s || !s->e)
        return;
    memset(&then_e, 0, sizeof then_e);
    memset(&else_e, 0, sizeof else_e);
    memset(&e, 0, sizeof e);

    then_e.kind = (uint32_t)HX_BLOCK;
    then_e.pos = s->then ? s->then->pos : s->pos;
    then_e.block = s->then;
    else_e.kind = (uint32_t)HX_BLOCK;
    else_e.pos = s->els ? s->els->pos : s->pos;
    else_e.block = s->els;

    e.kind = (uint32_t)HX_IF;
    e.pos = s->pos;
    e.ast = s->ast;
    e.a = s->e;
    e.b = s->then ? &then_e : NULL;
    e.c = s->els ? &else_e : NULL;
    e.ty = NULL;                        /* statement position: no value */
    e.flags2 = s->flags2;

    d = bld_temp_begin(b);
    bld_if(b, &e, NULL);
    bld_temp_end(b, d);
}

/* `let`/`const`/`var` with a simple binder: the local belongs to the
 * enclosing block scope, while the initialiser's temporaries live in a
 * statement temp scope. A destructuring pattern first evaluates the
 * initialiser into a result temporary and then binds the pattern in the
 * enclosing scope. */
static void bld_let(Bld *b, const HirStmt *s) {
    const HirPat *pat = s->pat;
    const HirExpr *init = s->init;
    size_t d;

    if (!b || !b->body)
        return;
    if (!pat || pat->kind == HP_BIND || pat->kind == HP_WILD) {
        if (pat && pat->kind == HP_BIND && pat->def &&
            (pat->def->flags & DF_GHOST))
            return; /* erased ghost local */
        if (pat && pat->kind == HP_BIND && pat->def) {
            SirLocal local = bld_local_of(b, pat->def);
            SirTy lty = (local != SIR_NONE && local < b->body->nlocals)
                            ? b->body->locals[local].ty : NULL;

            if (local != SIR_NONE && local < b->body->nlocals &&
                (b->body->locals[local].bind == SIR_NONE ||
                 b->body->locals[local].bind == 0) && pat->ast)
                b->body->locals[local].bind = (HirId)pat->ast->id;
            if (local == SIR_NONE) {
                if (init) {
                    d = bld_temp_begin(b);
                    bld_expr(b, init, NULL);
                    bld_temp_end(b, d);
                }
                return;
            }
            /* bld_reg_owner syncs locals into the enclosing scope and emits
             * the binding's StorageLive before the temporary scope opens. */
            if (bld_ty_needs_drop(b, lty))
                bld_reg_owner(b, local);
            if (init) {
                SirPlace lp = sir_place_local(b->body, local);

                d = bld_temp_begin(b);
                bld_expr_into(b, init, lp);
                bld_temp_end(b, d);
            }
            return;
        }
        if (init) {
            d = bld_temp_begin(b);
            bld_expr(b, init, NULL);
            bld_temp_end(b, d);
        }
        return;
    }

    /* Destructuring `let`/`const`/`var`: the RHS result lives in a temporary
     * of the enclosing scope so the pattern binder creates the named locals
     * there; the initialiser's own temporaries end with the statement. */
    {
        SirTy ty = NULL;
        SirLocal tmp;
        SirPlace tp;

        if (init && init->ty)
            ty = init->ty;
        else if (pat->ty)
            ty = pat->ty;
        else if (s->ty)
            ty = s->ty->ty;
        tmp = bld_temp(b, ty, init);
        if (tmp == SIR_NONE)
            return;
        tp = sir_place_local(b->body, tmp);
        if (init) {
            d = bld_temp_begin(b);
            bld_expr_into(b, init, tp);
            bld_temp_end(b, d);
        }
        if (b->cur == SIR_NONE)
            return;
        bld_pat_bind(b, pat, tp, BA_VALUE);
    }
}

static void bld_asm_stmt(Bld *b, const struct HirStmt *s) {
    const HirAsm *a = s ? s->asm_s : NULL;
    SirOperand *args = NULL;
    SirLocal *outs = NULL;
    SirPlace *out_places = NULL;
    SirTy void_t = ty_prim(b->cx->tc, P_VOID);
    SirLocal ret_tmp;
    SirBlock next = SIR_NONE;
    SirTerm tm;
    bool noreturn;

    if (!a)
        return;
    noreturn = (a->opts & ASM_OPT_NORETURN) != 0;
    if (a->nops > 0) {
        args = (SirOperand *)arena_alloc(b->a, (size_t)a->nops * sizeof *args);
        outs = (SirLocal *)arena_alloc(b->a, (size_t)a->nops * sizeof *outs);
        out_places = (SirPlace *)arena_alloc(b->a, (size_t)a->nops * sizeof *out_places);
        for (uint32_t i = 0; i < a->nops; i++) {
            const HirAsmOp *op = &a->ops[i];
            SirTy ty = (op->expr && op->expr->ty) ? op->expr->ty : void_t;

            outs[i] = SIR_NONE;
            memset(&args[i], 0, sizeof args[i]);
            memset(&out_places[i], 0, sizeof out_places[i]);
            if (op->kind == HASM_OUT || op->kind == HASM_LATEOUT) {
                SirLocal tmp = bld_temp(b, ty, op->expr);

                out_places[i] = bld_place(b, op->expr, BA_EXCL);
                outs[i] = tmp;
                args[i].kind = SO_CONST;
                args[i].ty = void_t;
            } else if (op->kind == HASM_INOUT) {
                SirLocal tmp = bld_temp(b, ty, op->expr);
                SirPlace p = bld_place(b, op->expr, BA_EXCL);
                SirOperand rd;
                SirRvalue rv;
                SirStmt as;

                out_places[i] = p;
                outs[i] = tmp;
                memset(&rd, 0, sizeof rd);
                rd.kind = SO_COPY;
                rd.place = p;
                rd.ty = ty;
                memset(&rv, 0, sizeof rv);
                rv.kind = RV_USE;
                rv.ty = ty;
                rv.n = 1;
                rv.ops = (SirOperand *)arena_alloc(b->a, sizeof *rv.ops);
                *(SirOperand *)rv.ops = rd;
                memset(&as, 0, sizeof as);
                as.kind = ST_ASSIGN;
                as.org = bld_origin(b, op->expr);
                as.u.assign.dst = sir_place_local(b->body, tmp);
                as.u.assign.rv = rv;
                bld_emit(b, as);

                args[i].kind = SO_COPY;
                args[i].place = sir_place_local(b->body, tmp);
                args[i].ty = ty;
            } else {
                args[i] = bld_operand(b, op->expr);
            }
        }
    }
    ret_tmp = bld_temp(b, void_t, NULL);
    if (!noreturn)
        next = sir_new_block(b->body);
    memset(&tm, 0, sizeof tm);
    tm.kind = TM_CALL;
    tm.org = bld_origin(b, NULL);
    tm.org.pos = s->pos;
    tm.u.call.callee.kind = CL_INTRINSIC;
    tm.u.call.callee.intrinsic = (uint16_t)IN_ASM;
    tm.u.call.callee.is_unsafe = 1;
    tm.u.call.callee.diverges = noreturn ? 1 : 0;
    tm.u.call.callee.asm_desc = a;
    tm.u.call.callee.asm_outs = outs;
    tm.u.call.callee.nasm_outs = a->nops;
    tm.u.call.args = args;
    tm.u.call.nargs = a->nops;
    tm.u.call.dest = sir_place_local(b->body, ret_tmp);
    tm.u.call.target = next;
    bld_term(b, tm);
    if (noreturn)
        return;
    bld_set_cur(b, next);
    for (uint32_t i = 0; i < a->nops; i++) {
        const HirAsmOp *op = &a->ops[i];

        if (outs[i] == SIR_NONE)
            continue;
        SirTy ty = (op->expr && op->expr->ty) ? op->expr->ty : void_t;
        SirOperand rd;
        SirRvalue rv;
        SirStmt as;

        memset(&rd, 0, sizeof rd);
        rd.kind = SO_COPY;
        rd.place = sir_place_local(b->body, outs[i]);
        rd.ty = ty;
        memset(&rv, 0, sizeof rv);
        rv.kind = RV_USE;
        rv.ty = ty;
        rv.n = 1;
        rv.ops = (SirOperand *)arena_alloc(b->a, sizeof *rv.ops);
        *(SirOperand *)rv.ops = rd;
        memset(&as, 0, sizeof as);
        as.kind = ST_ASSIGN;
        as.org = bld_origin(b, op->expr);
        as.u.assign.dst = out_places[i];
        as.u.assign.rv = rv;
        bld_emit(b, as);
    }
}

void bld_stmt(Bld *b, const struct HirStmt *s) {
    size_t d;

    if (!b || !s)
        return;
    /* A label defines a jump target even when the fall-through path is
     * already terminated: a forward `goto` can make it reachable. The goto
     * builder defines the label block (and delegates a labelled loop to
     * bld_loop, which owns loop labels for break/continue). */
    if (s->kind == HS_LABEL) {
        bld_goto_stmt(b, s);
        return;
    }
    if (b->cur == SIR_NONE) {
        /* Unreachable code is not lowered, but a `defer` or owner binding
         * between a forward `goto` and its label is still lexically visible
         * to the E403 rules; build_goto.c records them. */
        bld_goto_stmt(b, s);
        return;
    }

    switch (s->kind) {
    case HS_EXPR:
        if (!s->e)
            return;
        d = bld_temp_begin(b);
        bld_expr(b, s->e, NULL);
        bld_temp_end(b, d);
        return;
    case HS_LET:
        bld_let(b, s);
        return;
    case HS_ASSIGN:
        d = bld_temp_begin(b);
        bld_assign(b, s);
        bld_temp_end(b, d);
        return;
    case HS_RETURN:
        d = bld_temp_begin(b);
        bld_ctrl(b, s, NULL, NULL);
        bld_temp_end(b, d);
        return;
    case HS_BREAK:
    case HS_CONTINUE:
        bld_ctrl(b, s, NULL, NULL);
        return;
    case HS_IF:
        bld_if_stmt(b, s);
        return;
    case HS_WHILE:
        bld_loop(b, s);
        return;
    case HS_FOR:
        /* All HS_FOR nodes are the built-in range/element `for x in e`
         * (NK_FOR_IN: binder in `def`, iterable in `e`). */
        bld_for(b, s);
        return;
    case HS_MATCH:
        if (s->e)
            bld_match(b, s->e, NULL);
        return;
    case HS_DEFER:
        /* Registration on the enclosing scope: no statement temp scope. */
        bld_defer(b, s);
        return;
    case HS_UNSAFE:
        d = bld_temp_begin(b);
        bld_ctrl(b, s, NULL, NULL);
        bld_temp_end(b, d);
        return;
    case HS_ASM:
        d = bld_temp_begin(b);
        bld_asm_stmt(b, s);
        bld_temp_end(b, d);
        return;
    case HS_GOTO:
        bld_goto_stmt(b, s);
        return;
    case HS_LABEL:
        /* Handled above, before the reachability check. */
        bld_goto_stmt(b, s);
        return;
    case HS_BLOCK:
        d = bld_temp_begin(b);
        bld_ctrl(b, s, NULL, NULL);
        bld_temp_end(b, d);
        return;
    case HS_ITEM:
        /* A local item (function, type, const...) has no run-time
         * statements here; its body is built separately. */
        return;
    case HS_WHEN_CT:
        /* `when` is expanded while the HIR is built. */
        return;
    case HS_OTHER:
    default:
        bld_ice(b, NULL, "statement", s->kind);
        return;
    }
}

/* ---- blocks ---- */

void bld_block(Bld *b, const struct HirBlock *blk, SirPlace *dst) {
    size_t open_depth;
    uint32_t i;

    if (!b || !blk)
        return;
    if (b->cur == SIR_NONE)
        return;

    bld_scope_push(b, BS_BLOCK, SIR_NONE);
    open_depth = b->scopes.n;

    for (i = 0; i < blk->stmts.n; i++) {
        const HirStmt *st = blk->stmts.v ? blk->stmts.v[i] : NULL;

        if (st)
            bld_stmt(b, st);
    }
    /* The tail's value belongs to the caller (a block result temp or `_0`);
     * its temporaries belong to the enclosing statement's temp scope. */
    if (blk->tail && b->cur != SIR_NONE)
        bld_expr(b, blk->tail, dst);

    if (b->scopes.n == open_depth)
        bld_scope_pop(b);
}
