/* Builder primitives for the HIR -> SIR builder (compiler/docs/sir.md
 * "Statements", "Terminators", "Exit sequences"; spec/borrow-checker.md
 * §10.1): block allocation and the current-block cursor, statement and
 * terminator emission, the GOTO and SWITCH terminators, origins, the
 * local table, and scope and loop lookup. `bld_goto` is the GOTO
 * terminator primitive; the borrowck `goto` statement builder is
 * `bld_goto_stmt` (build_goto.c).
 *
 * Arena ownership: every value stored in the body (statements, terminators
 * and the copied switch case arrays) lives in the body's arena (falling
 * back to `b->a`), so a `SirBody` outlives the builder state that built it.
 *
 * Conventions the shared header leaves implicit, fixed here so every
 * builder file agrees:
 *
 *   - The "current defer copy" of an origin is the `label` field of the
 *     innermost open BS_DEFER_COPY scope (build_defer.c pushes that scope
 *     with the copy id as its label). With no such scope open, an origin's
 *     defer field is SIR_NONE.
 *   - `bld_goto` and `bld_switch` give the terminator an origin with no
 *     position, `hexpr == NULL`, the current defer copy and `edge == 0`;
 *     `bld_switch` sets `origin.hir` to `cond_whole` (or `cond` when
 *     `cond_whole` is SIR_NONE). A builder that has the source expression
 *     constructs its own `SirTerm` (with `bld_origin`) and calls `bld_term`.
 *   - `bld_local_of` copies the type from the def (`def->ty`, falling back
 *     to `def->as.local.ty->ty`), sets `bind` to the def's AST node id
 *     (SIR_NONE when the def has no AST), `scope_kind` to the innermost
 *     open scope kind (0 when no scope is open), and LF_ARG for DK_PARAM
 *     and LF_VAR for DF_MUTABLE; `sir_classify_locals` derives the rest.
 *   - An out-of-range block id passed to `bld_set_cur` leaves
 *     `cur == SIR_NONE` (unreachable) instead of a dangling index.
 *   - `bld_local_of` lazily creates `b->locals` (`map_new_ptr`) when it is
 *     NULL; the builder setup owns it and releases it with `map_free`. */

#include "sirbuild.h"
#include "syntax/ast.h"

#include <string.h>

/* The defer copy id of the innermost open BS_DEFER_COPY scope, or SIR_NONE
 * outside a defer copy. */
static uint32_t bld_defer_copy_of(const Bld *b) {
    size_t i;

    if (!b || !b->scopes.v)
        return SIR_NONE;
    for (i = b->scopes.n; i > 0; i--) {
        const BldScope *sc = &b->scopes.v[i - 1];

        if (sc->kind == (uint8_t)BS_DEFER_COPY)
            return sc->label;
    }
    return SIR_NONE;
}

/* The arena that owns the body's blocks, statements, terminators and case
 * arrays. */
static Arena *bld_arena(const Bld *b) {
    if (!b)
        return NULL;
    if (b->body && b->body->arena)
        return b->body->arena;
    return b->a;
}

SirBlock bld_new_block(Bld *b) {
    if (!b || !b->body)
        return SIR_NONE;
    return sir_new_block(b->body);
}

void bld_set_cur(Bld *b, SirBlock blk) {
    if (!b)
        return;
    if (blk != SIR_NONE && (!b->body || blk >= b->body->nblocks)) {
        b->cur = SIR_NONE;
        return;
    }
    b->cur = blk;
}

void bld_emit(Bld *b, SirStmt s) {
    if (!b || !b->body || b->cur == SIR_NONE)
        return;
    if (b->cur >= b->body->nblocks)
        return;
    sir_push_stmt(b->body, b->cur, s);
}

void bld_term(Bld *b, SirTerm t) {
    if (!b || !b->body || b->cur == SIR_NONE)
        return;
    if (b->cur < b->body->nblocks)
        sir_set_term(b->body, b->cur, t);
    b->cur = SIR_NONE;
}

void bld_goto(Bld *b, SirBlock target) {
    SirTerm t;

    if (!b || !b->body)
        return;
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_GOTO;
    t.org = bld_origin(b, NULL);
    t.u.go = target;
    bld_term(b, t);
}

void bld_switch(Bld *b, SirOperand discr, const SirCase *cases, uint32_t n, SirBlock otherwise,
                uint8_t origin_kind, HirId cond, HirId cond_whole, uint32_t loop) {
    SirTerm t;
    SirCase *cs = NULL;
    Arena *a;

    if (!b || !b->body || b->cur == SIR_NONE)
        return;
    a = bld_arena(b);
    if (cases && n && a) {
        size_t bytes = (size_t)n * sizeof *cs;

        if (bytes / sizeof *cs != (size_t)n)
            base_alloc_too_large("SIR switch cases");
        cs = (SirCase *)arena_alloc(a, bytes);
        memcpy(cs, cases, bytes);
    } else {
        n = 0;
    }
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_SWITCH;
    t.org = bld_origin(b, NULL);
    t.org.hir = cond_whole != SIR_NONE ? cond_whole : cond;
    t.u.sw.discr = discr;
    t.u.sw.ncase = n;
    t.u.sw.cases = cs;
    t.u.sw.otherwise = otherwise;
    t.u.sw.origin_kind = origin_kind;
    t.u.sw.cond = cond;
    t.u.sw.cond_whole = cond_whole;
    t.u.sw.loop = loop;
    bld_term(b, t);
}

SirOrigin bld_origin(Bld *b, const struct HirExpr *e) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.hir = SIR_NONE;
    o.defer = bld_defer_copy_of(b);
    o.edge = b ? b->exit_edge : 0;
    if (e) {
        o.pos = e->pos;
        /* Synthetic typeck nodes have no AST node and therefore id 0; `hexpr`
         * keeps the node itself because several may share that id. */
        o.hir = e->ast ? e->ast->id : 0;
        o.hexpr = e;
    }
    return o;
}

SirLocal bld_local_of(Bld *b, const struct HirDef *def) {
    void *slot;
    SirLocal id;
    SirTy ty;
    uint16_t flags;
    uint8_t kind;

    if (!b || !b->body || !def)
        return SIR_NONE;
    if (def->kind != DK_LOCAL && def->kind != DK_PARAM)
        return SIR_NONE;
    if (!b->locals)
        b->locals = map_new_ptr();
    slot = map_get(b->locals, def);
    if (slot) {
        SirLocal had = (SirLocal)((uintptr_t)slot - 1u);

        /* A `defer` body is lowered afresh on every exit edge; its local
         * definitions map to the same SirLocal. When a previous copy has
         * retired the local, make it available again for this copy so the
         * next scope sync emits its StorageLive at the declaration site
         * (build_scope.c: BS_RETIRED = 0x80 in scope_kind, depth tag in
         * bits 10..15 of flags). */
        if (had != SIR_NONE && had < b->body->nlocals) {
            SirLocalDecl *d = &b->body->locals[had];

            if (d->scope_kind & 0x80u) {
                d->scope_kind &= (uint8_t)~0x80u;
                d->flags &= (uint16_t)~(0x3Fu << 10);
            }
        }
        return had;
    }

    ty = def->ty;
    if (!ty && def->as.local.ty)
        ty = def->as.local.ty->ty;
    flags = 0;
    if (def->kind == DK_PARAM)
        flags |= LF_ARG;
    if (def->flags & DF_MUTABLE)
        flags |= LF_VAR;

    id = sir_new_local(b->body, ty, def->name, flags, def->pos);
    if (id == SIR_NONE)
        return SIR_NONE;
    if (id < b->body->nlocals) {
        SirLocalDecl *d = &b->body->locals[id];

        d->bind = def->ast ? def->ast->id : 0;  /* 0: synthetic / no binding AST node */
        kind = (b->scopes.n && b->scopes.v) ? b->scopes.v[b->scopes.n - 1].kind : 0;
        d->scope_kind = kind;
    }
    map_put(b->locals, def, (void *)(uintptr_t)(id + 1u));
    return id;
}

BldScope *bld_scope_top(Bld *b) {
    if (!b || !b->scopes.v || b->scopes.n == 0)
        return NULL;
    return &b->scopes.v[b->scopes.n - 1];
}

BldScope *bld_loop_find(Bld *b, HirId label) {
    size_t i;

    if (!b || !b->scopes.v)
        return NULL;
    for (i = b->scopes.n; i > 0; i--) {
        BldScope *sc = &b->scopes.v[i - 1];

        if (sc->kind != (uint8_t)BS_LOOP)
            continue;
        if (label == SIR_NONE || sc->label == label)
            return sc;
    }
    return NULL;
}
