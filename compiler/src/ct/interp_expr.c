#include "ct_int.h"
#include "meta_types.h"
#include "hyg.h"

#include <string.h>

#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/tc.h"

/* The expected-type form of ct_eval_expr_ct (defined below), for the callers
 * that know the type of the position: a declaration, a `return`, a body tail.
 * Not declared in ct_int.h: it is the interpreter's own entry point. */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);
/* ct_consts.c: the declared width of a float const (ISS-184).  A float
   constant is folded by Q119, never by the interpreter, so reaching it here
   is the E603 the spec asks for. */
int ct_const_float_bits(Sema *, const HirDef *);

CtCtx *ct_ctx_new(Sema *s, HirUnit *u, HirScope *sc, uint32_t seq) {
    CtCtx *cx = arena_alloc(s->arena, sizeof *cx);

    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->unit = u;
    cx->scope = sc;
    cx->seq = seq;
    cx->budget = s->opts.fuel ? s->opts.fuel : 1000000;
    cx->max_depth = 256;
    return cx;
}

void ct_ctx_free(CtCtx *cx) {
    (void)cx;                                   /* arena-owned */
}

uint32_t ct_bind_mark(CtCtx *cx) { return cx->nbinds; }

void ct_bind_release(CtCtx *cx, uint32_t mark) {
    if (mark < cx->nbinds)
        cx->nbinds = mark;
}

void ct_bind(CtCtx *cx, HirDef *d, const CtVal *v) {
    if (cx->nbinds == cx->capbinds) {
        uint32_t cap = cx->capbinds ? cx->capbinds * 2 : 16;
        struct CtBind *b = arena_alloc(cx->sema->arena, cap * sizeof *b);

        if (cx->nbinds)
            memcpy(b, cx->binds, cx->nbinds * sizeof *b);
        cx->binds = b;
        cx->capbinds = cap;
    }
    cx->binds[cx->nbinds].def = d;
    /* Tokens is a value type: binding it copies its mutable element buffer,
       so `var b = a;` and a function parameter do not alias the caller's
       sequence when one side pushes later. */
    cx->binds[cx->nbinds].val = (v && v->k == CV_TOKBUF) ? ctv_copy(cx, v) : v;
    cx->nbinds++;
}

const CtVal *ct_lookup(CtCtx *cx, HirDef *d) {
    for (uint32_t i = cx->nbinds; i > 0; i--)
        if (cx->binds[i - 1].def == d)
            return cx->binds[i - 1].val;
    return NULL;
}

/* Snapshot the active compile-time environment onto a quote token: when the
 * quote is stored in a Tokens sequence inside a loop and spliced later, each
 * element must resolve its `$` splices against the environment at the moment
 * the quote was evaluated, not the final one. */
static void quote_capture_binds(CtCtx *cx, CtVal *v) {
    CtSpliceBind *b;
    size_t m = 0;

    if (!cx->nbinds || !v)
        return;
    b = arena_alloc(cx->sema->arena, cx->nbinds * sizeof *b);
    for (uint32_t i = 0; i < cx->nbinds; i++) {
        HirDef *d = cx->binds[i].def;
        size_t j;

        if (!d || !d->name)
            continue;
        for (j = 0; j < m; j++)
            if (b[j].name == d->name)
                break;
        if (j == m) {
            b[m].name = d->name;
            m++;
        }
        {
            const CtVal *sv = cx->binds[i].val;

            if (sv && sv->k == CV_TOKBUF)
                sv = ctv_copy(cx, sv);
            b[j].val = sv;
        }
    }
    v->as.tok.binds = b;
    v->as.tok.nbinds = m;
}

/* ISS-167: a function-local `const` is a `DK_LOCAL` binding whose
 * initialiser lives on the enclosing `const` statement, not on the def (a
 * local has no `as.cnst`).  An array length is "a constant" in the term
 * language of `[N]T` (language.md §4.3), and §4.3's `typeof` bullet names
 * `const N: usize = sizeof(typeof(x));` as the spelling for an extent, so a
 * length that names such a binding must fold exactly as an item-level
 * `const` does (eval_const_def above).  The checker registers the
 * initialiser when it binds the local (sema/stmt.c,
 * bind_simple); the evaluator folds it on demand, once, and caches the
 * value.  A binding that is `var` is never registered: its value is not a
 * compile-time constant. */
typedef struct LocalConst {
    const HirExpr *init;
    const HirTy *ty;                 /* the declaration's annotation */
    const CtVal *cval;               /* folded value, once known */
    bool evaluating;                 /* a cycle guard, as DS_EVALUATING is */
    bool failed;                     /* its initialiser already reported */
} LocalConst;

/* Called with a local's def and its `const` statement.  Idempotent, and
 * harmless for anything that is not an immutable local with an initialiser. */
void ct_local_const_register(Sema *s, HirDef *d, const HirExpr *init,
                             const HirTy *ty) {
    LocalConst *lc;

    if (!s || !d || !init || d->kind != DK_LOCAL || (d->flags & DF_MUTABLE) ||
        d->ext)
        return;
    lc = arena_alloc(s->arena, sizeof *lc);
    lc->init = init;
    lc->ty = ty;
    d->ext = lc;
}

/* The value of a registered local `const`: 0 with *out set, 1 when the def
 * is not one, 2 when it is one but its initialiser could not be folded and
 * has already reported the reason (ISS-213: the caller must not add a second
 * E511 naming the local on top of the culprit's own diagnostic).  Evaluating
 * its initialiser needs the owning unit for layout checks (`sizeof` records
 * one), and an array length is elaborated outside any compile-time context,
 * so the unit is lent to the context for the call. */
static int eval_local_const(CtCtx *cx, HirDef *d, const CtVal **out) {
    LocalConst *lc = d ? (LocalConst *)d->ext : NULL;
    const CtVal *v = NULL;
    HirUnit *u0;
    int rc;

    if (!lc || !lc->init)
        return 1;
    if (lc->cval) {
        *out = lc->cval;
        return 0;
    }
    if (lc->failed)
        return 2;
    if (lc->evaluating) {
        sema_diag(cx->sema, SEV_ERROR, 606, d->pos, 0,
                  "constant '%s' depends on itself",
                  intern_str(cx->sema->in, d->name, NULL));
        cx->trapping = true;
        return 2;
    }
    lc->evaluating = true;
    u0 = cx->unit;
    if (!cx->unit && d->unit)
        cx->unit = d->unit;
    rc = ct_eval_expr_want(cx, lc->init, lc->ty, &v);
    cx->unit = u0;
    lc->evaluating = false;
    if (rc != 0) {
        /* Its initialiser has already reported the real diagnostic; remember
           that so another use of the binding does not repeat it either. */
        lc->failed = true;
        return 2;
    }
    lc->cval = v;
    *out = v;
    return 0;
}

/* ISS-213: the checker's array-length elaboration asks whether a named local
   const already failed to fold, so a second use of the binding does not add a
   misleading E300 after its initialiser's own diagnostic. */
bool ct_local_const_failed(const HirDef *d) {
    const LocalConst *lc = d ? (const LocalConst *)d->ext : NULL;

    return lc != NULL && lc->failed;
}

static int eval_const_def(CtCtx *cx, HirDef *d, const CtVal **out) {
    if (ct_const_float_bits(cx->sema, d) != 0) {
        sema_diag(cx->sema, SEV_ERROR, 603, d->pos, 0,
                  "a float in compile-time code");
        cx->trapping = true;
        return 1;
    }
    if (d->state == DS_VALUE_DONE || d->as.cnst.cval) {
        *out = d->as.cnst.cval;
        return *out ? 0 : 1;
    }
    if (d->state == DS_EVALUATING) {
        sema_diag(cx->sema, SEV_ERROR, 606, d->pos, 0, "constant '%s' depends on itself",
                  intern_str(cx->sema->in, d->name, NULL));
        cx->trapping = true;
        return 1;
    }
    if (!d->as.cnst.init) {
        /* An intrinsic constant of a compiler-provided unit: the value comes
         * from the CT intrinsic registry (std/target, ct_target.c). */
        int ir = ct_const_intrinsic(cx, d, out);

        if (ir == 0)
            return 0;
        if (ir < 0) {
            cx->trapping = true;
            return 1;
        }
    }
    d->state = DS_EVALUATING;
    {
        const CtVal *v = NULL;
        /* The declaration's type is the expectation the initialiser is read
         * with, so a literal in it takes the declared primitive type. */
        int rc = ct_eval_expr_want(cx, d->as.cnst.init, d->as.cnst.ty, &v);

        if (rc == 0) {
            ((HirDef *)d)->as.cnst.cval = v;
            d->state = DS_VALUE_DONE;
            *out = v;
            return 0;
        }
    }
    d->state = DS_ERROR;
    return 1;
}

/* A type name used as a compile-time value: CV_TYPE carries the HirTy the
   expansion machinery already knows how to interpret (§5.1-§5.2 receive
   `T: type` arguments this way).  A plain enum variant is a CV_ENUM over its
   parent declaration, so `when kind_of(T) == TypeKind.Struct` compares. */
static bool type_def_kind(DefKind k) {
    return k == DK_PRIM || k == DK_CTOR || k == DK_STRUCT || k == DK_ENUM ||
           k == DK_UNION || k == DK_ALIAS || k == DK_FOREIGN_TYPE || k == DK_TPARAM;
}

static uint32_t variant_index(const HirDef *v) {
    const HirDef *en = v ? v->parent : NULL;

    if (!en || en->kind != DK_ENUM)
        return 0;
    for (uint32_t i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] == v)
            return i;
    return 0;
}

static bool eval_name_value(CtCtx *cx, const HirExpr *e, const CtVal **out) {
    HirTy *ht;
    CtVal *v;

    if (!e->def)
        return false;
    if (e->def->kind == DK_VARIANT && e->def->parent &&
        e->def->as.variant.payload.n == 0) {
        v = ctv_new(cx, CV_ENUM);
        v->as.agg.def = e->def->parent;
        v->as.agg.variant = variant_index(e->def);
        *out = v;
        return true;
    }
    if (!type_def_kind(e->def->kind))
        return false;
    ht = hty_new(cx->sema, e->def->kind == DK_TPARAM ? HT_PARAM : HT_NAME, e->pos);
    ht->def = e->def;
    v = ctv_new(cx, CV_TYPE);
    v->as.ty = ht;
    *out = v;
    return true;
}

/* The member of a compile-time struct value (the Field/Variant/Param results
 * of meta_types.c).  The declaration's field order is the value's order. */
static const CtVal *struct_member(const CtVal *a, Sym name) {
    const HirDef *d = a ? a->as.agg.def : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return NULL;
    for (uint32_t i = 0; i < d->as.agg.fields.n && i < a->as.agg.n; i++)
        if (d->as.agg.fields.v[i]->name == name)
            return &a->as.agg.v[i];
    return NULL;
}


/* The zero value of a field a struct literal omits: primitives and str have
 * one (Q52), anything else must be written out and the caller reports it. */
static const CtVal *zero_of(CtCtx *cx, const Type *t) {
    if (!t)
        return NULL;
    if (t->kind == TY_PRIM) {
        if (t->prim == P_VOID)
            return NULL;
        if (t->prim == P_BOOL)
            return ctv_bool(cx, false);
        if (t->prim == P_CHAR)
            return ctv_int(cx, 0, 32, false);
        return ctv_int(cx, 0, (int)prim_bits_min(t->prim), prim_is_signed(t->prim));
    }
    if (t->kind == TY_STR) {
        CtVal *v = ctv_new(cx, CV_STR);

        v->as.s.p = "";
        v->as.s.n = 0;
        return v;
    }
    return NULL;
}

/* A payload variant constructed in compile-time code: `Shape.Circle(3)`.
 * The value is the CV_ENUM shape ct_materialise and the pattern matcher
 * (interp_pat.c, HP_VARIANT) already read: the parent enum declaration, the
 * variant index and the payload values in declaration order.  Before this
 * the call fell through to "call has no compile-time value" (ISS-144
 * item 4). */
static int eval_variant_ctor(CtCtx *cx, const HirDef *var,
                             const CtVal *const *args, uint32_t n, Pos at,
                             const CtVal **out) {
    const HirDef *en = var ? var->parent : NULL;
    uint32_t np;
    CtVal *v, *p;

    if (!en || en->kind != DK_ENUM) {
        ct_trap(cx, 601, at, "variant constructor without an enum declaration");
        return 1;
    }
    np = var->as.variant.payload.n;
    if (n != np) {
        ct_trap(cx, 601, at, "variant '%s' takes %u payload value%s, got %u",
                intern_str(cx->sema->in, var->name, NULL), np,
                np == 1 ? "" : "s", n);
        return 1;
    }
    p = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *p);
    for (uint32_t i = 0; i < n; i++)
        p[i] = *args[i];
    v = ctv_new(cx, CV_ENUM);
    v->as.agg.def = en;
    v->as.agg.variant = variant_index(var);
    v->as.agg.v = p;
    v->as.agg.n = n;
    *out = v;
    return 0;
}

/* A compile-time aggregate literal: [a, b, ..] (HX_ARRAY), (a, b) (HX_TUPLE)
 * and P { x: 1 } (HX_STRUCTLIT).  Without these a `comptime fn` body cannot build an
 * aggregate, so `quote { [1, 2, 3] }` is opaque to the evaluator (ISS-144).
 * Every loop charges a step per element (and per field): the element
 * evaluation charges its own steps, but the loop's own work is real too, so
 * without this a very long literal costs time without moving the budget. */
static int eval_aggregate(CtCtx *cx, const HirExpr *e, const CtVal **out) {
    if (e->kind == HX_STRUCTLIT) {
        /* ISS-181: the type head of a struct literal is `e->a`, the name
           expression the typer resolves; `e->def` is not set on HX_STRUCTLIT
           until check_structlit runs, which is after the CT stage has
           evaluated an item-level const initialiser.  Read the declaration
           from the type head (following an alias to its head, as the typer
           does) so the literal has its declaration in time. */
        const HirDef *d = e->def;

        if (!d && e->a && (e->a->kind == HX_DEF || e->a->kind == HX_QUAL))
            d = e->a->def;
        while (d && d->kind == DK_ALIAS && d->as.alias.head)
            d = d->as.alias.head;
        uint32_t n, k;
        CtVal *f;

        if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION)) {
            ct_trap(cx, 601, e->pos, "struct literal without a declaration");
            return 1;
        }
        n = d->as.agg.fields.n;
        f = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *f);
        {
            /* ISS-181: only an *omitted* field needs a zero value (Q52 gives
               one to primitives and str); a field the literal writes may be
               any compile-time value, including a nested struct or array.
               Deciding zero_of for every field regardless made a nested
               struct field fail with "must be written" even when it was
               written, so resolve the written fields first and zero only the
               rest. */
            bool *given = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *given);
            uint32_t *idxs = arena_alloc(cx->sema->arena,
                                         (e->list.n ? e->list.n : 1) * sizeof *idxs);

            memset(given, 0, (n ? n : 1) * sizeof *given);
            for (k = 0; k < e->list.n; k++) {
                uint32_t idx = k;

                if (ct_step(cx, e->pos))
                    return 1;
                if (e->fnames) {
                    uint32_t i;

                    for (i = 0; i < n; i++)
                        if (d->as.agg.fields.v[i]->name == e->fnames[k]) {
                            idx = i;
                            break;
                        }
                    if (i == n) {
                        ct_trap(cx, 601, e->pos, "no field '%s'",
                                intern_str(cx->sema->in, e->fnames[k], NULL));
                        return 1;
                    }
                }
                if (idx >= n) {
                    ct_trap(cx, 601, e->pos, "too many fields in a compile-time struct literal");
                    return 1;
                }
                idxs[k] = idx;
                given[idx] = true;
            }
            for (k = 0; k < n; k++) {
                const CtVal *z;
                const HirDef *fd;
                const Type *ft;

                if (given[k])
                    continue;
                if (ct_step(cx, e->pos))
                    return 1;
                /* The field's M3 type (`HirDef.ty`) is filled by the type
                   checker, which has not run yet at the CT stage; elaborate
                   the declared HirTy on demand so a zero value is decided on
                   the resolved type rather than on a missing one. */
                fd = d->as.agg.fields.v[k];
                ft = fd->ty;
                if (!ft && fd->as.field.ty)
                    ft = ty_elab(tc_for_sema(cx->sema), fd->as.field.ty,
                                 TYOF_LOCAL);
                z = zero_of(cx, ft);
                if (!z) {
                    ct_trap(cx, 601, e->pos, "field '%s' of a compile-time struct literal must be written",
                            intern_str(cx->sema->in, d->as.agg.fields.v[k]->name, NULL));
                    return 1;
                }
                f[k] = *z;
            }
            for (k = 0; k < e->list.n; k++) {
                const CtVal *v = NULL;

                if (ct_step(cx, e->pos))
                    return 1;
                if (ct_eval_expr_ct(cx, e->list.v[k], &v) || !v)
                    return 1;
                f[idxs[k]] = *v;
            }
        }
        {
            CtVal *r = ctv_new(cx, CV_STRUCT);

            r->as.agg.def = d;
            r->as.agg.v = f;
            r->as.agg.n = n;
            *out = r;
            return 0;
        }
    }
    {
        CtVal *r = ctv_new(cx, e->kind == HX_TUPLE ? CV_TUPLE : CV_ARRAY);
        CtVal *el = arena_alloc(cx->sema->arena, (e->list.n ? e->list.n : 1) * sizeof *el);
        uint32_t k;

        for (k = 0; k < e->list.n; k++) {
            const CtVal *v = NULL;

            if (ct_step(cx, e->pos))
                return 1;
            if (ct_eval_expr_ct(cx, e->list.v[k], &v) || !v)
                return 1;
            el[k] = *v;
        }
        r->as.arr.v = el;
        r->as.arr.n = e->list.n;
        *out = r;
        return 0;
    }
}

/* The declared type of a `const U: type = ...` is the compile-time `type`
 * name: a DK_STRUCT built by prelude_prim and marked DF_COMPTIME_ONLY. */
static bool hty_ct_type(CtCtx *cx, const HirTy *t) {
    const HirDef *d = t && t->kind == HT_NAME ? t->def : NULL;

    if (!d || d->kind != DK_STRUCT || !(d->flags & DF_COMPTIME_ONLY))
        return false;
    return strcmp(intern_str(cx->sema->in, d->name, NULL), "type") == 0;
}

/* The type a `sizeof`/`alignof` operand names when the operand is a compile-
 * time VALUE rather than a type name:
 *
 *   const U: type = i32;  ... sizeof(U)          -- the const's CV_TYPE
 *   sizeof(meta.type_of(x))                      -- a `comptime fn` type query
 *
 * A type query is written in a type position, so its syntax is re-read in the
 * expression category and evaluated unexpanded: the call stays a call and the
 * interpreter runs the intrinsic, instead of the expansion driver deciding it
 * sits in an expression position and rejecting its type result.  `sizeof(T)`
 * of an abstract parameter is neither a const nor a call, so it keeps the
 * E609 the layout model reports.  Returns 1 on a failure already reported. */
static int size_operand_value(CtCtx *cx, const HirExpr *e, const HirTy **out) {
    const HirTy *ht = e->tyarg;
    const CtVal *v = NULL;

    *out = NULL;
    if (!ht || ht->kind != HT_NAME || !ht->def)
        return 0;
    if (ht->def->kind == DK_CONST) {
        if (!hty_ct_type(cx, ht->def->as.cnst.ty))
            return 0;
        if (eval_const_def(cx, ht->def, &v))
            return 1;
        if (v && v->k == CV_TYPE && v->as.ty)
            *out = v->as.ty;
        return 0;
    }
    /* A `const` written inside a `comptime fn` body is a block binding, not an
       item: the interpreter holds its value in the binding stack. */
    if (ht->def->kind == DK_LOCAL || ht->def->kind == DK_PARAM ||
        ht->def->kind == DK_TPARAM) {
        v = ct_lookup(cx, ht->def);
        if (v && v->k == CV_TYPE && v->as.ty)
            *out = v->as.ty;
        return 0;
    }
    if (ht->def->kind == DK_CTFN) {
        const Node *arg = e->ast ? e->ast->a : NULL;
        const Node *en;
        HirExpr *he;
        TokSlice ts;

        if (!arg)
            return 0;
        ts = ct_lex_span(cx->sema, arg);
        if (!ts.v)
            return 0;
        en = ct_quote_try_toks(cx->sema, ts.v, ts.n, PC_EXPR);
        if (!en)
            return 0;
        /* The operand is written in the `comptime fn` body being interpreted, so its
           names (a parameter `x` of `type_of(x)`) resolve in that body's
           block, not in the caller scope the expansion builds in -- the same
           definition-site rule every other build of body syntax follows
           (ct_syntax_scope, Q152).  No rebinding of cx->scope is needed. */
        he = ct_hir_expr_unexpanded(cx->sema, ct_syntax_scope(cx), cx->seq, en);
        if (!he || he->kind == HX_ERR)
            return 0;
        if (ct_eval_expr_ct(cx, he, &v))
            return 1;
        if (v && v->k == CV_TYPE && v->as.ty)
            *out = v->as.ty;
    }
    return 0;
}

/* The primitive type an expected HirTy names: `u8`...`i64`, `isize`, `usize`,
 * and an alias whose head is one of them.  A `bool`, `char`, float, aggregate
 * or absent expectation is not an integer type, so a literal keeps its default
 * reading.  The names are the ones the prelude declares as DK_PRIM
 * (prelude_prim); this is the interpreter's only need for them outside HX_CAST
 * and the min_value/max_value fold below, which use the same table. */
static bool prim_of_hirty(CtCtx *cx, const HirTy *t, int *bits, bool *sgn) {
    return ct_int_prim(cx->sema, t, bits, sgn);
}

/* Type equality for a compile-time `==` on two values of type `type`
 * (spec/language.md §4.8): the same type constructor -- for a primitive or a
 * declared type, the same name -- with equal arguments.  The interpreter has
 * the written form (resolved names, term arguments), which is the rule's
 * "two neutral types are equal only when their written forms are identical";
 * a term this cannot read (a computed array length, a hole, a type still
 * being elaborated) is *not comparable*, and §4.8 says that is E501, not a
 * mismatch (rules.md G.5.4).  Returns 1 equal, 0 different, -1 not
 * comparable.
 *
 * CT-M3: HX_BINARY had no CV_TYPE case at all, so `t == i32` fell through to
 * ct_arith_bin and reported E601 "arithmetic on a non-integer". */
static int len_same(const HirExpr *a, const HirExpr *b) {
    if (a == b)
        return 1;
    if (!a || !b)
        return -1;
    if (a->kind == HX_INT && b->kind == HX_INT)
        return a->lit.u.i.mag == b->lit.u.i.mag ? 1 : 0;
    return -1;
}

static int hty_same(const HirTy *a, const HirTy *b, unsigned depth) {
    int r;

    if (a == b)
        return a ? 1 : 1;
    if (!a || !b)
        return -1;
    if (a->kind != b->kind)
        return 0;
    if (depth > 16)
        return -1;
    if (a->kind == HT_ERR)
        return -1;
    if (a->def != b->def)
        return 0;
    if (a->kind == HT_ARRAY) {
        r = len_same(a->len, b->len);
        if (r <= 0)
            return r;
    }
    if (a->args.n != b->args.n)
        return 0;
    for (uint32_t i = 0; i < a->args.n; i++)
        if ((r = hty_same(a->args.v[i], b->args.v[i], depth + 1)) <= 0)
            return r;
    if (a->inner != b->inner) {
        if (!a->inner || !b->inner)
            return 0;
        if ((r = hty_same(a->inner, b->inner, depth + 1)) <= 0)
            return r;
    }
    if (a->inner2 != b->inner2) {
        if (!a->inner2 || !b->inner2)
            return 0;
        if ((r = hty_same(a->inner2, b->inner2, depth + 1)) <= 0)
            return r;
    }
    return 1;
}

static int eval_expr(CtCtx *cx, const HirExpr *e, const HirTy *want, const CtVal **out);

int ct_eval_expr_want(CtCtx *cx, const HirExpr *e, const HirTy *want, const CtVal **out);

int ct_eval_expr_ct(CtCtx *cx, const HirExpr *e, const CtVal **out) {
    return eval_expr(cx, e, NULL, out);
}

int ct_eval_expr_want(CtCtx *cx, const HirExpr *e, const HirTy *want, const CtVal **out) {
    return eval_expr(cx, e, want, out);
}

/* `match` in compile-time code (ISS-661): evaluate the scrutinee once, then
 * take the first arm whose pattern matches (ct_bind_pat binds the pattern's
 * binders; a failed attempt's bindings are released) and whose guard holds,
 * and evaluate that arm's body.  A block-bodied arm has no tail to read, so
 * its value is the body's return if it returned, else void -- which is what a
 * statement match discards anyway.  No matching arm is E601. */
static int eval_match(CtCtx *cx, const HirExpr *e, const HirTy *want,
                      const CtVal **out) {
    const CtVal *scrut = NULL;
    HirScope *saved = cx->block;

    if (ct_eval_expr_ct(cx, e->a, &scrut))
        return 1;
    if (!scrut || scrut->k == CV_VOID) {
        sema_diag(cx->sema, SEV_ERROR, 601, e->pos, 0,
                  "a match needs a value to match on in compile-time code");
        cx->trapping = true;
        return 1;
    }
    for (uint32_t i = 0; i < e->narms; i++) {
        const HirArm *arm = &e->arms[i];
        uint32_t mark = ct_bind_mark(cx);
        const CtVal *g = NULL;
        int rc;

        /* Probe the pattern under a catch: ct_bind_pat traps on a plain
         * mismatch (it is the `let` binder, where a mismatch IS an error),
         * but a match must fall through to the next arm.  The catch turns
         * that trap into data -- no diagnostic is recorded -- but ct_catch_end
         * also rolls the binding stack back to the catch mark, which would
         * undo a SUCCESSFUL probe's pattern bindings (a guard or body that
         * reads the bound name then has no value).  So: on success, re-bind
         * the pattern for real; on failure, the rollback has already left
         * nothing behind and the next arm is tried.  A diagnostic the catch
         * cannot absorb (fuel, depth) still aborts. */
        if (arm->pat) {
            int mrc;

            if (!ct_catch_begin(cx))
                return 1;
            mrc = ct_bind_pat(cx, arm->pat, scrut);
            if (ct_catch_end(cx, mrc) < 0)
                return 1;
            if (mrc) {
                ct_bind_release(cx, mark);
                continue;
            }
            if (ct_bind_pat(cx, arm->pat, scrut)) {
                ct_bind_release(cx, mark);
                return 1;
            }
        }
        if (arm->guard) {
            if (arm->scope)
                cx->block = arm->scope;
            rc = ct_eval_expr_ct(cx, arm->guard, &g);
            cx->block = saved;
            if (rc) {
                ct_bind_release(cx, mark);
                return 1;
            }
            if (!g || g->k != CV_BOOL || !g->as.b) {
                ct_bind_release(cx, mark);
                continue;
            }
        }
        if (!arm->body) {
            ct_bind_release(cx, mark);
            *out = ctv_new(cx, CV_VOID);
            return 0;
        }
        if (arm->body->kind == HX_BLOCK) {
            const CtVal *t = NULL;

            if (arm->scope)
                cx->block = arm->scope;
            rc = ct_eval_block_ct(cx, arm->body->block);
            cx->block = saved;
            if (rc) {
                ct_bind_release(cx, mark);
                return 1;
            }
            if (cx->returned) {
                const CtVal *r = cx->ret;

                ct_bind_release(cx, mark);
                *out = r;
                return 0;
            }
            if (cx->broke || cx->continued) {
                ct_bind_release(cx, mark);
                *out = ctv_new(cx, CV_VOID);
                return 0;
            }
            if (arm->body->block && arm->body->block->tail) {
                if (arm->scope)
                    cx->block = arm->scope;
                rc = eval_expr(cx, arm->body->block->tail, want, &t);
                cx->block = saved;
                if (rc) {
                    ct_bind_release(cx, mark);
                    return 1;
                }
                ct_bind_release(cx, mark);
                *out = t;
                return 0;
            }
            ct_bind_release(cx, mark);
            *out = ctv_new(cx, CV_VOID);
            return 0;
        }
        if (arm->scope)
            cx->block = arm->scope;
        rc = eval_expr(cx, arm->body, want, out);
        cx->block = saved;
        ct_bind_release(cx, mark);
        return rc;
    }
    sema_diag(cx->sema, SEV_ERROR, 601, e->pos, 0,
              "no match arm matched in compile-time code");
    cx->trapping = true;
    return 1;
}
static HirDef *find_type_method(Sema *s, const HirDef *ty, Sym name) {
    HirUnit *u;

    if (!s || !ty || !ty->name)
        return NULL;
    u = ty->unit;
    if (!u)
        return NULL;
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];

        if (!d || d->kind != DK_CTFN || d->name != name)
            continue;
        if (d->ast && d->ast->kind == NK_FN && d->ast->a &&
            d->ast->a->kind == NK_TYPE_HEAD && d->ast->a->name == ty->name)
            return d;
    }
    return NULL;
}


static int eval_expr(CtCtx *cx, const HirExpr *e, const HirTy *want, const CtVal **out) {
    if (!e) {
        *out = NULL;
        return 1;
    }
    if (ct_step(cx, e->pos))
        return 1;
    switch (e->kind) {
    case HX_INT: {
        /* A literal takes the type the position expects (CT-H4): with
         * `const D: i64 = 2147483647 + 1` both literals are i64 and the sum is
         * 2147483648, where a hardcoded i32 gave -2147483648, and
         * `const B: u8 = 200 + 100` is read in u8, so the sum wraps to 44 the
         * way the checker's own arithmetic does.  Neither the value nor a
         * range complaint is invented here: see the two comments below. */
        int bits = 32;
        bool sgn = true;
        uint64_t mag = e->lit.u.i.mag;

        if (!prim_of_hirty(cx, want, &bits, &sgn)) {
            /* No expectation.  The smallest type that holds the magnitude:
             * i32 for an ordinary literal (so untyped compile-time code keeps
             * the reading it had), i64 when it does not fit i32, u64 above
             * INT64_MAX.  A literal with no expectation that the checker would
             * reject as out of range for i32 (`E313`) therefore still has its
             * written value here; the checker reports it where it matters. */
            if (mag > (uint64_t)INT32_MAX) {
                bits = 64;
                sgn = mag <= (uint64_t)INT64_MAX;
            }
        }
        /* The value is the one written, read as the expected type: a literal
         * that does not FIT that type is not wrapped here.  Truncating it would
         * hide the checker's literal range rule -- `comptime fn v() -> u8 { return 300; }`
         * used as `const C: u8 = v();` silently became 44 instead of the
         * E313 the written program earns (the folded literal is materialised
         * at the call and checked against the declared type).  Arithmetic reads
         * the value through the type's width, so an over-large literal still
         * takes part in the wrapping arithmetic of its type. */
        *out = ctv_int(cx, (int64_t)mag, bits, sgn);
        return 0;
    }
    case HX_BOOL:
        *out = ctv_bool(cx, e->lit.u.b);
        return 0;
    case HX_FLOAT:
        if (cx->unit && cx->unit->comptime_float) {
            CtVal *v = ctv_new(cx, CV_FLOAT);
            v->bits = 64;
            v->as.f = strtod(e->lit.u.f.text ? e->lit.u.f.text : "0", NULL);
            *out = v;
            return 0;
        }
        sema_diag(cx->sema, SEV_ERROR, 603, e->pos, 0, "a float in compile-time code");
        cx->trapping = true;
        return 1;
    case HX_CHAR: {
        CtVal *v = ctv_new(cx, CV_CHAR);

        v->as.ch = e->lit.u.ch;
        *out = v;
        return 0;
    }
    case HX_STR: {
        CtVal *v = ctv_new(cx, CV_STR);

        v->as.s.p = (const char *)e->lit.u.s.p;
        v->as.s.n = e->lit.u.s.n;
        *out = v;
        return 0;
    }
    case HX_DURATION:
        *out = ctv_int(cx, (int64_t)e->lit.u.dur_ms, 64, false);
        return 0;
    case HX_QUOTE: {
        /* A quote is a token value until the expansion driver parses it in
           the category of the position (or of the declared result type).  It
           carries its token run so meta.children/text_of can walk it, and the
           body scope it was written in: that scope is the definition site the
           expansion's literal names resolve in (Q152). */
        CtVal *v = ctv_new(cx, CV_TOKEN);

        v->as.tok.node = e->ast;
        if (e->ast && e->ast->kind == NK_QUOTE && e->ast->a &&
            e->ast->a->kind == NK_TOKTREE)
            v->as.tok.toks = e->ast->a->toks;
        v->as.tok.cat = 0;
        v->as.tok.hyg = e->hyg;
        v->as.tok.pos = e->pos;
        v->as.tok.scope = cx->block;
        v->as.tok.fn = cx->fn;
        {
            Span callspan = (Span){ e->pos.file, e->pos.off, e->pos.off };
            HirScope *defsc = cx->block ? cx->block
                : (cx->fn && cx->fn->unit ? cx->fn->unit->scope : NULL);

            if (cx->nframes)
                callspan = (Span){ cx->frames[0].call.file, cx->frames[0].call.off,
                                   cx->frames[0].call.off };
            v->as.tok.org = ast_origin_new(cx->sema->ast,
                                           e->ast ? e->ast->span
                                                  : (Span){ e->pos.file, e->pos.off, e->pos.off },
                                           callspan, cx->expand_org,
                                           cx->fn ? cx->fn->name : 0);
            v->as.tok.hyg = hyg_new(cx->sema, v->as.tok.org, cx->fn, defsc, e->pos);
        }
        quote_capture_binds(cx, v);
        *out = v;
        return 0;
    }
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const CtVal *v;

        if (e->def && (v = ct_lookup(cx, e->def)) != NULL) {
            *out = v;
            return 0;
        }
        if (e->def && e->def->kind == DK_CONST)
            return eval_const_def(cx, e->def, out);
        /* A function-local `const` (ISS-167): a registered DK_LOCAL folds
         * exactly as the item-level case above.  ISS-213: when its
         * initialiser could not be folded, the culprit's own diagnostic has
         * been reported (E511 on `x`, or the cycle's E606); reporting one
         * here naming the local too would only be a cascade. */
        if (e->def && e->def->kind == DK_LOCAL) {
            int lr = eval_local_const(cx, e->def, out);

            if (lr == 0)
                return 0;
            if (lr == 2) {
                cx->trapping = true;
                return 1;
            }
        }
        if (eval_name_value(cx, e, out))
            return 0;
        sema_diag(cx->sema, SEV_ERROR, 511, e->pos, 0, "'%s' has no compile-time value",
                  e->def ? intern_str(cx->sema->in, e->def->name, NULL) : "?");
        cx->trapping = true;
        return 1;
    }
    case HX_TYPE: {
        CtVal *v = ctv_new(cx, CV_TYPE);

        v->as.ty = e->tyarg;
        *out = v;
        return 0;
    }
    case HX_CALL: {
        const CtVal **args = NULL;
        uint32_t n = 0;
        HirDef *cd = (e->a && (e->a->kind == HX_DEF || e->a->kind == HX_QUAL))
                         ? e->a->def : NULL;
        if (e->a && e->a->kind == HX_MEMBER && e->a->name) {
            HirExpr *base = e->a->a;
            const CtVal *recv = NULL;
            bool static_type = base && (base->kind == HX_QUAL || base->kind == HX_DEF) &&
                               base->def && type_def_kind(base->def->kind);
            HirDef *tokty = ct_meta_decl(cx->sema, "Tokens");
            HirDef *tm = find_type_method(cx->sema, tokty, e->a->name);

            if (static_type) {
                HirDef *m = find_type_method(cx->sema, base->def, e->a->name);

                if (m) {
                    int mr = ct_method_call(cx, m, NULL, e->list.v, e->list.n,
                                            e->pos, out);

                    if (mr != 2)
                        return mr;
                }
            } else if (tm && base) {
                if (ct_eval_expr_ct(cx, base, &recv))
                    return 1;
                if (recv && recv->k == CV_TOKBUF) {
                    int mr = ct_method_call(cx, tm, recv, e->list.v, e->list.n,
                                            e->pos, out);

                    if (mr != 2)
                        return mr;
                }
            }
        }
        /* `Shape.Circle(3)`: a payload variant built as a value.  Its
         * arguments are payload values, not a callable's, so ct_call_args
         * does not apply (a variant is not a function). */
        if (cd && cd->kind == DK_VARIANT) {
            const CtVal **pa = arena_alloc(cx->sema->arena,
                                           (e->list.n ? e->list.n : 1) * sizeof *pa);

            for (uint32_t i = 0; i < e->list.n; i++)
                if (ct_eval_expr_ct(cx, e->list.v[i], &pa[i]) || !pa[i])
                    return 1;
            return eval_variant_ctor(cx, cd, (const CtVal *const *)pa, e->list.n,
                                     e->pos, out);
        }

        if (ct_call_args(cx, cd, e->list.v, e->list.n, e->pos, &args, &n))
            return 1;
        /* `Option(i32)` in expression position is a call that names a type
         * application; build the HirTy the type queries expect (§5.5). */
        if (cd && type_def_kind(cd->kind)) {
            HirTy *ht = hty_new(cx->sema, HT_NAME, e->pos);
            CtVal *tv;

            ht->def = cd;
            ht->args.v = arena_alloc(cx->sema->arena,
                                     (n ? n : 1) * sizeof *ht->args.v);
            for (uint32_t i = 0; i < n; i++) {
                if (args[i] && args[i]->k == CV_TYPE && args[i]->as.ty) {
                    ht->args.v[i] = (HirTy *)args[i]->as.ty;
                } else {
                    ht->args.v[i] = hty_new(cx->sema, HT_ERR, e->pos);
                }
                ht->args.n++;
            }
            tv = ctv_new(cx, CV_TYPE);
            tv->as.ty = ht;
            *out = tv;
            return 0;
        }
        if (cd && cd->kind == DK_CTFN && cd->as.fn.body)
            return ct_call_body(cx, cd, (const CtVal *const *)args, n, e->pos, out);
        if (cd && (cd->kind == DK_FN || cd->kind == DK_METHOD) && cd->as.fn.body)
            return ct_call_body(cx, cd, (const CtVal *const *)args, n, e->pos, out);
        if (e->a && (e->a->kind == HX_QUAL || e->a->kind == HX_MEMBER) && e->a->name &&
            (strcmp(intern_str(cx->sema->in, e->a->name, NULL), "min_value") == 0 ||
             strcmp(intern_str(cx->sema->in, e->a->name, NULL), "max_value") == 0)) {
            const HirDef *ty = e->a->a && e->a->a->def ? e->a->a->def : NULL;
            int bits = 32;
            bool sgn = true;
            uint64_t m;
            bool is_max = strcmp(intern_str(cx->sema->in, e->a->name, NULL), "max_value") == 0;

            while (ty && ty->kind == DK_ALIAS && ty->as.alias.head)
                ty = ty->as.alias.head;
            if (ty && ty->kind == DK_PRIM)
                (void)ct_int_name(cx->sema, intern_str(cx->sema->in, ty->name, NULL), &bits, &sgn);
            m = bits >= 64 ? ~(uint64_t)0 : (((uint64_t)1 << bits) - 1);
            if (sgn)
                *out = ctv_int(cx, is_max ? (int64_t)(m >> 1) : -(int64_t)(m >> 1) - 1, bits, true);
            else
                *out = ctv_int(cx, is_max ? (int64_t)m : 0, bits, false);
            return 0;
        }
        if (e->a && (e->a->kind == HX_DEF || e->a->kind == HX_QUAL) && e->a->def) {
            /* Keyed by the callee unit's real path, so a std unit reached by
               `-I <std-dir>` dispatches like the same unit reached as
               `std/<file>` (see ct_intrinsic_for). */
            const char *nm = intern_str(cx->sema->in, e->a->def->name, NULL);
            const CtIntrinsic *in = ct_intrinsic_for(e->a->def->unit, nm);

            if (in) {
                CtCall call;

                call.in = in;
                call.args = (const CtVal *const *)args;
                call.nargs = n;
                call.pos = e->pos;
                call.def = e->a->def;
                call.node = e->ast;
                {
                    CtVal *r = ctv_new(cx, CV_VOID);

                    if (in->fn(cx, &call, r) == 0) {
                        *out = r;
                        return 0;
                    }
                    return 1;
                }
            }
        }
        sema_diag(cx->sema, SEV_ERROR, 511, e->pos, 0,
                  "call has no compile-time value");
        cx->trapping = true;
        return 1;
    }
    case HX_UNARY: {
        const CtVal *a;
        CtVal *r = NULL;

        /* `-2147483648` is a unary minus on a literal: the operand must be
         * typed by the position, or the magnitude does not fit its i32. */
        if (eval_expr(cx, e->a, want, &a))
            return 1;
        if (e->op == UN_NOT && a && a->k == CV_BOOL) {
            *out = ctv_bool(cx, !a->as.b);
            return 0;
        }
        if (e->op == UN_NEG && a && a->k == CV_FLOAT) {
            CtVal *fv = ctv_new(cx, CV_FLOAT);
            fv->bits = a->bits;
            fv->as.f = -a->as.f;
            *out = fv;
            return 0;
        }
        return ct_arith_un(cx, e->op, a, e->pos, &r) ? 1 : (*out = r, 0);
    }
    case HX_BINARY: {
        const CtVal *a, *b;
        CtVal *r = NULL;
        /* A comparison or a logical operator yields bool, so the expected type
         * says nothing about its operands; a shift takes its type from the
         * left operand only; an arithmetic operator gives its operands the
         * result's type. */
        const HirTy *wa = NULL, *wb = NULL;

        if (e->op == BIN_ADD || e->op == BIN_SUB || e->op == BIN_MUL ||
            e->op == BIN_DIV || e->op == BIN_REM || e->op == BIN_BITAND ||
            e->op == BIN_BITOR || e->op == BIN_BITXOR) {
            wa = want;
            wb = want;
        } else if (e->op == BIN_SHL || e->op == BIN_SHR) {
            wa = want;
        }
        if (eval_expr(cx, e->a, wa, &a))
            return 1;
        if (!a) {
            *out = NULL;
            return 0;
        }
        /* `&&` and `||` short-circuit: the right operand is not evaluated when
         * the left one already decides the result, so the guard
         * `n != 0 && 10 / n > 1` does not divide by zero when n is 0 (and a
         * `falseA || sideEffect()` does not run the right side either).  The
         * value is the bool the deciding operand implies, which is what the
         * fully evaluated form would have produced. */
        if (e->op == BIN_LAND || e->op == BIN_LOR) {
            bool truth = a->k == CV_BOOL ? a->as.b : (a->k == CV_INT && a->as.i != 0);

            if (e->op == BIN_LAND ? !truth : truth) {
                *out = ctv_bool(cx, e->op == BIN_LOR);
                return 0;
            }
        }
        if (eval_expr(cx, e->b, wb, &b))
            return 1;
        if (!b) {
            *out = NULL;
            return 0;
        }
        if (a->k == CV_FLOAT && b->k == CV_FLOAT) {
            if (e->op == BIN_ADD || e->op == BIN_SUB || e->op == BIN_MUL || e->op == BIN_DIV) {
                CtVal *fv = ctv_new(cx, CV_FLOAT);
                fv->bits = a->bits ? a->bits : 64;
                if (e->op == BIN_ADD) fv->as.f = a->as.f + b->as.f;
                else if (e->op == BIN_SUB) fv->as.f = a->as.f - b->as.f;
                else if (e->op == BIN_MUL) fv->as.f = a->as.f * b->as.f;
                else fv->as.f = a->as.f / b->as.f;
                *out = fv;
                return 0;
            }
            if (e->op == BIN_LT) { *out = ctv_bool(cx, a->as.f < b->as.f); return 0; }
            if (e->op == BIN_LE) { *out = ctv_bool(cx, a->as.f <= b->as.f); return 0; }
            if (e->op == BIN_GT) { *out = ctv_bool(cx, a->as.f > b->as.f); return 0; }
            if (e->op == BIN_GE) { *out = ctv_bool(cx, a->as.f >= b->as.f); return 0; }
            if (e->op == BIN_EQ) { *out = ctv_bool(cx, a->as.f == b->as.f); return 0; }
            if (e->op == BIN_NE) { *out = ctv_bool(cx, a->as.f != b->as.f); return 0; }
        }
        if (a->k == CV_BOOL && b->k == CV_BOOL) {
            if (e->op == BIN_LAND)
                *out = ctv_bool(cx, a->as.b && b->as.b);
            else if (e->op == BIN_LOR)
                *out = ctv_bool(cx, a->as.b || b->as.b);
            else if (e->op == BIN_EQ)
                *out = ctv_bool(cx, a->as.b == b->as.b);
            else if (e->op == BIN_NE)
                *out = ctv_bool(cx, a->as.b != b->as.b);
            else {
                ct_trap(cx, 601, e->pos, "operator '%u' is not defined on bool", e->op);
                return 1;
            }
            return 0;
        }
        /* A type compared with a type is the defined comparison of §4.8; a
           type compared with anything else, or the comparison of two types
           whose terms this cannot read, is E501 "types not comparable". */
        if (e->op == BIN_EQ || e->op == BIN_NE) {
            if (a->k == CV_TYPE || b->k == CV_TYPE) {
                int same = (a->k == CV_TYPE && b->k == CV_TYPE)
                               ? hty_same(a->as.ty, b->as.ty, 0) : -1;

                if (same < 0) {
                    ct_trap(cx, 501, e->pos, "types not comparable");
                    return 1;
                }
                *out = ctv_bool(cx, e->op == BIN_EQ ? same : !same);
                return 0;
            }
        }
        if ((e->op == BIN_EQ || e->op == BIN_NE) &&
            ((a->k == CV_ENUM && b->k == CV_ENUM) ||
             ((a->k == CV_STR || a->k == CV_BYTES) &&
              (b->k == CV_STR || b->k == CV_BYTES)))) {
            bool eq = ctv_eq(a, b);

            *out = ctv_bool(cx, e->op == BIN_EQ ? eq : !eq);
            return 0;
        }
        return ct_arith_bin(cx, e->op, a, b, e->pos, &r) ? 1 : (*out = r, 0);
    }
    case HX_CAST: {
        const CtVal *a;
        CtVal *r = NULL;
        int bits = 32;
        bool sgn = true;

        if (e->tyarg)
            (void)ct_int_prim(cx->sema, e->tyarg, &bits, &sgn);
        if (ct_eval_expr_ct(cx, e->a, &a))
            return 1;
        return ct_cast(cx, a, bits, sgn, e->pos, &r) ? 1 : (*out = r, 0);
    }
    case HX_MEMBER: {
        const CtVal *a;
        const char *name;

        if (ct_eval_expr_ct(cx, e->a, &a))
            return 1;
        name = e->name ? intern_str(cx->sema->in, e->name, NULL) : "";
        if (strcmp(name, "len") == 0 && a) {
            size_t len = ctv_seq_len(a);

            if (a->k == CV_ARRAY || a->k == CV_TUPLE || a->k == CV_SLICE ||
                a->k == CV_TOKBUF) {
                *out = ctv_int(cx, (int64_t)len, 64, false);
                return 0;
            }
            if (a->k == CV_STR || a->k == CV_BYTES) {
                *out = ctv_int(cx, (int64_t)a->as.s.n, 64, false);
                return 0;
            }
        }
        /* `t.1` on a tuple value: the HIR keeps a tuple field as HX_MEMBER
         * with no name and the field number in .op (hir_build_expr's
         * NK_TUPLE_FIELD).  Without this a compile-time tuple could be
         * indexed but not read by field, though both name the same
         * element (ISS-144 item 3). */
        if (a && a->k == CV_TUPLE && !e->name) {
            if (e->op >= a->as.arr.n) {
                ct_trap(cx, 601, e->pos,
                        "tuple field .%u is out of range (len %u)",
                        (unsigned)e->op, (unsigned)a->as.arr.n);
                return 1;
            }
            *out = &a->as.arr.v[e->op];
            return 0;
        }
        if (a && a->k == CV_STRUCT && e->name) {
            const CtVal *m = struct_member(a, e->name);

            if (m) {
                *out = m;
                return 0;
            }
        }
        ct_trap(cx, 601, e->pos, "member '%s' has no compile-time value", name);
        return 1;
    }
    case HX_INDEX: {
        const CtVal *a, *i;
        int64_t k;

        if (ct_eval_expr_ct(cx, e->a, &a) || ct_eval_expr_ct(cx, e->b, &i))
            return 1;
        if (!a || !i) {
            ct_trap(cx, 601, e->pos, "index on a non-array in compile-time code");
            return 1;
        }
        k = i->as.i;
        if (a->k == CV_STR || a->k == CV_BYTES) {
            if (k < 0 || (size_t)k >= a->as.s.n) {
                ct_trap(cx, 601, e->pos, "index %lld out of bounds (len %llu)", (long long)k,
                        (unsigned long long)a->as.s.n);
                return 1;
            }
            *out = ctv_int(cx, (unsigned char)a->as.s.p[k], 8, false);
            return 0;
        }
        if (a->k != CV_ARRAY && a->k != CV_TUPLE && a->k != CV_SLICE &&
            a->k != CV_TOKBUF) {
            ct_trap(cx, 601, e->pos, "index on a non-array in compile-time code");
            return 1;
        }
        if (k < 0 || (size_t)k >= ctv_seq_len(a)) {
            ct_trap(cx, 601, e->pos, "index %lld out of bounds (len %llu)", (long long)k,
                    (unsigned long long)ctv_seq_len(a));
            return 1;
        }
        *out = ctv_seq_at(a, (size_t)k);
        return 0;
    }
    case HX_SLICEOP: {
        /* `base[lo..hi]`: a sub-slice sharing the base's elements.  An
         * omitted low bound is 0 and an omitted high bound is the base
         * length (`..` starts at 0, `lo..` ends at the length, and `..=hi`
         * makes the upper bound exclusive with hi + 1 -- the same reading
         * emit_index_expr.c's view gives).  The result is a CV_SLICE over
         * the base's element array, so the CT `for` walks it like any
         * other slice (ISS-661). */
        const CtVal *a = NULL, *lov = NULL, *hiv = NULL;
        CtVal *r;
        int64_t lo = 0, hi;
        bool incl = e->ast && (e->ast->flags & NF_INCL);

        if (ct_eval_expr_ct(cx, e->a, &a))
            return 1;
        if (!a || (a->k != CV_ARRAY && a->k != CV_SLICE && a->k != CV_TUPLE &&
                   a->k != CV_STR && a->k != CV_BYTES)) {
            ct_trap(cx, 601, e->pos, "a range index needs an array or slice in compile-time code");
            return 1;
        }
        if (e->b && ct_eval_expr_ct(cx, e->b, &lov))
            return 1;
        if (e->c && ct_eval_expr_ct(cx, e->c, &hiv))
            return 1;
        if (lov) {
            if (lov->k != CV_INT) {
                ct_trap(cx, 601, e->pos, "a range index bound must be an integer");
                return 1;
            }
            lo = lov->as.i;
        }
        hi = (a->k == CV_STR || a->k == CV_BYTES)
           ? (int64_t)a->as.s.n : (int64_t)a->as.arr.n;
        if (hiv) {
            if (hiv->k != CV_INT) {
                ct_trap(cx, 601, e->pos, "a range index bound must be an integer");
                return 1;
            }
            hi = incl ? hiv->as.i + 1 : hiv->as.i;
        }
        if (lo < 0 || hi < lo ||
            (size_t)hi > (a->k == CV_STR || a->k == CV_BYTES
                          ? a->as.s.n : a->as.arr.n)) {
            ct_trap(cx, 601, e->pos, "range index %lld..%lld out of bounds (len %llu)",
                    (long long)lo, (long long)hi,
                    (unsigned long long)(a->k == CV_STR || a->k == CV_BYTES
                                         ? a->as.s.n : a->as.arr.n));
            return 1;
        }
        if (a->k == CV_STR || a->k == CV_BYTES) {
            r = ctv_new(cx, a->k);
            r->as.s.p = a->as.s.p ? a->as.s.p + lo : NULL;
            r->as.s.n = (size_t)(hi - lo);
            *out = r;
            return 0;
        }
        r = ctv_new(cx, CV_SLICE);
        r->as.arr.v = a->as.arr.v ? a->as.arr.v + lo : NULL;
        r->as.arr.n = (size_t)(hi - lo);
        *out = r;
        return 0;
    }
    case HX_IF: {
        const CtVal *c;

        if (ct_eval_expr_ct(cx, e->a, &c))
            return 1;
        if (!c || c->k != CV_BOOL) {
            sema_diag(cx->sema, SEV_ERROR, 602, e->pos, 0, "an if condition must be bool");
            cx->trapping = true;
            return 1;
        }
        return eval_expr(cx, c->as.b ? e->b : e->c, want, out);
    }
    case HX_BLOCK: {
        uint32_t mark = ct_bind_mark(cx);
        HirScope *saved = cx->block;
        const CtVal *t = NULL;
        int rc;

        if (ct_eval_block_ct(cx, e->block)) {
            ct_bind_release(cx, mark);
            return 1;
        }
        if (cx->returned) {
            /* A `return` written inside the block ends the CALL with that
             * value (CT-H7).  Giving the block that value and clearing the
             * flag made the return a plain expression result: the rest of the
             * enclosing body kept running and its tail won, so
             * `var x: i32 = { return 1; }; return 2;` yielded 2.  The flag
             * stays set so every enclosing block stops too, and cx->ret is the
             * value the call returns; the block's own bindings are released as
             * usual (values live in the arena, not in the binding stack). */
            ct_bind_release(cx, mark);
            *out = cx->ret;
            return 0;
        }
        /* The tail is part of the block, so it is evaluated in the block's
         * own frame: ct_eval_block_ct restores cx->block on the way out, and
         * before this the tail resolved its names in the ENCLOSING block (a
         * `sizeof(meta.type_of(y))` tail over a `const y` declared in the body
         * reported `E200: unresolved name 'y'`). */
        if (e->block && e->block->scope)
            cx->block = e->block->scope;
        rc = e->block && e->block->tail ? eval_expr(cx, e->block->tail, want, &t) : 0;
        cx->block = saved;
        ct_bind_release(cx, mark);
        if (rc == 0)
            *out = t;
        return rc;
    }
    case HX_ARRAY:
    case HX_TUPLE:
    case HX_STRUCTLIT:
        return eval_aggregate(cx, e, out);
    case HX_CTBYTES: {
        /* A compile-time byte array materialised by ct_materialise (Q168).
         * Without this case the node is opaque to the interpreter, so any
         * const whose initialiser was already materialised fails with
         * "expression kind 35 is not supported in compile-time code yet". */
        CtVal *v = ctv_new(cx, CV_BYTES);

        v->as.s.p = (const char *)e->lit.u.s.p;
        v->as.s.n = e->lit.u.s.n;
        *out = v;
        return 0;
    }
    case HX_SIZEOF:
    case HX_ALIGNOF: {
        const HirTy *ty = e->tyarg, *red = NULL;
        uint64_t n = 0;
        int rc;

        if (size_operand_value(cx, e, &red))
            return 1;
        if (red)
            ty = red;
        if (ty != e->tyarg && cx->nframes == 0)
            /* An item-level const initialiser keeps HX_SIZEOF in the HIR and
               the typer elaborates `tyarg` afterwards; giving it the reduced
               type keeps `sizeof(type_of(x))` from reporting E308 on the
               call's own name.  A `comptime fn` body is interpreted more than once
               (`s(i32)` and `s(u64)` share its nodes), so it must not be
               rewritten for one binding: nframes == 0 is the item-level
               constant being evaluated once, in place. */
            ((HirExpr *)(void *)e)->tyarg = (HirTy *)ty;
        /* ISS-192: an item-level `const N: usize = sizeof(typeof(x));` is
           evaluated here before the typer has resolved `typeof(x)`.  The
           operand elaborates independently of the enclosing const, so resolve
           it now (cached on the node for the typer that follows) rather than
           failing with E601.  A `comptime fn` body is evaluated more than once with
           different bindings, so only nframes == 0 rewrites the node. */
        if (ty && ty->kind == HT_TYPEOF && !ty->ty && cx->nframes == 0) {
            Tc *tc = tc_for_sema(cx->sema);

            if (tc)
                (void)ty_elab(tc, (HirTy *)(void *)ty, TYOF_LOCAL);
        }
        rc = e->kind == HX_SIZEOF
                 ? hir_sizeof(cx->sema, cx->unit, e->pos, ty, &n)
                 : hir_alignof(cx->sema, cx->unit, e->pos, ty, &n);
        if (rc)
            return 1;
        *out = ctv_int(cx, (int64_t)n, 64, false);
        return 0;
    }
    case HX_MATCH:
        return eval_match(cx, e, want, out);
    case HX_ERR:
        /* The build already diagnosed this node -- an unresolved name, a
           rejected operand -- and replaced it with HX_ERR.  Evaluating it
           would add a second, internal diagnostic (formerly
           `E601: expression kind 0 is not supported...`) for syntax that has
           already been reported once; the compile is failing anyway. */
        cx->trapping = true;
        return 1;
    default:
        sema_diag(cx->sema, SEV_ERROR, 601, e->pos, 0,
                  "expression kind %u is not supported in compile-time code yet", e->kind);
        cx->trapping = true;
        return 1;
    }
}
