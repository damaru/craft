#include "resolve.h"

#include <string.h>

#include "sema.h"
#include "ct/hyg.h"
#include "ct/hyg_stamp.h"
#include "ast_view.h"
#include "scope.h"
#include "hir_int.h"
#include "sema/hir_core.h"
#include "ct/ct.h"
#include "ct/rest.h"
#include "ct/expand_call.h"
#include "syntax/parser.h"

static HirExpr *mk(Sema *s, uint32_t kind, const Node *n) {
    HirExpr *e = hexpr_new(s, (HirExprKind)kind, node_pos(n));

    e->ast = n;
    e->hyg = hyg_of(s, n);   /* Q152: the expansion stamp the node was built with */
    return e;
}

static void build_list(Sema *s, HirScope *sc, uint32_t seq, const NodeList *nl, HirExprs *out) {
    if (!nl->n)
        return;
    out->v = arena_alloc(s->arena, nl->n * sizeof *out->v);
    out->n = 0;
    for (uint32_t i = 0; i < nl->n; i++) {
        if (nl->v[i] && nl->v[i]->kind == NK_TYPE_ARG) {
            HirExpr *e = mk(s, HX_TYPE, nl->v[i]);

            e->tyarg = hir_type(s, sc, nl->v[i]->a);
            out->v[out->n++] = e;
        } else {
            out->v[out->n++] = hir_expr(s, sc, seq, nl->v[i]);
        }
    }
}

/* A call to a `comptime fn` whose argument I is syntax (an `expr`, `token`,
 * `ident`,... parameter of a macro or a listed intrinsic) keeps the raw AST
 * node in the argument slot: a macro argument is not a name expression, so
 * building it as one reported E200 for a field name or a spliceable word the
 * macro is supposed to read as text. Value and type parameters build as
 * usual. Used where expansion is suppressed (a `comptime fn` body, an array
 * length) or was left for the CT evaluator. */
/* A bare name that names nothing in scope: in a syntax argument it is text
 * (a field name, a name the macro will bind), not an expression to resolve. */
static bool syntax_bare_unresolved(Sema *s, HirScope *sc, const Node *a) {
    Sym nm;
    uint32_t hyg;

    if (!a)
        return false;
    if (a->kind == NK_IDENT)
        nm = a->name;
    else if (a->kind == NK_PATH && a->list.n == 1)
        nm = a->list.v[0]->name;
    else
        return false;
    hyg = hyg_of(s, a);
    if (hyg_lookup_use(s, sc, nm, hyg, UINT32_MAX))
        return false;
    if (scope_lookup(sc, nm, hyg, UINT32_MAX))
        return false;
    return true;
}

static void build_call_args(Sema *s, HirScope *sc, uint32_t seq, const HirExpr *callee,
                            const NodeList *nl, HirExprs *out) {
    out->v = NULL;
    out->n = 0;
    if (!nl->n)
        return;
    out->v = arena_alloc(s->arena, nl->n * sizeof *out->v);
    out->n = 0;
    for (uint32_t i = 0; i < nl->n; i++) {
        const Node *arg = nl->v[i];

        if (arg && arg->kind == NK_TYPE_ARG) {
            HirExpr *e = mk(s, HX_TYPE, arg);

            e->tyarg = hir_type(s, sc, arg->a);
            out->v[out->n++] = e;
        } else if (arg && callee && callee->def && callee->def->kind == DK_CTFN &&
                   ct_arg_is_syntax(s, callee->def, i) &&
                   syntax_bare_unresolved(s, sc, arg)) {
            out->v[out->n++] = mk(s, HX_ERR, arg);
        } else {
            out->v[out->n++] = hir_expr(s, sc, seq, arg);
        }
    }
}

/* CB-5: an unqualified protocol operation resolved by resolve_path's
   fallback carries the type parameter it belongs to as rp.base. Build the
   `T.op` call shape that check_qual_op routes through op_lookup's param_use
   hook (Q93, generics.md §4). */
static HirExpr *reqop_member(Sema *s, const Node *n, const ResolvedPath *rp) {
    HirExpr *base = mk(s, HX_DEF, n);
    HirExpr *e;

    base->def = rp->base;
    e = mk(s, HX_MEMBER, n);
    e->name = rp->def->name;
    e->a = base;
    e->def = rp->def;
    return e;
}

static HirExpr *name_expr(Sema *s, HirScope *sc, const Node *n) {
    HirDef *d;
    HirExpr *e;

    if (n->kind == NK_PATH) {
        ResolvedPath rp;

        if (resolve_path(s, sc, UINT32_MAX, n, &rp) != 0)
            return mk(s, HX_ERR, n);
        if (rp.def && rp.def->kind == DK_REQ_OP && rp.base && rp.base->kind == DK_TPARAM)
            return reqop_member(s, n, &rp);
        e = mk(s, rp.used > 1 ? HX_QUAL : HX_DEF, n);
        e->def = rp.def;
        e->via_alias = rp.via_alias;
        return e;
    }
    d = hyg_lookup_use(s, sc, n->name, hyg_of(s, n), UINT32_MAX);
    if (!d) {
        ResolvedPath rp;

        if (resolve_path(s, sc, UINT32_MAX, n, &rp) == 0) {
            if (rp.def && rp.def->kind == DK_REQ_OP && rp.base && rp.base->kind == DK_TPARAM)
                return reqop_member(s, n, &rp);
            e = mk(s, rp.used > 1 ? HX_QUAL : HX_DEF, n);
            e->def = rp.def;
            e->via_alias = rp.via_alias;
            return e;
        }
        return mk(s, HX_ERR, n);
    }
    e = mk(s, (d->kind == DK_LOCAL || d->kind == DK_PARAM) ? HX_LOCAL : HX_DEF, n);
    e->def = d;
    return e;
}

static HirExpr *build_lit(Sema *s, const Node *n) {
    HirExpr *e;
    size_t len = 0;

    switch (n->kind) {
    case NK_INT:
        e = mk(s, HX_INT, n);
        e->lit.u.i.mag = n->val;
        e->lit.u.i.overflow = (n->flags & NF_OVERFLOW) != 0;
        return e;
    case NK_FLOAT:
        e = mk(s, HX_FLOAT, n);
        e->lit.u.f.text = node_text(s->ast, n->name);
        return e;
    case NK_STRING:
        e = mk(s, HX_STR, n);
        e->lit.u.s.p = (const uint8_t *)intern_str(s->in, n->name, &len);
        e->lit.u.s.n = len;
        return e;
    case NK_CHAR:
        e = mk(s, HX_CHAR, n);
        e->lit.u.ch = (uint32_t)n->val;
        return e;
    case NK_DURATION:
        e = mk(s, HX_DURATION, n);
        e->lit.u.dur_ms = n->val;
        return e;
    case NK_BOOL:
        e = mk(s, HX_BOOL, n);
        e->lit.u.b = n->val != 0;
        return e;
    default:
        return mk(s, HX_NULL, n);
    }
}

static HirExpr *build_arms(Sema *s, HirScope *sc, uint32_t seq, const Node *n, HirExpr *e) {
    if (!n->list.n)
        return e;
    e->arms = arena_alloc(s->arena, n->list.n * sizeof *e->arms);
    e->narms = 0;
    for (uint32_t i = 0; i < n->list.n; i++) {
        const Node *arm = n->list.v[i];
        /* One scope per arm, and the pattern is built BEFORE the guard and body:
           its binders must already be in scope when those are resolved, and C
           does not sequence function arguments. */
        HirScope *as = scope_new(s, sc, 4);
        HirPat *pat = arm->a ? hir_pat_match(s, as, arm->a) : NULL;
        HirExpr *guard = arm->b ? hir_expr(s, as, seq, arm->b) : NULL;
        HirExpr *body = arm->c ? hir_expr(s, as, seq, arm->c) : NULL;
        HirArm *a = hir_arm_new(s, pat, guard, body, as, node_pos(arm));

        e->arms[e->narms++] = *a;
    }
    return e;
}

/* The parser's CAP_* values are not the HIR's HCAP_* values: CAP_MOVE is 1,
   which would read as HCAP_COPY. Translate explicitly. */
static int capture_mode(int cap) {
    switch (cap) {
    case CAP_REF:
        return HCAP_REF;
    case CAP_MUT:
        return HCAP_MUT;
    default:
        return HCAP_MOVE;
    }
}

/* A closure literal: its DK_PARAM defs and body live in a fresh function-like
   scope, the capture list resolves in the enclosing scope, and an expression
   body becomes a block whose tail it is (the typer only walks blocks). */
static HirExpr *build_closure(Sema *s, HirScope *sc, uint32_t seq, const Node *n) {
    HirExpr *e = mk(s, HX_CLOSURE, n);
    HirScope *cs = scope_new(s, sc, 2);
    uint32_t np = n->list.n;

    if (np) {
        e->params.v = arena_alloc(s->arena, np * sizeof *e->params.v);
        e->params.n = 0;
    }
    for (uint32_t i = 0; i < np; i++) {
        const Node *p = n->list.v[i];
        HirDef *pd = hdef_new(s, DK_PARAM, p->name, node_pos(p), sc->unit);

        pd->flags |= (p->flags & NF_VAR) ? DF_MUTABLE : 0;
        /* Q152: a parameter the quote writes itself is hygienic (it cannot
           capture or be captured by the caller's names); one that arrived
           through `($name)` keeps the caller's hygiene. */
        if (!(p->e && p->e->kind == NK_IDENT))
            hdef_hyg(s, pd, p);
        pd->as.local.ty = p->a ? hir_type(s, cs, p->a) : NULL;
        scope_declare(cs, pd);
        e->params.v[e->params.n++] = pd;
    }
    if (n->flags & NF_HAS_CAPTURES) {
        e->caps_written = true;
        e->ncaps = n->list2.n;
        if (e->ncaps)
            e->caps = arena_alloc(s->arena, e->ncaps * sizeof *e->caps);
        for (uint32_t i = 0; i < e->ncaps; i++) {
            const Node *c = n->list2.v[i];
            HirDef *var = hyg_lookup_use(s, sc, c->name, hyg_of(s, c), UINT32_MAX);

            e->caps[i] = *hir_capture_new(s, var, capture_mode(c->aux), node_pos(c));
        }
    }
    if (n->a)
        e->ret = hir_type(s, cs, n->a);
    if (n->b) {
        if (n->b->kind == NK_BLOCK) {
            e->block = hir_block(s, cs, n->b);
        } else {
            HirBlock *b = arena_alloc(s->arena, sizeof *b);

            b->scope = scope_new(s, cs, 3);
            b->pos = node_pos(n->b);
            b->tail = hir_expr(s, b->scope, seq, n->b);
            e->block = b;
        }
    }
    return e;
}

HirExpr *hir_expr(Sema *s, HirScope *sc, uint32_t seq, const Node *n) {
    HirExpr *e;

    if (!n)
        return NULL;
    switch (n->kind) {
    case NK_INT: case NK_FLOAT: case NK_STRING: case NK_CHAR:
    case NK_DURATION: case NK_BOOL: case NK_NULL:
        return build_lit(s, n);
    case NK_IDENT:
    case NK_PATH:
        return name_expr(s, sc, n);
    case NK_CALL: {
        HirExpr *callee;

        e = mk(s, HX_CALL, n);
        e->a = hir_expr(s, sc, seq, n->a);
        callee = e->a;
        if (s->hooks.expand && !ct_expand_ctfn_active() && !s->in_array_len && callee &&
            (callee->kind == HX_DEF || callee->kind == HX_QUAL) && callee->def &&
            callee->def->kind == DK_CTFN) {
            Expansion x;
            int xrc;

            memset(&x, 0, sizeof x);
            x.pos_kind = CT_POS_EXPR;
            x.speculative = s->ct_const_init;
            x.call = n;
            x.fn = callee->def;
            x.scope = sc;
            x.seq = seq;
            x.unit = sc->unit;
            xrc = s->hooks.expand(s, &x);
            if (xrc == 0 && x.out_expr)
                return x.out_expr;
            if (xrc != 2)
                return mk(s, HX_ERR, n);
            /* rc 2: a compile-time-only value in a const initialiser; keep
               the call so the CT evaluator can compute it. */
        }
        /* A `comptime fn` call receives its arguments as syntax and parses and
         * evaluates them itself; building them here would reject an argument
         * that is only read (meta.text_of's operand, for instance). */
        build_call_args(s, sc, seq, callee, &n->list, &e->list);
        return e;
    }
    case NK_BINARY:
        /* Plain `or` is parsed as BIN_LOR with NF_SUGAR; `||` has no flag.
           The sugar node keeps its own kind so check_or can tell them apart. */
        e = mk(s, (n->flags & NF_SUGAR) ? HX_OR : HX_BINARY, n);
        e->op = n->aux;
        e->a = hir_expr(s, sc, seq, n->a);
        e->b = hir_expr(s, sc, seq, n->b);
        return e;
    case NK_OR_ELSE: {
        /* The binder belongs to the handler block's scope, so declare it
           before the block body is resolved. The built pattern is kept for
           check_or_else in.ext until the node is rewritten to HX_MATCH. */
        HirScope *bs = scope_new(s, sc, 3);
        HirPat *binder = n->b ? hir_pat(s, bs, n->b) : NULL;
        HirExpr *blk = n->c ? mk(s, HX_BLOCK, n->c) : NULL;

        if (blk)
            blk->block = hir_block(s, bs, n->c);
        e = mk(s, HX_ORELSE, n);
        e->a = hir_expr(s, sc, seq, n->a);
        e->c = blk;
        e->ext = binder;
        return e;
    }
    case NK_UNARY:
        e = mk(s, HX_UNARY, n);
        e->op = n->aux;
        e->a = hir_expr(s, sc, seq, n->a);
        return e;
    case NK_CAST:
        e = mk(s, HX_CAST, n);
        e->a = hir_expr(s, sc, seq, n->a);
        e->tyarg = hir_type(s, sc, n->b);
        return e;
    case NK_DOT: {
        HirExpr *base = hir_expr(s, sc, seq, n->a);

        e = mk(s, HX_MEMBER, n);
        e->name = n->name;
        e->a = base;
        /* A field reached through the base is a place projection, not a
           qualified name: keeping it an HX_MEMBER keeps the base, so the
           assignment checker can name the binding a write goes through
           instead of the field declaration. */
        if (base && (base->kind == HX_DEF || base->kind == HX_QUAL) && base->def) {
            ResolvedPath rp;

            if (resolve_member(s, base->def, n->name, node_pos(n), &rp) == 0 &&
                rp.def && rp.def->kind != DK_FIELD) {
                e->kind = HX_QUAL;
                e->def = rp.def;
                e->via_alias = rp.via_alias;
            }
        } else if (base && (base->kind == HX_LOCAL || base->kind == HX_DEF) && base->def) {
            HirTy *ty = base->def->as.local.ty;
            HirDef *m = res_assoc(s, ty, n->name);

            if (m && m->kind != DK_FIELD) {
                e->kind = HX_QUAL;
                e->def = m;
            }
            /* A miss is NOT reported here: the same node is a field access
               (check_field reports E200) or a method call (method.c reports
               E200 naming the method), and only the checker knows which. */
        }
        return e;
    }
    case NK_TUPLE_FIELD:
        e = mk(s, HX_MEMBER, n);
        e->op = (uint32_t)n->val;
        e->a = hir_expr(s, sc, seq, n->a);
        return e;
    case NK_INDEX:
        e = mk(s, HX_INDEX, n);
        e->a = hir_expr(s, sc, seq, n->a);
        e->b = hir_expr(s, sc, seq, n->b);
        return e;
    case NK_RANGE:
        /* A for-in range keeps its HX_OTHER identity (typeck resolves it in
           sugar_for.c), but its bounds are built here so the checker can type
           them; a range node otherwise has no operands in HIR. */
        e = mk(s, HX_OTHER, n);
        e->other = NK_RANGE;
        e->a = n->a ? hir_expr(s, sc, seq, n->a) : NULL;
        e->b = n->b ? hir_expr(s, sc, seq, n->b) : NULL;
        return e;
    case NK_RANGE_INDEX:
        e = mk(s, HX_SLICEOP, n);
        e->a = hir_expr(s, sc, seq, n->a);
        e->b = n->b ? hir_expr(s, sc, seq, n->b) : NULL;
        e->c = n->c ? hir_expr(s, sc, seq, n->c) : NULL;
        return e;
    case NK_ARRAY_LIT:
        e = mk(s, HX_ARRAY, n);
        build_list(s, sc, seq, &n->list, &e->list);
        return e;
    case NK_TUPLE:
        e = mk(s, HX_TUPLE, n);
        build_list(s, sc, seq, &n->list, &e->list);
        return e;
    case NK_STRUCT_LIT: {
        HirExpr *base_expr = n->b ? hir_expr(s, sc, seq, n->b) : NULL;

        e = mk(s, HX_STRUCTLIT, n);
        e->a = hir_expr(s, sc, seq, n->a);
        if (n->val)
            e->flags2 |= (uint32_t)F2_STRUCT_DEFAULTS;
        if (n->list.n) {
            e->list.v = arena_alloc(s->arena, n->list.n * sizeof *e->list.v);
            e->list.n = n->list.n;
            e->fnames = arena_alloc(s->arena, n->list.n * sizeof *e->fnames);
            for (uint32_t i = 0; i < n->list.n; i++) {
                e->fnames[i] = n->list.v[i]->name;
                e->list.v[i] = hir_expr(s, sc, seq, n->list.v[i]->a);
            }
        }
        if (base_expr) {
            /* Functional update reads the base once for all omitted fields:
               bind it to a fresh local in a wrapper block, then let field
               checking turn each omitted field into a member access on it. */
            HirScope *bs = scope_new(s, sc, 4);
            Sym nm = intern(s->in, "$struct_base", 12);
            HirDef *tmp = hdef_new(s, DK_LOCAL, nm, node_pos(n), sc->unit);
            HirPat *pat;
            HirStmt *let;
            HirBlock *blk;
            HirExpr *rd, *wrap;

            tmp->flags |= DF_GENERATED;
            if (n)
                hdef_hyg(s, tmp, n);
            scope_declare(bs, tmp);
            rd = hexpr_new(s, HX_LOCAL, node_pos(n));
            rd->def = tmp;
            rd->ast = n;
            rd->hyg = hyg_of(s, n);
            pat = arena_alloc(s->arena, sizeof *pat);
            memset(pat, 0, sizeof *pat);
            pat->kind = HP_BIND;
            pat->pos = node_pos(n);
            pat->ast = n;
            pat->def = tmp;
            pat->hyg = hyg_of(s, n);
            let = arena_alloc(s->arena, sizeof *let);
            memset(let, 0, sizeof *let);
            let->kind = HS_LET;
            let->pos = node_pos(n);
            let->ast = n;
            let->pat = pat;
            let->def = tmp;
            let->init = base_expr;
            let->hyg = hyg_of(s, n);
            blk = arena_alloc(s->arena, sizeof *blk);
            memset(blk, 0, sizeof *blk);
            blk->scope = bs;
            blk->pos = node_pos(n);
            blk->stmts.n = 1;
            blk->stmts.v = arena_alloc(s->arena, sizeof *blk->stmts.v);
            blk->stmts.v[0] = let;
            wrap = hexpr_new(s, HX_BLOCK, node_pos(n));
            wrap->block = blk;
            wrap->ast = n;
            wrap->hyg = hyg_of(s, n);
            e->b = rd;
            blk->tail = e;
            return wrap;
        }
        return e;
    }
    case NK_IF:
        e = mk(s, HX_IF, n);
        e->a = hir_expr(s, sc, seq, n->a);
        e->b = n->b ? hir_expr(s, sc, seq, n->b) : NULL;
        e->c = n->c ? hir_expr(s, sc, seq, n->c) : NULL;
        return e;
    case NK_MATCH: {
        HirExpr *scrut = hir_expr(s, sc, seq, n->a);
        HirScope *arm_scope = scope_new(s, sc, 4);

        e = mk(s, HX_MATCH, n);
        e->a = scrut;
        e->list.v = arena_alloc(s->arena, 1);
        e->list.n = 0;
        return build_arms(s, arm_scope, seq, n, e);
    }
    case NK_BLOCK:
        e = mk(s, HX_BLOCK, n);
        e->block = hir_block(s, sc, n);
        return e;
    case NK_UNSAFE: {
        /* An `unsafe {... }` in expression or block-tail position is a block
           that happens to be trusted: the safety context belongs to the
           tokens, not to the HIR shape (Q58). Its statements live in slot b,
           where the statement form reads them too; this node has no `.list`,
           so handing it to hir_block produced an empty block and the
           expansion silently lost its body.

           The context has to survive into the HIR: check_block_expr reads
           F2_UNSAFE_BLOCK to set tc->in_unsafe while it walks the block.
           Without it the block was typed with the context clear and every
           unsafe operation written inside it was rejected (ST-borrowck). */
        HirExpr *u = n->b == NULL ? mk(s, HX_BLOCK, n)
                                  : hir_expr(s, sc, seq, n->b);

        if (u)
            u->flags2 |= (uint32_t)F2_UNSAFE_BLOCK;
        return u;
    }
    case NK_SIZEOF:
    case NK_ALIGNOF:
        e = mk(s, n->kind == NK_SIZEOF ? HX_SIZEOF : HX_ALIGNOF, n);
        e->tyarg = hir_type(s, sc, n->a);
        return e;
    case NK_CLOSURE:
        return build_closure(s, sc, seq, n);
    case NK_WHEN: {
        const Node *b = ct_when_branch(s, sc->unit, sc, seq, n);

        if (b && b->kind == NK_BLOCK)
            return hir_expr(s, sc, seq, b->a ? b->a : b);
        return mk(s, HX_ERR, n);
    }
    case NK_TRY: {
        /* `e?` -- the operand is n->a; typing and error propagation are typeck,
           but the node must keep its identity so `?` inside a defer body can
           be rejected with E300 instead of "unregistered AST form". */
        HirExpr *e2 = mk(s, HX_TRY, n);

        e2->a = hir_expr(s, sc, seq, n->a);
        return e2;
    }
    case NK_SCOPE: {
        HirExpr *eo = mk(s, HX_OTHER, n);
        eo->other = (uint32_t)NK_SCOPE;
        eo->a = n->a ? hir_expr(s, sc, seq, n->a) : NULL;
        eo->block = n->b ? hir_block(s, sc, n->b) : NULL;
        return eo;
    }
    case NK_START:
    case NK_SPAWN: {
        HirExpr *eo = mk(s, HX_OTHER, n);
        eo->other = (uint32_t)n->kind;
        eo->a = n->a ? hir_expr(s, sc, seq, n->a) : NULL;
        return eo;
    }
    case NK_SELECT: {
        HirExpr *eo = mk(s, HX_OTHER, n);
        eo->other = (uint32_t)NK_SELECT;
        if (n->list.n) {
            eo->arms = (HirArm *)arena_alloc(s->arena, n->list.n * sizeof *eo->arms);
            eo->narms = n->list.n;
            for (uint32_t i = 0; i < n->list.n; i++) {
                const Node *an = n->list.v[i];
                HirScope *asc = scope_new(s, sc, 4);
                eo->arms[i].pat = (an && an->a) ? hir_pat(s, asc, an->a) : NULL;
                eo->arms[i].guard = (an && an->b) ? hir_expr(s, sc, seq, an->b) : NULL;
                eo->arms[i].body = (an && an->c) ? hir_expr(s, asc, seq, an->c) : NULL;
                eo->arms[i].scope = asc;
                eo->arms[i].pos = an ? node_pos(an) : node_pos(n);
            }
        }
        return eo;
    }
    case NK_DYN_LIST: {
        HirExpr *eo = mk(s, HX_OTHER, n);
        eo->other = (uint32_t)NK_DYN_LIST;
        build_list(s, sc, seq, &n->list, &eo->list);
        return eo;
    }
    case NK_DYN_MAP: {
        HirExpr *eo = mk(s, HX_OTHER, n);
        eo->other = (uint32_t)NK_DYN_MAP;
        if (n->list.n) {
            eo->list.v = (HirExpr **)arena_alloc(s->arena, (size_t)n->list.n * 2u * sizeof *eo->list.v);
            eo->list.n = n->list.n * 2u;
            for (uint32_t i = 0; i < n->list.n; i++) {
                const Node *en = n->list.v[i];
                eo->list.v[2u * i]     = (en && en->a) ? hir_expr(s, sc, seq, en->a) : NULL;
                eo->list.v[2u * i + 1] = (en && en->b) ? hir_expr(s, sc, seq, en->b) : NULL;
            }
        }
        return eo;
    }
    case NK_QUOTE:
    case NK_TOKTREE:
        return mk(s, HX_QUOTE, n);
    default: {
        /* .other is the AST kind the registries are keyed by (typer.h's
           tc_other_find). Without this line every unlowered form reported
           "AST form 0", because.other stayed zero -- which made a real gap
           look like a missing registration. */
        HirExpr *eo = mk(s, HX_OTHER, n);

        eo->other = (uint32_t)n->kind;
        return eo;
    }
    }
}
