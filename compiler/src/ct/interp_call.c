#include "ct_int.h"

#include <string.h>
#include <stdio.h>

#include "rest.h"
#include "token_int.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/lexer.h"

/* interp_expr.c: the value of EXPR read with WANT as the type the position
 * expects, so a literal takes that primitive type. */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);

int ct_call_body(CtCtx *cx, HirDef *fn, const CtVal *const *args, uint32_t n, Pos call,
                 const CtVal **out) {
    uint32_t mark = ct_bind_mark(cx);
    HirDef *saved_fn = cx->fn;
    bool saved_ret = cx->returned;
    int rc = 0;

    if (!fn) {
        *out = NULL;
        return 0;
    }
    if (ct_frame_push(cx, fn, call, NULL))
        return 1;
    /* The body being interpreted is FN's: `meta.type_of` types its argument
     * with the enclosing function set (tc->fn), and a `return` inside it is
     * read with FN's declared result type. Without this assignment cx->fn
     * stayed NULL for every call. */
    cx->fn = fn;
    cx->returned = false;
    cx->ret = NULL;
    for (uint32_t i = 0; i < fn->as.fn.params.n && i < n; i++)
        ct_bind(cx, fn->as.fn.params.v[i], args[i]);
    if (fn->as.fn.body)
        rc = ct_eval_block_ct(cx, fn->as.fn.body);
    if (rc == 0) {
        const CtVal *tail = NULL;

        if (cx->returned)
            tail = cx->ret;
        else if (fn->as.fn.body && fn->as.fn.body->tail) {
            /* The tail is the body's value: its position expects the declared
             * result type, so the literals in it take that type, and it is
             * evaluated in the body's own frame -- ct_eval_block_ct restored
             * cx->block, so the names the statement list declared were not
             * visible to it. */
            HirScope *saved_block = cx->block;

            if (fn->as.fn.body->scope)
                cx->block = fn->as.fn.body->scope;
            if (ct_eval_expr_want(cx, fn->as.fn.body->tail, fn->as.fn.ret, &tail))
                rc = 1;
            cx->block = saved_block;
        }
        /* A `comptime fn` whose result type is a refinement (`-> decl`, `-> stmt`,
         * `-> expr`,...) yields a token of that category -- the rule the
         * expansion driver applies (ct_declared_cat). Stamping it here too lets
         * a `comptime fn` inspect a helper's result (meta.category), which the
         * driver path cannot: it parses the token immediately. */
        if (tail && tail->k == CV_TOKEN && tail->as.tok.cat <= 0) {
            int rcat = ct_declared_cat(cx->sema, fn);

            if (rcat > 0) {
                CtVal *c = ctv_copy(cx, tail);

                c->as.tok.cat = rcat;
                tail = c;
            }
        }
        *out = tail;
    }
    cx->returned = saved_ret;
    cx->fn = saved_fn;
    ct_frame_pop(cx);
    ct_bind_release(cx, mark);
    return rc;
}

/* e22: the argument boundary of a compile-time call. A `token` (or token
 * refinement) parameter receives the syntax of its argument, a `T: type`
 * parameter receives the argument's HirTy, and every other parameter receives
 * the evaluated value. The expansion driver (expand_call.c) uses the same
 * reading of the call site, so `ct_arg_hirty` and `ct_syntax_tok` are shared. */

static bool type_def(const HirDef *d) {
    if (!d)
        return false;
    switch (d->kind) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE:
        return true;
    default:
        return false;
    }
}

static HirTy *name_ty(Sema *s, const Node *ast, HirDef *d) {
    HirTy *t = arena_alloc(s->arena, sizeof *t);

    memset(t, 0, sizeof *t);
    t->kind = HT_NAME;
    t->pos = ast ? node_pos(ast) : (Pos){ 0, 0 };
    t->def = d;
    t->ast = ast;
    return t;
}

typedef struct { FileId file; uint32_t lo, hi; } Extent;

static void extent_cb(const Node *c, const char *slot, void *ud) {
    Extent *e = ud;

    (void)slot;
    if (!c || c->span.file != e->file || c->span.hi < c->span.lo)
        return;
    if (c->span.lo < e->lo)
        e->lo = c->span.lo;
    if (c->span.hi > e->hi)
        e->hi = c->span.hi;
    ast_children(c, extent_cb, ud);
}

/* Lex the source text a node covers. A node's own span is not always its
 * extent (`7 + 8` as NK_BINARY spans only the operator and right side), so
 * widen it over the subtree's children. Tokens are arena-owned by the Ast.
 *
 * Two properties this must keep:
 *
 * 1. The span is COPIED before srcmap_add. Adding a file may realloc the
 *    SrcMap's entry array, so a pointer taken from srcmap_text must not be
 *    passed as the text argument. The text block happens to live
 *    in its own allocation today, but that is srcmap.c's business, not a
 *    contract this function may rely on.
 * 2. The fragment is position-PADDED with the original line and column, and
 *    registered under the original path, so a diagnostic raised while the
 *    re-lexed syntax is typed cites `file.craft:LINE:COL` where the user wrote
 *    it, not a synthetic `<ct-arg>:1:1`. sci_write_ct.c does the same thing
 *    for `comptime fn` bodies serialised into a `.crafti`.
 *
 * Shared with the sequence-splice machinery (splice_seq.c), which re-lexes a
 * spliced value that kept no token run; a diagnostic raised on such a token
 * must land where the syntax was written. */
TokSlice ct_lex_span(Sema *s, const Node *n) {
    size_t len = 0, span;
    const char *txt;
    const char *path;
    char *frag;
    LineCol lc;
    Extent e;
    FileId f;
    unsigned nerr = 0;
    TokVec tv;

    if (!s || !n || !n->span.file || n->span.hi < n->span.lo)
        return (TokSlice){ NULL, 0 };
    e = (Extent){ n->span.file, n->span.lo, n->span.hi };
    ast_children(n, extent_cb, &e);
    txt = srcmap_text(s->map, e.file, &len);
    if (!txt || e.hi > len || e.lo > e.hi)
        return (TokSlice){ NULL, 0 };
    /* Parenthesized subexpressions keep the inner node's span (for diagnostics),
       so a binary expression whose left operand was grouped can start after its
       unmatched `(` and include the `)`. Balance the leading parens before
       re-lexing the span so quote splices receive a valid expression fragment. */
    {
        size_t i;
        long bal = 0, minbal = 0;
        bool instr = false;
        char q = 0;
        size_t p;

        for (i = e.lo; i < e.hi; i++) {
            const char c = txt[i];

            if (instr) {
                if (c == '\\' && i + 1 < e.hi) { i++; continue; }
                if (c == q) instr = false;
            } else if (c == '"' || c == '\'') {
                instr = true;
                q = c;
            } else if (c == '(') {
                bal++;
            } else if (c == ')') {
                bal--;
                if (bal < minbal) minbal = bal;
            }
        }
        p = e.lo;
        while (minbal < 0 && p > 0) {
            size_t q2 = p;

            while (q2 > 0 && (txt[q2 - 1] == ' ' || txt[q2 - 1] == '\t' ||
                              txt[q2 - 1] == '\n' || txt[q2 - 1] == '\r'))
                q2--;
            if (q2 > 0 && txt[q2 - 1] == '(') {
                p = q2 - 1;
                minbal++;
            } else {
                break;
            }
        }
        if (minbal == 0)
            e.lo = p;
    }
    span = e.hi - e.lo;
    lc = srcmap_linecol(s->map, (Pos){ e.file, e.lo });
    frag = arena_alloc(ast_arena(s->ast), (lc.line > 0 ? lc.line : 1) + lc.col + span);
    for (uint32_t i = 1; i < lc.line; i++)
        frag[i - 1] = '\n';
    for (uint32_t i = 1; i < lc.col; i++)
        frag[(lc.line > 0 ? lc.line : 1) - 1 + i - 1] = ' ';
    memcpy(frag + (lc.line > 0 ? lc.line : 1) - 1 + lc.col - 1, txt + e.lo, span);
    path = srcmap_path(s->map, e.file);
    f = srcmap_add(s->map, path ? path : "<ct-arg>", frag,
                   (lc.line > 0 ? lc.line : 1) - 1 + lc.col - 1 + span);
    tv = lex_file(s->ast, f, &nerr);
    if (nerr || !tv.n)
        return (TokSlice){ NULL, 0 };
    return (TokSlice){ tv.v, tv.n };
}

/* The scope a piece of syntax written in the interpreted `comptime fn` body resolves
 * in: the innermost body block, which holds the body's DK_PARAMs and locals.
 * Outside a body (the expansion driver reading the call site) it is the
 * caller scope the expansion builds in, as before. */
HirScope *ct_syntax_scope(CtCtx *cx) {
    if (!cx)
        return NULL;
    return cx->block ? cx->block : cx->scope;
}

/* The definition site a token value carries: the block it was captured in (a
 * quote's body block, or an argument written in the interpreted body, both
 * stamped by ct_syntax_tok). A token with no definition site came from the
 * caller -- a `token` parameter bound at the call site -- so it resolves in the
 * caller scope the expansion builds in, and `s->ct_defsite` is the floor for a
 * call made while an expansion result is being built. */
HirScope *ct_arg_scope(Sema *s, CtCtx *cx, const CtVal *v) {
    if (v && v->k == CV_TOKEN && v->as.tok.scope)
        return v->as.tok.scope;
    if (cx && cx->scope)
        return cx->scope;
    return s ? s->ct_defsite : NULL;
}

CtVal *ct_syntax_tok(CtCtx *cx, const Node *n, int cat, uint32_t hyg, Pos pos) {
    CtVal *v = ctv_new(cx, CV_TOKEN);

    v->as.tok.node = n;
    v->as.tok.cat = cat;
    v->as.tok.hyg = hyg;
    v->as.tok.pos = pos;
    /* Syntax captured while a `comptime fn` body is interpreted was written in that
       body: record its block as the token's definition site, so an intrinsic
       that later builds the syntax (type_of, static_assert, try_eval) resolves
       the body's names there and not in the caller scope (Q152). The driver
       binds the call site's arguments outside any body (cx->block is NULL),
       so a caller's syntax keeps no definition site of its own. */
    v->as.tok.scope = cx->block;
    if (n) {
        if (n->kind == NK_QUOTE && n->a && n->a->kind == NK_TOKTREE)
            v->as.tok.toks = n->a->toks;
        else if (n->kind == NK_TOKTREE)
            v->as.tok.toks = n->toks;
        else
            v->as.tok.toks = ct_lex_span(cx->sema, n);
    }
    return v;
}

static bool is_type_node(const Node *n) {
    if (!n)
        return false;
    switch (n->kind) {
    case NK_PATH: case NK_TY_APP: case NK_TY_ARRAY:
    case NK_TY_SLICE: case NK_TY_TUPLE: case NK_TY_FN: case NK_TY_RESULT:
    case NK_TY_TYPEOF: case NK_TY_HOLE: case NK_GPARAM: case NK_DYN_BOUND:
        return true;
    default:
        return false;
    }
}

/* The HirTy an argument denotes. T:type arguments reach the interpreter as a
 * bare name or an expression-shaped type (`Pair(i32, str(static))` was parsed
 * as a call), so a non-type node is re-parsed from its source text in the type
 * category. This is the "received as syntax and resolved on demand" rule of
 * spec/lib/meta.md §5. */
HirTy *ct_arg_hirty(Sema *s, HirScope *sc, const Node *arg) {
    const Node *n = arg && arg->kind == NK_TYPE_ARG ? arg->a : arg;
    TokSlice ts;
    const Node *tn;

    if (!s || !n)
        return NULL;
    if (is_type_node(n))
        return hir_type(s, sc, n);
    if (n->kind == NK_IDENT) {
        HirDef *d = scope_lookup(sc, n->name, 0, UINT32_MAX);

        if (d && type_def(d))
            return name_ty(s, n, d);
    }
    ts = ct_lex_span(s, n);
    if (!ts.v)
        return NULL;
    tn = ct_quote_parse_toks(s, ts.v, ts.n, PC_TYPE, node_pos(n), -1);
    if (!tn)
        return NULL;
    return hir_type(s, sc, tn);
}

/* Parse an argument's syntax in CAT (E605 naming ELEM on a mismatch). Used
 * by rest binding so every element is checked against the declared category. */
const Node *ct_arg_node_in(Sema *s, const Node *arg, int cat, int elem) {
    const Node *n = arg && arg->kind == NK_TYPE_ARG ? arg->a : arg;
    TokSlice ts;

    if (!s || !n)
        return NULL;
    ts = ct_lex_span(s, n);
    if (!ts.v) {
        ct_quote_error(s, node_pos(n), cat, elem);
        return NULL;
    }
    return ct_quote_parse_toks(s, ts.v, ts.n, cat, node_pos(n), elem);
}

static int param_cat(Sema *s, const HirDef *p) {
    return ct_param_cat(s, p);
}

static int wrong_arg(CtCtx *cx, Pos at, const char *want) {
    ct_trap(cx, 308, at, "compile-time argument is not %s", want);
    return 1;
}

/* A `T: type` argument that is a type-valued EXPRESSION (`type_of(x)`,
 * `underlying_of(E)`, a user `comptime fn` returning a type) denotes the type value
 * it evaluates to, not the syntax of its own name: `type_name(type_of(x))`
 * must bind type_of's result. Building the call without expanding it keeps
 * the argument's own category (a `comptime fn` result in expression position is a
 * value here, not a macro splice), and the interpreter already evaluates a
 * `comptime fn`/intrinsic call to its CV_TYPE. A call to anything that is not a
 * compile-time function, or a syntax that is not a call at all, is left to
 * ct_arg_hirty. */
int ct_type_arg_value(CtCtx *cx, HirScope *sc, const Node *arg, const CtVal **out) {
    const Node *n = arg && arg->kind == NK_TYPE_ARG ? arg->a : arg;
    HirExpr *callee, *he;
    const CtVal *v = NULL;

    *out = NULL;
    if (!cx || !n || n->kind != NK_CALL || !n->a)
        return 0;
    /* The callee alone, so an argument that is not a compile-time call falls
       through without evaluating (or diagnosing) anything. */
    callee = hir_expr(cx->sema, sc, cx->seq, n->a);
    if (!callee || callee->kind == HX_ERR || !callee->def ||
        callee->def->kind != DK_CTFN)
        return 0;
    he = ct_hir_expr_unexpanded(cx->sema, sc, cx->seq, n);
    if (!he || he->kind == HX_ERR)
        return 0;
    if (ct_eval_expr_ct(cx, he, &v))
        return 1;
    if (v && v->k == CV_TYPE && v->as.ty)
        *out = v;
    return 0;
}

static int type_arg(CtCtx *cx, HirExpr *e, Pos call, const CtVal **out) {
    const CtVal *v = NULL;
    HirTy *t;

    if (!e) {
        *out = NULL;
        return 0;
    }
    if (e->kind == HX_TYPE) {
        CtVal *r;

        if (!e->tyarg)
            return wrong_arg(cx, call, "a type");
        r = ctv_new(cx, CV_TYPE);
        r->as.ty = e->tyarg;
        *out = r;
        return 0;
    }
    /* `type_name(type_of(x))`: the argument is a compile-time call whose
       result is a type; bind the type it holds, not the call's own syntax. */
    if (e->kind == HX_CALL) {
        const CtVal *tv = NULL;

        if (ct_type_arg_value(cx, ct_syntax_scope(cx), e->ast, &tv))
            return 1;
        if (tv) {
            *out = tv;
            return 0;
        }
    }
    if (e->kind == HX_LOCAL || e->kind == HX_DEF || e->kind == HX_QUAL) {
        if (e->def && (v = ct_lookup(cx, e->def)) != NULL && v->k == CV_TYPE) {
            *out = v;
            return 0;
        }
        if (e->def && e->def->kind == DK_TPARAM) {
            /* A type parameter of the calling `comptime fn`: pass its value
               (rules.md §B.1). */
            if (ct_eval_expr_ct(cx, e, &v))
                return 1;
            if (v && v->k == CV_TYPE) {
                *out = v;
                return 0;
            }
            return wrong_arg(cx, call, "a type");
        }
        if (e->def && type_def(e->def)) {
            CtVal *r;

            /* Receiving a type argument is using the type: demand its item
               type now. For an array length whose own item is still being
               elaborated this is the demand cycle of spec/language.md §2.2
               (E606); elsewhere it checks the item first, as Q118 requires. */
            if (demand(cx->sema, e->def, NEED_TYPE, e->pos) != 0)
                return 1;
            r = ctv_new(cx, CV_TYPE);
            r->as.ty = name_ty(cx->sema, e->ast, e->def);
            *out = r;
            return 0;
        }
    }
    t = ct_arg_hirty(cx->sema, ct_syntax_scope(cx), e->ast);
    if (!t)
        return wrong_arg(cx, call, "a type");
    {
        CtVal *r = ctv_new(cx, CV_TYPE);

        r->as.ty = t;
        *out = r;
    }
    return 0;
}

/* A `token` parameter: a value of token type (a parameter, local, const,
 * children(t)[i], a helper's result, a quote) denotes the node it holds; any
 * other expression is captured as the syntax it is written as. */
static int tok_arg(CtCtx *cx, HirExpr *e, int cat, Pos call, const CtVal **out) {
    const CtVal *v = NULL;

    if (!e) {
        *out = ct_syntax_tok(cx, NULL, cat, 0, call);
        return 0;
    }
    switch (e->kind) {
    case HX_QUOTE:
    case HX_LOCAL:
    case HX_INDEX:
    case HX_MEMBER:
    case HX_CALL:
        if (ct_eval_expr_ct(cx, e, &v))
            return 1;
        if (v && v->k == CV_TOKEN) {
            *out = v;
            return 0;
        }
        return wrong_arg(cx, call, "a token");
    case HX_DEF:
    case HX_QUAL:
        if (e->def && (e->def->kind == DK_CONST || e->def->kind == DK_VAR)) {
            if (ct_eval_expr_ct(cx, e, &v))
                return 1;
            if (v && v->k == CV_TOKEN) {
                *out = v;
                return 0;
            }
            return wrong_arg(cx, call, "a token");
        }
        break;                       /* a type or function name is syntax */
    default:
        break;
    }
    *out = ct_syntax_tok(cx, e->ast, cat, e->hyg, e->pos);
    return 0;
}

/* The caller's syntax, exactly as written -- except that a name already bound
 * to a token value denotes that token (Q48: syntax is unevaluated only when it
 * is written out). Nothing is *evaluated* here: `try_eval` must evaluate its
 * argument inside its catch, and `type_of` must type it rather than run it. */
static int raw_arg(CtCtx *cx, HirExpr *e, int cat, const CtVal **out) {
    const CtVal *v;

    if (e && (e->kind == HX_LOCAL || e->kind == HX_DEF || e->kind == HX_QUAL) &&
        e->def && (v = ct_lookup(cx, e->def)) != NULL && v->k == CV_TOKEN) {
        *out = v;
        return 0;
    }
    *out = ct_syntax_tok(cx, e ? e->ast : NULL, cat, e ? e->hyg : 0,
                         e ? e->pos : (Pos){ 0, 0 });
    return 0;
}

static int eval_arg(CtCtx *cx, HirExpr *e, const CtVal **out) {
    const CtVal *v = NULL;

    if (!e) {
        *out = NULL;
        return 0;
    }
    if (ct_eval_expr_ct(cx, e, &v))
        return 1;
    *out = v;
    return 0;
}

/* INTRINSIC call args are the values the intrinsic body expects, except the
 * parameters a std/meta signature declares as syntax. A `token` parameter is
 * syntax by its written type; across an interface the written type is not
 * visible, so ct_intrinsic_syntax_arg names the remaining ones (`text_of`'s
 * argument, `type_of`'s `expr`, `try_eval`'s `expr`,...). Everything else is
 * evaluated: `concat`'s parts are values, not syntax. */
static int syntax_arg(CtCtx *, HirExpr *, int, Pos, const CtVal **);

static int make_arg(CtCtx *cx, HirDef *fn, uint32_t idx, HirDef *p, HirExpr *e,
                    Pos call, bool intrinsic, const CtVal **out) {
    int cat;

    if (p && p->kind == DK_TPARAM)
        return type_arg(cx, e, call, out);
    if (intrinsic && fn && fn->name) {
        const char *fnm = intern_str(cx->sema->in, fn->name, NULL);

        if (ct_intrinsic_value_arg(fnm, idx, ct_rest_is(p)))
            return eval_arg(cx, e, out);
    }
    cat = param_cat(cx->sema, p);
    /* A user `comptime fn`'s `token` parameter takes the build-time rule
       (syntax_arg); an intrinsic's keeps the strict tok_arg rule, because its
       declaration says the parameter *is* a token value. */
    if (cat == CT_REST_TOKEN && intrinsic)
        return tok_arg(cx, e, ct_arg_cat(e ? e->ast : NULL), call, out);
    /* A rest parameter's elements are values even when the intrinsic reads
       syntax elsewhere (`concat(parts:...expr)` concatenates str values). */
    if (intrinsic && fn && fn->name && !ct_rest_is(p)) {
        const char *nm = intern_str(cx->sema->in, fn->name, NULL);

        if (ct_intrinsic_raw_arg(nm, idx))
            return raw_arg(cx, e, cat > 0 ? cat : ct_arg_cat(e ? e->ast : NULL), out);
        if (ct_intrinsic_syntax_arg(fn, nm, idx, false))
            return tok_arg(cx, e, cat > 0 ? cat : ct_arg_cat(e ? e->ast : NULL), call, out);
    }
    if (cat != CT_REST_NONE && !intrinsic)
        return syntax_arg(cx, e, cat, call, out);
    return eval_arg(cx, e, out);
}

/* A user `comptime fn`'s `token` argument, which is the same rule the build-time
 * boundary applies (expand_call.c's token_arg_value, rules.md §B.1): an
 * argument that already has type token -- a quote, or a name bound to a token
 * value -- is passed as that value, and anything else is the argument's own
 * syntax. A name bound to a compile-time value of *another* type is syntax
 * here, not a diagnosis: `comptime fn f(t: token)` called as `f(n)` with
 * `const n: i32` receives the identifier `n`, exactly what `f` receives when
 * the same call is expanded at build time. The intrinsic boundary keeps the
 * stricter tok_arg rule -- `meta.category(N)` with an i32 `N` is E308
 * (meta/err_cat_not_a_token.craft) -- because those parameters are declared
 * `token` precisely to demand a token value.
 *
 * CT-C1 rest: rest_elem handed the HirExpr to tok_arg, which evaluated a
 * non-token binding and reported E308 where its fixed sibling (bind_args)
 * passed the identifier; make_arg did the same for a fixed parameter in
 * interpreted code, so both user-function paths now go through this. */
static int syntax_arg(CtCtx *cx, HirExpr *e, int cat, Pos call, const CtVal **out) {
    const CtVal *v = NULL;

    if (e) {
        switch (e->kind) {
        case HX_QUOTE:
            *out = ct_syntax_tok(cx, e->ast, 0, 0, e->pos);
            return 0;
        case HX_LOCAL:
        case HX_INDEX:
        case HX_MEMBER:
        case HX_CALL:
            if (ct_eval_expr_ct(cx, e, &v))
                return 1;
            if (v && v->k == CV_TOKEN) {
                *out = v;
                return 0;
            }
            break;
        case HX_DEF:
        case HX_QUAL:
            if (e->def && (e->def->kind == DK_CONST || e->def->kind == DK_VAR)) {
                if (ct_eval_expr_ct(cx, e, &v))
                    return 1;
                if (v && v->k == CV_TOKEN) {
                    *out = v;
                    return 0;
                }
            }
            break;
        default:
            break;
        }
    }
    *out = ct_syntax_tok(cx, e ? e->ast : NULL, cat, e ? e->hyg : 0,
                         e ? e->pos : call);
    return 0;
}

/* One rest element of a user `comptime fn`: parsed in the declared category, so a
 * mismatch is E605 naming the argument (spec/language.md §3.1). */
static int rest_elem(CtCtx *cx, int cat, HirExpr *e, uint32_t idx, const CtVal **out) {
    const Node *nd;

    if (cat == CT_REST_TOKEN)
        return syntax_arg(cx, e, ct_arg_cat(e ? e->ast : NULL),
                          e ? e->pos : (Pos){ 0, 0 }, out);
    nd = ct_arg_node_in(cx->sema, e ? e->ast : NULL, cat, (int)idx);
    if (!nd)
        return 1;
    *out = ct_syntax_tok(cx, nd, cat, e->hyg, e->pos);
    return 0;
}

static int rest_slice(CtCtx *cx, HirDef *p, HirExpr *const *exprs, uint32_t n, Pos call,
                      const CtVal **out) {
    int cat = ct_rest_cat(cx->sema, p);
    CtVal *slice = ctv_new(cx, CV_SLICE);
    CtVal *elems = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *elems);
    uint32_t i;

    if (cat == CT_REST_NONE) {
        ct_trap(cx, 601, call, "rest parameter has no compile-time category");
        return 1;
    }
    for (i = 0; i < n; i++) {
        const CtVal *el = NULL;

        if (rest_elem(cx, cat, exprs[i], i, &el))
            return 1;
        elems[i] = *el;
    }
    slice->as.arr.v = elems;
    slice->as.arr.n = n;
    *out = slice;
    return 0;
}

static bool callable(const HirDef *d) {
    return d && (d->kind == DK_CTFN || d->kind == DK_FN || d->kind == DK_METHOD ||
                 d->kind == DK_FOREIGN_FN);
}

int ct_call_args(CtCtx *cx, HirDef *fn, HirExpr *const *exprs, uint32_t n, Pos call,
                 const CtVal ***out, uint32_t *outn) {
    const HirDefs *ps;
    bool intrinsic, rest;
    const CtVal **argv;
    uint32_t fixed, i;

    if (!callable(fn)) {
        *outn = 0;
        *out = NULL;
        return 0;
    }
    ps = &fn->as.fn.params;
    intrinsic = fn->kind == DK_CTFN && !fn->as.fn.body;
    rest = ps->n && ct_rest_is(ps->v[ps->n - 1]);
    if (intrinsic) {
        argv = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *argv);
        for (i = 0; i < n; i++) {
            HirDef *p = NULL;

            if (ps->n) {
                uint32_t pi = i < ps->n ? i : ps->n - 1;

                if (rest && i >= ps->n - 1)
                    pi = ps->n - 1;
                p = ps->v[pi];
            }
            if (make_arg(cx, fn, i, p, exprs[i], call, true, &argv[i]))
                return 1;
        }
        *out = argv;
        *outn = n;
        return 0;
    }
    fixed = rest ? ps->n - 1 : ps->n;
    if (rest ? n < fixed : n != fixed) {
        sema_diag(cx->sema, SEV_ERROR, 601, call, 0,
                  "compile-time function expects %s%u argument%s, got %u",
                  rest ? "at least " : "", fixed, fixed == 1 ? "" : "s", n);
        return 1;
    }
    argv = arena_alloc(cx->sema->arena, (ps->n ? ps->n : 1) * sizeof *argv);
    for (i = 0; i < fixed; i++)
        if (make_arg(cx, fn, i, ps->v[i], exprs[i], call, false, &argv[i]))
            return 1;
    if (rest && rest_slice(cx, ps->v[fixed], exprs + fixed, n - fixed, call, &argv[fixed]))
        return 1;
    *out = argv;
    *outn = ps->n;
    return 0;
}

int ct_method_call(CtCtx *cx, HirDef *fn, const CtVal *self,
                   HirExpr *const *exprs, uint32_t n, Pos call, const CtVal **out) {
    const HirDefs *ps;
    const CtIntrinsic *in;
    char key[160];
    const char *mname, *tname;
    bool has_self;
    uint32_t start, i;
    const CtVal **argv;
    CtCall c;
    CtVal *r;

    if (!cx || !fn || fn->kind != DK_CTFN || fn->as.fn.body)
        return 2;
    if (!(fn->ast && fn->ast->kind == NK_FN && fn->ast->a &&
          fn->ast->a->kind == NK_TYPE_HEAD && fn->ast->a->name))
        return 2;
    mname = fn->name ? intern_str(cx->sema->in, fn->name, NULL) : "?";
    tname = intern_str(cx->sema->in, fn->ast->a->name, NULL);
    snprintf(key, sizeof key, "%s.%s", tname, mname);
    in = ct_intrinsic_for(fn->unit, key);
    if (!in)
        return 2;
    ps = &fn->as.fn.params;
    has_self = ps->n > 0 && ps->v[0] && ps->v[0]->name &&
               strcmp(intern_str(cx->sema->in, ps->v[0]->name, NULL), "self") == 0;
    start = (has_self && self) ? 1 : 0;
    if (start + n != ps->n) {
        sema_diag(cx->sema, SEV_ERROR, 601, call, 0,
                  "compile-time function '%s' expects %u argument%s, got %u",
                  mname, ps->n - start, ps->n - start == 1 ? "" : "s", n);
        return 1;
    }
    argv = arena_alloc(cx->sema->arena, (ps->n ? ps->n : 1) * sizeof *argv);
    if (self)
        argv[0] = self;
    for (i = 0; i < n; i++)
        if (make_arg(cx, fn, start + i, ps->v[start + i], exprs[i], call, true,
                     &argv[start + i]))
            return 1;
    c.in = in;
    c.args = argv;
    c.nargs = ps->n;
    c.pos = call;
    c.def = fn;
    c.node = NULL;
    r = ctv_new(cx, CV_VOID);
    if (in->fn(cx, &c, r))
        return 1;
    *out = r;
    return 0;
}
