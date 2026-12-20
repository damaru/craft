/* HIR -> SIR entry point for one function body (M5a a34).
 *
 * `sir_build_fn` creates the `SirBody`, the signature and the fixed local
 * layout the rest of the builder relies on, then hands the typed HIR body to
 * the block builder and closes the function scope:
 *
 *   _0            return slot (LF_RET), typed by the signature
 *   _1 .. _nargs  value parameters in declaration order (LF_ARG, plus LF_VAR
 *                 for a `var` parameter), typed by the signature
 *   rest          named bindings and temporaries created while building
 *
 * `_0` is created before the BS_FN scope is pushed so build_scope's storage
 * sync attributes it to the function scope and emits its StorageLive; the
 * parameters are created through `bld_local_of` inside the scope and
 * registered as owners (the scope's exit drops only parameters whose type
 * needs a drop, `bs_needs_drop`).  `_0` is deliberately not registered as an
 * owner: a returned value is moved into the caller's slot and is never
 * dropped by the callee (spec/language.md §9.2, §8.7; the drop-elaboration
 * pass owns raw drops).  The final exit sequence (drops of parameters that
 * need one, `defer` copies and `ST_STORAGE_DEAD`) is emitted by
 * `bld_scope_pop`.
 *
 * The signature is attached as `body->sig`.  SIR stores no regions, so the
 * named lifetime parameters and their bounds of the signature are the
 * universal lifetime declarations of the body (spec/borrow-checker.md
 * §10.6): the region pass derives them from `body->sig` (`nlife`,
 * `life_name`, `bound`, `implied`).  Elision is owned only by `sig_elide`, so
 * this file calls it once for the body instead of duplicating the rules.
 *
 * Globals: `SirBody.globals` is a per-body table indexed by `PB_GLOBAL`
 * places.  This file prepopulates it with every top-level `const`/`var`
 * declaration referenced anywhere in the function body (including const
 * patterns), in deterministic first-reference order, deduplicated by the
 * `HirDef *` the place builder sees (`build_place.c`'s `global_of`).  Nested
 * closure bodies are skipped: each child
 * `SirBody` has its own globals table and is built by `bld_closure`.  The
 * table is an ordinary arena array (`SirGlobal *`, `nglobals`); the place
 * builder may append a global it discovers later as long as it checks the
 * `decl` pointers first.
 *
 * `SirBody.closures` starts empty: `bld_closure` owns the child list and
 * appends each child `SirBody *` to `body->closures` as it is built.
 *
 * `diverges` functions (spec/language.md §6.3, §8.2; spec/borrow-checker.md
 * §10.3, Q149) are marked with `BODY_DIVERGES`.  This builder does *not*
 * diagnose E019: it builds the reachable fall-through exit like any other
 * body (a final `TM_RETURN` after the exit sequence), and `diverge_run` later
 * inspects the finished CFG for a reachable exit or a `return`.  A function
 * whose body ends in a trap or a diverging call simply has no fall-through
 * block left to terminate, and an unreachable trailing block does not count
 * as an exit.
 *
 * A body that has no HIR body (foreign, intrinsic, requirement operation,
 * compile-time item, or `DK_TEST`) is not lowered and returns NULL. */

#include <string.h>

#include "sirbuild.h"

#include "check/check.h"
#include "check/sig.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"

/* ---- small predicates and origins ---- */

static bool fn_buildable(const HirDef *fn) {
    if (!fn)
        return false;
    if (fn->kind != DK_FN && fn->kind != DK_METHOD && fn->kind != DK_TEST)
        return false;
    return fn->as.fn.body != NULL;
}

/* A generic function is lowered once with abstract types
 * (spec/language.md §9.8): a type/const parameter may appear in
 * `as.fn.gen.params` (a type head's parameters) or among `as.fn.params`
 * (the function's own list; M2 keeps both there for methods).  A lifetime
 * parameter is erased in C, so it alone does not make the function generic
 * (`fn filled(a: lifetime, ...)` is an ordinary function). */
static bool fn_is_generic(const HirDef *fn) {
    uint32_t i;

    for (i = 0; i < fn->as.fn.gen.params.n; i++) {
        const HirDef *p = fn->as.fn.gen.params.v[i];

        if (p && p->kind != DK_LPARAM)
            return true;
    }
    for (i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];
        DefKind k = p ? p->kind : DK_NONE;

        if (k == DK_TPARAM || k == DK_CPARAM)
            return true;
    }
    return false;
}

static bool sir_ty_is_void(const TyView *tv, SirTy ty) {
    if (!ty)
        return true;
    if (tv && tv->kind)
        return tv->kind(tv->cx, ty) == STK_VOID;
    return false;
}

static SirOrigin origin_at(Pos pos, HirId hir, const struct HirExpr *hexpr) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.pos = pos;
    o.hir = hir;
    o.hexpr = hexpr;
    o.defer = SIR_NONE;
    o.edge = 0;
    return o;
}

static HirId def_node_id(const HirDef *d) {
    return d && d->ast ? d->ast->id : SIR_NONE;
}

/* ---- globals table ---- */

static bool is_global_def(const HirDef *d) {
    return d && (d->kind == DK_CONST || d->kind == DK_VAR);
}

/* Returns the `SirBody.globals` index of D, appending it when absent.  A
 * global's type is its elaborated M3 type (`HirDef.ty`), kept opaque here and
 * read only through the TyView.  The decl pointer is recorded exactly as the
 * HIR reference names it, which is the pointer `build_place.c`'s `global_of`
 * compares against, so pre-scanned entries are reused rather than repeated. */
static uint32_t global_slot(Bld *b, const HirDef *d) {
    SirBody *body = b->body;
    SirGlobal *arr;
    uint32_t i;

    if (!is_global_def(d))
        return SIR_NONE;
    for (i = 0; i < body->nglobals; i++)
        if (body->globals[i].decl == d)
            return i;
    if (body->nglobals == UINT32_MAX)
        return SIR_NONE;
    arr = (SirGlobal *)arena_alloc(b->a, ((size_t)body->nglobals + 1) * sizeof *arr);
    if (body->nglobals)
        memcpy(arr, body->globals, (size_t)body->nglobals * sizeof *arr);
    i = body->nglobals;
    memset(&arr[i], 0, sizeof arr[i]);
    arr[i].decl = d;
    arr[i].name = d->name;
    arr[i].ty = d->ty;
    arr[i].is_var = (uint8_t)(d->kind == DK_VAR ? 1 : 0);
    arr[i].pos = d->pos;
    body->globals = arr;
    body->nglobals = i + 1;
    return i;
}

/* ---- HIR walk that collects referenced globals ---- */

typedef struct GlobalScan {
    Bld *b;
} GlobalScan;

static void scan_expr(GlobalScan *s, const HirExpr *e);
static void scan_block(GlobalScan *s, const HirBlock *b);

static void scan_pat(GlobalScan *s, const HirPat *p) {
    uint32_t i;

    if (!p)
        return;
    if (is_global_def(p->def))
        (void)global_slot(s->b, p->def);
    scan_expr(s, p->lit);
    scan_expr(s, p->lit2);
    for (i = 0; i < p->n; i++)
        scan_pat(s, p->kids[i]);
}

static void scan_core(GlobalScan *s, const HirExpr *e) {
    const HirCore *c;
    uint32_t i;

    if (e->kind < HK_COERCE || e->kind > HK_CLOSURE_CORE)
        return;
    c = hir_core(e);
    if (!c)
        return;
    switch (e->kind) {
    case HK_REQCALL:
        for (i = 0; i < c->u.reqcall.args.n; i++)
            scan_expr(s, c->u.reqcall.args.v[i]);
        break;
    case HK_INDEX_BI:
        scan_expr(s, c->u.index.key);
        break;
    case HK_VIEW:
        scan_expr(s, c->u.view.lo);
        scan_expr(s, c->u.view.hi);
        break;
    default:
        /* The remaining core payloads keep their operands in the HIR node's
         * ordinary `a`/`b`/`list` fields, which the caller walks. */
        break;
    }
}

static void scan_expr(GlobalScan *s, const HirExpr *e) {
    uint32_t i;

    if (!e)
        return;
    if (is_global_def(e->def))
        (void)global_slot(s->b, e->def);

    /* A closure literal's body is a child SirBody with its own globals table
     * and is lowered by bld_closure; nothing in the enclosing expression but
     * the literal itself is part of this body. */
    if (e->kind == HX_CLOSURE || e->kind == HK_CLOSURE_CORE)
        return;

    switch (e->kind) {
    case HX_DEF:
    case HX_LOCAL:
    case HX_TYPE:
    case HX_ERR:
        /* `a` is not an operand of a resolved name. */
        break;
    case HX_QUAL:
        /* `base.member` keeps its base in `a`; a bare path does not. */
        scan_expr(s, e->a);
        break;
    default:
        scan_expr(s, e->a);
        break;
    }
    scan_expr(s, e->b);
    scan_expr(s, e->c);
    for (i = 0; i < e->list.n; i++)
        scan_expr(s, e->list.v[i]);
    scan_block(s, e->block);
    for (i = 0; i < e->narms; i++) {
        scan_pat(s, e->arms[i].pat);
        scan_expr(s, e->arms[i].guard);
        scan_expr(s, e->arms[i].body);
    }
    scan_core(s, e);
}

static void scan_stmt(GlobalScan *s, const HirStmt *st) {
    uint32_t i;

    if (!st)
        return;
    if (st->kind == HS_ITEM)
        return;                       /* item bodies are lowered separately */
    if (st->kind == HS_FOR) {
        /* C-style `for` keeps its init as a HirStmt in `st->init` and its
         * step in `st->step`; a `for ... in` leaves both NULL. */
        if (st->init)
            scan_stmt(s, (const HirStmt *)(const void *)st->init);
        scan_expr(s, st->e);
        if (st->step)
            scan_stmt(s, st->step);
        scan_block(s, st->then);
        return;
    }
    scan_expr(s, st->e);
    scan_expr(s, st->init);
    scan_pat(s, st->pat);
    scan_block(s, st->then);
    scan_block(s, st->els);
    if (st->kids)
        for (i = 0; i < st->kids->n; i++)
            scan_stmt(s, st->kids->v[i]);
}

static void scan_block(GlobalScan *s, const HirBlock *b) {
    uint32_t i;

    if (!b)
        return;
    for (i = 0; i < b->stmts.n; i++)
        scan_stmt(s, b->stmts.v[i]);
    scan_expr(s, b->tail);
}

/* ---- entry point ---- */

SirBody *sir_build_fn(struct CheckCx *cx, const struct HirDef *fn) {
    Arena *ar;
    const TyView *tv;
    const SirSig *sig;
    SirBody *body;
    Bld bld;
    GlobalScan scan;
    SirTy ret_ty;
    SirPlace ret_place;
    uint32_t nargs = 0, i;
    bool ret_void;

    if (!cx || !cx->s || !fn_buildable(fn))
        return NULL;
    ar = cx->s->arena;
    if (!ar)
        return NULL;

    tv = tyview_real(cx, fn);
    body = sir_body_new(ar, fn->name, def_node_id(fn), fn->pos, tv);
    if (!body)
        return NULL;

    /* Body flags: unsafe/diverging declarations come from the definition;
     * the signature carries the same two flags for dump/callee use.  The
     * closure and generic cases are decided here because they describe the
     * body as a whole (spec/language.md §6.3, §9.8). */
    if (fn->flags & DF_UNSAFE)
        body->flags |= BODY_UNSAFE_FN;
    if (fn->flags & DF_DIVERGES)
        body->flags |= BODY_DIVERGES;
    if (fn_is_generic(fn))
        body->flags |= BODY_GENERIC;

    /* The body's signature, once elided (spec/borrow-checker.md §10.6).
     * Universal lifetime declarations of the body are read from this
     * signature by the region pass; SIR itself carries no region values. */
    sig = sig_elide(cx, fn, cx->diags);
    body->sig = sig;
    if (sig) {
        if (sig->diverges)
            body->flags |= BODY_DIVERGES;
        if (sig->is_unsafe)
            body->flags |= BODY_UNSAFE_FN;
    }

    /* Builder state.  `next_defer_copy` starts at SIR_NONE: top-level
     * statements are not inside a copied `defer` body. */
    memset(&bld, 0, sizeof bld);
    bld.a = ar;
    bld.cx = cx;
    bld.body = body;
    bld.fn = fn;
    bld.tv = tv;
    bld.diags = cx->diags;
    bld.cur = SIR_NONE;
    bld.next_defer_copy = SIR_NONE;
    bld.locals = map_new_ptr();
    bld.labels = map_new_ptr();

    /* Entry block, return slot and function scope.  `_0` exists before the
     * scope push: `bld_scope_push` runs build_scope's storage sync first, so
     * the push attributes the return slot to the function scope and emits
     * its ST_STORAGE_LIVE at the entry block.  It is not registered as an
     * owner (see the comment at the top). */
    body->entry = bld_new_block(&bld);
    bld_set_cur(&bld, body->entry);
    ret_ty = sig ? sig->ret : (fn->as.fn.ret ? fn->as.fn.ret->ty : NULL);
    if (!ret_ty && cx->tc)
        ret_ty = ty_prim(cx->tc, P_VOID);
    {
        SirLocal zero = sir_new_local(body, ret_ty, 0, (uint16_t)LF_RET, fn->pos);

        if (zero != SIR_NONE && zero < body->nlocals) {
            body->locals[zero].bind = def_node_id(fn);
            body->locals[zero].scope_kind = (uint8_t)BS_FN;
        }
    }
    bld_scope_push(&bld, BS_FN, SIR_NONE);

    /* Value parameters `_1 .. _nargs`, in declaration order.  Type
     * parameters and const/lifetime parameters in `as.fn.params` are not
     * value arguments and get no local.  `bld_local_of` creates the local
     * with the declaration site's flags/name/bind and enters it in the
     * local table; the signature's parameter type is authoritative when a
     * signature is available (elided/omitted parameter types).  Registering
     * the parameter as an owner also drives build_scope's storage sync,
     * which emits its ST_STORAGE_LIVE; the exit sequence drops only
     * parameters whose type needs a drop. */
    for (i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];
        SirTy pty;
        SirLocal l;

        if (!p || p->kind != DK_PARAM)
            continue;
        pty = (sig && nargs < sig->nparam && sig->param) ? sig->param[nargs]
                                                         : (p->ty ? p->ty
                                                              : (p->as.local.ty ? p->as.local.ty->ty : NULL));
        l = bld_local_of(&bld, p);
        if (l == SIR_NONE || l >= body->nlocals) {
            uint16_t flags = (uint16_t)LF_ARG;

            if (p->flags & DF_MUTABLE)
                flags |= (uint16_t)LF_VAR;
            l = sir_new_local(body, pty, p->name, flags, p->pos);
            if (l != SIR_NONE && l < body->nlocals) {
                body->locals[l].bind = def_node_id(p);
                body->locals[l].scope_kind = (uint8_t)BS_FN;
            }
        } else {
            body->locals[l].ty = pty;
        }
        if (l != SIR_NONE && l < body->nlocals)
            bld_reg_owner(&bld, l);
        nargs++;
    }
    body->nargs = nargs;

    /* Globals referenced by this body (not by nested closure bodies). */
    scan.b = &bld;
    scan_block(&scan, fn->as.fn.body);

    /* Lower the body.  A non-void result block writes its tail value into
     * the return slot; a void body has no result place. */
    ret_void = sir_ty_is_void(tv, ret_ty) || body->nlocals == 0;
    memset(&ret_place, 0, sizeof ret_place);
    ret_place = sir_place_local(body, 0);
    bld_block(&bld, fn->as.fn.body, ret_void ? NULL : &ret_place);

    /* Final exit: leave every scope still open (normally just BS_FN),
     * innermost first, emitting drops, defer copies and STORAGE_DEAD.  When
     * the body fell through, terminate with TM_RETURN; when it already ended
     * in a terminator (return, trap, diverging call) `bld_cur` is SIR_NONE
     * and no continuation is emitted (invariant I5). */
    while (bld.scopes.n > 0)
        bld_scope_pop(&bld);
    if (bld.cur != SIR_NONE) {
        SirTerm t;

        memset(&t, 0, sizeof t);
        t.kind = TM_RETURN;
        t.org = origin_at(fn->as.fn.body ? fn->as.fn.body->pos : fn->pos,
                          def_node_id(fn), NULL);
        bld_term(&bld, t);
    }

    /* The scope stack is now empty: build_scope has cleared its depth tags
     * and retired marks, so the final classification sets only the LF_*
     * flags for every local.  The initial numbering makes the raw body
     * verifiable (sir_verify checks `first`/`npoints`); elaboration renumbers
     * after editing the CFG. */
    sir_classify_locals(body);
    (void)sir_number(body);

    map_free(bld.locals);
    map_free(bld.labels);
    vec_free(&bld.scopes);
    return body;
}
