/*
 * SIR operand construction (compiler/docs/sir.md, "Operands"; "Builder
 * rules"): value expressions become an operand, a constant, or a temporary
 * materialised in the current temporary scope.
 *
 * Three kinds of HIR expression yield an operand without creating a
 * temporary:
 *   - a literal or compile-time value is an SO_CONST operand;
 *   - a place expression (a local, a global const/var, a field, an index, a
 *     dereference or a tuple field) is read with SO_COPY when TyView says the
 *     type is Copy and with SO_MOVE otherwise;
 *   - a borrow expression is delegated to build_borrow.c, which emits
 *     its REF and returns the operand of the resulting view.
 *
 * An implicit reborrow coercion (the type checker's HK_COERCE with CO_REBORROW, Q77) is a
 * property of the operand, not a value: the place is read with SO_MOVE and
 * SOF_REBORROW, and no temporary sits in between so the loan and the access
 * still name the caller's place.
 *
 * Every other value expression is materialised: a temporary local is created
 * through bld_temp (registered in the current temporary scope), the
 * expression is lowered into it, and the operand reads the temporary (Copy
 * for a Copy type, move otherwise).
 *
 * bld_expr_into lowers an expression into an existing destination place.
 * Direct operands are assigned there with one RV_USE; the dispatcher
 * (build_expr.c) handles the remaining kinds, which can write the
 * destination directly.
 */

#include <stdlib.h>
#include <string.h>

#include "sirbuild.h"
#include "sema/hir_core.h"
#include "check/check.h"
#include "ct/ct.h"
#include "ct/value.h"

/* A constant operand's literal value. SirConst is the resolver's CtVal tree; the
 * builder owns the nodes it produces and keeps them in the body arena.
 * CtVal has no float kind (Q119 stores float constants as IEEE bits), so a
 * float literal is encoded as a 64-bit bit pattern in CV_INT with bits = 64
 * and sgn = false: the type in the operand says it is a float, and the
 * pattern is the f64 rounding of the literal (lower narrows to f32 when the
 * type says so). Integer magnitudes are stored the same way, unsigned at 64
 * bits, which prints correctly for every written integer value; negation is
 * an RV_UNARY of the positive literal. */
_Static_assert(sizeof(double) == sizeof(uint64_t),
               "float literal encoding assumes IEEE-754 binary64");

static CtVal *cv_new(Bld *b, CtKind k) {
    CtVal *v;

    if (!b || !b->a)
        return NULL;
    v = (CtVal *)arena_alloc(b->a, sizeof *v);
    v->k = k;
    return v;
}

static int64_t u64_to_i64(uint64_t u) {
    int64_t i;

    memcpy(&i, &u, sizeof i);
    return i;
}

/* The IEEE-754 binary64 bit pattern of the source text. The front end has
 * already validated the literal; a malformed text (which cannot reach the
 * builder on a successful check) folds to zero rather than guessing. */
static uint64_t float_bits(const HirExpr *e) {
    const char *txt = e->lit.u.f.text;
    char *end = NULL;
    double d;
    uint64_t bits = 0;

    if (!txt)
        return 0;
    d = strtod(txt, &end);
    if (end == txt || (end && *end != '\0'))
        d = 0.0;
    memcpy(&bits, &d, sizeof bits);
    return bits;
}

static const CtVal *literal_cval(Bld *b, const HirExpr *e) {
    CtVal *v;

    switch (e->kind) {
    case HX_CTVAL:
        return e->cval;
    case HX_INT:
        v = cv_new(b, CV_INT);
        if (v) {
            v->bits = 64;
            v->sgn = false;
            v->as.i = u64_to_i64(e->lit.u.i.mag);
        }
        return v;
    case HX_DURATION:
        v = cv_new(b, CV_INT);
        if (v) {
            v->bits = 64;
            v->sgn = false;
            v->as.i = u64_to_i64(e->lit.u.dur_ms);
        }
        return v;
    case HX_FLOAT:
        v = cv_new(b, CV_INT);
        if (v) {
            v->bits = 64;
            v->sgn = false;
            v->as.i = u64_to_i64(float_bits(e));
        }
        return v;
    case HX_BOOL:
        v = cv_new(b, CV_BOOL);
        if (v)
            v->as.b = e->lit.u.b;
        return v;
    case HX_CHAR:
        v = cv_new(b, CV_CHAR);
        if (v)
            v->as.ch = e->lit.u.ch;
        return v;
    case HX_STR:
        v = cv_new(b, CV_STR);
        if (v) {
            v->as.s.p = (const char *)e->lit.u.s.p;
            v->as.s.n = e->lit.u.s.n;
        }
        return v;
    case HX_CTBYTES:
        v = cv_new(b, CV_BYTES);
        if (v) {
            v->as.s.p = (const char *)e->lit.u.s.p;
            v->as.s.n = e->lit.u.s.n;
        }
        return v;
    case HX_NULL:
        v = cv_new(b, CV_INT);
        if (v) {
            v->bits = 64;
            v->sgn = false;
            v->as.i = 0;
        }
        return v;
    default:
        return NULL;
    }
}

static bool is_constant_kind(const HirExpr *e) {
    switch (e->kind) {
    case HX_CTVAL:
    case HX_INT:
    case HX_FLOAT:
    case HX_STR:
    case HX_CHAR:
    case HX_BOOL:
    case HX_NULL:
    case HX_DURATION:
    case HX_CTBYTES:
        return true;
    default:
        return false;
    }
}

static bool is_method_value(const HirExpr *e) {
    return e->def && e->def->kind == DK_METHOD;
}

/* Whether E denotes a place: the forms typeck types in place context (see
 * tc_is_place and the borrow checker's place walk). HK_TEMP is an owner
 * temporary wrapper over a value, not a place; a method designator is a
 * value, not a field place. */
static bool is_place_expr(const Bld *b, const HirExpr *e) {
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def &&
               (e->def->kind == DK_VAR || e->def->kind == DK_CONST ||
                e->def->kind == DK_CPARAM);
    case HX_MEMBER:
        return !is_method_value(e) && !bld_is_len_member(b, e);
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

static bool is_borrow_expr(const HirExpr *e) {
    return e->kind == HX_BORROW || e->kind == HK_BORROW_CORE;
}

/* typeck wraps a direct call argument or receiver that is an exclusive view in
 * HK_COERCE CO_REBORROW (Q77). The coercion shortens the view's lifetime
 * and is represented by SOF_REBORROW on the operand. */
static const HirExpr *reborrow_operand(const HirExpr *e) {
    const HirCore *c;

    if (!e || e->kind != HK_COERCE)
        return NULL;
    c = hir_core(e);
    if (!c || c->kind != HK_COERCE || c->u.coerce.co_kind != CO_REBORROW)
        return NULL;
    return c->u.coerce.operand ? c->u.coerce.operand : e->a;
}

static bool is_direct_operand(const Bld *b, const HirExpr *e) {
    return is_constant_kind(e) || is_borrow_expr(e) || is_place_expr(b, e) ||
           reborrow_operand(e) != NULL;
}

static bool tv_is_copy(const Bld *b, SirTy ty) {
    if (!ty || !b || !b->tv || !b->tv->is_copy)
        return false;
    return b->tv->is_copy(b->tv->cx, ty);
}

/* Copy vs move is decided by the type's Copy property (Q77 list, no_copy,
 * where Copy(T)); the HIR use-mode flag is a hint from the typer and the
 * fallback when no TyView is available. Only Copy places may be read with
 * SO_COPY; every other place is consumed with SO_MOVE. */
static bool read_is_copy(const Bld *b, const HirExpr *e, SirTy ty) {
    if (ty && b && b->tv && b->tv->is_copy)
        return tv_is_copy(b, ty);
    return hir_use_mode(e) != UM_MOVE;
}

static SirOperand operand_from_place(Bld *b, const HirExpr *e, SirPlace p,
                                     SirTy ty, bool reborrow) {
    SirOperand o;
    bool copy;

    memset(&o, 0, sizeof o);
    copy = read_is_copy(b, e, ty);
    if (reborrow && !copy) {
        o.kind = SO_MOVE;
        o.flags = SOF_REBORROW;
    } else {
        o.kind = copy ? SO_COPY : SO_MOVE;
    }
    o.place = p;
    o.ty = ty ? ty : e->ty;
    return o;
}

static SirOperand materialise(Bld *b, const HirExpr *e) {
    SirLocal tmp;
    SirPlace tp;
    SirOperand o;

    if (!b || !b->body || !e)
        return operand_from_place(b, e, sir_place_local(b ? b->body : NULL, SIR_NONE), NULL, false);
    tmp = bld_temp(b, e->ty, e);
    tp = sir_place_local(b->body, tmp);
    bld_expr(b, e, &tp);
    memset(&o, 0, sizeof o);
    o.kind = tv_is_copy(b, e->ty) ? SO_COPY : SO_MOVE;
    o.place = tp;
    o.ty = e->ty;
    return o;
}

static const CtVal *const_def_value(Bld *b, const HirExpr *e) {
    const HirDef *d;
    const CtVal *v = NULL;

    if (!e || (e->kind != HX_DEF && e->kind != HX_QUAL))
        return NULL;
    d = e->def;
    if (!d || d->kind != DK_CONST || d->as.cnst.init != NULL)
        return NULL;
    v = d->as.cnst.cval;
    if (!v && b && b->cx && b->cx->sema)
        (void)ct_eval_const(b->cx->sema, (HirDef *)d, &v);
    return v;
}

SirOperand bld_operand(Bld *b, const struct HirExpr *e) {
    const HirExpr *inner;
    SirOperand o;
    SirPlace p;

    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    if (!e)
        return o;
    o.ty = e->ty;

    if ((inner = reborrow_operand(e)) != NULL) {
        o = bld_operand(b, inner);
        if (o.kind == SO_MOVE)
            o.flags |= SOF_REBORROW;
        o.ty = e->ty ? e->ty : o.ty;
        return o;
    }
    if (is_constant_kind(e)) {
        o.kind = SO_CONST;
        o.ty = e->ty;
        o.k = literal_cval(b, e);
        return o;
    }
    {
        const CtVal *cv = const_def_value(b, e);

        if (cv) {
            o.kind = SO_CONST;
            o.ty = e->ty;
            o.k = cv;
            return o;
        }
    }
    if ((e->kind == HX_DEF || e->kind == HX_QUAL) && e->def &&
        e->def->kind == DK_CPARAM) {
        o.kind = SO_CONST;
        o.ty = e->ty;
        o.cterm = e->cterm;
        return o;
    }
    if (is_borrow_expr(e)) {
        return bld_borrow(b, e);
    }
    if (is_place_expr(b, e)) {
        if (!b || !b->body)
            return o;
        p = bld_place(b, e, BA_VALUE);
        return operand_from_place(b, e, p, e->ty, false);
    }
    return materialise(b, e);
}

/* Emit `dst = use op` with the origin of E. The operand array lives in the
 * body arena: a SirStmt outlives the builder call that created it. */
static void emit_use(Bld *b, const HirExpr *e, SirPlace dst, SirOperand op) {
    SirStmt st;
    SirOperand *ops;

    if (!b || !b->a || !b->body)
        return;
    memset(&st, 0, sizeof st);
    st.kind = ST_ASSIGN;
    st.org = bld_origin(b, e);
    st.u.assign.dst = dst;
    st.u.assign.rv.kind = RV_USE;
    st.u.assign.rv.sub = 0;
    st.u.assign.rv.ty = op.ty ? op.ty : (e ? e->ty : NULL);
    st.u.assign.rv.n = 1;
    ops = (SirOperand *)arena_alloc(b->a, sizeof *ops);
    *ops = op;
    st.u.assign.rv.ops = ops;
    bld_emit(b, st);
}

void bld_expr_into(Bld *b, const struct HirExpr *e, SirPlace dst) {
    if (!b || !e)
        return;
    if (is_direct_operand(b, e)) {
        emit_use(b, e, dst, bld_operand(b, e));
        return;
    }
    bld_expr(b, e, &dst);
}
