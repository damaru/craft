#include "expand_call.h"

#include <string.h>

#include "ct_int.h"
#include "multi_item.h"
#include "rest.h"
#include "sema/resolve.h"
#include "sema/sema.h"

/* e20: the one entry that turns a `fn @` call's result into HIR for the
   position that asked.  The interpreter returns a CtVal; a token result is
   parsed in the position's category (or the category the `fn @` declared on
   its result), a `decl` result of an item call becomes a list of items, a
   rest parameter is a compile-time slice, and every other value goes through
   ct_materialise.  E605 is the category mismatch, E604 the unbound splice;
   both are raised by quote.c/splice.c. */

static bool g_in_ctfn;

void ct_expand_ctfn(bool on) {
    g_in_ctfn = on;
}

bool ct_expand_ctfn_active(void) {
    return g_in_ctfn;
}

static int cat_class(int c) {
    switch (c) {
    case PC_EXPR: return 1;
    case PC_TYPE: return 2;
    case PC_ITEM: case PC_ITEMS: return 3;
    case PC_STMT: case PC_STMTS: case PC_BLOCK: return 4;
    case PC_PATTERN: return 5;
    case PC_IDENT: return 6;
    default: return 0;
    }
}

static bool cat_fits(int have, int want) {
    if (!have || !want)
        return true;
    if (have == PC_IDENT)
        return true;                       /* an identifier fits every category */
    if (have == PC_BLOCK && want == PC_EXPR)
        return true;                       /* a block literal is an expression */
    if (want == PC_ITEM && (have == PC_ITEM || have == PC_ITEMS))
        return true;
    if (want == PC_ITEMS && (have == PC_ITEM || have == PC_ITEMS))
        return true;
    return cat_class(have) == cat_class(want);
}

static int want_cat(int pos) {
    switch ((CtPos)pos) {
    case CT_POS_EXPR: return PC_EXPR;
    case CT_POS_TYPE: return PC_TYPE;
    case CT_POS_STMT: return PC_STMT;
    case CT_POS_ITEM: return PC_ITEMS;
    }
    return 0;
}

static Pos at_of(const Expansion *x) {
    return x->call ? node_pos(x->call) : (Pos){ 0, 0 };
}

static const char *fn_name(Sema *s, HirDef *fn) {
    return fn && fn->name ? intern_str(s->in, fn->name, NULL) : "?";
}

/* The result category the `fn @` declared, if its result type is a token
   refinement (`-> expr`, `-> stmt`, ...).  The AST keeps the written type;
   the built HirTy of a plain NK_PATH does not. */
static int declared_cat(Sema *s, HirDef *fn) {
    int c;

    if (!fn || !fn->ast || fn->ast->kind != NK_FN || !fn->ast->b)
        return 0;
    c = ct_rest_cat_ast(s, fn->ast->b);
    return c > 0 ? c : 0;
}

static int param_cat(Sema *s, HirDef *p) {
    if (!p || p->kind != DK_PARAM || !p->ast || !p->ast->a)
        return CT_REST_NONE;
    return ct_rest_cat_ast(s, p->ast->a);
}

static const Node *arg_node(const Node *a) {
    return a && a->kind == NK_TYPE_ARG ? a->a : a;
}

static CtVal *tok_arg(CtCtx *cx, const Node *n, int cat) {
    CtVal *v = ctv_new(cx, CV_TOKEN);

    v->as.tok.node = n;
    v->as.tok.cat = cat;
    v->as.tok.hyg = 0;
    v->as.tok.pos = n ? node_pos(n) : (Pos){ 0, 0 };
    return v;
}

static void arity(Sema *s, Expansion *x, uint32_t got, uint32_t want, bool rest, Pos at) {
    sema_diag(s, SEV_ERROR, 601, at, 0,
              "compile-time function '%s' expects %s%u argument%s, got %u",
              fn_name(s, x->fn), rest ? "at least " : "", want, want == 1 ? "" : "s", got);
}

/* One token per syntax argument.  The call site already parsed the argument,
   so its AST node is the token body; a refinement (`expr`, `stmt`, ...) only
   decides the category the splice machinery will check. */
static int bind_args(Sema *s, CtCtx *cx, Expansion *x, const Node *call,
                     const CtVal ***out, uint32_t *nout) {
    HirDefs *ps = &x->fn->as.fn.params;
    const CtVal **argv;
    uint32_t nargs = call->list.n, i = 0, ai = 0;
    bool rest = ps->n && ct_rest_is(ps->v[ps->n - 1]);
    uint32_t fixed = rest ? ps->n - 1 : ps->n;

    if (rest ? nargs < fixed : nargs != fixed) {
        arity(s, x, nargs, fixed, rest, at_of(x));
        return 1;
    }
    argv = arena_alloc(s->arena, (nargs ? nargs : 1) * sizeof *argv);
    for (i = 0; i < fixed; i++, ai++) {
        HirDef *p = ps->v[i];
        const Node *an = arg_node(call->list.v[ai]);
        int cat = param_cat(s, p);

        if (p->kind == DK_TPARAM) {
            CtVal *v = ctv_new(cx, CV_TYPE);

            v->as.ty = an ? hir_type(s, x->scope, an) : NULL;
            argv[i] = v;
        } else if (cat != CT_REST_NONE) {
            argv[i] = tok_arg(cx, an, cat == CT_REST_TOKEN ? PC_EXPR : cat);
        } else {
            const CtVal *v = NULL;
            HirExpr *he = an ? hir_expr(s, x->scope, x->seq, an) : NULL;

            if (!he || he->kind == HX_ERR || ct_eval_expr_ct(cx, he, &v))
                return 1;
            argv[i] = v;
        }
    }
    if (rest) {
        HirDef *p = ps->v[ps->n - 1];
        int cat = ct_rest_cat(s, p);
        uint32_t nrem = nargs - fixed;
        CtVal *slice = ctv_new(cx, CV_SLICE);
        CtVal *elems = arena_alloc(s->arena, (nrem ? nrem : 1) * sizeof *elems);

        for (uint32_t k = 0; k < nrem; k++, ai++) {
            const Node *an = arg_node(call->list.v[ai]);

            elems[k] = *tok_arg(cx, an, cat == CT_REST_TOKEN ? PC_ARGS : cat);
        }
        slice->as.arr.v = elems;
        slice->as.arr.n = nrem;
        argv[fixed] = slice;
    }
    *out = argv;
    *nout = ps->n;
    return 0;
}

/* Evaluate the body and keep the bindings (parameters and locals/consts) for
   the splice scan.  ct_call_body releases its frame before returning, which
   is right for a nested call but would lose `$const` splices. */
static int run_ctfn(Sema *s, CtCtx *cx, HirDef *fn, const CtVal *const *args, uint32_t n,
                    Pos call, const CtVal **out, CtSpliceBind **binds, size_t *nbinds) {
    uint32_t mark = ct_bind_mark(cx);
    HirDef *saved_fn = cx->fn;
    bool saved_ret = cx->returned;
    const CtVal *saved_val = cx->ret;
    int rc = 0;

    *out = NULL;
    if (ct_frame_push(cx, fn, call))
        return 1;
    cx->returned = false;
    cx->ret = NULL;
    for (uint32_t i = 0; i < fn->as.fn.params.n && i < n; i++)
        ct_bind(cx, fn->as.fn.params.v[i], args[i]);
    if (fn->as.fn.body)
        rc = ct_eval_block_ct(cx, fn->as.fn.body);
    if (rc == 0) {
        if (cx->returned)
            *out = cx->ret;
        else if (fn->as.fn.body && fn->as.fn.body->tail) {
            if (ct_eval_expr_ct(cx, fn->as.fn.body->tail, out))
                rc = 1;
        }
    }
    if (rc == 0 && binds) {
        size_t cap = cx->nbinds - mark, m = 0;
        CtSpliceBind *b = arena_alloc(s->arena, (cap ? cap : 1) * sizeof *b);

        for (uint32_t i = mark; i < cx->nbinds; i++) {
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
            b[j].val = cx->binds[i].val;
        }
        *binds = b;
        *nbinds = m;
    }
    cx->returned = saved_ret;
    cx->ret = saved_val;
    cx->fn = saved_fn;
    ct_frame_pop(cx);
    ct_bind_release(cx, mark);
    return rc;
}

static bool is_token_tree(const Node *n) {
    return n && (n->kind == NK_QUOTE || n->kind == NK_TOKTREE);
}

static const Node *instantiate(Sema *s, Expansion *x, const Node *quote, int pcat,
                               const CtSpliceBind *binds, size_t nbinds, Pos at) {
    const Node *tmpl = ct_quote_template(s, NULL, quote, pcat, at);
    const Node *out;
    unsigned nerr = diags_count(s->diags, SEV_ERROR);
    CtSpliceEnv env;

    if (!tmpl)
        return NULL;
    env.org = ast_origin_new(s->ast, quote->span, x->call ? x->call->span : quote->span, 0,
                             x->fn ? x->fn->name : 0);
    env.call = at;
    env.cat = (ParseCat)pcat;
    env.in_quote = true;
    out = ct_splice_instantiate(s, tmpl, binds, nbinds, &env);
    if (!out && diags_count(s->diags, SEV_ERROR) == nerr)
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' did not produce %s syntax",
                  fn_name(s, x->fn), ct_parse_cat_name(pcat));
    return out;
}

static int build_expr(Sema *s, Expansion *x, const Node *n, Pos at) {
    HirExpr *e = n ? hir_expr(s, x->scope, x->seq, n) : NULL;

    if (!e) {
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' produced no expression", fn_name(s, x->fn));
        return 1;
    }
    x->out_expr = e;
    return 0;
}

static int build_type(Sema *s, Expansion *x, const Node *n, Pos at) {
    HirTy *t = n ? hir_type(s, x->scope, n) : NULL;

    if (!t) {
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' produced no type", fn_name(s, x->fn));
        return 1;
    }
    x->out_ty = t;
    return 0;
}

static int build_stmts(Sema *s, Expansion *x, const Node *n, Pos at) {
    if (!n) {
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' produced no statement", fn_name(s, x->fn));
        return 1;
    }
    if (n->kind == NK_BLOCK) {
        HirBlock *b = hir_block(s, x->scope, n);

        if (!b)
            return 1;
        x->out_stmts = b->stmts;
        return 0;
    }
    if (n->kind == NK_SEQ) {
        uint32_t nst = n->list.n;

        x->out_stmts.v = arena_alloc(s->arena, (nst ? nst : 1) * sizeof *x->out_stmts.v);
        x->out_stmts.n = 0;
        for (uint32_t i = 0; i < nst; i++) {
            HirStmt *st = hir_stmt(s, x->scope, n->list.v[i]);

            if (st)
                x->out_stmts.v[x->out_stmts.n++] = st;
        }
        return 0;
    }
    x->out_stmts.v = arena_alloc(s->arena, sizeof *x->out_stmts.v);
    x->out_stmts.n = 0;
    {
        HirStmt *st = hir_stmt(s, x->scope, n);

        if (!st) {
            sema_diag(s, SEV_ERROR, 605, at, 0,
                      "compile-time function '%s' did not produce a statement",
                      fn_name(s, x->fn));
            return 1;
        }
        x->out_stmts.v[x->out_stmts.n++] = st;
    }
    return 0;
}

static int build_items(Sema *s, Expansion *x, const Node *n, Pos at) {
    CtMulti m;

    memset(&m, 0, sizeof m);
    if (ct_multi_begin(s, x->unit ? x->unit : (x->scope ? x->scope->unit : NULL),
                       x->scope, 0, x->fn, at, &m))
        return 1;
    if (ct_multi_add(s, &m, n))
        return 1;
    x->out_items = m.items;
    return 0;
}

static int build_token_result(Sema *s, Expansion *x, const CtVal *v, int want, int qcat,
                              const CtSpliceBind *binds, size_t nbinds, Pos at) {
    const Node *n = v->as.tok.node;
    int have = v->as.tok.cat;
    int pcat;

    if (have <= 0 && qcat > 0)
        have = qcat;
    if (have <= 0)
        pcat = want;
    else {
        if (!cat_fits(have, want)) {
            sema_diag(s, SEV_ERROR, 605, at, 0,
                      "compile-time function '%s' returns %s but the call is in %s position",
                      fn_name(s, x->fn), ct_parse_cat_name(have), ct_parse_cat_name(want));
            return 1;
        }
        pcat = have;
    }
    if (is_token_tree(n)) {
        n = instantiate(s, x, n, pcat, binds, nbinds, at);
        if (!n)
            return 1;
    } else if (!n) {
        unsigned nerr = diags_count(s->diags, SEV_ERROR);

        n = ct_quote_parse_toks(s, v->as.tok.toks.v, v->as.tok.toks.n, pcat, at, -1);
        if (!n)
            return diags_count(s->diags, SEV_ERROR) != nerr;
    }
    switch ((CtPos)x->pos_kind) {
    case CT_POS_EXPR: return build_expr(s, x, n, at);
    case CT_POS_TYPE: return build_type(s, x, n, at);
    case CT_POS_STMT: return build_stmts(s, x, n, at);
    case CT_POS_ITEM: return build_items(s, x, n, at);
    }
    return 1;
}

int ct_expand_call(Sema *s, Expansion *x) {
    CtCtx *cx;
    const CtVal **argv = NULL;
    const CtVal *v = NULL;
    CtSpliceBind *binds = NULL;
    size_t nbinds = 0;
    int rc = 1;
    int want;
    int qcat;
    Pos at;
    uint32_t nargs = 0;

    if (!s || !x || !x->fn || x->fn->kind != DK_CTFN || !x->call)
        return 1;
    if (g_in_ctfn)
        return 1;
    at = at_of(x);
    want = want_cat(x->pos_kind);
    qcat = declared_cat(s, x->fn);
    cx = ct_ctx_new(s, x->unit, x->scope, x->seq);
    if (bind_args(s, cx, x, x->call, &argv, &nargs) ||
        run_ctfn(s, cx, x->fn, argv, nargs, at, &v, &binds, &nbinds))
        return 1;
    if (v && v->k == CV_TOKEN) {
        rc = build_token_result(s, x, v, want, qcat, binds, nbinds, at);
    } else if (v && v->k == CV_TYPE) {
        if (want != PC_TYPE) {
            sema_diag(s, SEV_ERROR, 605, at, 0,
                      "compile-time function '%s' returns a type but the call is in %s position",
                      fn_name(s, x->fn), ct_parse_cat_name(want));
        } else {
            x->out_ty = (HirTy *)v->as.ty;
            rc = 0;
        }
    } else if (want == PC_EXPR && v) {
        int mat = ct_materialise(s, v, x->scope, x);

        if (mat == 0) {
            rc = 0;
        } else {
            sema_diag(s, SEV_ERROR, 605, at, 0,
                      "compile-time function '%s' returns a %s value, which is not an expression",
                      fn_name(s, x->fn), ctv_kind_name(v->k));
        }
    } else if (!v) {
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' produced no result", fn_name(s, x->fn));
    } else {
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' returns a %s value in %s position",
                  fn_name(s, x->fn), ctv_kind_name(v->k), ct_parse_cat_name(want));
    }
    return rc;
}
