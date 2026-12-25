/* Aggregates, casts, unary/binary operators, sizeof/alignof and box
   (borrowck; compiler/docs/sir.md "Rvalues", spec/language.md §4.3, §4.3a,
   §4.3b, §4.3d, §4.8, §7.1, §11.2, §11.4).

   `bld_agg` is the one entry point build_expr.c dispatches these HIR forms
   to. Operands are always evaluated through `bld_operand`, in source order
   (spec/language.md §7.5/Q81), and the resulting `SirRvalue` is stored into
   `*dst` with one ST_ASSIGN. When `dst == NULL` (the value is discarded) the
   result is materialised in a temporary of the current temp scope through
   `bld_temp`, so an owned aggregate or box is dropped by the scope exit
   sequence; a Copy result just gets a dead temporary.

   Conventions fixed here because sir.h leaves the payload layout to the
   builder (compiler/docs/sir.md "Rvalues"):

     SAG_STRUCT ops are in declared field order; a field omitted from the
                 literal (Zeroable by spec/language.md §4.3a, Q38) has an
                 opaque zero constant (`SO_CONST` with `k == NULL` and the
                 field type), not a moved operand.
     SAG_TUPLE ops are the elements in order.
     SAG_ARRAY ops are the written elements in order. A trailing `..`
                 (NF_ZERO_FILL, Q164) is not expanded: `rv.n` is smaller than
                 the array length in `rv.ty`, which lower zero-fills. The length
                 itself is not reachable through TyView (see the header gaps
                 noted in the review report).
     SAG_VARIANT ops[0] is the variant discriminant: an `SO_CONST` CV_INT
                 carrying the variant's `HirDef.as.variant.disc` value (the
                 declaration index when `has_disc` was not filled), typed by
                 the enum type. ops[1..] are the non-void payload operands in
                 declaration order.
     RV_BOX `sub` is IN_BOX or IN_BOX_ZEROED from intrin.h; `ops[0]` is
                 the moved value for `box(v)`, and an opaque zero constant of
                 the pointee type for `box_zeroed(T)`. `traced` is 1 when the
                 pointee is GC-carrying (invariant I3, spec/language.md
                 §11.4).

   `sizeof(T)` and `alignof(T)` in run-time position lower to an opaque
   constant of type `usize` (`SO_CONST` with `k == NULL`): the borrow checker
   only needs that it is a constant value, and no TyView query reports layout
   (spec/language.md §7.1/Q146; see the header gap in the report). The
   statement origin keeps the HIR node (`SirOrigin.hexpr`), so lower can lower
   the run-time size/alignment from it.

   Value-position `&&` and `||` (outside a condition, where build_if.c owns
   the condition lowering) are lowered to short-circuit `TM_SWITCH` blocks:
   the left operand is tested and either the short result or the right
   operand reaches the destination. `cond` names the tested left operand and
   `cond_whole` the whole written expression, as proof expects (compiler/docs/
   sir.md "Terminators"). */

#include "sirbuild.h"
#include "check/check.h"
#include "intrin.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "ct/value.h"
#include "syntax/ast.h"

#include <string.h>

/* ---- small helpers ---- */

static HirId agg_hir_id(const HirExpr *e) {
    return (e && e->ast) ? (HirId)e->ast->id : (HirId)0;
}

static SirOperand agg_const(SirTy ty, SirConst k) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_CONST;
    o.ty = ty;
    o.k = k;
    return o;
}

static SirOperand agg_copy(SirTy ty, SirPlace p) {
    SirOperand o;

    memset(&o, 0, sizeof o);
    o.kind = SO_COPY;
    o.ty = ty;
    o.place = p;
    return o;
}

static const CtVal *agg_bool_val(Bld *b, bool v) {
    CtVal *c = (CtVal *)arena_alloc(b->a, sizeof *c);

    c->k = CV_BOOL;
    c->bits = 1;
    c->sgn = false;
    c->as.b = v;
    return c;
}

static const CtVal *agg_int_val(Bld *b, uint64_t bits) {
    CtVal *c = (CtVal *)arena_alloc(b->a, sizeof *c);

    c->k = CV_INT;
    c->bits = 64;
    c->sgn = false;
    c->as.u = bits;
    return c;
}

static SirOperand *agg_ops(Bld *b, uint32_t n) {
    size_t bytes;

    if (!n)
        return NULL;
    bytes = (size_t)n * sizeof(SirOperand);
    if (bytes / sizeof(SirOperand) != (size_t)n)
        base_alloc_too_large("SIR aggregate operands");
    return (SirOperand *)arena_alloc(b->a, bytes);
}

/* The destination place: *dst when the caller supplied one, otherwise a
   fresh temporary of the current temp scope (bld_temp registers it). */
static SirPlace agg_dst(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirLocal t;

    if (dst)
        return *dst;
    t = bld_temp(b, e->ty, e);
    return sir_place_local(b->body, t);
}

static void agg_assign(Bld *b, const HirExpr *e, SirPlace place, SirRvalue rv) {
    SirStmt s;

    memset(&s, 0, sizeof s);
    s.kind = ST_ASSIGN;
    s.org = bld_origin(b, e);
    s.u.assign.dst = place;
    s.u.assign.rv = rv;
    bld_emit(b, s);
}

/* `dest = use op`, the common RV_USE assignment. */
static void agg_use(Bld *b, const HirExpr *e, SirPlace dest, SirOperand op,
                    SirTy ty) {
    SirOperand *ops = agg_ops(b, 1);
    SirRvalue rv;

    ops[0] = op;
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_USE;
    rv.ty = ty;
    rv.n = 1;
    rv.ops = ops;
    agg_assign(b, e, dest, rv);
}

static void agg_rv_agg(Bld *b, const HirExpr *e, SirPlace *dst, uint8_t sub,
                       SirOperand *ops, uint32_t n) {
    SirPlace place = agg_dst(b, e, dst);
    SirRvalue rv;

    memset(&rv, 0, sizeof rv);
    rv.kind = RV_AGG;
    rv.sub = sub;
    rv.ty = e->ty;
    rv.n = n;
    rv.ops = ops;
    agg_assign(b, e, place, rv);
}

/* ---- casts (spec/language.md §4.8) ---- */

static bool agg_numeric_kind(SirTyKind k) {
    return k == STK_INT || k == STK_FLOAT || k == STK_BOOL ||
           k == STK_CHAR || k == STK_PLAIN_ENUM;
}

static bool agg_borrow_kind(SirTyKind k) {
    return k == STK_REF || k == STK_MUT || k == STK_OWN;
}

/* Map the source/target kinds onto SirCastKind. The four special kinds carry
   the meaning the passes need: SCK_DYN is the generics trait-object coercion,
   SCK_BORROW_TO_RAW is the proof exposure event (`&x as ptr T`, `^x as ptr T`),
   SCK_RAW_TO_BORROW is the unsafe pointer-to-borrow conversion, and every
   numeric/enum/char conversion is SCK_NUMERIC; the remaining rows (pointer to
   pointer, gc to own, function-value casts) are SCK_OTHER. */
static uint8_t agg_cast_kind(Bld *b, SirTy from, SirTy to) {
    const TyView *tv = b->tv;
    SirTyKind fk, tk;

    if (!tv || !tv->kind || !from || !to)
        return SCK_OTHER;
    fk = tv->kind(tv->cx, from);
    tk = tv->kind(tv->cx, to);
    if (tk == STK_DYN_REF || tk == STK_DYN_MUT || tk == STK_DYN_OWN)
        return SCK_DYN;
    if (agg_borrow_kind(fk) && tk == STK_PTR)
        return SCK_BORROW_TO_RAW;
    if (fk == STK_PTR && agg_borrow_kind(tk))
        return SCK_RAW_TO_BORROW;
    if (agg_numeric_kind(fk) && agg_numeric_kind(tk))
        return SCK_NUMERIC;
    return SCK_OTHER;
}

static void agg_cast(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand *ops = agg_ops(b, 1);
    SirPlace place;
    SirRvalue rv;

    if (!e->a)
        return;
    ops[0] = bld_operand(b, e->a);
    place = agg_dst(b, e, dst);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_CAST;
    rv.sub = agg_cast_kind(b, e->a->ty, e->ty);
    rv.ty = e->ty;
    rv.n = 1;
    rv.ops = ops;
    agg_assign(b, e, place, rv);
}

/* ---- unary and binary operators (spec/language.md §7.1) ---- */

static void agg_unary(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand *ops;
    SirPlace place;
    SirRvalue rv;

    /* `&`, `^` and `*` are rewritten by typeck to HK_BORROW_CORE / HK_DEREF_BI
       and never reach this builder; only `-`, `!` and `~` are RV_UNARY. */
    if (!e->a || (e->op != UN_NEG && e->op != UN_NOT && e->op != UN_BITNOT))
        return;
    ops = agg_ops(b, 1);
    ops[0] = bld_operand(b, e->a);
    place = agg_dst(b, e, dst);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_UNARY;
    rv.sub = (uint8_t)e->op;
    rv.ty = e->ty;
    rv.n = 1;
    rv.ops = ops;
    agg_assign(b, e, place, rv);
}

static bool agg_is_logic(const HirExpr *e) {
    /* `mask` overloads && and || as lane-wise bitwise operators (Q202);
       only a bool-valued expression is short-circuit control flow. */
    if (!e || e->kind != HX_BINARY ||
        (e->op != BIN_LAND && e->op != BIN_LOR))
        return false;
    return !(e->ty && ty_prune(e->ty)->kind == TY_MASK);
}

/* Lower a short-circuit expression into DEST. WHOLE is the HirId of the
   outermost written condition/expression, carried by every SWITCH of the
   chain (compiler/docs/sir.md "Terminators"). */
static void agg_logic_into(Bld *b, const HirExpr *e, SirPlace dest,
                           HirId whole);

/* Evaluate one operand of a short-circuit chain to an operand that can be
   tested. A nested `&&`/`||` is lowered with the same WHOLE into a bool
   temporary first so its own SWITCHes keep the outermost provenance. */
static SirOperand agg_logic_operand(Bld *b, const HirExpr *e, HirId whole) {
    if (agg_is_logic(e)) {
        SirLocal t = bld_temp(b, e->ty, e);
        SirPlace p = sir_place_local(b->body, t);

        agg_logic_into(b, e, p, whole);
        return agg_copy(e->ty, p);
    }
    return bld_operand(b, e);
}

static void agg_logic_into(Bld *b, const HirExpr *e, SirPlace dest,
                           HirId whole) {
    bool is_and = (e->op == BIN_LAND);
    SirOperand lhs, rhs;
    SirBlock b_short, b_rhs, b_join;
    SirCase *cs;

    lhs = agg_logic_operand(b, e->a, whole);
    b_short = bld_new_block(b);
    b_rhs = bld_new_block(b);
    b_join = bld_new_block(b);
    cs = (SirCase *)arena_alloc(b->a, sizeof *cs);
    cs->value = is_and ? 0 : 1;           /* value of lhs that short-circuits */
    cs->target = b_short;
    bld_switch(b, lhs, cs, 1, b_rhs, SW_OTHER, agg_hir_id(e->a), whole,
               SIR_NONE);

    /* Short-circuit arm: the result is the constant that decided it
       (`false` for `&&`, `true` for `||`). */
    bld_set_cur(b, b_short);
    agg_use(b, e, dest, agg_const(e->ty, agg_bool_val(b, !is_and)), e->ty);
    bld_goto(b, b_join);

    /* Right arm: evaluate the right operand into the destination. The
       right operand's temporaries belong to this arm only: they must be
       StorageDead before the join, or the short-circuit path (which never
       created them) would reach the join with a different storage state
       (Q140). */
    bld_set_cur(b, b_rhs);
    bld_scope_push(b, BS_COND_TEMP, SIR_NONE);
    if (agg_is_logic(e->b)) {
        agg_logic_into(b, e->b, dest, whole);
    } else {
        rhs = e->b ? bld_operand(b, e->b)
                   : agg_const(e->ty, agg_bool_val(b, is_and));
        agg_use(b, e, dest, rhs, e->ty);
    }
    bld_scope_pop(b);
    bld_goto(b, b_join);

    bld_set_cur(b, b_join);
}

static bool agg_binop_borrows(uint8_t op) {
    switch (op) {
    case BIN_ADD: case BIN_SUB: case BIN_MUL: case BIN_DIV: case BIN_REM:
    case BIN_EQ: case BIN_NE: case BIN_LT: case BIN_LE: case BIN_GT: case BIN_GE:
        return true;
    default:
        return false;
    }
}

static void agg_binary(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirOperand *ops;
    SirPlace place;
    SirRvalue rv;

    if (!e->a || !e->b)
        return;
    if (agg_is_logic(e)) {
        SirPlace dest = agg_dst(b, e, dst);

        agg_logic_into(b, e, dest, agg_hir_id(e));
        return;
    }
    /* Operands left to right (spec/language.md §7.5/Q81). The HIR node is
       the shared operator enum, so its value is the SIR `sub` id. */
    ops = agg_ops(b, 2);
    ops[0] = bld_operand(b, e->a);
    ops[1] = bld_operand(b, e->b);
    /* Q140 / prelude/reqs.craft: arithmetic and comparison requirements on a
       TY_PARAM take ref(T) operands, so they read rather than move. */
    if (agg_binop_borrows((uint8_t)e->op) && b->tv && b->tv->kind) {
        for (uint32_t i = 0; i < 2; i++) {
            if (ops[i].kind == SO_MOVE && ops[i].flags == 0 && ops[i].ty &&
                b->tv->kind(b->tv->cx, ops[i].ty) == STK_PARAM)
                ops[i].kind = SO_COPY;
        }
    }
    place = agg_dst(b, e, dst);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_BINARY;
    rv.sub = (uint8_t)e->op;
    rv.ty = e->ty;
    rv.n = 2;
    rv.ops = ops;
    agg_assign(b, e, place, rv);
}

/* ---- aggregates (spec/language.md §4.3, §4.3a, §4.3b, §4.3d) ---- */

static void agg_tuple(Bld *b, const HirExpr *e, SirPlace *dst) {
    uint32_t n = e->list.n, i;
    SirOperand *ops = agg_ops(b, n);

    for (i = 0; i < n; i++)
        ops[i] = e->list.v[i] ? bld_operand(b, e->list.v[i])
                              : agg_const(NULL, NULL);
    agg_rv_agg(b, e, dst, SAG_TUPLE, ops, n);
}

static void agg_array(Bld *b, const HirExpr *e, SirPlace *dst) {
    uint32_t n = e->list.n, i;
    SirOperand *ops = agg_ops(b, n);

    /* A trailing `..` (NF_ZERO_FILL) leaves the omitted tail out of ops; the
       array length is in rv.ty and those elements are zero (Q164). */
    for (i = 0; i < n; i++)
        ops[i] = e->list.v[i] ? bld_operand(b, e->list.v[i])
                              : agg_const(NULL, NULL);
    agg_rv_agg(b, e, dst, SAG_ARRAY, ops, n);
}

/* The struct/union declaration a literal head names, following an alias to
   its head. The literal head is `Name` or the applied `Name(type args)`. */
static const HirDef *agg_head_decl(const HirExpr *head) {
    const HirExpr *h = head;
    const HirDef *d;

    if (h && h->kind == HX_CALL)
        h = h->a;
    if (!h || (h->kind != HX_DEF && h->kind != HX_QUAL))
        return NULL;
    d = genh_canon_def(h->def);
    while (d && d->kind == DK_ALIAS && d->as.alias.head)
        d = genh_canon_def(d->as.alias.head);
    if (d && (d->kind == DK_STRUCT || d->kind == DK_UNION))
        return d;
    return NULL;
}

static uint32_t agg_field_index(const HirDef *decl, Sym name) {
    uint32_t i;

    if (!decl || !name || (decl->kind != DK_STRUCT && decl->kind != DK_UNION))
        return SIR_NONE;
    for (i = 0; i < decl->as.agg.fields.n; i++) {
        const HirDef *f = decl->as.agg.fields.v[i];

        if (f && f->name == name)
            return i;
    }
    return SIR_NONE;
}

static void agg_struct(Bld *b, const HirExpr *e, SirPlace *dst) {
    const HirDef *decl = agg_head_decl(e->a);
    uint32_t nf = 0, i, j;
    uint8_t *given;
    SirOperand *ops;

    if (decl)
        nf = decl->as.agg.fields.n;
    else if (b->tv && b->tv->nfields && e->ty)
        nf = b->tv->nfields(b->tv->cx, e->ty);
    ops = agg_ops(b, nf);
    given = nf ? (uint8_t *)arena_alloc(b->a, nf) : NULL;

    /* Evaluate the written field expressions in source order (Q81), then put
       each operand in its declared field slot: `S { b: x, a: y }` evaluates
       x before y but its AGG operands are (y, x). */
    for (i = 0; i < e->list.n; i++) {
        uint32_t idx = SIR_NONE;
        HirExpr *ve = e->list.v[i];

        if (!ve)
            continue;
        if (e->fnames && decl)
            idx = agg_field_index(decl, e->fnames[i]);
        else if (!e->fnames)
            idx = i;
        if (idx == SIR_NONE || idx >= nf) {
            /* The typer rejects an unknown or duplicate field; on an error
               path still evaluate the value so its side effects keep their
               order. */
            (void)bld_operand(b, ve);
            continue;
        }
        if (decl && idx < decl->as.agg.fields.n &&
            (decl->as.agg.fields.v[idx]->flags & DF_GHOST)) {
            SirTy ft = (b->tv && b->tv->field && e->ty)
                           ? b->tv->field(b->tv->cx, e->ty, idx)
                           : NULL;
            ops[idx] = agg_const(ft, NULL);
            given[idx] = 1;
            continue;
        }
        ops[idx] = bld_operand(b, ve);
        given[idx] = 1;
    }

    /* Omitted fields are zero-initialized (Q29/Q38); an opaque constant of the
       field type marks the zero value. */
    for (j = 0; j < nf; j++) {
        if (given[j])
            continue;
        SirTy ft = NULL;

        if (b->tv && b->tv->field && e->ty)
            ft = b->tv->field(b->tv->cx, e->ty, j);
        ops[j] = agg_const(ft, NULL);
    }
    agg_rv_agg(b, e, dst, SAG_STRUCT, ops, nf);
}

/* The variant's discriminant value: `disc` when the enum's discriminants were
   filled (`: T` or `= e`, Q200), otherwise the declaration index, which is
   also the default tag (spec/language.md §4.3b). */
static uint64_t agg_variant_disc(const HirDef *en, uint32_t idx) {
    if (en && en->kind == DK_ENUM && idx < en->as.en.variants.n) {
        const HirDef *v = en->as.en.variants.v[idx];

        if (v && v->as.variant.has_disc)
            return v->as.variant.disc;
    }
    return (uint64_t)idx;
}

static void agg_variant(Bld *b, const HirExpr *e, SirPlace *dst) {
    const HirCore *c = hir_core(e);
    const HirDef *en = c ? (const HirDef *)c->u.variant.decl : NULL;
    uint32_t vi = c ? c->u.variant.variant : 0;
    uint32_t np = e->list.n, n = 1 + np, i;
    SirOperand *ops = agg_ops(b, n);

    ops[0] = agg_const(e->ty, agg_int_val(b, agg_variant_disc(en, vi)));
    for (i = 0; i < np; i++)
        ops[1 + i] = e->list.v[i] ? bld_operand(b, e->list.v[i])
                                  : agg_const(NULL, NULL);
    agg_rv_agg(b, e, dst, SAG_VARIANT, ops, n);
}

/* ---- sizeof and alignof (spec/language.md §7.1, Q146) ---- */

static void agg_size_const(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirPlace place = agg_dst(b, e, dst);

    /* No TyView query reports layout, so the builder records an opaque
       constant of the result type (usize) and keeps the HIR node in the
       statement origin for the emitter. */
    agg_use(b, e, place, agg_const(e->ty, NULL), e->ty);
}

/* ---- box / box_zeroed (spec/language.md §11.2, §11.4) ---- */

/* The builtin names are prelude function declarations reached through an
   ordinary HX_CALL; `bld_call`/`build_expr` hands these two to bld_agg. */
static bool agg_box_kind(Bld *b, const HirExpr *e, bool *zeroed) {
    const HirExpr *cal;
    const HirDef *d;
    const char *name;

    if (!e || e->kind != HX_CALL || !e->a)
        return false;
    cal = e->a;
    if (cal->kind != HX_DEF && cal->kind != HX_QUAL)
        return false;
    d = cal->def;
    if (!d || !d->name || !b->cx || !b->cx->sema || !b->cx->sema->in)
        return false;
    name = intern_str(b->cx->sema->in, d->name, NULL);
    if (!name)
        return false;
    if (strcmp(name, "box") == 0) {
        *zeroed = false;
        return true;
    }
    if (strcmp(name, "box_zeroed") == 0) {
        *zeroed = true;
        return true;
    }
    return false;
}

static SirTy agg_box_pointee(Bld *b, const HirExpr *e, const HirExpr *arg) {
    const TyView *tv = b->tv;

    if (arg && arg->ty)
        return arg->ty;
    if (tv && tv->kind && tv->arg && e->ty &&
        tv->kind(tv->cx, e->ty) == STK_OWN)
        return tv->arg(tv->cx, e->ty, 0);
    return NULL;
}

static void agg_box(Bld *b, const HirExpr *e, SirPlace *dst, bool zeroed) {
    const HirExpr *arg = e->list.n ? e->list.v[0] : NULL;
    SirTy pointee = agg_box_pointee(b, e, arg);
    SirOperand *ops = agg_ops(b, 1);
    SirPlace place;
    SirRvalue rv;

    if (zeroed || !arg)
        ops[0] = agg_const(pointee, NULL);         /* box_zeroed(T) */
    else
        ops[0] = bld_operand(b, arg);              /* box(v) moves v in */
    place = agg_dst(b, e, dst);
    memset(&rv, 0, sizeof rv);
    rv.kind = RV_BOX;
    rv.sub = (uint8_t)(zeroed ? IN_BOX_ZEROED : IN_BOX);
    rv.ty = e->ty;
    rv.n = 1;
    rv.ops = ops;
    rv.traced = (pointee && b->tv && b->tv->gc_carrying &&
                 b->tv->gc_carrying(b->tv->cx, pointee)) ? 1u : 0u;
    agg_assign(b, e, place, rv);
}

/* `.len` on an array, slice, slice_mut or str (spec/language.md §4.4, §4.3,
   Q164): a built-in length rvalue, not a field projection. typeck types the
   member as `usize` without rewriting the node, so the builder recognises the
   same four base kinds the type checker's check_field does before field lookup. */
bool bld_is_len_member(const Bld *b, const struct HirExpr *e) {
    const HirExpr *base;
    const char *nm;
    SirTyKind k;

    if (!e || e->kind != HX_MEMBER || !e->name || !e->a)
        return false;
    if (e->def && e->def->kind != DK_FIELD)
        return false;
    nm = intern_str_any(e->name);
    if (!nm || strcmp(nm, "len") != 0)
        return false;
    base = e->a;
    if (!base->ty)
        return false;
    if (b && b->tv && b->tv->kind) {
        k = b->tv->kind(b->tv->cx, base->ty);
    } else {
        const Type *t = ty_prune((const Type *)base->ty);

        if (!t)
            return false;
        switch (t->kind) {
        case TY_ARRAY: k = STK_ARRAY; break;
        case TY_SLICE: k = STK_SLICE; break;
        case TY_SLICE_MUT: k = STK_SLICE_MUT; break;
        case TY_STR: k = STK_STR; break;
        default: return false;
        }
    }
    return k == STK_ARRAY || k == STK_SLICE || k == STK_SLICE_MUT ||
           k == STK_STR;
}

/* Lower `base.len` into DST by reading the place's length. The base is a
   place (a local, field, element or global) or is materialised into a
   temporary by bld_place; no borrow or loan is formed. */
static void agg_len(Bld *b, const HirExpr *e, SirPlace *dst) {
    SirPlace base = bld_place(b, e->a, BA_VALUE);
    SirPlace place = agg_dst(b, e, dst);
    SirRvalue rv;

    memset(&rv, 0, sizeof rv);
    rv.kind = RV_LEN;
    rv.ty = e->ty;
    rv.place = base;
    agg_assign(b, e, place, rv);
}

/* ---- entry point ---- */

void bld_agg(Bld *b, const HirExpr *e, SirPlace *dst) {
    bool zeroed = false;

    if (!b || !e)
        return;
    if (e->kind == HX_TUPLE && e->list.n == 0)
        return;                         /* `` empty value has no storage */
    switch (e->kind) {
    case HX_UNARY:
        agg_unary(b, e, dst);
        break;
    case HX_BINARY:
        agg_binary(b, e, dst);
        break;
    case HX_CAST:
        agg_cast(b, e, dst);
        break;
    case HX_TUPLE:
        agg_tuple(b, e, dst);
        break;
    case HX_ARRAY:
        agg_array(b, e, dst);
        break;
    case HX_STRUCTLIT:
        agg_struct(b, e, dst);
        break;
    case HK_VARIANT:
        agg_variant(b, e, dst);
        break;
    case HX_MEMBER:
        if (bld_is_len_member(b, e))
            agg_len(b, e, dst);
        break;
    case HX_SIZEOF:
    case HX_ALIGNOF:
        agg_size_const(b, e, dst);
        break;
    case HX_CALL:
        if (agg_box_kind(b, e, &zeroed))
            agg_box(b, e, dst, zeroed);
        break;
    /* Literal leaves are normally lowered by bld_operand/build_expr; this
       arm keeps bld_agg total for a dispatcher that forwards them here. */
    case HX_INT: case HX_FLOAT: case HX_STR: case HX_CHAR: case HX_BOOL:
    case HX_NULL: case HX_DURATION: case HX_CTVAL: case HX_CTBYTES: {
        SirPlace place = agg_dst(b, e, dst);

        agg_use(b, e, place, bld_operand(b, e), e->ty);
        break;
    }
    default:
        break;
    }
}
