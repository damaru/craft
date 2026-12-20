/* HIR places -> SIR places (M5a a21; spec/borrow-checker.md §10.1,
 * spec/language.md §7.1, §7.2, §7.5; compiler/docs/sir.md "Places").
 *
 * `bld_place` turns one typed HIR place expression into a rooted SIR access
 * path in the requested §7.1 access context (value, shared place, exclusive
 * place).  The rules implemented here:
 *
 *   - a local binding roots at its SIR local (`bld_local_of`), a top-level
 *     `var`/`const` at a body-global slot (`SirBody.globals`);
 *   - field access and built-in indexing auto-dereference `ref`, `mut`, `own`
 *     and `gc` by appending explicit `PJ_DEREF` projections first
 *     (spec/language.md §7.2); an explicit `*p` is one `PJ_DEREF` of its
 *     pointer place (a non-place pointer operand is materialised into a temp);
 *   - a built-in index (`HK_INDEX_BI`) becomes `PJ_INDEX`.  A compile-time
 *     constant key K uses the constant-index representation of `place.c`
 *     (kind `PJ_INDEX`, `key == SIR_NONE`, `idx == K`; ISS-706), so
 *     `place_overlaps` can keep `a[K1]` and `a[K2]` disjoint.  A run-time key
 *     is held in a local (`key`), evaluated after the base in source order
 *     (spec/language.md §7.5); `place_overlaps` treats it as `[*]`.
 *   - a leftover user `HX_INDEX` (M3 leaves the requirement-index node in the
 *     HIR; see docs/lowering.md) is lowered by access context: shared place
 *     uses `IndexRef.get_ref(&x, k)` (or the `Index.get` copy fallback),
 *     exclusive place `IndexMut.get_mut(^x, k)`, value `Index.get(&x, k)`.
 *     The call is built as a synthetic `HK_REQCALL` and handed to `bld_expr`;
 *     the result lives in a temp local and that temp's place is returned.
 *   - a non-place base (a call result, an aggregate literal, ...) is
 *     materialised into a temp local and the projections are taken from it;
 *     an `HK_TEMP` owner temporary is materialised the same way.
 *
 * Access contexts of §7.1 otherwise do not change the shape of a built-in
 * place: M3 has already rejected the invalid combinations (writes through
 * `ref`, `^` of a `const` place, ...).  The context propagates inward through
 * fields, indexing and dereference, as §7.1 requires.
 *
 * Known header gaps (reported, not redesigned here):
 *   - `SirProj` has no constant-index discriminator and no field name for the
 *     source type; `place.c` (a12) established `PJ_INDEX` with
 *     `key == SIR_NONE` and `idx = K` for a constant index, and `ty` = the
 *     source type before the projection.  `dump.c` currently prints that
 *     sentinel as `[*]`, the opposite of the constant-index meaning, so a
 *     constant-index place dumps as `[*]` until the header and dumper are
 *     reconciled.
 *   - `PJ_INDEX` is reserved for array/slice bases: raw-pointer indexing
 *     `p[k]` is lowered as a temporary `p + k` pointer (a `RV_BINARY` add)
 *     followed by `PJ_DEREF`, so the loan/unsafe rules are those of `*p`
 *     (spec/borrow-checker.md §10.4) and the emitted C keeps the offset.
 *   - M3's `HX_INDEX` node does not record which requirement operation the
 *     place context selected; where a read was typed in shared-place context
 *     with `IndexRef` the node's type is the resulting `ref`, and the builder
 *     resolves `IndexRef` through M4's requirement table again.  A user index
 *     whose element type is itself a borrow can make that inferred result
 *     ambiguous; rewriting user indexing to `HK_REQCALL` in M3 would remove
 *     the ambiguity.  The synthetic call shares the source position and AST
 *     node, so its `SirOrigin.hir` is right, but `SirOrigin.hexpr` points at
 *     the synthetic node rather than the original `HX_INDEX`. */

#include "sir/sirbuild.h"

#include <string.h>

#include "syntax/ast.h"
#include "sema/hir_core.h"
#include "sema/types.h"
#include "sema/sema.h"
#include "sema/reqs.h"
#include "sema/generics.h"
#include "ct/ct.h"
#include "check/check.h"

/* ---- small SIR place helpers ---- */

static SirPlace bld_place_typed(Bld *b, const HirExpr *e, BldAccess access,
                                SirTy *out_ty);

static SirPlace place_absent(Bld *b) {
    return sir_place_local(b ? b->body : NULL, SIR_NONE);
}

static SirPlace append_proj(Bld *b, SirPlace p, uint8_t kind, uint32_t idx,
                            SirLocal key, SirTy ty) {
    SirProj pr;

    pr.kind = kind;
    pr.idx = idx;
    pr.key = key;
    pr.ty = ty;
    return sir_place_proj(b ? b->body : NULL, p, pr);
}

/* The kind of a type, through the body's TyView when it is wired, with a
 * small M3 fallback for builder unit tests that have no adapter yet. */
static SirTyKind sir_kind_of(Bld *b, SirTy t) {
    const Type *ty = (const Type *)t;

    if (!t)
        return STK_VOID;
    if (b && b->tv && b->tv->kind)
        return b->tv->kind(b->tv->cx, t);
    ty = ty_prune(ty);
    if (!ty)
        return STK_VOID;
    switch (ty->kind) {
    case TY_REF: return STK_REF;
    case TY_MUT: return STK_MUT;
    case TY_OWN: return STK_OWN;
    case TY_GC: return STK_GC;
    case TY_PTR: return STK_PTR;
    case TY_SLICE: return STK_SLICE;
    case TY_SLICE_MUT: return STK_SLICE_MUT;
    case TY_STR: return STK_STR;
    case TY_ARRAY: return STK_ARRAY;
    case TY_TUPLE: return STK_TUPLE;
    case TY_DYN: return STK_DYN_REF;
    case TY_PARAM: return STK_PARAM;
    case TY_ADT: return STK_STRUCT;
    default: return STK_VOID;
    }
}

static bool is_auto_deref_kind(SirTyKind k) {
    return k == STK_REF || k == STK_MUT || k == STK_OWN || k == STK_GC;
}

/* The pointee of a pointer-like type, peeling a `const(T)` pointee. */
static SirTy peel_pointee(SirTy t) {
    const Type *ty = (const Type *)t;
    const Type *el;

    if (!ty)
        return NULL;
    ty = ty_prune(ty);
    if (ty && ty->kind == TY_CONST)
        ty = ty_prune(ty->elem);
    if (!ty)
        return NULL;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_OWN: case TY_GC: case TY_PTR:
        el = ty->elem;
        if (el && ty_prune(el)->kind == TY_CONST)
            el = ty_prune(el)->elem;
        return (SirTy)el;
    default:
        if (t && (const Type *)t != ty)
            return (SirTy)ty;
        return NULL;
    }
}

/* Append `PJ_DEREF` for every automatic-dereference wrapper of CUR, updating
 * CUR to the pointee type.  Every projection records the source type in
 * `SirProj.ty` (the place.c convention needed by place_through_deref). */
static bool peel_auto_deref(Bld *b, SirPlace *p, SirTy *cur) {
    uint32_t guard = 0;

    while (cur && *cur && guard++ < 64) {
        SirTyKind k = sir_kind_of(b, *cur);
        SirTy next;

        if (!is_auto_deref_kind(k))
            return true;
        next = peel_pointee(*cur);
        *p = append_proj(b, *p, PJ_DEREF, 0, SIR_NONE, *cur);
        if (!next)
            return false;
        *cur = next;
    }
    return cur && *cur;
}

/* Does the type expose built-in indexing after the auto-deref wrappers
 * (spec/language.md §7.1, §4.3)? */
static bool has_builtin_index(Bld *b, SirTy t) {
    uint32_t guard = 0;

    while (t && guard++ < 64) {
        SirTyKind k = sir_kind_of(b, t);

        if (is_auto_deref_kind(k)) {
            t = peel_pointee(t);
            continue;
        }
        return k == STK_ARRAY || k == STK_SLICE || k == STK_SLICE_MUT ||
               k == STK_STR || k == STK_PTR;
    }
    return false;
}

/* ---- value materialisation and temp placements ---- */

static bool is_place_hir(const HirExpr *e);

static SirPlace materialize_value(Bld *b, const HirExpr *e, SirTy *out_ty) {
    SirTy ty = e ? e->ty : NULL;
    SirLocal t = bld_temp(b, ty, e);
    SirPlace p = sir_place_local(b ? b->body : NULL, t);

    if (e)
        bld_expr(b, e, &p);
    if (out_ty)
        *out_ty = ty;
    return p;
}

/* The local holding a run-time index key: a plain local binding is used
 * directly, every other expression is evaluated once into a temp. */
static SirLocal key_local(Bld *b, const HirExpr *key) {
    if (key) {
        const HirExpr *k = key;
        const HirCore *c;

        while (k && k->kind == HK_COERCE &&
               (c = hir_core(k)) != NULL &&
               (c->u.coerce.co_kind == CO_ADD_CONST ||
                c->u.coerce.co_kind == CO_FN_LIT))
            k = c->u.coerce.operand;
        if (k && (k->kind == HX_LOCAL ||
                  ((k->kind == HX_DEF || k->kind == HX_QUAL) && k->def &&
                   (k->def->kind == DK_LOCAL || k->def->kind == DK_PARAM))))
            return bld_local_of(b, k->def);
    }
    {
        SirTy ty = key ? key->ty : NULL;
        SirLocal t = bld_temp(b, ty, key);
        SirPlace p = sir_place_local(b ? b->body : NULL, t);

        if (key)
            bld_expr(b, key, &p);
        return t;
    }
}

/* ---- constant-index keys (ISS-706) ---- */

/* The syntactic constant form index.c hands to the compile-time evaluator. */
static bool key_const_form(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT:
    case HX_CHAR:
    case HX_DURATION:
        return true;
    case HX_DEF:
    case HX_QUAL:
    case HX_LOCAL:
        return e->def && e->def->kind == DK_CONST;
    case HX_UNARY:
        return e->op == UN_NEG && key_const_form(e->a);
    case HX_BINARY:
        return key_const_form(e->a) && key_const_form(e->b);
    default:
        return false;
    }
}

static bool const_key_fallback(const HirExpr *e, uint32_t *out) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INT:
        if (e->lit.u.i.overflow || e->lit.u.i.mag > UINT32_MAX)
            return false;
        *out = (uint32_t)e->lit.u.i.mag;
        return true;
    case HX_CHAR:
        if (e->lit.u.ch > UINT32_MAX)
            return false;
        *out = (uint32_t)e->lit.u.ch;
        return true;
    case HX_DEF:
    case HX_QUAL:
        if (e->def && e->def->kind == DK_CONST && e->def->as.cnst.cval &&
            e->def->as.cnst.cval->k == CV_INT) {
            const CtVal *v = e->def->as.cnst.cval;

            if (v->sgn) {
                if (v->as.i < 0 || (uint64_t)v->as.i > UINT32_MAX)
                    return false;
                *out = (uint32_t)v->as.i;
            } else {
                if (v->as.u > UINT32_MAX)
                    return false;
                *out = (uint32_t)v->as.u;
            }
            return true;
        }
        return false;
    default:
        return false;
    }
}

/* A compile-time non-negative integer key K of a built-in index.  Uses M2's
 * compile-time evaluator when a checks context is present, matching the
 * constant-evaluation rule of spec/language.md §4.3; a negative, non-integer
 * or non-constant expression is a run-time key. */
static bool const_index_value(Bld *b, const HirExpr *key, uint32_t *out) {
    uint64_t v = 0;

    if (!key || !out)
        return false;
    if (b && b->cx && b->cx->sema && key_const_form(key)) {
        if (ct_eval_u64(b->cx->sema, key, &v) == 0) {
            if (v > (uint64_t)UINT32_MAX)
                return false;
            *out = (uint32_t)v;
            return true;
        }
        return false;
    }
    return const_key_fallback(key, out);
}

/* ---- fields and tuple projections ---- */

static const HirDef *adt_decl_of(const Type *t) {
    if (!t)
        return NULL;
    t = ty_prune(t);
    if (!t || t->kind != TY_ADT || !t->decl)
        return NULL;
    return (const HirDef *)t->decl;
}

static bool field_index_named(Bld *b, SirTy t, const HirExpr *e,
                              uint32_t *out) {
    const Type *ty = (const Type *)t;
    const HirDef *d = adt_decl_of(ty);
    uint32_t i, n;

    if (d && (d->kind == DK_STRUCT || d->kind == DK_UNION)) {
        n = d->as.agg.fields.n;
        for (i = 0; i < n; i++) {
            const HirDef *f = d->as.agg.fields.v[i];

            if (f && f->name == e->name) {
                *out = i;
                return true;
            }
        }
    }
    /* Defensive: a resolved field declaration gives its position in its
     * enclosing struct's declaration-order field list. */
    if (e->def && e->def->kind == DK_FIELD && e->def->parent) {
        const HirDef *par = e->def->parent;

        if (par->kind == DK_STRUCT || par->kind == DK_UNION) {
            n = par->as.agg.fields.n;
            for (i = 0; i < n; i++)
                if (par->as.agg.fields.v[i] == e->def) {
                    *out = i;
                    return true;
                }
        }
    }
    /* Imported/stub declarations: ask the TyHost for the field spelling. */
    if (d && b && b->cx && b->cx->tc && b->tv && b->tv->nfields) {
        const TyHost *h = tyctx_host(b->cx->tc);

        if (h && h->field_name) {
            n = b->tv->nfields(b->tv->cx, t);
            for (i = 0; i < n; i++)
                if (h->field_name(h->self, d, i) == e->name) {
                    *out = i;
                    return true;
                }
        }
    }
    return false;
}

static bool tuple_field_index(const HirExpr *e, uint32_t *out) {
    const HirCore *c;

    if (!e)
        return false;
    if (e->kind == HK_FIELD_TUPLE) {
        c = hir_core(e);
        if (c && c->kind == HK_FIELD_TUPLE)
            *out = c->u.field.field;
        else
            *out = e->op;
        return true;
    }
    /* A tuple field that still carries its NK_TUPLE_FIELD index in .op. */
    if (e->kind == HX_MEMBER) {
        c = hir_core(e);
        if (c && c->kind == HK_FIELD_TUPLE) {
            *out = c->u.field.field;
            return true;
        }
        *out = e->op;
        return true;
    }
    return false;
}

/* ---- globals table ---- */

static SirLocal global_of(Bld *b, const HirDef *def, SirTy ty) {
    SirBody *body = b ? b->body : NULL;
    Arena *a;
    uint32_t i, n;
    SirGlobal *ng;

    if (!body || !def)
        return SIR_NONE;
    for (i = 0; i < body->nglobals; i++)
        if (body->globals && body->globals[i].decl == def)
            return i;
    if (body->nglobals == UINT32_MAX)
        return SIR_NONE;
    a = body->arena ? body->arena : (b ? b->a : NULL);
    if (!a)
        return SIR_NONE;
    n = body->nglobals;
    ng = (SirGlobal *)arena_alloc(a, (size_t)(n + 1) * sizeof *ng);
    if (n && body->globals)
        memcpy(ng, body->globals, (size_t)n * sizeof *ng);
    memset(&ng[n], 0, sizeof ng[n]);
    ng[n].decl = def;
    ng[n].name = def->name;
    ng[n].ty = ty ? ty : def->ty;
    ng[n].is_var = (uint8_t)(def->kind == DK_VAR ? 1 : 0);
    ng[n].pos = def->pos;
    body->globals = ng;
    body->nglobals = n + 1;
    return n;
}

/* ---- user indexing through the prelude requirements (§7.1) ---- */

static bool is_index_place(const HirExpr *e) {
    const HirCore *c;

    if (!e)
        return false;
    if (e->kind == HK_COERCE) {
        c = hir_core(e);
        return c && (c->u.coerce.co_kind == CO_ADD_CONST ||
                     c->u.coerce.co_kind == CO_FN_LIT) &&
               is_index_place(c->u.coerce.operand);
    }
    return is_place_hir(e);
}

static bool req_satisfied(Bld *b, PreludeReq which, SirTy t, SirTy k,
                          SirTy vcand, Pos at) {
    CheckCx *cx = b ? b->cx : NULL;
    GenCtx *g;
    ReqId rid;
    const Type *args[3];
    Resolution res;

    if (!cx || !cx->gen || !cx->tc)
        return false;
    g = cx->gen;
    rid = req_known(g, which);
    if (!rid)
        return false;
    args[0] = (const Type *)t;
    args[1] = (const Type *)k;
    args[2] = (const Type *)vcand;
    if (!args[2])
        args[2] = ty_var(cx->tc, VK_GENERAL, at, false);
    res = req_resolve(g, gen_env(g), rid, args, 3, RM_QUERY);
    return res.kind == RES_FOUND || res.kind == RES_ASSUMED ||
           res.kind == RES_BUILTIN;
}

static HirTy *tyarg_node(Sema *s, SirTy t, Pos at) {
    HirTy *h = hty_new(s, HT_NAME, at);

    if (!h)
        return NULL;
    h->ty = (const Type *)t;
    h->pos = at;
    return h;
}

/* Build `get(&x, k)`, `get_ref(&x, k)` or `get_mut(^x, k)` for a left-over
 * M3 `HX_INDEX` of a type with a requirement satisfaction, execute it into a
 * temp local and return that temp's place (typed by E->TY, the view the
 * context asked for). */
static SirPlace place_index_user(Bld *b, const HirExpr *e, const HirExpr *key,
                                 BldAccess access, SirTy *out_ty) {
    CheckCx *cx = b ? b->cx : NULL;
    Sema *s;
    TyCtx *tc;
    GenCtx *g;
    const HirExpr *base = e->a;
    SirTy bt, obj, kt, vt;
    SirTyKind ek;
    PreludeReq which;
    const char *opname;
    ReqId rid;
    const Req *rq;
    HirExpr *br, *call;
    HirExprs args;
    HirTys tyargs;
    HirTy **tav;
    HirExpr **av;
    Sym op;
    SirLocal tmp;
    SirPlace tp;
    Pos at;
    bool excl;

    if (!cx || !cx->sema || !cx->tc || !cx->gen || !base || !key ||
        !e->ty || !base->ty || !key->ty)
        return place_absent(b);
    s = cx->sema;
    tc = cx->tc;
    g = cx->gen;
    at = e->pos;
    bt = base->ty;
    obj = bt;
    {
        uint32_t guard = 0;

        while (obj && guard++ < 64) {
            SirTyKind k = sir_kind_of(b, obj);

            if (!is_auto_deref_kind(k))
                break;
            obj = peel_pointee(obj);
        }
    }
    if (!obj)
        return place_absent(b);
    kt = key->ty;

    /* Result type V of the selected operation: `get` yields V, `get_ref` and
     * `get_mut` yield `ref(_, V)` / `mut(_, V)`. */
    ek = sir_kind_of(b, e->ty);
    which = PR_INDEX;
    opname = "get";
    excl = false;
    if (access == BA_EXCL) {
        which = PR_INDEX_MUT;
        opname = "get_mut";
        excl = true;
        vt = (b && b->tv && b->tv->arg && ek == STK_MUT) ? b->tv->arg(b->tv->cx, e->ty, 0) : e->ty;
    } else if (access == BA_SHARED) {
        SirTy cand = (b && b->tv && b->tv->arg && ek == STK_REF)
            ? b->tv->arg(b->tv->cx, e->ty, 0) : e->ty;

        if (req_satisfied(b, PR_INDEX_REF, obj, kt, cand, at)) {
            which = PR_INDEX_REF;
            opname = "get_ref";
            vt = cand;
        } else {
            /* §7.1 fallback: Index with a Copy element is copied into a temp
             * and the read takes the place of the copy. */
            which = PR_INDEX;
            opname = "get";
            vt = e->ty;
        }
    } else {
        which = PR_INDEX;
        opname = "get";
        vt = e->ty;
    }

    rid = req_known(g, which);
    rq = rid ? req_get(g, rid) : NULL;
    if (!rq || !rq->def || !vt)
        return place_absent(b);

    /* The borrow of the base in the requirement call: `&x` or `^x`, origin
     * BO_INDEX so build_borrow maps it to LV_INDEX and the two-phase rule
     * of Q81. */
    br = hir_mk_borrow(s, at, excl, (HirExpr *)base, !is_index_place(base),
                       BO_INDEX);
    if (!br)
        return place_absent(b);
    br->pos = at;
    br->ast = base->ast;
    br->ty = excl ? ty_mut(tc, region_elided(tc), (const Type *)obj)
                  : ty_ref(tc, region_elided(tc), (const Type *)obj);

    av = (HirExpr **)arena_alloc(s->arena, 2 * sizeof *av);
    if (!av)
        return place_absent(b);
    av[0] = br;
    av[1] = (HirExpr *)key;
    args.v = av;
    args.n = 2;

    tav = (HirTy **)arena_alloc(s->arena, 3 * sizeof *tav);
    if (!tav)
        return place_absent(b);
    tav[0] = tyarg_node(s, obj, at);
    tav[1] = tyarg_node(s, kt, at);
    tav[2] = tyarg_node(s, vt, at);
    if (!tav[0] || !tav[1] || !tav[2])
        return place_absent(b);
    tyargs.v = tav;
    tyargs.n = 3;

    op = intern(s->in, opname, strlen(opname));
    call = hir_mk_reqcall(s, at, rq->def, op, tyargs, args, 0);
    if (!call)
        return place_absent(b);
    call->ast = e->ast;
    call->pos = e->pos;
    call->ty = e->ty;

    tmp = bld_temp(b, e->ty, e);
    tp = sir_place_local(b->body, tmp);
    bld_expr(b, call, &tp);
    if (out_ty)
        *out_ty = e->ty;
    return tp;
}

/* ---- built-in index and explicit dereference ---- */

static SirPlace place_index_builtin(Bld *b, const HirExpr *e,
                                    const HirExpr *base, const HirExpr *key,
                                    BldAccess access, SirTy *out_ty) {
    SirPlace p;
    SirTy cur = NULL;
    SirTyKind k;
    uint32_t ck = 0;

    if (!base)
        return place_absent(b);
    if (is_place_hir(base))
        p = bld_place_typed(b, base, access, &cur);
    else
        p = materialize_value(b, base, &cur);
    if (!peel_auto_deref(b, &p, &cur))
        return place_absent(b);
    k = sir_kind_of(b, cur);

    if (k == STK_PTR) {
        /* Raw-pointer indexing is `*(p + k)` (spec/language.md §7.2), whose
         * loan rules are those of `*p` (§10.4).  Evaluate the offset into a
         * temporary pointer, then project the dereference: the loan/unsafe
         * analyses still see a pointer dereference, and the emitted place
         * carries no index projection (which PJ_INDEX reserves for
         * array/slice bases). */
        SirOperand lhs, rhs, *ops;
        SirRvalue rv;
        SirStmt st;
        SirLocal t;
        SirPlace tp;

        if (!key)
            return place_absent(b);
        memset(&lhs, 0, sizeof lhs);
        lhs.kind = SO_COPY;
        lhs.place = p;
        lhs.ty = cur;
        rhs = bld_operand(b, key);
        t = bld_temp(b, cur, e);
        tp = sir_place_local(b->body, t);
        ops = (SirOperand *)arena_alloc(b->a, 2 * sizeof *ops);
        if (!ops)
            return place_absent(b);
        ops[0] = lhs;
        ops[1] = rhs;
        memset(&rv, 0, sizeof rv);
        rv.kind = RV_BINARY;
        rv.sub = (uint8_t)BIN_ADD;
        rv.ty = cur;
        rv.n = 2;
        rv.ops = ops;
        memset(&st, 0, sizeof st);
        st.kind = ST_ASSIGN;
        st.org = bld_origin(b, e);
        st.u.assign.dst = tp;
        st.u.assign.rv = rv;
        bld_emit(b, st);
        p = append_proj(b, tp, PJ_DEREF, 0, SIR_NONE, cur);
        if (out_ty)
            *out_ty = e->ty ? e->ty : peel_pointee(cur);
        return p;
    }

    if (!key)
        return place_absent(b);
    if (const_index_value(b, key, &ck)) {
        /* Constant index K (ISS-706): key == SIR_NONE, idx == K. */
        p = append_proj(b, p, PJ_INDEX, ck, SIR_NONE, cur);
    } else {
        SirLocal kl = key_local(b, key);

        if (kl == SIR_NONE)
            kl = 0;                 /* never the SIR_NONE constant sentinel */
        p = append_proj(b, p, PJ_INDEX, 0, kl, cur);
    }
    if (out_ty)
        *out_ty = e->ty ? e->ty : NULL;
    return p;
}

static SirPlace place_deref(Bld *b, const HirExpr *e, BldAccess access,
                            SirTy *out_ty) {
    const HirExpr *base = e->a;
    SirPlace p;
    SirTy cur = NULL;

    if (!base)
        return place_absent(b);
    if (is_place_hir(base))
        p = bld_place_typed(b, base, access, &cur);
    else
        p = materialize_value(b, base, &cur);
    /* One explicit dereference: the pointer type before the projection is
     * recorded in SirProj.ty for place_through_deref. */
    p = append_proj(b, p, PJ_DEREF, 0, SIR_NONE, cur ? cur : base->ty);
    if (out_ty)
        *out_ty = e->ty ? e->ty : NULL;
    return p;
}

/* ---- the place walker ---- */

static bool is_place_hir(const HirExpr *e) {
    const HirCore *c;

    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
        return true;
    case HX_DEF:
        return e->def && (e->def->kind == DK_VAR || e->def->kind == DK_CONST ||
                          e->def->kind == DK_LOCAL || e->def->kind == DK_PARAM);
    case HX_QUAL:
        if (e->def)
            return e->def->kind == DK_VAR || e->def->kind == DK_CONST ||
                   e->def->kind == DK_LOCAL || e->def->kind == DK_PARAM ||
                   e->def->kind == DK_FIELD;
        return e->a != NULL && e->name != 0;
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD);
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
    case HK_TEMP:
        return true;
    case HX_UNARY:
        return e->op == UN_DEREF;
    case HK_COERCE:
        c = hir_core(e);
        return c && (c->u.coerce.co_kind == CO_ADD_CONST ||
                     c->u.coerce.co_kind == CO_FN_LIT) &&
               is_place_hir(c->u.coerce.operand);
    default:
        return false;
    }
}

static SirPlace place_member(Bld *b, const HirExpr *e, BldAccess access,
                             SirTy *out_ty) {
    const HirExpr *base = e->a;
    SirPlace p;
    SirTy cur = NULL;
    SirTyKind k;
    uint32_t idx = 0;
    bool ok = false;

    if (!base)
        return place_absent(b);
    if (is_place_hir(base))
        p = bld_place_typed(b, base, access, &cur);
    else
        p = materialize_value(b, base, &cur);
    if (!peel_auto_deref(b, &p, &cur))
        return place_absent(b);
    k = sir_kind_of(b, cur);
    if (k == STK_TUPLE)
        ok = tuple_field_index(e, &idx);
    else
        ok = field_index_named(b, cur, e, &idx);
    if (!ok)
        return place_absent(b);
    p = append_proj(b, p, PJ_FIELD, idx, SIR_NONE, cur);
    if (out_ty)
        *out_ty = e->ty ? e->ty : NULL;
    return p;
}

static SirPlace place_tuple_field(Bld *b, const HirExpr *e, BldAccess access,
                                  SirTy *out_ty) {
    const HirExpr *base = e->a;
    SirPlace p;
    SirTy cur = NULL;
    uint32_t idx = 0;

    if (!base)
        return place_absent(b);
    if (is_place_hir(base))
        p = bld_place_typed(b, base, access, &cur);
    else
        p = materialize_value(b, base, &cur);
    if (!peel_auto_deref(b, &p, &cur))
        return place_absent(b);
    if (sir_kind_of(b, cur) != STK_TUPLE || !tuple_field_index(e, &idx))
        return place_absent(b);
    p = append_proj(b, p, PJ_FIELD, idx, SIR_NONE, cur);
    if (out_ty)
        *out_ty = e->ty ? e->ty : NULL;
    return p;
}

static SirPlace bld_place_typed(Bld *b, const HirExpr *e, BldAccess access,
                                SirTy *out_ty) {
    const HirCore *c;
    const HirDef *d;

    if (out_ty)
        *out_ty = e ? e->ty : NULL;
    if (!b || !e || !b->body)
        return place_absent(b);

    switch (e->kind) {
    case HK_COERCE:
        c = hir_core(e);
        if (c && (c->u.coerce.co_kind == CO_ADD_CONST ||
                  c->u.coerce.co_kind == CO_FN_LIT) &&
            c->u.coerce.operand && is_place_hir(c->u.coerce.operand)) {
            SirPlace p = bld_place_typed(b, c->u.coerce.operand, access, out_ty);

            if (out_ty)
                *out_ty = e->ty ? e->ty : *out_ty;
            return p;
        }
        break;
    case HX_LOCAL:
        if (!e->def)
            return place_absent(b);
        {
            SirLocal l = bld_local_of(b, e->def);
            SirTy ty = e->ty ? e->ty : (l < b->body->nlocals ? b->body->locals[l].ty : NULL);

            if (out_ty)
                *out_ty = ty;
            return sir_place_local(b->body, l);
        }
    case HX_DEF:
    case HX_QUAL:
        d = e->def;
        if (d && (d->kind == DK_LOCAL || d->kind == DK_PARAM)) {
            SirLocal l = bld_local_of(b, d);

            if (out_ty)
                *out_ty = e->ty ? e->ty : (l < b->body->nlocals ? b->body->locals[l].ty : NULL);
            return sir_place_local(b->body, l);
        }
        if (d && (d->kind == DK_VAR || d->kind == DK_CONST)) {
            SirLocal g = global_of(b, d, e->ty ? e->ty : d->ty);

            if (out_ty)
                *out_ty = e->ty ? e->ty : d->ty;
            if (g == SIR_NONE)
                return place_absent(b);
            {
                SirPlace p;

                p.base = PB_GLOBAL;
                p.id = g;
                p.nproj = 0;
                p.proj = NULL;
                return p;
            }
        }
        if ((!d || d->kind == DK_FIELD) && e->kind == HX_QUAL &&
            e->a && e->name)
            return place_member(b, e, access, out_ty);
        /* Non-place item name (a function, type, ...): not a place. */
        return place_absent(b);
    case HX_MEMBER:
        if (e->def && e->def->kind == DK_METHOD)
            return place_absent(b);
        return place_member(b, e, access, out_ty);
    case HK_FIELD_TUPLE:
        return place_tuple_field(b, e, access, out_ty);
    case HK_INDEX_BI: {
        const HirExpr *key = e->b;

        c = hir_core(e);
        if (c && c->kind == HK_INDEX_BI && c->u.index.key)
            key = c->u.index.key;
        return place_index_builtin(b, e, e->a, key, access, out_ty);
    }
    case HX_INDEX:
        if (has_builtin_index(b, e->a ? e->a->ty : NULL))
            return place_index_builtin(b, e, e->a, e->b, access, out_ty);
        return place_index_user(b, e, e->b, access, out_ty);
    case HK_DEREF_BI:
    case HX_DEREF:
        return place_deref(b, e, access, out_ty);
    case HX_UNARY:
        if (e->op == UN_DEREF)
            return place_deref(b, e, access, out_ty);
        break;
    case HK_TEMP: {
        const HirExpr *owner = e->a;
        SirLocal t = bld_temp(b, e->ty, e);
        SirPlace p = sir_place_local(b->body, t);

        if (owner)
            bld_expr(b, owner, &p);
        if (out_ty)
            *out_ty = e->ty;
        return p;
    }
    default:
        break;
    }

    /* A place-kind expression that could not be resolved is not materialised
     * again (that would re-enter the dispatcher); only genuine value kinds
     * are evaluated into a temp place. */
    if (!is_place_hir(e)) {
        switch (e->kind) {
        case HX_INT: case HX_FLOAT: case HX_STR: case HX_CHAR: case HX_BOOL:
        case HX_NULL: case HX_DURATION: case HX_CALL: case HX_BINARY:
        case HX_UNARY: case HX_CAST: case HX_ARRAY: case HX_TUPLE:
        case HX_STRUCTLIT: case HX_IF: case HX_MATCH: case HX_BLOCK: case HX_OR:
        case HX_ORELSE: case HX_TRY: case HX_CLOSURE: case HX_SIZEOF:
        case HX_ALIGNOF: case HX_CTVAL: case HX_CTBYTES: case HX_OTHER:
        case HK_REQCALL: case HK_BORROW_CORE: case HK_VIEW: case HK_VARIANT:
        case HK_CLOSURE_CORE:
            return materialize_value(b, e, out_ty);
        default:
            break;
        }
    }
    return place_absent(b);
}

/* ---- public entry ---- */

SirPlace bld_place(Bld *b, const HirExpr *e, BldAccess access) {
    SirTy ty = NULL;
    SirPlace p;

    if (!b || !b->body || !e)
        return place_absent(b);
    p = bld_place_typed(b, e, access, &ty);
    return p;
}
