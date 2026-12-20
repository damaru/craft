/* HIR `match` lowering (spec/language.md §8.4, spec/control-flow.md §2,
 * compiler/docs/sir.md "Terminators", "Statements", "Dump formats").
 *
 * A match evaluates its scrutinee once into a place.  The scrutinee's
 * temporaries live for the whole match statement (spec/language.md §7.5, Q140), so the
 * builder opens a BS_MATCH_TEMP scope around scrutinee evaluation and closes
 * it at the merge block after all arms.
 *
 * Arm patterns are lowered into a decision chain of basic blocks.  A pattern
 * test receives a success block and a failure block; literal tests use a
 * one-case TM_SWITCH on the scrutinee place, range tests compare the place
 * against the two inclusive bounds, variant tests read RV_DISCR into a
 * scratch temporary and switch on it, and tuple/struct/variant payloads are
 * tested recursively through their place projections.  OR-patterns try each
 * alternative in turn, with the last failure leaving the arm.
 *
 * Pattern bindings, unbound drops, guard borrows and CONSUME are owned by
 * build_pat.c.  The builder calls bld_pat_bind for the arm's chosen access
 * mode.  A guarded arm first binds shared borrows for the guard, tests the
 * guard, and only after it succeeds performs the actual move/borrow binding
 * and destructuring (spec/control-flow.md §2, Q124).
 *
 * The builder has no primitive for a conditional branch: a test whose
 * result is not a literal-switch case assigns its boolean comparison to a
 * match-scope scratch local and switches on that local.  A match with no
 * catch-all arm ends its unmatched path in TM_TRAP unreachable; the type
 * checker has already proved exhaustiveness, so that path is unreachable. */

#include "check/check.h"
#include "sirbuild.h"
#include "sema/types.h"
#include "ct/value.h"
#include "syntax/ast.h"
#include "base/codes.h"
#include "intern.h"
#include "sir/intrin.h"

#include <string.h>

/* A handful of match-scope locals are enough: the materialised scrutinee
 * (when the scrutinee is not a place), one comparison/discriminant scratch,
 * and one guard scratch. */
#define MB_MAX_MSCOPE_TEMPS 4u

typedef struct MB {
    Bld *b;
    const HirExpr *e;
    const HirExpr *scrut_expr;
    SirPlace scrut;
    SirTy scrut_ty;
    BldAccess mode;
    SirLocal scratch;
    SirTy scratch_ty;
    SirLocal guard_tmp;
    SirTy guard_ty;
    SirLocal mscope_temps[MB_MAX_MSCOPE_TEMPS];
    uint32_t nmscope_temps;
    size_t match_depth;
} MB;

static Arena *mb_arena(const Bld *b) {
    if (!b)
        return NULL;
    if (b->body && b->body->arena)
        return b->body->arena;
    return b->a;
}

static HirId mb_hir_id(const HirExpr *e) {
    return (e && e->ast) ? e->ast->id : 0u;
}

static SirTyKind mb_kind(const Bld *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->kind || !ty)
        return STK_VOID;
    return b->tv->kind(b->tv->cx, ty);
}

static bool mb_needs_drop(const Bld *b, SirTy ty) {
    if (!b || !b->tv || !b->tv->needs_drop || !ty)
        return false;
    return b->tv->needs_drop(b->tv->cx, ty);
}

static uint32_t mb_loop_id(Bld *b) {
    BldScope *sc;

    if (!b)
        return SIR_NONE;
    sc = bld_loop_find(b, SIR_NONE);
    return sc ? sc->label : SIR_NONE;
}

static bool mb_is_scalar_nodrop(const Bld *b, SirTy ty) {
    SirTyKind k;

    if (!ty || mb_needs_drop(b, ty))
        return false;
    k = mb_kind(b, ty);
    return k == STK_INT || k == STK_BOOL || k == STK_CHAR;
}

static SirPlace mb_local_place(const Bld *b, SirLocal local) {
    return sir_place_local(b ? b->body : NULL, local);
}

static SirPlace mb_project(const Bld *b, SirPlace place, ProjKind kind,
                           uint32_t idx, SirTy source_ty) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = (uint8_t)kind;
    pr.idx = idx;
    pr.key = SIR_NONE;
    pr.ty = source_ty;
    return sir_place_proj(b->body, place, pr);
}

static SirPlace mb_deref_place(const Bld *b, SirPlace place, SirTy ref_ty) {
    SirProj pr;

    memset(&pr, 0, sizeof pr);
    pr.kind = PJ_DEREF;
    pr.idx = 0;
    pr.key = SIR_NONE;
    pr.ty = ref_ty;
    return sir_place_proj(b->body, place, pr);
}

static bool mb_is_place_expr(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_INDEX:
    case HX_DEREF:
        return true;
    case HX_MEMBER:
        return !e->def || e->def->kind != DK_METHOD;
    case HX_DEF:
    case HX_QUAL:
        return e->def && (e->def->kind == DK_VAR || e->def->kind == DK_CONST);
    default:
        return false;
    }
}

static void mb_note_mscope(MB *m, SirLocal local) {
    if (!m || local == SIR_NONE)
        return;
    if (m->nmscope_temps < MB_MAX_MSCOPE_TEMPS)
        m->mscope_temps[m->nmscope_temps++] = local;
}

static void mb_emit_assign(MB *m, SirPlace dst, SirRvalue rv, const HirExpr *at) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = (uint8_t)ST_ASSIGN;
    s.org = bld_origin(m->b, at);
    s.u.assign.dst = dst;
    s.u.assign.rv = rv;
    bld_emit(m->b, s);
}

static void mb_emit_trap(MB *m, const HirExpr *at) {
    SirTerm t;

    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_TRAP;
    t.org = bld_origin(m->b, at ? at : m->e);
    t.u.trap.trap_kind = 0;                 /* unreachable */
    t.u.trap.msg.place.base = PB_LOCAL;
    t.u.trap.msg.place.id = SIR_NONE;
    t.u.trap.msg.ty = NULL;
    bld_term(m->b, t);
}

static void mb_switch1(MB *m, SirOperand discr, int64_t value,
                       SirBlock succ, SirBlock fail) {
    SirTerm t;
    SirCase *cs;
    Arena *a;
    HirId cond;

    if (!m || !m->b || m->b->cur == SIR_NONE)
        return;
    a = mb_arena(m->b);
    cs = a ? (SirCase *)arena_alloc(a, sizeof *cs) : NULL;
    if (cs) {
        cs[0].value = value;
        cs[0].target = succ;
    }
    cond = mb_hir_id(m->scrut_expr ? m->scrut_expr : m->e);
    memset(&t, 0, sizeof t);
    t.kind = (uint8_t)TM_SWITCH;
    t.org = bld_origin(m->b, m->scrut_expr ? m->scrut_expr : m->e);
    t.org.hir = cond;
    t.u.sw.discr = discr;
    t.u.sw.ncase = cs ? 1u : 0u;
    t.u.sw.cases = cs;
    t.u.sw.otherwise = fail;
    t.u.sw.origin_kind = (uint8_t)SW_MATCH;
    t.u.sw.cond = cond;
    t.u.sw.cond_whole = cond;
    t.u.sw.loop = mb_loop_id(m->b);
    bld_term(m->b, t);
}

static SirOperand mb_copy_local(const MB *m, SirLocal local, SirTy ty) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = (uint8_t)SO_COPY;
    o.place = mb_local_place(m->b, local);
    o.ty = ty;
    return o;
}

static SirOperand mb_copy_place(const MB *m, SirPlace place, SirTy ty) {
    SirOperand o;

    (void)m;
    memset(&o, 0, sizeof o);
    o.kind = (uint8_t)SO_COPY;
    o.place = place;
    o.ty = ty;
    return o;
}

static bool mb_num_lit(const HirExpr *e, int64_t *out) {
    if (!e || !out)
        return false;
    if (e->kind == HX_UNARY && e->op == UN_NEG && e->a &&
        e->a->kind == HX_INT && !e->a->lit.u.i.overflow) {
        uint64_t z = 0;

        *out = (int64_t)(z - e->a->lit.u.i.mag);
        return true;
    }
    switch (e->kind) {
    case HX_INT:
        if (e->lit.u.i.overflow)
            return false;
        *out = (int64_t)e->lit.u.i.mag;
        return true;
    case HX_BOOL:
        *out = e->lit.u.b ? 1 : 0;
        return true;
    case HX_CHAR:
        *out = (int64_t)e->lit.u.ch;
        return true;
    case HX_DURATION:
        *out = (int64_t)e->lit.u.dur_ms;
        return true;
    case HX_DEF:
    case HX_QUAL: {
        const CtVal *v;

        if (!e->def || e->def->kind != DK_CONST)
            return false;
        v = e->def->as.cnst.cval;
        if (!v)
            return false;
        switch (v->k) {
        case CV_INT:
            *out = (int64_t)v->as.i;
            return true;
        case CV_BOOL:
            *out = v->as.b ? 1 : 0;
            return true;
        case CV_CHAR:
            *out = (int64_t)v->as.ch;
            return true;
        default:
            return false;
        }
    }
    default:
        return false;
    }
}

static bool mb_cval_int(const CtVal *v, int64_t *out) {
    if (!v || !out)
        return false;
    switch (v->k) {
    case CV_INT:
        *out = (int64_t)v->as.i;
        return true;
    case CV_BOOL:
        *out = v->as.b ? 1 : 0;
        return true;
    case CV_CHAR:
        *out = (int64_t)v->as.ch;
        return true;
    default:
        return false;
    }
}

static bool mb_pat_has_range_type(const Bld *b, const HirPat *p, SirTy *out, bool want_bool);

static bool mb_ty_eq_bool(const Bld *b, SirTy ty) {
    return ty && mb_kind(b, ty) == STK_BOOL;
}

static bool mb_pat_has_range_type(const Bld *b, const HirPat *p, SirTy *out, bool want_bool) {
    uint32_t i;

    if (!p)
        return false;
    if (p->kind == HP_LIT || p->kind == HP_RANGE) {
        const HirExpr *lit = p->lit;

        if (lit && lit->ty && (want_bool ? mb_ty_eq_bool(b, lit->ty)
                                         : mb_is_scalar_nodrop(b, lit->ty))) {
            if (out)
                *out = lit->ty;
            return true;
        }
    }
    if (p->kids)
        for (i = 0; i < p->n; i++)
            if (mb_pat_has_range_type(b, p->kids[i], out, want_bool))
                return true;
    return false;
}

/* ---- Q124 guard rule ----
 *
 * A by-value match guard sees its by-value bindings only as shared borrows
 * of the scrutinee parts, and the scrutinee itself is not moved either: a
 * guard may not move, free or drop a binding or the scrutinee (E002), and
 * may not form `^` on them (E001).  The builder lowers the guard bindings
 * with BA_SHARED (RV_REF SB_SHARED into the binding local) and then the
 * guard expression; the SIR of the guard is scanned once before the arm body
 * is lowered, while the binding locals are still the guard views.  (The
 * checker's ownership pass sees the guard views as borrow-valued locals, so
 * the rule is enforced here, where the guard region is known exactly.) */

typedef struct GuardScope {
    Bld *b;
    uint32_t first_local, bind_end;
    SirLocal scrut;
} GuardScope;

static const char *mb_local_name(const Bld *b, SirLocal local) {
    const char *p;

    if (!b || !b->body || local >= b->body->nlocals || !b->body->locals)
        return "?";
    p = b->body->locals[local].name
            ? intern_str_any(b->body->locals[local].name)
            : NULL;
    return p && p[0] ? p : "?";
}

static bool mb_guard_protected(const GuardScope *g, SirLocal local) {
    if (local == SIR_NONE || !g || !g->b || !g->b->body)
        return false;
    if (local >= g->b->body->nlocals)
        return false;
    return (local >= g->first_local && local < g->bind_end) ||
           local == g->scrut;
}

static void mb_guard_diag(const GuardScope *g, unsigned code, Pos at,
                          const char *what, SirLocal local) {
    char buf[256];

    if (!g || !g->b || !g->b->diags)
        return;
    snprintf(buf, sizeof buf,
             "%s of `%s` in a match guard; a guard sees bindings only as "
             "shared borrows and may not move, free or drop them or form `^` "
             "on them",
             what, mb_local_name(g->b, local));
    (void)diag_add(g->b->diags, SEV_ERROR, code, at, "%s", buf);
}

static void mb_guard_place(const GuardScope *g, const SirPlace *p,
                           unsigned code, const char *what, Pos at) {
    if (!p || p->base != PB_LOCAL)
        return;
    if (mb_guard_protected(g, p->id))
        mb_guard_diag(g, code, at, what, p->id);
}

static void mb_guard_operand(const GuardScope *g, const SirOperand *op,
                             bool force_move, Pos at) {
    if (!op || op->kind == SO_CONST)
        return;
    if (!force_move && op->kind != SO_MOVE)
        return;
    mb_guard_place(g, &op->place, E_002, "move", at);
}

static void mb_guard_rvalue(const GuardScope *g, const SirRvalue *rv, Pos at) {
    uint32_t i;

    if (!rv)
        return;
    switch (rv->kind) {
    case RV_REF:
        if (rv->sub == SB_MUT || rv->sub == SB_MUT_2PHASE)
            mb_guard_place(g, &rv->place, E_001, "exclusive borrow", at);
        break;
    case RV_USE:
    case RV_UNARY:
    case RV_CAST:
    case RV_BOX:
        if (rv->n && rv->ops)
            mb_guard_operand(g, &rv->ops[0], false, at);
        break;
    case RV_BINARY:
    case RV_AGG:
        for (i = 0; rv->ops && i < rv->n; i++)
            mb_guard_operand(g, &rv->ops[i], false, at);
        break;
    case RV_CLOSURE:
        for (i = 0; rv->ops && i < rv->n; i++)
            mb_guard_operand(g, &rv->ops[i], true, at);
        break;
    case RV_LEN:
    case RV_DISCR:
        mb_guard_place(g, &rv->place, E_002, "move", at);
        break;
    default:
        break;
    }
}

static void mb_guard_term(const GuardScope *g, const SirTerm *t) {
    uint32_t i;

    if (!t)
        return;
    switch (t->kind) {
    case TM_SWITCH:
        mb_guard_operand(g, &t->u.sw.discr, false, t->org.pos);
        break;
    case TM_TRAP:
        mb_guard_operand(g, &t->u.trap.msg, false, t->org.pos);
        break;
    case TM_CALL: {
        bool is_free = t->u.call.callee.kind == CL_INTRINSIC &&
                       t->u.call.callee.intrinsic == (uint16_t)IN_FREE;
        bool is_drop = t->u.call.callee.kind == CL_INTRINSIC &&
                       t->u.call.callee.intrinsic == (uint16_t)IN_DROP;

        if (t->u.call.callee.kind == CL_INDIRECT)
            mb_guard_operand(g, &t->u.call.callee.fnval, false, t->org.pos);
        for (i = 0; t->u.call.args && i < t->u.call.nargs; i++) {
            const SirOperand *a = &t->u.call.args[i];

            if (i == 0 && (is_free || is_drop)) {
                if (a->kind != SO_CONST)
                    mb_guard_place(g, &a->place, E_002,
                                   is_free ? "free" : "drop", t->org.pos);
            } else {
                mb_guard_operand(g, a, false, t->org.pos);
            }
        }
        break;
    }
    default:
        break;
    }
}

static void mb_guard_stmt(const GuardScope *g, const SirStmt *s) {
    if (!s)
        return;
    switch (s->kind) {
    case ST_ASSIGN:
        mb_guard_rvalue(g, &s->u.assign.rv, s->org.pos);
        break;
    case ST_FREE:
        mb_guard_place(g, &s->u.place, E_002, "free", s->org.pos);
        break;
    case ST_DROP:
        mb_guard_place(g, &s->u.drop.place, E_002, "drop", s->org.pos);
        break;
    case ST_CONSUME:
        mb_guard_place(g, &s->u.place, E_002, "move", s->org.pos);
        break;
    default:
        break;
    }
}

static void mb_check_guard(Bld *b, uint32_t body_blk, uint32_t extra_start,
                           uint32_t first_local, uint32_t bind_end,
                           SirLocal scrut) {
    GuardScope g;
    uint32_t i, j, nb;

    if (!b || !b->body || !b->diags)
        return;
    g.b = b;
    g.first_local = first_local;
    g.bind_end = bind_end;
    g.scrut = scrut;
    nb = b->body->nblocks;
    if (body_blk < nb) {
        const SirBlockData *bd = &b->body->blocks[body_blk];

        for (j = 0; j < bd->nstmt; j++)
            mb_guard_stmt(&g, &bd->stmt[j]);
        mb_guard_term(&g, &bd->term);
    }
    for (i = extra_start; i < nb; i++) {
        const SirBlockData *bd = &b->body->blocks[i];

        for (j = 0; j < bd->nstmt; j++)
            mb_guard_stmt(&g, &bd->stmt[j]);
        mb_guard_term(&g, &bd->term);
    }
}

static SirTy mb_first_guard_ty(const Bld *b, const HirExpr *e) {
    uint32_t i;

    if (!e || !e->arms)
        return NULL;
    for (i = 0; i < e->narms; i++)
        if (e->arms[i].guard && e->arms[i].guard->ty)
            return e->arms[i].guard->ty;
    (void)b;
    return NULL;
}

static SirTy mb_pick_scratch_ty(const Bld *b, const HirExpr *e) {
    uint32_t i;
    SirTy t = NULL;

    if (!b || !e)
        return NULL;
    /* Prefer a bool type for comparison results and guards. */
    t = mb_first_guard_ty(b, e);
    if (mb_ty_eq_bool(b, t))
        return t;
    if (e->arms) {
        for (i = 0; i < e->narms; i++) {
            const HirArm *a = &e->arms[i];

            if (a->pat && mb_pat_has_range_type(b, a->pat, &t, true))
                return t;
        }
    }
    if (b->body && b->body->locals) {
        for (i = 0; i < b->body->nlocals; i++)
            if (mb_ty_eq_bool(b, b->body->locals[i].ty))
                return b->body->locals[i].ty;
    }
    if (mb_ty_eq_bool(b, e->ty))
        return e->ty;

    /* Otherwise use any no-drop scalar type (integer or char). */
    if (e->arms) {
        for (i = 0; i < e->narms; i++) {
            const HirArm *a = &e->arms[i];

            if (a->pat && mb_pat_has_range_type(b, a->pat, &t, false))
                return t;
        }
    }
    if (b->body && b->body->locals) {
        for (i = 0; i < b->body->nlocals; i++) {
            SirTy lt = b->body->locals[i].ty;

            if (mb_is_scalar_nodrop(b, lt))
                return lt;
        }
    }
    if (mb_is_scalar_nodrop(b, e->ty))
        return e->ty;
    if (e->a && mb_is_scalar_nodrop(b, e->a->ty))
        return e->a->ty;
    if (e->arms) {
        for (i = 0; i < e->narms; i++) {
            const HirArm *a = &e->arms[i];
            const HirDef *d;

            if (!a->pat || a->pat->kind != HP_VARIANT || !a->pat->def)
                continue;
            d = a->pat->def->parent;
            if (d && d->kind == DK_ENUM && d->as.en.underlying &&
                mb_is_scalar_nodrop(b, d->as.en.underlying->ty))
                return d->as.en.underlying->ty;
        }
    }
    /* If no scalar local/underlying type was found, use i32 so RV_DISCR
       always gets an integer scalar rather than a tagged-union struct. */
    if (b->cx && b->cx->tc)
        return (SirTy)ty_prim(b->cx->tc, P_I32);
    /* Last resort: the scrutinee or first pattern type. */
    if (e->a && e->a->ty)
        return e->a->ty;
    if (e->arms)
        for (i = 0; i < e->narms; i++)
            if (e->arms[i].pat && e->arms[i].pat->ty)
                return e->arms[i].pat->ty;
    if (e->ty)
        return e->ty;
    if (b->body && b->body->locals && b->body->nlocals)
        return b->body->locals[0].ty;
    return NULL;
}

static bool mb_pat_needs_scratch(const Bld *b, const HirPat *p) {
    uint32_t i;
    int64_t v;

    (void)b;
    if (!p)
        return false;
    switch (p->kind) {
    case HP_RANGE:
        return true;
    case HP_LIT:
        return !mb_num_lit(p->lit, &v);
    case HP_VARIANT:
        return true;
    case HP_CONST:
        return !mb_cval_int((p->def && p->def->kind == DK_CONST)
                                ? p->def->as.cnst.cval
                                : NULL, &v);
    case HP_OR:
    case HP_TUPLE:
    case HP_STRUCT:
        if (p->kids)
            for (i = 0; i < p->n; i++)
                if (mb_pat_needs_scratch(b, p->kids[i]))
                    return true;
        return false;
    default:
        return false;
    }
}

static void mb_cleanup_locals(MB *m, uint32_t first, uint32_t last,
                              const HirExpr *at) {
    uint32_t i;

    if (!m || !m->b || !m->b->body || first >= last ||
        last > m->b->body->nlocals)
        return;
    i = last;
    while (i > first) {
        SirLocal local;
        SirTy ty;

        i--;
        local = i;
        ty = m->b->body->locals[local].ty;
        if (mb_needs_drop(m->b, ty)) {
            SirStmt d;

            memset(&d, 0, sizeof d);
            d.kind = (uint8_t)ST_DROP;
            d.org = bld_origin(m->b, at);
            d.u.drop.place = mb_local_place(m->b, local);
            d.u.drop.dk = (uint8_t)DROP_SCOPE;
            bld_emit(m->b, d);
        }
        {
            SirStmt sd;

            memset(&sd, 0, sizeof sd);
            sd.kind = (uint8_t)ST_STORAGE_DEAD;
            sd.org = bld_origin(m->b, at);
            sd.u.local = local;
            bld_emit(m->b, sd);
        }
    }
}

static void mb_sync_locals(MB *m, const HirExpr *at) {
    /* Any scope operation synchronises the locals created by the previous
     * builder call (build_scope.c).  A temporary empty BS_BLOCK pushes and
     * immediately pops, leaving the lexical stack unchanged. */
    (void)at;
    if (!m || !m->b || m->b->cur == SIR_NONE)
        return;
    bld_scope_push(m->b, BS_BLOCK, SIR_NONE);
    bld_scope_pop(m->b);
}

static bool mb_pat_trivial(const HirPat *p) {
    uint32_t i;

    if (!p)
        return true;
    switch (p->kind) {
    case HP_WILD:
    case HP_BIND:
    case HP_ERR:
    case HP_OTHER:
    case HP_REF:
        return true;
    case HP_OR:
        if (!p->kids || p->n == 0)
            return false;
        for (i = 0; i < p->n; i++)
            if (mb_pat_trivial(p->kids[i]))
                return true;
        return false;
    case HP_TUPLE:
    case HP_STRUCT:
        if (p->kids)
            for (i = 0; i < p->n; i++)
                if (!mb_pat_trivial(p->kids[i]))
                    return false;
        return true;
    default:
        return false;
    }
}

static uint32_t mb_struct_field_index(const HirPat *p, uint32_t kid) {
    const HirDef *d = p ? p->def : NULL;
    Sym name = (p && p->fnames) ? p->fnames[kid] : 0;
    uint32_t i;

    if (!name || !d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return kid;
    for (i = 0; i < d->as.agg.fields.n; i++) {
        const HirDef *f = d->as.agg.fields.v[i];

        if (f && f->name == name)
            return i;
    }
    return kid;
}

static uint32_t mb_variant_index(const HirPat *p) {
    const HirDef *v = p ? p->def : NULL;
    const HirDef *en;
    uint32_t i;

    if (!v)
        return 0;
    en = v->parent;
    if (en && en->kind == DK_ENUM) {
        for (i = 0; i < en->as.en.variants.n; i++) {
            const HirDef *w = en->as.en.variants.v[i];

            if (w == v || (w && w->name == v->name))
                return i;
        }
    }
    if (v->kind == DK_VARIANT)
        return v->as.variant.tag;
    return 0;
}

static int64_t mb_variant_disc(const HirPat *p) {
    const HirDef *v = p ? p->def : NULL;

    if (!v || v->kind != DK_VARIANT)
        return 0;
    if (v->as.variant.has_disc)
        return (int64_t)v->as.variant.disc;
    return (int64_t)v->as.variant.tag;
}

static SirTy mb_tuple_field_ty(const Bld *b, SirTy ty, uint32_t i,
                               const HirPat *kid) {
    if (b && b->tv && b->tv->arg && ty && i < b->tv->nargs(b->tv->cx, ty)) {
        SirTy t = b->tv->arg(b->tv->cx, ty, i);

        if (t)
            return t;
    }
    return kid ? kid->ty : ty;
}

static SirTy mb_struct_field_ty(const Bld *b, SirTy ty, uint32_t idx,
                                const HirPat *kid) {
    if (b && b->tv && b->tv->field && ty && idx < b->tv->nfields(b->tv->cx, ty)) {
        SirTy t = b->tv->field(b->tv->cx, ty, idx);

        if (t)
            return t;
    }
    return kid ? kid->ty : ty;
}

static SirTy mb_variant_field_ty(const Bld *b, SirTy ty, uint32_t variant,
                                 uint32_t i, const HirPat *kid) {
    if (b && b->tv && b->tv->vfield && ty &&
        variant < b->tv->nvariants(b->tv->cx, ty) &&
        i < b->tv->nvfields(b->tv->cx, ty, variant)) {
        SirTy t = b->tv->vfield(b->tv->cx, ty, variant, i);

        if (t)
            return t;
    }
    return kid ? kid->ty : ty;
}

static void mb_test(MB *m, const HirPat *p, SirPlace place, SirTy ty,
                    SirBlock succ, SirBlock fail);

static void mb_test_compare(MB *m, SirPlace place, SirTy ty, uint8_t op,
                            const HirExpr *lit, SirBlock succ, SirBlock fail) {
    SirOperand ops[2];
    SirRvalue rv;
    SirPlace dst;
    Arena *a;
    const HirExpr *at = lit ? lit : m->e;
    SirTy rty;

    if (!m || m->b->cur == SIR_NONE)
        return;
    if (!lit || m->scratch == SIR_NONE) {
        bld_goto(m->b, fail);
        return;
    }
    ops[0] = mb_copy_place(m, place, ty);
    ops[1] = bld_operand(m->b, lit);
    if (!ops[1].ty)
        ops[1].ty = ty;
    rty = m->scratch_ty ? m->scratch_ty : ty;
    if (!rty)
        rty = ty;
    a = mb_arena(m->b);
    memset(&rv, 0, sizeof rv);
    rv.kind = (uint8_t)RV_BINARY;
    rv.sub = op;
    rv.ty = rty;
    rv.n = 2;
    if (a) {
        SirOperand *heap = (SirOperand *)arena_alloc(a, 2 * sizeof *heap);

        heap[0] = ops[0];
        heap[1] = ops[1];
        rv.ops = heap;
    }
    dst = mb_local_place(m->b, m->scratch);
    if (rv.ops)
        mb_emit_assign(m, dst, rv, at);
    mb_switch1(m, mb_copy_local(m, m->scratch, rty), 1, succ, fail);
}

static void mb_test_fields(MB *m, const HirPat *p, SirPlace place, SirTy ty,
                           SirBlock succ, SirBlock fail, bool is_struct) {
    uint32_t i, j;

    if (!p || !p->kids || p->n == 0) {
        if (m->b->cur != SIR_NONE)
            bld_goto(m->b, succ);
        return;
    }
    for (i = 0; i < p->n; i++) {
        const HirPat *kid = p->kids[i];
        bool later = false;
        SirBlock cont;
        SirPlace fp;
        SirTy ft;
        uint32_t idx;

        if (!kid || mb_pat_trivial(kid))
            continue;
        for (j = i + 1; j < p->n; j++) {
            const HirPat *nk = p->kids[j];

            if (nk && !mb_pat_trivial(nk)) {
                later = true;
                break;
            }
        }
        cont = later ? bld_new_block(m->b) : succ;
        idx = is_struct ? mb_struct_field_index(p, i) : i;
        ft = is_struct ? mb_struct_field_ty(m->b, ty, idx, kid)
                       : mb_tuple_field_ty(m->b, ty, i, kid);
        fp = mb_project(m->b, place, PJ_FIELD, idx, ty);
        mb_test(m, kid, fp, ft, cont, fail);
        if (!later)
            return;
        bld_set_cur(m->b, cont);
        if (m->b->cur == SIR_NONE)
            return;
    }
    if (m->b->cur != SIR_NONE)
        bld_goto(m->b, succ);
}

static void mb_test_variant(MB *m, const HirPat *p, SirPlace place, SirTy ty,
                            SirBlock succ, SirBlock fail) {
    uint32_t vi, i, j;
    SirRvalue rv;
    SirTy rty;
    bool later = false;
    bool any = false;
    SirBlock cont;
    SirPlace down;

    if (!p || !p->def || m->b->cur == SIR_NONE) {
        bld_goto(m->b, succ);
        return;
    }
    if (p->kids) {
        for (i = 0; i < p->n; i++) {
            if (p->kids[i] && !mb_pat_trivial(p->kids[i])) {
                any = true;
                break;
            }
        }
    }
    cont = any ? bld_new_block(m->b) : succ;
    rty = m->scratch_ty ? m->scratch_ty : ty;
    if (!rty)
        rty = ty;
    memset(&rv, 0, sizeof rv);
    rv.kind = (uint8_t)RV_DISCR;
    rv.ty = rty;
    rv.place = place;
    if (m->scratch != SIR_NONE) {
        mb_emit_assign(m, mb_local_place(m->b, m->scratch), rv, m->e);
        mb_switch1(m, mb_copy_local(m, m->scratch, rty),
                   mb_variant_disc(p), cont, fail);
    } else {
        /* No scratch local is available; discriminate through the place
         * directly when the type layer permits it. */
        mb_switch1(m, mb_copy_place(m, place, ty),
                   mb_variant_disc(p), cont, fail);
    }
    if (!any)
        return;
    bld_set_cur(m->b, cont);
    if (m->b->cur == SIR_NONE)
        return;
    vi = mb_variant_index(p);
    down = mb_project(m->b, place, PJ_DOWNCAST, vi, ty);
    for (i = 0; i < p->n; i++) {
        const HirPat *kid = p->kids[i];
        SirBlock kcont;
        SirPlace fp;
        SirTy ft;

        if (!kid || mb_pat_trivial(kid))
            continue;
        for (j = i + 1; j < p->n; j++) {
            const HirPat *nk = p->kids[j];

            if (nk && !mb_pat_trivial(nk)) {
                later = true;
                break;
            }
        }
        kcont = later ? bld_new_block(m->b) : succ;
        ft = mb_variant_field_ty(m->b, ty, vi, i, kid);
        fp = mb_project(m->b, down, PJ_FIELD, i, ft);
        mb_test(m, kid, fp, ft, kcont, fail);
        if (!later)
            return;
        bld_set_cur(m->b, kcont);
        if (m->b->cur == SIR_NONE)
            return;
        later = false;
    }
    if (m->b->cur != SIR_NONE)
        bld_goto(m->b, succ);
}

static void mb_test(MB *m, const HirPat *p, SirPlace place, SirTy ty,
                    SirBlock succ, SirBlock fail) {
    uint32_t i;

    if (!m || !m->b || m->b->cur == SIR_NONE)
        return;
    if (!p) {
        bld_goto(m->b, succ);
        return;
    }
    switch (p->kind) {
    case HP_WILD:
    case HP_BIND:
    case HP_ERR:
    case HP_OTHER:
    case HP_REF:
        bld_goto(m->b, succ);
        return;
    case HP_LIT: {
        int64_t v;

        if (mb_num_lit(p->lit, &v)) {
            mb_switch1(m, mb_copy_place(m, place, ty), v, succ, fail);
        } else {
            mb_test_compare(m, place, ty, (uint8_t)BIN_EQ, p->lit, succ, fail);
        }
        return;
    }
    case HP_CONST: {
        int64_t v;
        const CtVal *cv = (p->def && p->def->kind == DK_CONST)
                              ? p->def->as.cnst.cval
                              : NULL;

        if (mb_cval_int(cv, &v)) {
            mb_switch1(m, mb_copy_place(m, place, ty), v, succ, fail);
        } else {
            bld_goto(m->b, succ);
        }
        return;
    }
    case HP_RANGE: {
        bool have_lo = p->lit != NULL;
        bool have_hi = p->lit2 != NULL;
        SirBlock cont;

        if (!have_lo && !have_hi) {
            bld_goto(m->b, succ);
            return;
        }
        if (have_lo && have_hi) {
            cont = bld_new_block(m->b);
            mb_test_compare(m, place, ty, (uint8_t)BIN_GE, p->lit, cont, fail);
            bld_set_cur(m->b, cont);
            if (m->b->cur == SIR_NONE)
                return;
            mb_test_compare(m, place, ty, (uint8_t)BIN_LE, p->lit2, succ, fail);
        } else if (have_lo) {
            mb_test_compare(m, place, ty, (uint8_t)BIN_GE, p->lit, succ, fail);
        } else {
            mb_test_compare(m, place, ty, (uint8_t)BIN_LE, p->lit2, succ, fail);
        }
        return;
    }
    case HP_VARIANT:
        mb_test_variant(m, p, place, ty, succ, fail);
        return;
    case HP_TUPLE:
        mb_test_fields(m, p, place, ty, succ, fail, false);
        return;
    case HP_STRUCT:
        mb_test_fields(m, p, place, ty, succ, fail, true);
        return;
    case HP_OR:
        if (!p->kids || p->n == 0) {
            bld_goto(m->b, fail);
            return;
        }
        for (i = 0; i < p->n; i++) {
            const HirPat *kid = p->kids[i];
            SirBlock next;
            bool last = (i + 1 == p->n);

            if (!kid || mb_pat_trivial(kid)) {
                bld_goto(m->b, succ);
                return;
            }
            next = last ? fail : bld_new_block(m->b);
            mb_test(m, kid, place, ty, succ, next);
            if (last)
                return;
            bld_set_cur(m->b, next);
            if (m->b->cur == SIR_NONE)
                return;
        }
        return;
    default:
        bld_goto(m->b, succ);
        return;
    }
}

static bool mb_top_scope_kind(const Bld *b, uint8_t kind) {
    if (!b || !b->scopes.v || b->scopes.n == 0)
        return false;
    return b->scopes.v[b->scopes.n - 1].kind == kind;
}

static void mb_mscope_cleanup(MB *m, const HirExpr *at) {
    uint32_t i;

    if (!m || m->b->cur == SIR_NONE)
        return;
    i = m->nmscope_temps;
    while (i > 0) {
        SirLocal local = m->mscope_temps[--i];
        SirTy ty;

        if (!m->b->body || local >= m->b->body->nlocals)
            continue;
        ty = m->b->body->locals[local].ty;
        if (mb_needs_drop(m->b, ty)) {
            SirStmt d;

            memset(&d, 0, sizeof d);
            d.kind = (uint8_t)ST_DROP;
            d.org = bld_origin(m->b, at);
            d.u.drop.place = mb_local_place(m->b, local);
            d.u.drop.dk = (uint8_t)DROP_TEMP;
            bld_emit(m->b, d);
        }
        {
            SirStmt sd;

            memset(&sd, 0, sizeof sd);
            sd.kind = (uint8_t)ST_STORAGE_DEAD;
            sd.org = bld_origin(m->b, at);
            sd.u.local = local;
            bld_emit(m->b, sd);
        }
    }
}

void bld_match(Bld *b, const struct HirExpr *e, SirPlace *dst) {
    MB m;
    const HirArm *arms;
    uint32_t n, i;
    bool need_scratch = false;
    bool need_guard = false;
    SirBlock merge;
    bool fallback = false;
    bool scope_lost = false;

    if (!b || !e || !b->body)
        return;
    if (b->cur == SIR_NONE)
        return;
    memset(&m, 0, sizeof m);
    m.b = b;
    m.e = e;
    m.scrut_expr = e->a;
    m.scratch = SIR_NONE;
    m.guard_tmp = SIR_NONE;
    m.mode = BA_VALUE;
    arms = e->arms;
    n = e->narms;

    for (i = 0; i < n; i++) {
        if (arms[i].guard)
            need_guard = true;
        if (mb_pat_needs_scratch(b, arms[i].pat))
            need_scratch = true;
    }

    bld_scope_push(b, BS_MATCH_TEMP, SIR_NONE);
    m.match_depth = b->scopes.n;

    /* Evaluate the scrutinee once.  A place expression is used directly; any
     * other expression materialises in a match-scope temporary. */
    if (e->a) {
        if (mb_is_place_expr(e->a)) {
            m.scrut = bld_place(b, e->a, BA_VALUE);
            m.scrut_ty = e->a->ty;
        } else {
            SirTy ty = e->a->ty ? e->a->ty : e->ty;
            SirLocal tmp = bld_temp(b, ty, e->a);

            if (tmp != SIR_NONE) {
                SirPlace tp = mb_local_place(b, tmp);

                mb_note_mscope(&m, tmp);
                bld_expr_into(b, e->a, tp);
                m.scrut = tp;
                m.scrut_ty = ty;
            }
        }
    }
    if (!m.scrut_ty && e->a)
        m.scrut_ty = e->a->ty;

    /* Peel one leading borrow for the pattern tests (Q124). */
    if (m.scrut_ty) {
        SirTyKind k = mb_kind(b, m.scrut_ty);

        if (k == STK_REF || k == STK_MUT) {
            SirTy inner = NULL;

            m.mode = (k == STK_REF) ? BA_SHARED : BA_EXCL;
            if (b->tv && b->tv->arg)
                inner = b->tv->arg(b->tv->cx, m.scrut_ty, 0);
            m.scrut = mb_deref_place(b, m.scrut, m.scrut_ty);
            if (inner)
                m.scrut_ty = inner;
        }
    }

    if (need_scratch) {
        m.scratch_ty = mb_pick_scratch_ty(b, e);
        if (!m.scratch_ty && b->cx && b->cx->tc)
            m.scratch_ty = (SirTy)ty_prim(b->cx->tc, P_I32);
        if (!m.scratch_ty)
            m.scratch_ty = m.scrut_ty;
        m.scratch = bld_temp(b, m.scratch_ty, e);
        if (m.scratch != SIR_NONE) {
            mb_note_mscope(&m, m.scratch);
            if (!m.scratch_ty && b->body->nlocals > m.scratch)
                m.scratch_ty = b->body->locals[m.scratch].ty;
        }
    }
    if (need_guard) {
        m.guard_ty = mb_first_guard_ty(b, e);
        if (!m.guard_ty)
            m.guard_ty = m.scratch_ty;
        m.guard_tmp = bld_temp(b, m.guard_ty, e);
        if (m.guard_tmp != SIR_NONE) {
            mb_note_mscope(&m, m.guard_tmp);
            if (!m.guard_ty && b->body->nlocals > m.guard_tmp)
                m.guard_ty = b->body->locals[m.guard_tmp].ty;
        }
    }

    /* Attribute any locals created while forming the scrutinee place to the
     * match temp scope and emit their StorageLive before the first test. */
    mb_sync_locals(&m, e);

    merge = bld_new_block(b);

    if (n == 0 || b->cur == SIR_NONE) {
        if (b->cur != SIR_NONE)
            bld_goto(b, merge);
        bld_set_cur(b, merge);
        if (mb_top_scope_kind(b, (uint8_t)BS_MATCH_TEMP))
            bld_scope_pop(b);
        else
            mb_mscope_cleanup(&m, e);
        return;
    }

    for (i = 0; i < n; i++) {
        const HirArm *arm = &arms[i];
        bool last = (i + 1 == n);
        bool trivial = mb_pat_trivial(arm->pat);
        SirBlock body_blk = bld_new_block(b);
        SirBlock next_blk = SIR_NONE;
        bool need_next;

        need_next = !(last && trivial && !arm->guard);
        if (need_next)
            next_blk = bld_new_block(b);

        if (trivial) {
            if (b->cur != SIR_NONE)
                bld_goto(b, body_blk);
        } else {
            mb_test(&m, arm->pat, m.scrut, m.scrut_ty, body_blk, next_blk);
        }

        bld_set_cur(b, body_blk);
        /* An earlier arm that returned may have unwound the lexical scope
         * stack through bld_exit; make sure the arm still has its depth. */
        while (b->scopes.n < m.match_depth) {
            bld_scope_push(b, BS_MATCH_TEMP, SIR_NONE);
            scope_lost = true;
        }
        bld_scope_push(b, BS_BLOCK, SIR_NONE);

        if (arm->guard) {
            uint32_t first_local = b->body->nlocals;
            uint32_t bind_end;
            uint32_t extra_start;
            SirBlock ok_blk = bld_new_block(b);
            SirBlock fail_blk = bld_new_block(b);
            SirLocal scrut_root = SIR_NONE;
            SirPlace gplace;

            if (arm->pat)
                bld_pat_bind(b, arm->pat, m.scrut, BA_SHARED);
            mb_sync_locals(&m, arm->guard);
            bind_end = b->body->nlocals;
            if (m.scrut.base == PB_LOCAL)
                scrut_root = m.scrut.id;
            gplace = mb_local_place(b, m.guard_tmp);
            extra_start = b->body->nblocks;
            if (m.guard_tmp != SIR_NONE && b->cur != SIR_NONE)
                bld_expr_into(b, arm->guard, gplace);
            if (b->cur != SIR_NONE && m.guard_tmp != SIR_NONE)
                mb_switch1(&m, mb_copy_local(&m, m.guard_tmp, m.guard_ty),
                           1, ok_blk, fail_blk);
            else if (b->cur != SIR_NONE)
                bld_goto(b, ok_blk);
            mb_check_guard(b, body_blk, extra_start, first_local, bind_end,
                           scrut_root);

            /* Guard failure leaves the arm after dropping the shared-borrow
             * bindings made for the guard. */
            bld_set_cur(b, fail_blk);
            mb_cleanup_locals(&m, first_local, bind_end, arm->guard);
            if (b->cur != SIR_NONE) {
                if (need_next)
                    bld_goto(b, next_blk);
                else
                    bld_goto(b, merge);
            }

            /* Guard success performs the actual by-value/borrow binding. */
            bld_set_cur(b, ok_blk);
            while (b->scopes.n < m.match_depth) {
                bld_scope_push(b, BS_MATCH_TEMP, SIR_NONE);
                scope_lost = true;
            }
            if (!mb_top_scope_kind(b, (uint8_t)BS_BLOCK))
                bld_scope_push(b, BS_BLOCK, SIR_NONE);
            if (arm->pat && m.mode != BA_SHARED)
                bld_pat_bind(b, arm->pat, m.scrut, m.mode);
        } else if (arm->pat) {
            bld_pat_bind(b, arm->pat, m.scrut, m.mode);
        }

        if (b->cur != SIR_NONE && arm->body)
            bld_expr(b, arm->body, dst);
        if (b->scopes.n > m.match_depth &&
            mb_top_scope_kind(b, (uint8_t)BS_BLOCK))
            bld_scope_pop(b);
        if (b->cur != SIR_NONE)
            bld_goto(b, merge);

        if (need_next) {
            bld_set_cur(b, next_blk);
            fallback = !trivial || arm->guard != NULL;
        } else {
            bld_set_cur(b, SIR_NONE);
            fallback = false;
        }
    }

    if (fallback && b->cur != SIR_NONE)
        mb_emit_trap(&m, e);

    bld_set_cur(b, merge);
    if (!scope_lost && mb_top_scope_kind(b, (uint8_t)BS_MATCH_TEMP))
        bld_scope_pop(b);
    else
        mb_mscope_cleanup(&m, e);
}
