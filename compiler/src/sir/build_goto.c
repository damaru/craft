/* Labels and `goto` lowering for the HIR -> SIR builder (spec/language.md
 * §8.6, §8.8, Q86, Q79; spec/borrow-checker.md §10.3; compiler/docs/sir.md
 * "Statements", "Terminators"; compiler/docs/spec-issues.md).
 *
 * `bld_goto_stmt` is the one entry point for HS_GOTO and HS_LABEL. The
 * dispatcher (build_expr.c) calls it for every HS_LABEL even when the
 * fall-through path is already terminated, because a forward `goto` can make
 * a label in unreachable code reachable. A label chain that wraps a loop is
 * delegated to `bld_loop` (build_loop.c), which installs the labels on its
 * BS_LOOP scopes for `break`/`continue`; this file still defines the label
 * targets for `goto`, so a `goto` to a loop label enters the loop.
 *
 * Label identity follows build_loop.c: a label's HirId is the NodeId of its
 * NK_LABEL node (the DK_LABEL HirDef carries no `ast` pointer in sema, so it
 * is stamped from the statement node here as build_loop.c does). The
 * builder's label table (`Bld.labels`) is keyed by the label's interned name
 * (`Sym`), because a `goto` names its target by symbol and typeck leaves
 * `HirStmt.def` NULL for `goto`; one reserved key holds this file's serial
 * counter. A label record stores the target block, the scope depth of the
 * block holding the label (the number of open builder scopes at the label),
 * the owner and defer counts of that block at the label, and a scope
 * identity serial (stamped into the unused `BldScope.brk` of a non-loop
 * scope) so a jump from a sibling block is rejected.
 *
 * E403 rules enforced here (the `goto` outside `unsafe` rule is the type checker's, in
 * sema/stmt.c):
 *
 *   - the target label must be in the same block or an enclosing one;
 *   - a jump may not enter the scope of an owned declaration or a `defer`:
 *     a forward jump over an owner declaration of the label's block is
 *     E403, and so is a forward jump over a `defer` statement of the label's
 *     block (Q86, Q79); skipping a `defer` of a block the jump
 *     leaves is allowed because leaving runs that block's executed defers;
 *   - a backward jump over an owner declaration or a `defer` statement of
 *     the block that holds the label is E403.
 *
 * Exit sequences. A backward jump calls `bld_exit` for the scopes left (the
 * same path `break` uses). A forward jump does not know the label's depth
 * yet, so at the `goto` it emits a GOTO to a trampoline block and snapshots
 * the open scopes (pre-exit calls, defers, owners, temps and tagged locals).
 * When the label is reached, the scopes above the label's block are left in
 * the trampoline block, innermost first, with the same order as
 * `build_scope.c`'s exit sequence (pre-exit calls, defers in reverse
 * registration order as fresh copies, drops of owners and temps interleaved
 * in reverse declaration order, then ST_STORAGE_DEAD), each statement
 * carrying the BX_GOTO exit edge; the trampoline then jumps to the label
 * block. If the label is never reached the trampoline keeps a placeholder
 * unreachable trap, so the SIR stays structurally valid.
 *
 * Known header gaps worked around here (reported with this task):
 *   - `Bld` has no field for the goto label table or a scope serial; the
 *     label table `Bld.labels` is reused as described above, and the serial
 *     borrows `BldScope.brk` on non-loop scopes.
 *   - `build_scope.c` exposes no "leave this scope without popping the
 *     builder stack" primitive, so the snapshot exit sequence repeats its
 *     drop/retire order and reads the scope-depth tag stored by
 *     build_scope.c in the high bits of `SirLocalDecl.flags` (bits 10..15)
 *     and the retired bit (bit 7) of `SirLocalDecl.scope_kind`.
 *   - typeck does not resolve a `goto` target or reject an undefined label; an
 *     unresolved forward label leaves the placeholder trap and produces no
 *     diagnostic (a later sema pass should resolve goto labels, as
 *     `break`/`continue` labels already are). */

#include <string.h>

#include "sirbuild.h"

#include "base/codes.h"
#include "syntax/ast.h"

/* build_scope.c's scope-depth tag in SirLocalDecl.flags (bits 10..15) and
 * retired marker in SirLocalDecl.scope_kind (bit 7). */
enum { GT_TAG_SHIFT = 10, GT_TAG_MASK = 0x3F00, GT_RETIRED = 0x80 };

/* Reserved key in Bld.labels for this file's serial counter; label keys are
 * interned Sym values, which are small. */
#define GT_STATE_KEY ((void *)(uintptr_t)0xFFFFFFFEu)

/* A lexically skipped (unreachable) statement that still matters to the
 * E403 rules: a `defer` statement or an owned declaration of the block that
 * holds a label. Unreachable code is not lowered by the dispatcher, so its
 * owner/defer registration is not visible in the builder's scope tables;
 * these notes restore the lexical order between a `goto` and a label. */
typedef struct GotoLex {
    uint32_t seq;
    uint32_t depth;            /* builder scope depth where the statement sits */
    uint8_t kind;              /* 1 = defer, 2 = owned declaration */
    struct GotoLex *next;
} GotoLex;

typedef struct GotoState {
    uint32_t next_serial;
    uint32_t lex_seq;
    GotoLex *lex_head, **lex_tail;
} GotoState;

typedef struct GotoScopeSnap {
    uint32_t depth;            /* 1-based depth (scope index + 1) */
    uint8_t kind;
    uint32_t own_n, def_n;     /* owner/defer counts at the goto (forward checks) */
    uint32_t mark;             /* scope identity serial, SIR_NONE if unstamped */
    uint32_t n_pre; const struct HirExpr *const *pre;
    uint32_t n_def; const struct HirBlock *const *def;
    uint32_t n_own; const SirLocal *own;
    uint32_t n_tmp; const SirLocal *tmp;
    uint32_t n_loc; const SirLocal *loc;
} GotoScopeSnap;

typedef struct GotoPending {
    Sym name;
    SirBlock tramp;            /* block that receives the exit sequence */
    uint32_t depth;            /* builder scope depth at the goto */
    GotoScopeSnap *snap;       /* [depth], indexed by scope index */
    uint32_t seq;              /* GotoState.lex_seq at the goto */
    SirOrigin org;
    Pos pos;
    struct GotoPending *next;
} GotoPending;

typedef struct GotoLabel {
    Sym name;
    HirId hir;
    SirBlock block;            /* target block of the label */
    uint32_t depth;            /* scope depth at the label */
    uint32_t own_at, def_at;   /* owner/defer counts of its block at the label */
    uint32_t seq;              /* GotoState.lex_seq at the label */
    uint32_t serial;           /* scope identity of its block */
    bool defined;
    GotoPending *head, **tail;
} GotoLabel;

/* ---- helpers ---- */

static Arena *gt_arena(const Bld *b) {
    if (b && b->body && b->body->arena)
        return b->body->arena;
    return b ? b->a : NULL;
}

static void *gt_copy(Arena *ar, const void *src, uint32_t n, size_t esz) {
    void *p;

    if (!ar || !src || !n)
        return NULL;
    if ((size_t)n > SIZE_MAX / esz)
        base_alloc_too_large("goto scope snapshot");
    p = arena_alloc(ar, (size_t)n * esz);
    memcpy(p, src, (size_t)n * esz);
    return p;
}

static const char *gt_label_name(Sym sym) {
    const char *p = sym ? intern_str_any(sym) : NULL;

    return (p && p[0]) ? p : "?";
}

static GotoState *gt_state(Bld *b, bool create) {
    GotoState *gs;

    if (!b)
        return NULL;
    if (!b->labels) {
        if (!create)
            return NULL;
        b->labels = map_new_ptr();
    }
    gs = (GotoState *)map_get(b->labels, GT_STATE_KEY);
    if (!gs && create) {
        gs = (GotoState *)arena_alloc(gt_arena(b), sizeof *gs);
        if (!gs)
            return NULL;
        gs->next_serial = 1;
        gs->lex_tail = &gs->lex_head;
        map_put(b->labels, GT_STATE_KEY, gs);
    }
    return gs;
}

/* A fresh non-zero, non-SIR_NONE serial for a scope identity. */
static uint32_t gt_next_serial(Bld *b) {
    GotoState *gs = gt_state(b, true);

    if (!gs)
        return SIR_NONE;
    if (gs->next_serial == 0 || gs->next_serial >= SIR_NONE)
        gs->next_serial = 1;
    if (gs->next_serial == SIR_NONE)
        return SIR_NONE;
    return gs->next_serial++;
}

/* Record a lexically skipped `defer` (kind 1) or owned declaration
 * (kind 2) at the current builder scope depth. */
static void gt_lex_note(Bld *b, uint8_t kind) {
    GotoState *gs = gt_state(b, true);
    GotoLex *e;

    if (!gs)
        return;
    e = (GotoLex *)arena_alloc(gt_arena(b), sizeof *e);
    if (!e)
        return;
    e->seq = ++gs->lex_seq;
    e->depth = (uint32_t)b->scopes.n;
    e->kind = kind;
    *gs->lex_tail = e;
    gs->lex_tail = &e->next;
}

static uint32_t gt_lex_seq(Bld *b) {
    GotoState *gs = gt_state(b, false);

    return gs ? gs->lex_seq : 0;
}

/* True when a skipped defer (want 1) or owned declaration (want 2) of scope
 * depth DEPTH was recorded with label->seq < seq <= hi. */
static bool gt_lex_between(Bld *b, uint32_t lo, uint32_t hi, uint32_t depth,
                           uint8_t want) {
    GotoState *gs = gt_state(b, false);
    GotoLex *e;

    if (!gs)
        return false;
    for (e = gs->lex_head; e; e = e->next) {
        if (e->seq > lo && e->seq <= hi && e->depth == depth && e->kind == want)
            return true;
    }
    return false;
}

/* Scope identity of SC, stamped lazily into BldScope.brk (unused for
 * non-loop scopes). Loop scopes keep brk as their break target. */
static uint32_t gt_scope_mark(Bld *b, BldScope *sc) {
    if (!sc || sc->kind == (uint8_t)BS_LOOP)
        return SIR_NONE;
    if (sc->brk == SIR_NONE)
        sc->brk = gt_next_serial(b);
    return sc->brk;
}

/* Report one E403 at POS; FMT has at most one `%s` filled from ARG. */
static void gt_err(Bld *b, Pos pos, const char *fmt, const char *arg) {
    if (!b || !b->diags)
        return;
    if (arg)
        diag_add(b->diags, SEV_ERROR, E_403, pos, fmt, arg);
    else
        diag_add(b->diags, SEV_ERROR, E_403, pos, "%s", fmt);
}

static SirOperand gt_absent_operand(void) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.place.base = PB_LOCAL;
    o.place.id = SIR_NONE;
    o.ty = NULL;
    return o;
}

static SirOrigin gt_stmt_origin(Bld *b, const HirStmt *s) {
    SirOrigin o = bld_origin(b, NULL);

    o.pos = s ? s->pos : o.pos;
    o.hir = (s && s->ast) ? (HirId)s->ast->id : SIR_NONE;
    o.hexpr = NULL;
    o.edge = 0;
    return o;
}

static SirOrigin gt_local_origin(Bld *b, SirLocal local, uint8_t edge) {
    SirOrigin o = bld_origin(b, NULL);

    o.pos = (Pos){ 0, 0 };
    o.hir = SIR_NONE;
    o.hexpr = NULL;
    o.edge = edge;
    if (b && b->body && local < b->body->nlocals) {
        o.pos = b->body->locals[local].pos;
        o.hir = b->body->locals[local].bind;
    }
    return o;
}

/* An unreachable trap ends the current block without successors, keeping a
 * structurally valid CFG on erroneous HIR. */
static void gt_trap(Bld *b, SirOrigin org) {
    SirTerm t;

    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_TRAP;
    t.org = org;
    t.u.trap.trap_kind = 0;         /* unreachable */
    t.u.trap.msg = gt_absent_operand();
    bld_term(b, t);
}

static void gt_goto_term(Bld *b, SirBlock target, SirOrigin org) {
    SirTerm t;

    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_GOTO;
    t.org = org;
    t.u.go = target;
    bld_term(b, t);
}

/* ---- label chain helpers (same conventions as build_loop.c) ---- */

static const struct HirStmt *gt_label_inner(const struct HirStmt *s) {
    const HirBlock *b;

    if (!s || s->kind != HS_LABEL)
        return NULL;
    b = s->then;
    if (!b || b->tail || b->stmts.n != 1)
        return NULL;
    return b->stmts.v[0];
}

/* Stamp the NK_LABEL node on the resolver's DK_LABEL HirDef (which carries no `ast`)
 * and return the label's HirId, exactly as build_loop.c's label_hir does. */
static HirId gt_label_hir(const struct HirStmt *s) {
    if (!s || s->kind != HS_LABEL)
        return SIR_NONE;
    if (s->def && !s->def->ast && s->ast)
        s->def->ast = s->ast;
    if (s->def && s->def->ast)
        return (HirId)s->def->ast->id;
    if (s->ast)
        return (HirId)s->ast->id;
    return SIR_NONE;
}

static Sym gt_label_sym(const struct HirStmt *s) {
    if (!s || s->kind != HS_LABEL)
        return 0;
    if (s->def && s->def->name)
        return s->def->name;
    if (s->ast && s->ast->kind == NK_LABEL)
        return s->ast->name;
    return 0;
}

static GotoLabel *gt_label_get(Bld *b, Sym sym, bool create) {
    GotoLabel *g;

    if (!b || !b->labels || sym == 0 || (uintptr_t)sym == 0xFFFFFFFEu)
        return NULL;
    g = (GotoLabel *)map_get(b->labels, MAP_KEY(sym));
    if (!g && create) {
        g = (GotoLabel *)arena_alloc(gt_arena(b), sizeof *g);
        if (!g)
            return NULL;
        g->name = sym;
        g->block = SIR_NONE;        /* created when the label is defined */
        g->serial = SIR_NONE;
        g->tail = &g->head;
        map_put(b->labels, MAP_KEY(sym), g);
    }
    return g;
}

/* ---- snapshots ---- */

static uint32_t gt_local_depth(const SirBody *body, uint32_t i, uint32_t cur_depth) {
    uint16_t flags = body->locals[i].flags;
    uint8_t sk = body->locals[i].scope_kind;
    uint32_t tag = ((uint32_t)flags & (uint32_t)GT_TAG_MASK) >> GT_TAG_SHIFT;

    if (tag)
        return tag;
    if (sk & GT_RETIRED)
        return 0;                   /* already retired: belongs to no live scope */
    return cur_depth;               /* not yet tagged: the current scope's */
}

static void gt_snap_scope(Bld *b, BldScope *sc, uint32_t depth, GotoScopeSnap *out) {
    Arena *ar = gt_arena(b);

    memset(out, 0, sizeof *out);
    out->depth = depth;
    out->kind = sc->kind;
    out->own_n = (uint32_t)sc->owners.n;
    out->def_n = (uint32_t)sc->defers.n;
    out->mark = gt_scope_mark(b, sc);
    if (sc->pre_exit.n) {
        out->n_pre = (uint32_t)sc->pre_exit.n;
        out->pre = (const struct HirExpr *const *)gt_copy(
            ar, sc->pre_exit.v, out->n_pre, sizeof *sc->pre_exit.v);
    }
    if (sc->defers.n) {
        out->n_def = (uint32_t)sc->defers.n;
        out->def = (const struct HirBlock *const *)gt_copy(
            ar, sc->defers.v, out->n_def, sizeof *sc->defers.v);
    }
    if (sc->owners.n) {
        out->n_own = (uint32_t)sc->owners.n;
        out->own = (const SirLocal *)gt_copy(ar, sc->owners.v, out->n_own,
                                             sizeof *sc->owners.v);
    }
    if (sc->temps.n) {
        out->n_tmp = (uint32_t)sc->temps.n;
        out->tmp = (const SirLocal *)gt_copy(ar, sc->temps.v, out->n_tmp,
                                             sizeof *sc->temps.v);
    }
}

static GotoPending *gt_pending_new(Bld *b, Sym sym, SirBlock tramp,
                                   uint32_t depth, SirOrigin org, Pos pos) {
    Arena *ar = gt_arena(b);
    GotoPending *p;
    uint32_t *cnt = NULL, *cur = NULL;
    uint32_t k, i, nloc;

    if (!ar)
        return NULL;
    p = (GotoPending *)arena_alloc(ar, sizeof *p);
    if (!p)
        return NULL;
    p->name = sym;
    p->tramp = tramp;
    p->depth = depth;
    p->seq = gt_lex_seq(b);
    p->org = org;
    p->pos = pos;
    p->snap = (GotoScopeSnap *)arena_alloc(
        ar, (size_t)(depth ? depth : 1u) * sizeof *p->snap);
    for (k = 0; k < depth; k++)
        gt_snap_scope(b, &b->scopes.v[k], k + 1u, &p->snap[k]);

    /* Distribute the body's tagged locals over the snapshot scopes. */
    nloc = b->body ? b->body->nlocals : 0;
    cnt = (uint32_t *)arena_alloc(ar, (size_t)(depth ? depth : 1u) * sizeof *cnt);
    cur = (uint32_t *)arena_alloc(ar, (size_t)(depth ? depth : 1u) * sizeof *cur);
    for (i = 0; i < nloc; i++) {
        uint32_t d = gt_local_depth(b->body, i, depth);

        if (d >= 1u && d <= depth)
            cnt[d - 1u]++;
    }
    for (k = 0; k < depth; k++) {
        p->snap[k].n_loc = cnt[k];
        if (cnt[k])
            p->snap[k].loc = (const SirLocal *)arena_alloc(
                ar, (size_t)cnt[k] * sizeof(SirLocal));
    }
    for (i = 0; i < nloc; i++) {
        uint32_t d = gt_local_depth(b->body, i, depth);

        if (d >= 1u && d <= depth) {
            uint32_t slot = cur[d - 1u]++;

            if (slot < p->snap[d - 1u].n_loc)
                ((SirLocal *)p->snap[d - 1u].loc)[slot] = i;
        }
    }
    return p;
}

/* ---- exit sequence of one snapshotted scope ---- */

static bool gt_needs_drop(const Bld *b, SirLocal local) {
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

static void gt_emit_drop(Bld *b, SirLocal local, uint8_t dk) {
    SirStmt st;

    memset(&st, 0, sizeof st);
    st.kind = (uint8_t)ST_DROP;
    st.org = gt_local_origin(b, local, (uint8_t)BX_GOTO);
    st.u.drop.place = sir_place_local(b->body, local);
    st.u.drop.dk = dk;
    bld_emit(b, st);
}

static void gt_emit_storage_dead(Bld *b, SirLocal local) {
    SirStmt st;

    memset(&st, 0, sizeof st);
    st.kind = (uint8_t)ST_STORAGE_DEAD;
    st.org = gt_local_origin(b, local, (uint8_t)BX_GOTO);
    st.u.local = local;
    bld_emit(b, st);
}

/* Runs the exit sequence of one snapshot scope in the current block: pre_exit
 * calls, defer copies in reverse order, owner/temp drops interleaved in
 * reverse declaration order, then ST_STORAGE_DEAD. */
static void gt_emit_scope_exit(Bld *b, const GotoScopeSnap *ss) {
    uint32_t i;

    if (!b || !b->body || !ss || b->cur == SIR_NONE)
        return;

    /* 1. pre-exit calls in registration order, in their own temp scope so
     * their temporaries are dropped before the scope's defers. */
    if (ss->n_pre && ss->pre) {
        size_t d0 = b->scopes.n;

        bld_scope_push(b, BS_STMT_TEMP, SIR_NONE);
        for (i = 0; i < ss->n_pre && b->cur != SIR_NONE; i++) {
            if (ss->pre[i])
                bld_expr(b, ss->pre[i], NULL);
        }
        if (b->scopes.n > d0)
            bld_scope_pop(b);
    }

    /* 2. defer bodies in reverse registration order, fresh copy per edge. */
    for (i = ss->n_def; i-- > 0 && b->cur != SIR_NONE;) {
        const struct HirBlock *body = (ss->def && i < ss->n_def) ? ss->def[i] : NULL;
        uint32_t copy;
        size_t d0;

        if (!body)
            continue;
        if (b->next_defer_copy == SIR_NONE)
            b->next_defer_copy = 0;
        copy = b->next_defer_copy++;
        d0 = b->scopes.n;
        bld_scope_push(b, BS_DEFER_COPY, copy);
        bld_defer_copy(b, body, copy);
        while (b->scopes.n > d0)
            bld_scope_pop(b);
    }

    /* 3. drops of owners and temporaries, reverse declaration order. */
    {
        uint32_t oi = ss->own ? ss->n_own : 0;
        uint32_t ti = ss->tmp ? ss->n_tmp : 0;
        SirLocal last = SIR_NONE;
        bool have_last = false;

        while ((oi > 0 || ti > 0) && b->cur != SIR_NONE) {
            SirLocal local;
            bool owner;

            if (oi > 0 && ti > 0) {
                if (ss->own[oi - 1] >= ss->tmp[ti - 1]) {
                    local = ss->own[--oi];
                    owner = true;
                } else {
                    local = ss->tmp[--ti];
                    owner = false;
                }
            } else if (oi > 0) {
                local = ss->own[--oi];
                owner = true;
            } else {
                local = ss->tmp[--ti];
                owner = false;
            }
            if (have_last && local == last)
                continue;
            last = local;
            have_last = true;
            if (!gt_needs_drop(b, local))
                continue;
            gt_emit_drop(b, local, owner ? (uint8_t)DROP_SCOPE : (uint8_t)DROP_TEMP);
        }
    }

    /* 4. ST_STORAGE_DEAD for the locals of this scope, reverse order. */
    for (i = ss->n_loc; i-- > 0 && b->cur != SIR_NONE;) {
        if (ss->loc)
            gt_emit_storage_dead(b, ss->loc[i]);
    }
}

/* ---- forward gotos resolved at the label ---- */

static void gt_resolve_pending(Bld *b, GotoLabel *rec, GotoPending *p) {
    uint32_t d = rec->depth;
    uint32_t D = p->depth;
    uint32_t k;
    uint32_t hi = gt_lex_seq(b);
    const char *name = gt_label_name(rec->name);
    bool bad = false;

    bld_set_cur(b, p->tramp);
    if (d <= D) {
        const GotoScopeSnap *sn = &p->snap[d - 1u];

        if (rec->serial != SIR_NONE && sn->mark != rec->serial) {
            gt_err(b, p->pos,
                   "`goto` to label `%s` jumps into a block that is not "
                   "an enclosing block", name);
            bad = true;
        } else {
            BldScope *top = bld_scope_top(b);
            bool fwd_owner = gt_lex_between(b, p->seq, hi, d, 2);
            bool fwd_defer = gt_lex_between(b, p->seq, hi, d, 1);

            if (top && (uint32_t)top->owners.n > sn->own_n)
                fwd_owner = true;
            if (top && (uint32_t)top->defers.n > sn->def_n)
                fwd_defer = true;
            if (fwd_owner) {
                gt_err(b, p->pos,
                       "`goto` to label `%s` jumps forward into the scope "
                       "of an owned declaration", name);
                bad = true;
            }
            if (fwd_defer) {
                gt_err(b, p->pos,
                       "`goto` to label `%s` jumps forward over a `defer` "
                       "statement of the block that holds the label", name);
                bad = true;
            }
        }
        if (!bad) {
            /* Leave the scopes above the label's block, innermost first. */
            for (k = D; k > d && b->cur != SIR_NONE; k--)
                gt_emit_scope_exit(b, &p->snap[k - 1u]);
        }
    } else {
        gt_err(b, p->pos,
               "`goto` to label `%s` jumps into an inner block", name);
        bad = true;
    }
    if (!bad && b->cur != SIR_NONE)
        gt_goto_term(b, rec->block, p->org);
    /* An erroneous jump leaves the placeholder trap in the trampoline, so
     * the SIR stays structurally valid and carries no impossible edge. */
}

static void gt_define_label(Bld *b, const HirStmt *s) {
    Sym sym = gt_label_sym(s);
    HirId hir = gt_label_hir(s);
    GotoLabel *rec = gt_label_get(b, sym, true);
    BldScope *top = bld_scope_top(b);
    uint32_t depth = (uint32_t)b->scopes.n;
    uint32_t mark = gt_scope_mark(b, top);
    SirBlock prev;

    if (!rec)
        return;
    if (rec->defined) {
        gt_err(b, s->pos, "duplicate label `%s`", gt_label_name(sym));
        rec->block = SIR_NONE;
        rec->head = NULL;
        rec->tail = &rec->head;
    }
    if (rec->block == SIR_NONE)
        rec->block = bld_new_block(b);
    rec->hir = hir;
    rec->depth = depth;
    rec->own_at = top ? (uint32_t)top->owners.n : 0;
    rec->def_at = top ? (uint32_t)top->defers.n : 0;
    rec->seq = gt_lex_seq(b);
    rec->serial = mark;
    rec->defined = true;

    prev = b->cur;
    if (rec->head) {
        GotoPending *p = rec->head;

        /* Attribute and sync the live scope's untagged locals on the
         * fall-through block before any trampoline block is lowered. */
        bld_scope_push(b, BS_STMT_TEMP, SIR_NONE);
        bld_scope_pop(b);
        while (p) {
            gt_resolve_pending(b, rec, p);
            p = p->next;
        }
        rec->head = NULL;
        rec->tail = &rec->head;
    }
    b->cur = prev;
    if (prev != SIR_NONE)
        bld_goto(b, rec->block);
    bld_set_cur(b, rec->block);
}

/* ---- `goto` ---- */

static void gt_backward(Bld *b, GotoLabel *rec, const HirStmt *s, SirOrigin org) {
    uint32_t D = (uint32_t)b->scopes.n;
    uint32_t d = rec->depth;
    const char *name = gt_label_name(rec->name);
    bool ok = true;

    uint32_t hi = gt_lex_seq(b);

    if (d == 0 || d > D) {
        ok = false;
    } else {
        BldScope *sc = &b->scopes.v[d - 1u];
        bool back_owner, back_defer;

        if (rec->serial != SIR_NONE && gt_scope_mark(b, sc) != rec->serial)
            ok = false;
        if (ok) {
            back_owner = (uint32_t)sc->owners.n > rec->own_at ||
                         gt_lex_between(b, rec->seq, hi, d, 2);
            back_defer = (uint32_t)sc->defers.n > rec->def_at ||
                         gt_lex_between(b, rec->seq, hi, d, 1);
            if (back_owner) {
                gt_err(b, s->pos,
                       "`goto` to label `%s` jumps backward over an owner "
                       "declaration of the block that holds the label",
                       name);
                ok = false;
            }
            if (back_defer) {
                gt_err(b, s->pos,
                       "`goto` to label `%s` jumps backward over a `defer` "
                       "statement of the block that holds the label",
                       name);
                ok = false;
            }
        }
    }
    if (!ok) {
        if (d == 0 || d > D || (rec->serial != SIR_NONE && d <= D &&
                                gt_scope_mark(b, &b->scopes.v[d - 1u]) != rec->serial))
            gt_err(b, s->pos,
                   "`goto` to label `%s` is not in the same block or an "
                   "enclosing one", name);
        gt_trap(b, org);
        return;
    }
    bld_exit(b, d, BX_GOTO);
    if (b->cur != SIR_NONE)
        gt_goto_term(b, rec->block, org);
}

static void gt_forward(Bld *b, GotoLabel *rec, const HirStmt *s, SirOrigin org) {
    SirBlock tramp = bld_new_block(b);
    uint32_t D = (uint32_t)b->scopes.n;
    GotoPending *p;

    if (tramp == SIR_NONE) {
        gt_trap(b, org);
        return;
    }
    p = gt_pending_new(b, rec->name, tramp, D, org, s->pos);
    if (!p) {
        gt_trap(b, org);
        return;
    }
    p->next = NULL;
    *rec->tail = p;
    rec->tail = &p->next;

    gt_goto_term(b, tramp, org);
    /* Placeholder terminator until the label is reached. */
    bld_set_cur(b, tramp);
    gt_trap(b, org);
}

static void gt_stmt(Bld *b, const HirStmt *s) {
    const Node *ast = s->ast;
    Sym sym = (ast && ast->kind == NK_GOTO) ? ast->name : 0;
    SirOrigin org = gt_stmt_origin(b, s);
    GotoLabel *rec;

    if (!sym) {
        gt_err(b, s->pos, "`goto` names an unknown label", NULL);
        gt_trap(b, org);
        return;
    }
    rec = gt_label_get(b, sym, true);
    if (!rec) {
        gt_err(b, s->pos, "`goto` names an unknown label `%s`",
               gt_label_name(sym));
        gt_trap(b, org);
        return;
    }
    if (rec->defined)
        gt_backward(b, rec, s, org);
    else
        gt_forward(b, rec, s, org);
}

/* ---- labels ---- */

/* True when the label chain starting at S wraps a loop (build_loop.c owns
 * those labels for break/continue). */
static bool gt_chain_is_loop(const HirStmt *s) {
    const HirStmt *u = s;

    while (u && u->kind == HS_LABEL) {
        u = gt_label_inner(u);
        if (!u)
            return false;
    }
    return u && (u->kind == HS_WHILE || u->kind == HS_FOR);
}

static void gt_label_stmt(Bld *b, const HirStmt *s) {
    const HirStmt *t;

    if (gt_chain_is_loop(s)) {
        const HirStmt *v = s;

        while (v && v->kind == HS_LABEL) {
            gt_define_label(b, v);
            v = gt_label_inner(v);
            if (!v)
                break;
        }
        bld_loop(b, s);
        return;
    }
    t = s;
    while (t && t->kind == HS_LABEL) {
        const HirStmt *in;

        gt_define_label(b, t);
        in = gt_label_inner(t);
        if (!in) {
            if (t->then)
                bld_block(b, t->then, NULL);
            return;
        }
        t = in;
    }
    if (t)
        bld_stmt(b, t);
}

/* True when an HS_LET statement binds a needs-drop owner. Used for the
 * lexical E403 notes of skipped (unreachable) code. */
static bool gt_let_declares_owner(const Bld *b, const HirStmt *s) {
    const HirPat *pat;
    SirTy ty = NULL;

    if (!b || !s || s->kind != HS_LET)
        return false;
    pat = s->pat;
    if (pat && pat->kind == HP_BIND && pat->def)
        ty = pat->def->ty ? pat->def->ty
                          : (pat->def->as.local.ty ? pat->def->as.local.ty->ty : NULL);
    else if (pat)
        ty = pat->ty;
    else if (s->ty)
        ty = s->ty->ty;
    if (!ty)
        return false;
    if (!b->tv || !b->tv->needs_drop)
        return true;
    return b->tv->needs_drop(b->tv->cx, ty);
}

void bld_goto_stmt(Bld *b, const struct HirStmt *s) {
    if (!b || !s)
        return;
    if (s->kind == HS_GOTO) {
        if (b->cur == SIR_NONE)
            return;                 /* unreachable `goto` is not lowered */
        gt_stmt(b, s);
        return;
    }
    if (s->kind == HS_LABEL) {
        gt_label_stmt(b, s);
        return;
    }
    /* The dispatcher routes a skipped (unreachable) statement here so the
     * E403 rules still see a `defer` or owned declaration lying lexically
     * between a `goto` and its label. */
    if (s->kind == HS_DEFER)
        gt_lex_note(b, 1);
    else if (gt_let_declares_owner(b, s))
        gt_lex_note(b, 2);
}
