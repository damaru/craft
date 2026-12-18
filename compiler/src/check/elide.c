/* M5c c13: lifetime elision of a callable signature (spec/borrow-checker.md
 * §10.6, Q76, Q154, SI-047).
 *
 * `sig_elide` builds the `SirSig` of a function, method, foreign function or
 * requirement operation:
 *
 *   - the declared lifetime parameters of the signature, in declaration
 *     order (a method's type-head parameters first, then its own), followed
 *     by one fresh lifetime parameter for every elided borrow lifetime in a
 *     parameter type (`SliceIter(_, T)` gets one for the outer `ref` and one
 *     for `SliceIter`);
 *   - the canonical lifetime slots of every parameter and of the result
 *     (`SG_STATIC`, `SG_LIFE idx`, `SG_TPARAM idx`), with each parameter
 *     type's elided regions mapped to its fresh lifetime parameter;
 *   - result elision: with exactly one borrow parameter, its lifetime; a
 *     single borrow parameter that has more than one lifetime is ambiguous
 *     (E010); otherwise a `self: ref(T)`/`self: mut(T)` receiver supplies its
 *     outer borrow lifetime; otherwise the omission is E010 with a
 *     suggestion to name the source;
 *   - declared outlives bounds (`b: lifetime + a`) and the implied bounds
 *     of parameter types (`ref(a, T)` requires every lifetime in T outlive
 *     `a`), when present in the typed HIR;
 *   - the receiver kind and the `diverges`/`unsafe` flags.
 *
 * Requirement operations use the same rules (Q154/SI-047): their `ReqOp`
 * record from the M4 requirement table provides the signature, the receiver
 * mode, and the operation's declared lifetime parameters.  `sig_elide` is
 * the only elision pass in M5; E010 is reported here.
 *
 * The result and its arrays live in the session arena (`CheckCx.s` or
 * `CheckCx.sema`); when neither is present (a hand-built test context) they
 * are heap-allocated once and owned by the caller, like a cached signature. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check/check.h"
#include "check/sig.h"

#include "base/codes.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/sema.h"
#include "sema/types.h"
#include "driver/session.h"

/* ---- allocation and small helpers ---- */

static Arena *cx_arena(const CheckCx *cx) {
    if (!cx)
        return NULL;
    if (cx->sema && cx->sema->arena)
        return cx->sema->arena;
    if (cx->s && cx->s->arena)
        return cx->s->arena;
    return NULL;
}

/* A context with neither a session nor a Sema (a hand-built unit-test
 * fixture) still gets an arena; it is released at process exit. */
static Arena *fallback_arena;
static void fallback_arena_free(void) {
    if (fallback_arena) {
        arena_free(fallback_arena);
        fallback_arena = NULL;
    }
}

static Arena *sig_arena(const CheckCx *cx) {
    Arena *a = cx_arena(cx);

    if (a)
        return a;
    if (!fallback_arena) {
        fallback_arena = arena_new();
        if (fallback_arena)
            atexit(fallback_arena_free);
    }
    return fallback_arena;
}

static void *sig_alloc(const CheckCx *cx, size_t n) {
    Arena *a;

    if (n == 0)
        return NULL;
    a = sig_arena(cx);
    return a ? arena_alloc(a, n) : xcalloc(1, n);
}

static const Interner *cx_interner(const CheckCx *cx) {
    if (!cx)
        return NULL;
    if (cx->sema && cx->sema->in)
        return cx->sema->in;
    if (cx->s && cx->s->in)
        return cx->s->in;
    return NULL;
}

static const char *cx_sym_text(const CheckCx *cx, Sym s) {
    const Interner *in;
    const char *p;

    if (!s)
        return NULL;
    in = cx_interner(cx);
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p)
        p = intern_str_any(s);
    return p;
}

static bool sym_is(const CheckCx *cx, Sym s, const char *word) {
    const char *p = cx_sym_text(cx, s);

    return p && strcmp(p, word) == 0;
}

static const Type *ty_norm(const Type *t) {
    t = ty_prune(t);
    while (t && t->kind == TY_CONST && t->elem)
        t = ty_prune(t->elem);
    return t;
}

/* ---- declared lifetime table ---- */

typedef struct LifeTab {
    Sym *name;
    uint32_t n, cap;
} LifeTab;

static bool lt_push(LifeTab *lt, Sym name) {
    if (lt->n >= lt->cap)
        return false;
    lt->name[lt->n++] = name;
    return true;
}

static uint32_t lt_find_name(const LifeTab *lt, Sym name) {
    uint32_t i;

    if (!name)
        return UINT32_MAX;
    for (i = 0; i < lt->n; i++)
        if (lt->name[i] && lt->name[i] == name)
            return i;
    return UINT32_MAX;
}

/* Index of a named region in the lifetime table.  A source lifetime is
 * matched by name; the region index is only a fallback for a region whose
 * name could not be matched (or a synthetic harness region with no name). */
static uint32_t lt_for_region(LifeTab *lt, const Region *r) {
    uint32_t i;

    if (!r)
        return UINT32_MAX;
    if (r->name) {
        i = lt_find_name(lt, r->name);
        if (i != UINT32_MAX)
            return i;
    }
    if (r->k == RG_NAMED) {
        if (r->name) {
            i = lt->n;
            if (lt_push(lt, r->name))
                return i;
        }
        if (r->idx < lt->n && !r->name)
            return r->idx;
    }
    return UINT32_MAX;
}

/* ---- canonical slot sequence (same order as the region slot walk) ---- */

static uint32_t slot_count(const Type *t) {
    const Type *ty = ty_norm(t);
    uint32_t i, n = 0;

    if (!ty)
        return 0;
    switch (ty->kind) {
    case TY_STR: case TY_PARAM:
        return 1;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
        return 1 + slot_count(ty->elem);
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        return slot_count(ty->elem);
    case TY_TUPLE:
        for (i = 0; i < ty->n; i++)
            n += slot_count(ty->kids ? ty->kids[i] : NULL);
        return n;
    case TY_FN:
        for (i = 0; i < ty->n; i++)
            n += slot_count(ty->kids ? ty->kids[i] : NULL);
        return n + slot_count(ty->elem);
    case TY_ADT:
        n = ty->nrg;
        for (i = 0; i < ty->n; i++)
            n += slot_count(ty->kids ? ty->kids[i] : NULL);
        return n;
    case TY_DYN:
        n = 1;
        for (i = 0; i < ty->n; i++)
            n += slot_count(ty->kids ? ty->kids[i] : NULL);
        return n;
    case TY_PRIM: case TY_ERR: case TY_VAR: case TY_VEC: case TY_MASK:
    default:
        return 0;
    }
}

static bool type_has_elided(const Type *t) {
    const Type *ty = ty_norm(t);
    uint32_t i;

    if (!ty)
        return false;
    if (ty->rg && (ty->rg->k == RG_ELIDED || ty->rg->k == RG_INFER))
        return true;
    for (i = 0; i < ty->nrg; i++)
        if (ty->rgs && ty->rgs[i] &&
            (ty->rgs[i]->k == RG_ELIDED || ty->rgs[i]->k == RG_INFER))
            return true;
    switch (ty->kind) {
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        return type_has_elided(ty->elem);
    case TY_TUPLE:
        for (i = 0; i < ty->n; i++)
            if (type_has_elided(ty->kids ? ty->kids[i] : NULL))
                return true;
        return false;
    case TY_FN:
        for (i = 0; i < ty->n; i++)
            if (type_has_elided(ty->kids ? ty->kids[i] : NULL))
                return true;
        return type_has_elided(ty->elem);
    case TY_ADT: case TY_DYN:
        for (i = 0; i < ty->n; i++)
            if (type_has_elided(ty->kids ? ty->kids[i] : NULL))
                return true;
        return false;
    default:
        return false;
    }
}

/* How an elided result region is resolved: either `static` or a lifetime
 * table index. */
typedef struct Resolve {
    bool is_static;
    uint32_t life;
} Resolve;

typedef struct SlotWalk {
    LifeTab *lt;
    bool result;
    Resolve res;
    SigSlot *out;
    uint32_t n, cap;
} SlotWalk;

static void sw_emit(SlotWalk *w, uint8_t kind, uint32_t idx) {
    if (w->out && w->n < w->cap) {
        w->out[w->n].kind = kind;
        w->out[w->n].var = 0;
        w->out[w->n].idx = idx;
    }
    w->n++;
}

static void sw_region(SlotWalk *w, const Region *r) {
    uint32_t idx;

    if (!r || r->k == RG_ELIDED || r->k == RG_INFER) {
        if (!w->result) {
            idx = w->lt->n;
            if (!lt_push(w->lt, 0))
                idx = 0;
            sw_emit(w, SG_LIFE, idx);
            return;
        }
        if (w->res.is_static)
            sw_emit(w, SG_STATIC, 0);
        else
            sw_emit(w, SG_LIFE, w->res.life);
        return;
    }
    if (r->k == RG_STATIC) {
        sw_emit(w, SG_STATIC, 0);
        return;
    }
    idx = lt_for_region(w->lt, r);
    if (idx == UINT32_MAX) {
        idx = w->lt->n;
        if (!lt_push(w->lt, r->name))
            idx = 0;
    }
    sw_emit(w, SG_LIFE, idx);
}

static void sw_type(SlotWalk *w, const Type *t) {
    const Type *ty = ty_norm(t);
    uint32_t i;

    if (!ty)
        return;
    switch (ty->kind) {
    case TY_STR:
        sw_region(w, ty->rg);
        return;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT:
        sw_region(w, ty->rg);
        sw_type(w, ty->elem);
        return;
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        sw_type(w, ty->elem);
        return;
    case TY_TUPLE:
        for (i = 0; i < ty->n; i++)
            sw_type(w, ty->kids ? ty->kids[i] : NULL);
        return;
    case TY_FN:
        for (i = 0; i < ty->n; i++)
            sw_type(w, ty->kids ? ty->kids[i] : NULL);
        sw_type(w, ty->elem);
        return;
    case TY_ADT:
        for (i = 0; i < ty->nrg; i++)
            sw_region(w, ty->rgs ? ty->rgs[i] : NULL);
        for (i = 0; i < ty->n; i++)
            sw_type(w, ty->kids ? ty->kids[i] : NULL);
        return;
    case TY_DYN:
        sw_region(w, ty->rg);
        for (i = 0; i < ty->n; i++)
            sw_type(w, ty->kids ? ty->kids[i] : NULL);
        return;
    case TY_PARAM:
        sw_emit(w, SG_TPARAM, ty->idx);
        return;
    default:
        return;
    }
}

/* ---- declared and implied bounds ---- */

typedef struct BoundVec {
    SigBound *v;
    uint32_t n, cap;
} BoundVec;

static void bv_add(BoundVec *bv, uint32_t longer, uint32_t shorter) {
    uint32_t i;

    if (longer == shorter)
        return;
    for (i = 0; i < bv->n; i++)
        if (bv->v[i].longer == longer && bv->v[i].shorter == shorter)
            return;
    if (bv->n == bv->cap) {
        uint32_t cap = bv->cap ? bv->cap * 2 : 8;
        SigBound *nv = (SigBound *)xrealloc(bv->v, (size_t)cap * sizeof *nv);

        bv->v = nv;
        bv->cap = cap;
    }
    bv->v[bv->n].longer = longer;
    bv->v[bv->n].shorter = shorter;
    bv->n++;
}

static void bv_free(BoundVec *bv) {
    free(bv->v);
    bv->v = NULL;
    bv->n = bv->cap = 0;
}

/* Declared `x: lifetime + y` bounds from one lifetime definition's AST
 * (`NK_GPARAM` keeps its outlives list in `.list`). */
static void bounds_from_def(LifeTab *lt, const HirDef *def, BoundVec *bv) {
    const Node *n;
    uint32_t cur, i;

    if (!def || def->kind != DK_LPARAM)
        return;
    cur = lt_find_name(lt, def->name);
    if (cur == UINT32_MAX)
        return;
    n = def->ast;
    if (!n || !((n->kind == NK_GPARAM && n->aux == GP_LIFETIME) ||
                n->kind == NK_PARAM))
        return;
    for (i = 0; i < n->list.n; i++) {
        const Node *b = n->list.v[i];
        uint32_t tgt;

        if (!b || b->kind != NK_LIFETIME || !b->name)
            continue;
        tgt = lt_find_name(lt, b->name);
        if (tgt != UINT32_MAX)
            bv_add(bv, cur, tgt);
    }
}

static void bounds_from_gp_list(const CheckCx *cx, LifeTab *lt, const Node *gen,
                                BoundVec *bv) {
    uint32_t i, k;
    (void)cx;

    if (!gen || gen->kind != NK_GENERICS)
        return;
    for (i = 0; i < gen->list.n; i++) {
        const Node *gp = gen->list.v[i];
        uint32_t cur;

        if (!gp || gp->kind != NK_GPARAM || gp->aux != GP_LIFETIME || !gp->name)
            continue;
        cur = lt_find_name(lt, gp->name);
        if (cur == UINT32_MAX)
            continue;
        for (k = 0; k < gp->list.n; k++) {
            const Node *b = gp->list.v[k];
            uint32_t tgt;

            if (!b || b->kind != NK_LIFETIME || !b->name)
                continue;
            tgt = lt_find_name(lt, b->name);
            if (tgt != UINT32_MAX)
                bv_add(bv, cur, tgt);
        }
    }
}

/* A bound of a type constructor: every lifetime in the operand of a borrow
 * constructor outlives the constructor's own lifetime
 * (spec/borrow-checker.md §10.6 "Well-formedness gives implied bounds"). */
static void implied_walk(const Type *t, const SigSlot *s, uint32_t *pos, BoundVec *bv) {
    const Type *ty = ty_norm(t);
    uint32_t i;

    if (!ty)
        return;
    switch (ty->kind) {
    case TY_STR:
        (*pos)++;
        return;
    case TY_REF: case TY_MUT: case TY_SLICE: case TY_SLICE_MUT: {
        const SigSlot *outer = &s[*pos];
        uint32_t child_start = *pos + 1;
        uint32_t child_n = slot_count(ty->elem);
        uint32_t k;

        (*pos)++;
        if (outer->kind == SG_LIFE) {
            for (k = child_start; k < child_start + child_n; k++)
                if (s[k].kind == SG_LIFE)
                    bv_add(bv, s[k].idx, outer->idx);
        }
        implied_walk(ty->elem, s, pos, bv);
        return;
    }
    case TY_DYN: {
        const SigSlot *outer = &s[*pos];
        uint32_t k;

        (*pos)++;
        if (outer->kind == SG_LIFE) {
            uint32_t start = *pos, total = 0;

            for (i = 0; i < ty->n; i++)
                total += slot_count(ty->kids ? ty->kids[i] : NULL);
            for (k = start; k < start + total; k++)
                if (s[k].kind == SG_LIFE)
                    bv_add(bv, s[k].idx, outer->idx);
        }
        for (i = 0; i < ty->n; i++)
            implied_walk(ty->kids ? ty->kids[i] : NULL, s, pos, bv);
        return;
    }
    case TY_OWN: case TY_GC: case TY_PTR: case TY_ARRAY:
        implied_walk(ty->elem, s, pos, bv);
        return;
    case TY_TUPLE:
        for (i = 0; i < ty->n; i++)
            implied_walk(ty->kids ? ty->kids[i] : NULL, s, pos, bv);
        return;
    case TY_FN:
        for (i = 0; i < ty->n; i++)
            implied_walk(ty->kids ? ty->kids[i] : NULL, s, pos, bv);
        implied_walk(ty->elem, s, pos, bv);
        return;
    case TY_ADT:
        *pos += ty->nrg;
        for (i = 0; i < ty->n; i++)
            implied_walk(ty->kids ? ty->kids[i] : NULL, s, pos, bv);
        return;
    case TY_PARAM:
        (*pos)++;
        return;
    default:
        return;
    }
}

/* ---- signature extraction ---- */

typedef struct FnSigSrc {
    const Type *fn_ty;                         /* TY_FN or NULL */
    const Type *const *param; uint32_t nparam; /* overridden when fn_ty is NULL */
    const Type *ret;
    const HirDef *def;                         /* fn_or_op */
    bool is_op;
    uint32_t recv;                             /* 0 none,1 value,2 ref,3 mut,4 own */
    uint32_t self_idx;                         /* UINT32_MAX when no self param */
    bool diverges, is_unsafe;
} FnSigSrc;

static uint32_t recv_of_param_def(const CheckCx *cx, const HirDef *fn, uint32_t val_idx,
                                  const HirDef *p) {
    const Type *t;

    if (!p || p->kind != DK_PARAM)
        return 0;
    if (!sym_is(cx, p->name, "self"))
        return 0;
    if (fn->kind != DK_METHOD && fn->kind != DK_FOREIGN_FN)
        return 0;
    t = fn->ty && fn->ty->kind == TY_FN && val_idx < fn->ty->n ? fn->ty->kids[val_idx] : p->ty;
    t = ty_norm(t);
    if (!t)
        return 1;
    switch (t->kind) {
    case TY_REF: return 2;
    case TY_MUT: return 3;
    case TY_OWN: return 4;
    default:     return 1;
    }
}

static void src_from_fn(const CheckCx *cx, const HirDef *fn, FnSigSrc *src) {
    uint32_t i, vi = 0;

    memset(src, 0, sizeof *src);
    src->def = fn;
    src->self_idx = UINT32_MAX;
    src->diverges = (fn->flags & DF_DIVERGES) != 0 ||
                    (fn->ast && (fn->ast->flags & NF_DIVERGES));
    src->is_unsafe = (fn->flags & DF_UNSAFE) != 0 ||
                     (fn->ast && (fn->ast->flags & NF_UNSAFE));
    if (fn->ty && fn->ty->kind == TY_FN) {
        src->fn_ty = fn->ty;
        src->nparam = fn->ty->n;
        src->param = fn->ty->kids;
        src->ret = fn->ty->elem;
    } else {
        /* A hand-built or un-typed declaration may carry the parameter types
         * on the DK_PARAM definitions instead. */
        uint32_t np = 0;

        for (i = 0; i < fn->as.fn.params.n; i++) {
            const HirDef *p = fn->as.fn.params.v[i];

            if (p && p->kind == DK_PARAM && np < UINT32_MAX)
                np++;
        }
        src->nparam = np;
        if (np) {
            const Type **ps = (const Type **)sig_alloc(cx, (size_t)np * sizeof *ps);

            for (i = 0; i < fn->as.fn.params.n; i++) {
                const HirDef *p = fn->as.fn.params.v[i];

                if (p && p->kind == DK_PARAM && vi < np)
                    ps[vi++] = p->ty;
            }
            src->param = ps;
        }
        src->ret = fn->as.fn.ret ? fn->as.fn.ret->ty : NULL;
    }
    vi = 0;
    for (i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];

        if (!p || p->kind != DK_PARAM)
            continue;
        if (sym_is(cx, p->name, "self") &&
            (fn->kind == DK_METHOD || fn->kind == DK_FOREIGN_FN)) {
            src->recv = recv_of_param_def(cx, fn, vi, p);
            if (src->recv)
                src->self_idx = vi;
        }
        vi++;
    }
    /* A method whose parameters were not filled in as defs (a hand-built
     * signature carrying only the TY_FN) still has its receiver first. */
    if ((fn->kind == DK_METHOD || fn->kind == DK_FOREIGN_FN) && !src->recv &&
        fn->as.fn.params.n == 0 && src->nparam > 0) {
        const Type *t = ty_norm(src->param ? src->param[0] : NULL);

        if (t) {
            src->recv = t->kind == TY_REF ? 2 : t->kind == TY_MUT ? 3
                      : t->kind == TY_OWN ? 4 : 1;
            src->self_idx = 0;
        }
    }
}

/* AST value-parameter position of `self` in a requirement operation, or
 * UINT32_MAX. */
static uint32_t ast_self_index(const CheckCx *cx, const Node *fn) {
    uint32_t i, vi = 0;

    if (!fn || fn->kind != NK_FN)
        return UINT32_MAX;
    for (i = 0; i < fn->list.n; i++) {
        const Node *p = fn->list.v[i];
        const Node *ty;

        if (!p || p->kind != NK_PARAM)
            continue;
        ty = p->a;
        if (ty && ty->kind == NK_PATH && ty->name &&
            sym_is(cx, ty->name, "lifetime"))
            continue;
        if (sym_is(cx, p->name, "self"))
            return vi;
        vi++;
    }
    return UINT32_MAX;
}

static void src_from_op(const CheckCx *cx, const HirDef *op, FnSigSrc *src,
                        const Req **out_req, const ReqOp **out_rop) {
    ReqId rid = 0;
    const Req *r = NULL;
    const ReqOp *rop = NULL;
    int oi = -1;

    memset(src, 0, sizeof *src);
    src->def = op;
    src->is_op = true;
    src->self_idx = UINT32_MAX;
    *out_req = NULL;
    *out_rop = NULL;
    if (!cx || !cx->gen || !op)
        return;
    if (op->parent)
        rid = req_by_decl(cx->gen, genh_canon_def(op->parent));
    if (!rid && op->parent)
        rid = req_by_decl(cx->gen, op->parent);
    if (rid) {
        r = req_get(cx->gen, rid);
        if (r) {
            oi = req_op_index(r, op->name);
            if (oi >= 0 && (uint32_t)oi < r->nops)
                rop = &r->ops[oi];
        }
    }
    if (!rop) {
        uint32_t k, j;

        for (k = 1; k <= req_count(cx->gen); k++) {
            r = req_get(cx->gen, k);
            if (!r)
                continue;
            for (j = 0; j < r->nops; j++) {
                if (r->ops[j].def == (Decl)op ||
                    r->ops[j].def == genh_canon_def(op)) {
                    rop = &r->ops[j];
                    break;
                }
            }
            if (rop)
                break;
        }
    }
    if (r && rop) {
        const Type *fsig = (op->ty && op->ty->kind == TY_FN) ? op->ty : rop->sig;

        *out_req = r;
        *out_rop = rop;
        if (fsig && fsig->kind == TY_FN) {
            src->fn_ty = fsig;
            src->nparam = fsig->n;
            src->param = fsig->kids;
            src->ret = fsig->elem;
        }
        if (rop->self == SELF_REF)
            src->recv = 2;
        else if (rop->self == SELF_MUT)
            src->recv = 3;
        else if (rop->self == SELF_OWN)
            src->recv = 4;
        else if (rop->self == SELF_VAL)
            src->recv = 1;
        if (src->recv)
            src->self_idx = ast_self_index(cx, op->ast);
        if (src->self_idx == UINT32_MAX && src->recv)
            src->self_idx = 0;
        src->diverges = (op->flags & DF_DIVERGES) != 0 ||
                        (op->ast && (op->ast->flags & NF_DIVERGES));
        src->is_unsafe = (op->flags & DF_UNSAFE) != 0 ||
                         (op->ast && (op->ast->flags & NF_UNSAFE));
        return;
    }
    /* Fallback for a hand-built operation that carries its own TY_FN: */
    if (op->ty && op->ty->kind == TY_FN) {
        src->fn_ty = op->ty;
        src->nparam = op->ty->n;
        src->param = op->ty->kids;
        src->ret = op->ty->elem;
        {
            uint32_t si = ast_self_index(cx, op->ast);

            if (si < src->nparam) {
                const Type *t = ty_norm(src->param[si]);

                if (t) {
                    src->recv = t->kind == TY_REF ? 2 : t->kind == TY_MUT ? 3
                              : t->kind == TY_OWN ? 4 : 1;
                    src->self_idx = si;
                }
            }
        }
    }
    src->diverges = (op->flags & DF_DIVERGES) != 0 ||
                    (op->ast && (op->ast->flags & NF_DIVERGES));
    src->is_unsafe = (op->flags & DF_UNSAFE) != 0 ||
                     (op->ast && (op->ast->flags & NF_UNSAFE));
}

/* ---- declared lifetime parameters ---- */

static uint32_t count_lifetimes(const HirDefs *ps) {
    uint32_t i, n = 0;

    if (!ps)
        return 0;
    for (i = 0; i < ps->n; i++)
        if (ps->v[i] && ps->v[i]->kind == DK_LPARAM)
            n++;
    return n;
}

static uint32_t count_gp_lifetimes(const GParam *gp, uint32_t n) {
    uint32_t i, k = 0;

    for (i = 0; i < n; i++)
        if (gp[i].kind == GP_LIFETIME)
            k++;
    return k;
}

static void fill_fn_lifetimes(LifeTab *lt, const HirDef *fn, BoundVec *bv) {
    uint32_t i;

    for (i = 0; i < fn->as.fn.gen.params.n; i++) {
        const HirDef *p = fn->as.fn.gen.params.v[i];

        if (p && p->kind == DK_LPARAM)
            (void)lt_push(lt, p->name);
    }
    for (i = 0; i < fn->as.fn.params.n; i++) {
        const HirDef *p = fn->as.fn.params.v[i];

        if (p && p->kind == DK_LPARAM)
            (void)lt_push(lt, p->name);
    }
    if (!bv)
        return;
    /* Head generics (`fn S(a: lifetime, b: lifetime + a).m(...)`) keep their
     * bounds on the type-head AST. */
    if (fn->ast && fn->ast->kind == NK_FN && fn->ast->a &&
        fn->ast->a->kind == NK_TYPE_HEAD && fn->ast->a->a)
        bounds_from_gp_list(NULL, lt, fn->ast->a->a, bv);
    for (i = 0; i < fn->as.fn.gen.params.n; i++)
        bounds_from_def(lt, fn->as.fn.gen.params.v[i], bv);
    for (i = 0; i < fn->as.fn.params.n; i++)
        bounds_from_def(lt, fn->as.fn.params.v[i], bv);
}

/* Lifetimes and declared bounds of a requirement operation: the
 * requirement's own lifetime parameters first, then the operation's. */
static uint32_t fill_op_lifetimes(LifeTab *lt, const Req *r, const ReqOp *rop,
                                  BoundVec *bv) {
    uint32_t base = 0, nreq = 0, nop = 0, i;

    if (!r || !rop)
        return 0;
    nreq = r->gen.nparams;
    nop = rop->gen.nparams;
    for (i = 0; i < nreq; i++)
        if (r->gen.params[i].kind == GP_LIFETIME)
            (void)lt_push(lt, r->gen.params[i].name);
    for (i = 0; i < nop; i++)
        if (rop->gen.params[i].kind == GP_LIFETIME)
            (void)lt_push(lt, rop->gen.params[i].name);
    if (bv) {
        uint32_t *req_map = nreq ? (uint32_t *)xmalloc((size_t)nreq * sizeof *req_map) : NULL;
        uint32_t *op_map = nop ? (uint32_t *)xmalloc((size_t)nop * sizeof *op_map) : NULL;

        for (i = 0; i < nreq; i++)
            req_map[i] = r->gen.params[i].kind == GP_LIFETIME ? base++ : UINT32_MAX;
        for (i = 0; i < nop; i++)
            op_map[i] = rop->gen.params[i].kind == GP_LIFETIME ? base++ : UINT32_MAX;
        for (i = 0; i < nreq; i++) {
            const GParam *gp = &r->gen.params[i];
            uint32_t k;

            if (gp->kind != GP_LIFETIME)
                continue;
            for (k = 0; k < gp->nout; k++) {
                uint32_t j = gp->outlives ? gp->outlives[k] : UINT32_MAX;

                if (j < nreq && req_map[j] != UINT32_MAX)
                    bv_add(bv, req_map[i], req_map[j]);
            }
        }
        for (i = 0; i < nop; i++) {
            const GParam *gp = &rop->gen.params[i];
            uint32_t k;

            if (gp->kind != GP_LIFETIME)
                continue;
            for (k = 0; k < gp->nout; k++) {
                uint32_t j = gp->outlives ? gp->outlives[k] : UINT32_MAX;

                if (j < nop && op_map[j] != UINT32_MAX)
                    bv_add(bv, op_map[i], op_map[j]);
            }
        }
        free(req_map);
        free(op_map);
    }
    return base;
}

/* ---- diagnostics ---- */

static void report_e010(const CheckCx *cx, Diags *d, const FnSigSrc *src,
                        const char *why) {
    DiagId id;
    Pos at = src->def ? src->def->pos : (Pos){ 0, 0 };

    if (!d)
        return;
    (void)cx;
    id = diag_add(d, SEV_ERROR, E_010, at,
                  "cannot infer the lifetime of the returned borrow: %s; name the source lifetime in the return type",
                  why);
    diag_note(d, id, at,
              "suggest adding a lifetime parameter such as `a: lifetime` to the signature and writing the return borrow as `ref(a, ...)`, tied to the parameter it borrows from");
}

/* ---- parameter lifetime summary ---- */

typedef struct LifeIds {
    uint32_t *v;
    uint32_t n, cap;
} LifeIds;

static void li_add(LifeIds *li, uint32_t id) {
    uint32_t i;

    for (i = 0; i < li->n; i++)
        if (li->v[i] == id)
            return;
    if (li->n == li->cap) {
        uint32_t cap = li->cap ? li->cap * 2 : 8;
        uint32_t *nv = (uint32_t *)xrealloc(li->v, (size_t)cap * sizeof *nv);

        li->v = nv;
        li->cap = cap;
    }
    li->v[li->n++] = id;
}

/* ---- the elision pass ---- */

SirSig *sig_elide(CheckCx *cx, const struct HirDef *fn_or_op, Diags *diags) {
    FnSigSrc src;
    const Req *req = NULL;
    const ReqOp *rop = NULL;
    Diags *d = diags ? diags : (cx ? cx->diags : NULL);
    BoundVec bounds = { 0 }, implied = { 0 };
    LifeTab lt = { 0 };
    SigSlots *pslots = NULL;
    SigSlot *rslots = NULL;
    uint32_t *param_has = NULL;
    LifeIds all_lifes = { 0 };
    uint32_t total_slots = 0, decl_n, i, j;
    uint32_t borrow_params = 0, first_borrow = UINT32_MAX;
    Resolve res = { false, 0 };
    bool need_result = false, have_res = false, failed = false;
    SirSig *sig = NULL;

    if (!cx || !fn_or_op)
        return NULL;
    if (fn_or_op->kind == DK_REQ_OP)
        src_from_op(cx, fn_or_op, &src, &req, &rop);
    else
        src_from_fn(cx, fn_or_op, &src);
    if (!src.param && src.nparam)
        return NULL;

    /* Slot counts and declared lifetime parameter names. */
    for (i = 0; i < src.nparam; i++)
        total_slots += slot_count(src.param ? src.param[i] : NULL);
    total_slots += slot_count(src.ret);
    if (src.is_op) {
        if (req && rop)
            decl_n = count_gp_lifetimes(req->gen.params, req->gen.nparams) +
                     count_gp_lifetimes(rop->gen.params, rop->gen.nparams);
        else
            decl_n = 0;
    } else {
        decl_n = count_lifetimes(&src.def->as.fn.gen.params) +
                 count_lifetimes(&src.def->as.fn.params);
    }
    lt.cap = decl_n + total_slots + 8;
    lt.name = (Sym *)sig_alloc(cx, (size_t)lt.cap * sizeof *lt.name);
    if (!lt.name) {
        lt.cap = 0;
        return NULL;
    }
    if (src.is_op) {
        if (req && rop)
            (void)fill_op_lifetimes(&lt, req, rop, &bounds);
    } else {
        fill_fn_lifetimes(&lt, src.def, &bounds);
    }

    /* Parameter slots: every elided occurrence in a parameter type gets a
     * fresh lifetime parameter of its own. */
    if (src.nparam) {
        pslots = (SigSlots *)sig_alloc(cx, (size_t)src.nparam * sizeof *pslots);
        param_has = (uint32_t *)sig_alloc(cx, (size_t)src.nparam * sizeof *param_has);
        if (!pslots || !param_has)
            failed = true;
    }
    for (i = 0; i < src.nparam && !failed; i++) {
        const Type *pt = ty_norm(src.param[i]);
        uint32_t n = slot_count(pt);
        SlotWalk w;

        if (n) {
            pslots[i].s = (const SigSlot *)sig_alloc(cx, (size_t)n * sizeof *pslots[i].s);
            if (!pslots[i].s) {
                failed = true;
                break;
            }
        }
        memset(&w, 0, sizeof w);
        w.lt = &lt;
        w.result = false;
        w.out = (SigSlot *)pslots[i].s;
        w.cap = n;
        sw_type(&w, pt);
        pslots[i].n = w.n;
        for (j = 0; j < pslots[i].n; j++) {
            const SigSlot *sl = &pslots[i].s[j];

            if (sl->kind == SG_STATIC) {
                param_has[i] = 1;
                li_add(&all_lifes, UINT32_MAX);
            } else if (sl->kind == SG_LIFE) {
                param_has[i] = 1;
                li_add(&all_lifes, sl->idx);
            }
        }
        if (param_has[i]) {
            borrow_params++;
            if (first_borrow == UINT32_MAX)
                first_borrow = i;
        }
    }

    /* Result elision decision (spec/borrow-checker.md §10.6). */
    if (!failed) {
        need_result = type_has_elided(src.ret);
        if (need_result) {
            bool self_borrow = src.recv == 2 || src.recv == 3;
            bool self_ok = false;
            Resolve self_res = { false, 0 };

            if (self_borrow && src.self_idx != UINT32_MAX &&
                src.self_idx < src.nparam && pslots[src.self_idx].n > 0) {
                const SigSlot *s0 = &pslots[src.self_idx].s[0];

                if (s0->kind == SG_STATIC) {
                    self_res.is_static = true;
                    self_ok = true;
                } else if (s0->kind == SG_LIFE) {
                    self_res.life = s0->idx;
                    self_ok = true;
                }
            }
            if (borrow_params == 1) {
                if (self_ok && first_borrow == src.self_idx) {
                    res = self_res;
                    have_res = true;
                } else if (all_lifes.n == 1) {
                    res.is_static = all_lifes.v[0] == UINT32_MAX;
                    res.life = res.is_static ? 0 : all_lifes.v[0];
                    have_res = true;
                } else {
                    report_e010(cx, d, &src,
                                "the only borrow parameter has more than one lifetime, so the result lifetime is ambiguous");
                    failed = true;
                }
            } else if (borrow_params > 1) {
                if (self_ok) {
                    res = self_res;
                    have_res = true;
                } else {
                    report_e010(cx, d, &src,
                                "more than one parameter carries a borrow, so the result lifetime is ambiguous");
                    failed = true;
                }
            } else {
                report_e010(cx, d, &src,
                            "there is no borrow parameter or `self: ref`/`self: mut` receiver to take the lifetime from");
                failed = true;
            }
            (void)have_res;
        }
    }

    if (failed) {
        /* One E010 is reported for the signature.  No usable signature exists. */
        bv_free(&bounds);
        bv_free(&implied);
        free(all_lifes.v);
        return NULL;
    }

    /* Implied bounds of the parameter types. */
    for (i = 0; i < src.nparam; i++) {
        const Type *pt = ty_norm(src.param[i]);
        uint32_t pos = 0;

        if (!pt)
            continue;
        implied_walk(pt, pslots[i].s, &pos, &implied);
    }

    /* Result slots and the signature record. */
    {
        uint32_t n = slot_count(src.ret);
        SlotWalk w;

        if (n) {
            rslots = (SigSlot *)sig_alloc(cx, (size_t)n * sizeof *rslots);
            if (!rslots) {
                bv_free(&bounds);
                bv_free(&implied);
                free(all_lifes.v);
                return NULL;
            }
        }
        memset(&w, 0, sizeof w);
        w.lt = &lt;
        w.result = true;
        w.res = res;
        w.out = rslots;
        w.cap = n;
        sw_type(&w, src.ret);

        sig = (SirSig *)sig_alloc(cx, sizeof *sig);
        if (!sig) {
            bv_free(&bounds);
            bv_free(&implied);
            free(all_lifes.v);
            return NULL;
        }
        memset(sig, 0, sizeof *sig);
        sig->nlife = lt.n;
        if (lt.n) {
            Sym *names = (Sym *)sig_alloc(cx, (size_t)lt.n * sizeof *names);

            if (names)
                memcpy(names, lt.name, (size_t)lt.n * sizeof *names);
            sig->life_name = names;
        }
        if (bounds.n) {
            SigBound *b = (SigBound *)sig_alloc(cx, (size_t)bounds.n * sizeof *b);

            if (b)
                memcpy(b, bounds.v, (size_t)bounds.n * sizeof *b);
            sig->nbound = bounds.n;
            sig->bound = b;
        }
        if (implied.n) {
            SigBound *b = (SigBound *)sig_alloc(cx, (size_t)implied.n * sizeof *b);

            if (b)
                memcpy(b, implied.v, (size_t)implied.n * sizeof *b);
            sig->nimplied = implied.n;
            sig->implied = b;
        }
        sig->nparam = src.nparam;
        if (src.nparam) {
            SirTy *ps = (SirTy *)sig_alloc(cx, (size_t)src.nparam * sizeof *ps);
            SigSlots *slotarr = (SigSlots *)sig_alloc(cx, (size_t)src.nparam * sizeof *slotarr);

            for (i = 0; i < src.nparam; i++) {
                if (ps)
                    ps[i] = (SirTy)src.param[i];
                if (slotarr) {
                    slotarr[i].n = pslots[i].n;
                    slotarr[i].s = pslots[i].s;
                }
            }
            sig->param = ps;
            sig->pslots = slotarr;
        }
        sig->ret = (SirTy)src.ret;
        sig->rslots.n = w.n;
        sig->rslots.s = rslots;
        sig->recv = (uint8_t)src.recv;
        sig->diverges = src.diverges;
        sig->is_unsafe = src.is_unsafe;
    }
    bv_free(&bounds);
    bv_free(&implied);
    free(all_lifes.v);
    return sig;
}
