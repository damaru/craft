/* Scope stack, temporaries, owners, defers and exit sequences for the
 * HIR -> SIR builder.
 *
 * One builder state `Bld` (sirbuild.h) walks one typed HIR body.  Scopes are
 * pushed and popped in lexical order; every exit edge (break, continue,
 * labelled jumps, return, ?, goto and fall-through) runs the exit sequence
 * of each scope it leaves, innermost first (spec/control-flow.md §1,
 * spec/borrow-checker.md §10.3, compiler/docs/sir.md "Statements"):
 *
 *   1. pre_exit calls registered with bld_scope_pre_exit, in registration
 *      order (M9 scope barrier);
 *   2. defer bodies in reverse registration order, each lowered as a fresh
 *      copy on that edge with its own copy id (Q79);
 *   3. local drops in reverse declaration order, owners and temporaries
 *      interleaved LIFO;
 *   4. ST_STORAGE_DEAD for the locals the scope leaves.
 *
 * Temporaries (Q140, spec/language.md §7.5) are registered in the innermost
 * enclosing temp scope (BS_STMT_TEMP, BS_COND_TEMP, BS_MATCH_TEMP) when one
 * is open, otherwise in the current top scope.
 *
 * StorageLive/StorageDead bookkeeping: a local is marked live when the
 * builder first sees it in the current scope.  The mark lives in the high
 * six bits of SirLocalDecl.flags (LF_* uses bits 0..9) and holds the 1-based
 * scope depth; the retired marker is bit 7 of SirLocalDecl.scope_kind.  All
 * markers are removed when the body's scope stack unwinds, so the flags in
 * the finished SirBody contain only LF_* bits.  `scope_sync` attributes
 * locals created through build_core's bld_local_of to the current scope,
 * since there is no dedicated local-created hook in sirbuild.h. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sirbuild.h"
#include "syntax/ast.h"

/* Bits 10..15 of SirLocalDecl.flags: 1-based scope depth of the owning
 * scope (0 = not yet attributed).  LF_* occupies bits 0..9. */
#define BS_TAG_SHIFT 10
#define BS_TAG_MASK  ((uint16_t)0x3Fu << BS_TAG_SHIFT)
#define BS_MAX_DEPTH 63u

/* sir.h's SirLocalDecl.scope_kind holds the BldScopeKind.  While we build we
 * borrow its high bit to remember that a local has already been retired
 * (we cleared its depth tag), so a later sweep does not re-attribute a dead
 * local of an earlier scope.  The bit is cleared when the scope stack is
 * empty at the end of the body. */
#define BS_RETIRED 0x80u

static uint16_t bs_tag_for(size_t depth) {
    uint32_t d = depth ? (uint32_t)depth : 1u;

    if (d > BS_MAX_DEPTH)
        d = BS_MAX_DEPTH;
    return (uint16_t)(d << BS_TAG_SHIFT);
}

/* The copy id of the innermost BS_DEFER_COPY scope (its BldScope.label), or
 * SIR_NONE outside a copied defer body. */
static uint32_t bs_active_copy(const Bld *b) {
    size_t i = b ? b->scopes.n : 0;

    while (i > 0) {
        const BldScope *s = &b->scopes.v[--i];

        if (s->kind == BS_DEFER_COPY)
            return s->label;
    }
    return SIR_NONE;
}

static SirOrigin bs_origin(Bld *b, Pos pos, HirId hir, const struct HirExpr *hexpr,
                           uint8_t edge) {
    SirOrigin o;

    memset(&o, 0, sizeof o);
    o.pos = pos;
    o.hir = hir;
    o.hexpr = hexpr;
    o.defer = bs_active_copy(b);
    o.edge = edge ? edge : (b ? b->exit_edge : 0);
    return o;
}

static SirOrigin bs_expr_origin(Bld *b, const struct HirExpr *at, uint8_t edge) {
    SirOrigin o;

    if (at) {
        o = bld_origin(b, at);
        o.edge = edge;
        return o;
    }
    return bs_origin(b, (Pos){0, 0}, SIR_NONE, NULL, edge);
}

static SirOrigin bs_local_origin(Bld *b, SirLocal local, uint8_t edge) {
    Pos pos = {0, 0};
    HirId bind = SIR_NONE;

    if (b->body && local < b->body->nlocals) {
        pos = b->body->locals[local].pos;
        bind = b->body->locals[local].bind;
    }
    return bs_origin(b, pos, bind, NULL, edge);
}

static void bs_emit_storage(Bld *b, uint8_t kind, SirLocal local, uint8_t edge) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = kind;
    s.org = bs_local_origin(b, local, edge);
    s.u.local = local;
    bld_emit(b, s);
}

static void bs_emit_drop(Bld *b, SirLocal local, uint8_t dk, uint8_t edge) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_DROP;
    s.org = bs_local_origin(b, local, edge);
    s.u.drop.place = sir_place_local(b->body, local);
    s.u.drop.dk = dk;
    bld_emit(b, s);
}

static bool bs_needs_drop(const Bld *b, SirLocal local) {
    SirTy ty;

    if (!b || !b->body || local >= b->body->nlocals)
        return false;
    ty = b->body->locals[local].ty;
    if (!ty)
        return false;
    if (!b->tv || !b->tv->needs_drop)
        return true;
    return b->tv->needs_drop(b->tv->cx, ty);
}

/* Attribute any local created since the previous scope operation to the
 * current scope and emit its ST_STORAGE_LIVE.  Locals that already carry a
 * tag, or that were retired when their scope was left, are skipped. */
static void bs_sync_locals(Bld *b) {
    uint16_t tag;
    uint32_t i;

    if (!b || !b->body)
        return;
    tag = bs_tag_for(b->scopes.n);
    for (i = 0; i < b->body->nlocals; i++) {
        SirLocalDecl *d = &b->body->locals[i];

        if (d->flags & BS_TAG_MASK)
            continue;
        if (d->scope_kind & BS_RETIRED)
            continue;
        d->flags |= tag;
        bs_emit_storage(b, ST_STORAGE_LIVE, i, 0);
    }
}

/* Retire the locals tagged for the current (top) scope.  Dead storage is
 * emitted only on a live path; on an unreachable path the bookkeeping is
 * still cleared so the marker never leaks into the finished body. */
static void bs_retire_locals(Bld *b, uint16_t tag, uint8_t edge) {
    uint32_t i;

    if (!b || !b->body)
        return;
    i = b->body->nlocals;
    while (i-- > 0) {
        SirLocalDecl *d = &b->body->locals[i];

        if ((d->flags & BS_TAG_MASK) != tag)
            continue;
        if (b->cur != SIR_NONE)
            bs_emit_storage(b, ST_STORAGE_DEAD, i, edge);
        d->flags &= (uint16_t)~BS_TAG_MASK;
        d->scope_kind |= BS_RETIRED;
    }
}

static BldScope *bs_temp_scope(Bld *b) {
    size_t i = b ? b->scopes.n : 0;

    while (i > 0) {
        BldScope *s = &b->scopes.v[--i];

        if (s->kind == BS_STMT_TEMP || s->kind == BS_COND_TEMP ||
            s->kind == BS_MATCH_TEMP)
            return s;
        /* A copied defer body runs on an exit edge; its temporaries belong
         * to the copy, not to a statement temp scope of the exiting code. */
        if (s->kind == BS_DEFER_COPY)
            return s;
    }
    return (b && b->scopes.n) ? &b->scopes.v[b->scopes.n - 1] : NULL;
}

/* Emit the drops of the scope at index SI, interleaving owners and
 * temporaries in reverse declaration order (larger SirLocal first). */
static void bs_emit_drops_at(Bld *b, size_t si, uint8_t edge) {
    BldScope *s;
    size_t oi, ti;
    SirLocal last = SIR_NONE;
    bool have_last = false;

    if (!b || !b->body || si >= b->scopes.n)
        return;
    s = &b->scopes.v[si];
    oi = s->owners.n;
    ti = s->temps.n;
    while (oi > 0 || ti > 0) {
        SirLocal local;
        bool owner;

        if (oi > 0 && ti > 0) {
            if (s->owners.v[oi - 1] >= s->temps.v[ti - 1]) {
                local = s->owners.v[--oi];
                owner = true;
            } else {
                local = s->temps.v[--ti];
                owner = false;
            }
        } else if (oi > 0) {
            local = s->owners.v[--oi];
            owner = true;
        } else {
            local = s->temps.v[--ti];
            owner = false;
        }
        if (have_last && local == last)
            continue;
        last = local;
        have_last = true;
        if (!bs_needs_drop(b, local))
            continue;
        bs_emit_drop(b, local, owner ? (uint8_t)DROP_SCOPE : (uint8_t)DROP_TEMP, edge);
    }
}

/* Emit the drops of the top scope. */
static void bs_emit_drops(Bld *b, uint8_t edge) {
    if (!b || b->scopes.n == 0)
        return;
    bs_emit_drops_at(b, b->scopes.n - 1, edge);
}

/* Emit ST_STORAGE_DEAD for the locals tagged with depth TAG, reverse
 * declaration order, without changing their tags (non-destructive exit). */
static void bs_emit_dead_tag(Bld *b, uint16_t tag, uint8_t edge) {
    uint32_t i;

    if (!b || !b->body)
        return;
    i = b->body->nlocals;
    while (i-- > 0) {
        SirLocalDecl *d = &b->body->locals[i];

        if ((d->flags & BS_TAG_MASK) != tag)
            continue;
        if (b->cur != SIR_NONE)
            bs_emit_storage(b, ST_STORAGE_DEAD, i, edge);
    }
}

static void bs_leave_one(Bld *b, BldExitKind kind);

/* Run the exit sequence of the scope at index SI on the current edge
 * without popping it or retiring its locals.  bld_exit uses this so a jump
 * (break, continue, return, goto) leaves the lexical scope stack and local
 * liveness intact for sibling blocks and the rest of the function; the
 * ordinary bld_scope_pop remains destructive. */
static void bs_emit_scope_exit(Bld *b, size_t si, BldExitKind kind) {
    uint8_t edge = (uint8_t)kind;
    uint16_t tag;
    size_t limit, i, n, base;
    uint32_t copy, depth;

    if (!b || si >= b->scopes.n)
        return;
    if (edge == 0 && b->exit_edge != 0)
        edge = b->exit_edge;
    base = b->scopes.n;
    n = si + 1;
    tag = bs_tag_for(n);

    /* 1. pre_exit calls, in registration order. */
    limit = b->scopes.v[si].pre_exit.n;
    for (i = 0; i < limit && b->cur != SIR_NONE; i++) {
        const struct HirExpr *call = b->scopes.v[si].pre_exit.v[i];

        if (call)
            bld_expr(b, call, NULL);
    }
    if (b->scopes.n != base)
        return;

    /* 2. defer bodies in reverse registration order, each a fresh copy. */
    limit = b->scopes.v[si].defers.n;
    for (i = limit; i-- > 0;) {
        const struct HirBlock *body = b->scopes.v[si].defers.v[i];

        if (b->cur == SIR_NONE || b->scopes.n != base)
            break;
        if (!body)
            continue;
        if (b->next_defer_copy == SIR_NONE)
            b->next_defer_copy = 0;
        copy = b->next_defer_copy++;
        depth = (uint32_t)b->scopes.n;
        {
            uint8_t saved_edge = b->exit_edge;

            b->exit_edge = edge;
            bld_scope_push(b, BS_DEFER_COPY, copy);
            bld_defer_copy(b, body, copy);
            b->exit_edge = saved_edge;
        }
        while ((uint32_t)b->scopes.n > depth) {
            bs_sync_locals(b);
            bs_leave_one(b, kind);
        }
    }

    /* 3. local drops, reverse declaration order, owners and temps LIFO. */
    if (b->cur != SIR_NONE)
        bs_emit_drops_at(b, si, edge);

    /* 4. ST_STORAGE_DEAD for the left locals, without retiring them. */
    if (b->cur != SIR_NONE)
        bs_emit_dead_tag(b, tag, edge);
}

/* Run one scope's exit sequence and pop it.  `kind` is the edge kind that
 * left the scope and is recorded in the origin of the inserted drops and
 * storage-dead statements (BX_FALL is zero, so it prints no /e suffix). */
static void bs_leave_one(Bld *b, BldExitKind kind) {
    size_t n = b->scopes.n;
    size_t i, limit;
    uint16_t tag;
    uint8_t edge = (uint8_t)kind;

    if (n == 0)
        return;
    if (edge == 0 && b->exit_edge != 0)
        edge = b->exit_edge;
    tag = bs_tag_for(n);

    /* 1. pre_exit calls, in registration order. */
    if (b->cur != SIR_NONE) {
        limit = b->scopes.v[n - 1].pre_exit.n;
        for (i = 0; i < limit && b->cur != SIR_NONE; i++) {
            const struct HirExpr *call;

            if (b->scopes.n != n)
                break;
            call = b->scopes.v[n - 1].pre_exit.v[i];
            if (call)
                bld_expr(b, call, NULL);
        }
    }
    if (b->scopes.n == n)
        bs_sync_locals(b);

    /* 2. defer bodies in reverse registration order, each a fresh copy. */
    limit = (b->scopes.n == n) ? b->scopes.v[n - 1].defers.n : 0;
    for (i = limit; i-- > 0;) {
        const struct HirBlock *body;
        uint32_t copy, depth;

        if (b->scopes.n != n || b->cur == SIR_NONE)
            break;
        body = b->scopes.v[n - 1].defers.v[i];
        if (!body)
            continue;
        if (b->next_defer_copy == SIR_NONE)
            b->next_defer_copy = 0;
        copy = b->next_defer_copy++;
        depth = (uint32_t)b->scopes.n;
        {
            uint8_t saved_edge = b->exit_edge;

            b->exit_edge = edge;
            bld_scope_push(b, BS_DEFER_COPY, copy);
            bld_defer_copy(b, body, copy);
            b->exit_edge = saved_edge;
        }
        /* bld_defer_copy owns the body scope; restore the depth even if it
         * left a scope open, then leave our defer-copy scope. */
        while ((uint32_t)b->scopes.n > depth) {
            bs_sync_locals(b);
            bs_leave_one(b, kind);
        }
    }

    /* 3. local drops, reverse declaration order, owners and temps LIFO. */
    if (b->scopes.n == n && b->cur != SIR_NONE)
        bs_emit_drops(b, edge);

    /* 4. ST_STORAGE_DEAD for the left locals. */
    if (b->scopes.n == n)
        bs_retire_locals(b, tag, edge);

    if (b->scopes.n == n) {
        BldScope *s = &b->scopes.v[n - 1];

        vec_free(&s->owners);
        vec_free(&s->temps);
        vec_free(&s->defers);
        vec_free(&s->pre_exit);
        b->scopes.n--;
    }
    if (b->scopes.n == 0 && b->body) {
        uint32_t li;

        for (li = 0; li < b->body->nlocals; li++)
            b->body->locals[li].scope_kind &= (uint8_t)~BS_RETIRED;
    }
}

void bld_scope_push(Bld *b, BldScopeKind kind, HirId label) {
    BldScope s;

    if (!b)
        return;
    bs_sync_locals(b);
    memset(&s, 0, sizeof s);
    s.kind = (uint8_t)kind;
    s.label = label;
    s.brk = SIR_NONE;
    s.cont = SIR_NONE;
    s.first_local = b->body ? b->body->nlocals : 0;
    vec_push(&b->scopes, s);
}

void bld_scope_pop(Bld *b) {
    if (!b || b->scopes.n == 0)
        return;
    bs_sync_locals(b);
    bs_leave_one(b, BX_FALL);
}

SirLocal bld_temp(Bld *b, SirTy ty, const struct HirExpr *at) {
    BldScope *ts;
    SirLocal local;
    uint16_t tag;
    SirStmt st;

    if (!b || !b->body)
        return SIR_NONE;
    bs_sync_locals(b);
    local = sir_new_local(b->body, ty, 0, (uint16_t)LF_TEMP,
                          at ? at->pos : (Pos){0, 0});
    if (local == SIR_NONE || local >= b->body->nlocals)
        return SIR_NONE;
    b->body->locals[local].bind = (at && at->ast) ? (HirId)at->ast->id : 0;
    tag = bs_tag_for(b->scopes.n);
    b->body->locals[local].flags |= tag;
    ts = bs_temp_scope(b);
    if (ts) {
        b->body->locals[local].scope_kind = ts->kind;
        vec_push(&ts->temps, local);
    }
    memset(&st, 0, sizeof st);
    st.kind = ST_STORAGE_LIVE;
    st.org = at ? bs_expr_origin(b, at, 0) : bs_local_origin(b, local, 0);
    st.u.local = local;
    bld_emit(b, st);
    return local;
}

void bld_local_live(Bld *b, SirLocal local) {
    (void)local;
    if (b)
        bs_sync_locals(b);
}

void bld_reg_owner(Bld *b, SirLocal local) {
    BldScope *s;
    size_t i;

    if (!b || !b->body || local >= b->body->nlocals)
        return;
    bs_sync_locals(b);
    s = bld_scope_top(b);
    if (!s)
        return;
    for (i = 0; i < s->owners.n; i++) {
        if (s->owners.v[i] == local)
            return;
    }
    vec_push(&s->owners, local);
}

void bld_reg_defer(Bld *b, const struct HirBlock *body, HirId id) {
    BldScope *s;
    SirStmt st;
    Pos pos = {0, 0};

    if (!b)
        return;
    bs_sync_locals(b);
    s = bld_scope_top(b);
    if (!s)
        return;
    if (body) {
        if (body->pos.off || body->pos.file)
            pos = body->pos;
        vec_push(&s->defers, body);
    }
    memset(&st, 0, sizeof st);
    st.kind = ST_DEFER_ARM;
    st.u.id = id;
    st.org = bs_origin(b, pos, id, NULL, 0);
    bld_emit(b, st);
}

void bld_scope_pre_exit(Bld *b, const struct HirExpr *call) {
    BldScope *s;

    if (!b || !call)
        return;
    bs_sync_locals(b);
    s = bld_scope_top(b);
    if (!s)
        return;
    vec_push(&s->pre_exit, call);
}

void bld_exit(Bld *b, uint32_t to_depth, BldExitKind kind) {
    size_t n;

    if (!b)
        return;
    n = b->scopes.n;
    if (to_depth > n)
        to_depth = (uint32_t)n;
    if (n == 0)
        return;
    bs_sync_locals(b);
    while (n > to_depth) {
        bs_emit_scope_exit(b, n - 1, kind);
        n--;
    }
}
