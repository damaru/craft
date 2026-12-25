#include "expand_call.h"

#include <string.h>

#include "ct_int.h"
#include "multi_item.h"
#include "rest.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "token_int.h"

/* e20: the one entry that turns a `comptime fn` call's result into HIR for the
   position that asked. The interpreter returns a CtVal; a token result is
   parsed in the position's category (or the category the `comptime fn` declared on
   its result), a `decl` result of an item call becomes a list of items, a
   rest parameter is a compile-time slice, and every other value goes through
   ct_materialise. E605 is the category mismatch, E604 the unbound splice;
   both are raised by quote.c/splice.c. */

static bool g_in_ctfn;

/* CM-H1: a `comptime fn` whose quote expands to a call to itself -- directly or
 * through a mutual pair -- recurses through the *caller's* hir_expr, and each
 * level used to build a fresh CtCtx with a fresh fuel budget, so nothing
 * bounded it but the C stack. The spec's bound is the fuel budget of
 * language.md §3.2 ("compile-time code runs under a fuel budget. When the
 * budget is used up, compilation stops with a diagnostic naming the
 * function", E600), applied here to the whole expansion *tree*: a nested
 * expansion inherits the steps its enclosing expansions already spent, and
 * the tree is also bounded by the interpreter's own call-depth limit (256,
 * ct_ctx_new). Both diagnostics are E600, the code the interpreter already
 * uses for fuel and depth, and both name the macro. */
#define CT_EXPAND_MAX_DEPTH 256u

static uint32_t g_expand_depth;   /* nesting of ct_expand_call */
static uint64_t g_expand_steps;   /* steps charged to the current tree */
static uint64_t g_expand_total;   /* the same, summed over finished trees */
/* The nodes one outer expansion emitted, including duplicated splice trees
 * (E617). The fuel budget already charges one step per node, so by default
 * this is a wider cap (4x the fuel budget); --ct-nodes sets an explicit one,
 * which is how a build bounds output size directly. */
static uint64_t g_expand_nodes;

static uint64_t node_budget(Sema *s) {
    uint64_t fuel = s->opts.fuel ? s->opts.fuel : 1000000;

    return s->opts.ct_nodes ? s->opts.ct_nodes : fuel * 4;
}

/* The expansion tree's steps so far, for `--stats`. Most compile-time
 * work happens HERE, not in ct_eval_const: a `const` whose initialiser is a
 * `comptime fn` call is folded at build time, so the driver's later evaluation of
 * that const sees a value and spends nothing. Reporting only ct_consts'
 * counter made `--stats` say "1 compile-time step" for a 1000-iteration
 * macro loop. Read-only: it changes no budget, only the number printed.
 * Declared in ct_consts.c rather than ct.h/ct_int.h on purpose -- the header
 * is frozen for this batch and a new public name is not wanted there. */
uint64_t ct_expand_steps_total(void) {
    return g_expand_total + g_expand_steps;
}

void ct_expand_ctfn(bool on) {
    g_in_ctfn = on;
}

bool ct_expand_ctfn_active(void) {
    return g_in_ctfn;
}

/* The category rules of the whole compile-time layer. They are exported
 * through ct_int.h so that std/meta's `category`/`fits` intrinsics (meta_cat.c)
 * apply exactly the rules expansion applies: one implementation, no drift.
 * ct_cat_class groups the categories values may be exchanged within;
 * ct_cat_fits adds the four asymmetries (ident, block, the two item lists). */
int ct_cat_class(int c) {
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

bool ct_cat_fits(int have, int want) {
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
    return ct_cat_class(have) == ct_cat_class(want);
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

static const Node *arg_node(const Node *a);
static CtVal *tok_arg(CtCtx *cx, const Node *n, int cat);

/* The token tree an expansion returns is work, and the interpreter's steps do
 * not see it. splice.c, splice_seq.c and the item expansion of multi_item.c
 * copy, re-parse and hygiene-stamp one node per token, so a `comptime fn` that
 * writes `$x` twice doubles the tree it was given for a constant number of
 * interpreter steps:
 *
 *     comptime fn twice(x: expr) -> expr { return quote { $x + $x }; }
 *     twice(twice(twice(... 1...)))
 *
 * charges nothing per level before this, and the work grows as 2^depth: 14
 * levels take 2.2 s and 18 take 8 minutes, from a source four bytes longer,
 * under the default budget of 10^6 steps. That is the CT-H1 hole again in a
 * different place -- not recursion unbounded in depth (p4a's 256-level limit
 * handles that) but work unbounded in the size of one expansion.
 *
 * So an expansion is charged one step per node of the token tree it produced,
 * the same rate `err_fuel_agg` uses for the elements of a long array literal
 *, and against the tree's budget (g_expand_steps) so nested
 * expansions stay on one budget. The diagnostic keeps ct_step's wording so a
 * test that looks for "fuel exhausted... (budget N)" sees the same shape. */
static uint64_t count_nodes(const Node *n) {
    const Node *kids[5];
    uint64_t k = 1;

    if (!n)
        return 0;
    kids[0] = n->a; kids[1] = n->b; kids[2] = n->c; kids[3] = n->d; kids[4] = n->e;
    for (int i = 0; i < 5; i++)
        k += count_nodes(kids[i]);
    for (uint32_t i = 0; i < n->list.n; i++)
        k += count_nodes(n->list.v[i]);
    for (uint32_t i = 0; i < n->list2.n; i++)
        k += count_nodes(n->list2.v[i]);
    for (uint32_t i = 0; i < n->pragmas.n; i++)
        k += count_nodes(n->pragmas.v[i]);
    return k;
}

static int charge_expansion(Sema *s, HirDef *fn, Pos at, uint64_t n) {
    uint64_t budget = s->opts.fuel ? s->opts.fuel : 1000000;
    uint64_t nbud = node_budget(s);

    if (n == 0)
        n = 1;
    if (g_expand_nodes > nbud)
        return 0;                          /* already trapped: one diagnostic */
    if (g_expand_nodes + n > nbud) {
        g_expand_nodes += n;
        sema_diag(s, SEV_ERROR, 617, at, 0,
                  "expansion of '%s' emitted more than %llu syntax nodes (--ct-nodes)",
                  fn_name(s, fn), (unsigned long long)nbud);
        return 1;
    }
    g_expand_nodes += n;
    if (g_expand_steps > budget)
        return 0;                          /* already trapped: one diagnostic */
    g_expand_steps += n;
    if (g_expand_steps > budget) {
        sema_diag(s, SEV_ERROR, 600, at, 0,
                  "compile-time fuel exhausted after %llu steps (budget %llu) in the "
                  "expansion of '%s'",
                  (unsigned long long)g_expand_steps, (unsigned long long)budget,
                  fn_name(s, fn));
        return 1;
    }
    return 0;
}

int ct_expand_charge_nodes(Sema *s, uint64_t n, Sym macro, Pos at) {
    uint64_t nbud;
    const char *name;

    if (!s || n == 0)
        return 0;
    nbud = node_budget(s);
    if (g_expand_nodes > nbud)
        return 0;                          /* already trapped: one diagnostic */
    if (g_expand_nodes + n > nbud) {
        g_expand_nodes += n;
        name = macro ? intern_str(s->in, macro, NULL) : "?";
        sema_diag(s, SEV_ERROR, 617, at, 0,
                  "expansion of '%s' emitted more than %llu syntax nodes (--ct-nodes)",
                  name, (unsigned long long)nbud);
        return 1;
    }
    g_expand_nodes += n;
    return 0;
}

/* An intrinsic is a bodiless `comptime fn` of a compiler-provided unit whose name
 * the compiler registered. Expansion of such a call must run the registered
 * function rather than a (missing) body. The registry key is derived from
 * the callee unit's real path (ct_intrinsic_for), so a std unit reached
 * through `-I <std-dir>` dispatches exactly like the same unit reached as
 * `std/<file>`. */
static Sym callee_last(const Node *n) {
    if (!n)
        return 0;
    if (n->kind == NK_IDENT || n->kind == NK_DOT)
        return n->name;
    if (n->kind == NK_PATH && n->list.n)
        return n->list.v[n->list.n - 1]->name;
    return 0;
}

bool ct_intrinsic_is(const Sema *s, const HirDef *fn) {
    const char *nm;

    if (!s || !fn || fn->kind != DK_CTFN || !fn->name || fn->as.fn.body)
        return false;
    /* An imported stub's own HirUnit is a fresh one; the provided flag lives
     * on the Module. */
    if (fn->unit && fn->unit->mod && !fn->unit->mod->provided)
        return false;
    nm = intern_str(s->in, fn->name, NULL);
    return ct_intrinsic_for(fn->unit, nm) != NULL;
}

/* The callee of a call written `name(...)` or `mod.name(...)` when it names a
 * registered intrinsic. Only callees whose final identifier is registered are
 * resolved, so an ordinary call leaves resolution to its normal path. */
HirDef *ct_intrinsic_callee(Sema *s, HirScope *sc, const Node *callee) {
    Sym nm;
    const char *t;
    HirExpr *e;

    if (!s || !sc || !callee)
        return NULL;
    nm = callee_last(callee);
    if (!nm)
        return NULL;
    t = intern_str(s->in, nm, NULL);
    if (!ct_intrinsic_any(t))
        return NULL;
    e = hir_expr(s, sc, UINT32_MAX, callee);
    if (!e || (e->kind != HX_DEF && e->kind != HX_QUAL) || !e->def)
        return NULL;
    return ct_intrinsic_is(s, e->def) ? e->def : NULL;
}

HirDef *ct_ctfn_callee(Sema *s, HirScope *sc, const Node *callee) {
    HirDef *d = ct_intrinsic_callee(s, sc, callee);
    HirExpr *e;

    if (d || !s || !sc || !callee)
        return d;
    /* Not a registered intrinsic; an ordinary `comptime fn` returning a quote still
       expands in statement or item position. An unresolved callee diagnoses
       here, and sema_diag's one-per-(code, pos, text) rule keeps the caller's
       own build from reporting the same name a second time. */
    e = hir_expr(s, sc, UINT32_MAX, callee);
    if (e && (e->kind == HX_DEF || e->kind == HX_QUAL) && e->def &&
        e->def->kind == DK_CTFN)
        return e->def;
    return NULL;
}

/* The result category the `comptime fn` declared, if its result type is a token
   refinement (`-> expr`, `-> stmt`,...). The AST keeps the written type;
   the built HirTy of a plain NK_PATH does not. */
int ct_declared_cat(Sema *s, HirDef *fn) {
    int c;

    if (!fn || !fn->ast || fn->ast->kind != NK_FN || !fn->ast->b)
        return 0;
    c = ct_rest_cat_ast(s, fn->ast->b);
    return c > 0 ? c : 0;
}

static int param_cat(Sema *s, HirDef *p) {
    return ct_param_cat(s, p);
}

static const Node *arg_node(const Node *a) {
    return a && a->kind == NK_TYPE_ARG ? a->a : a;
}

static CtVal *tok_arg(CtCtx *cx, const Node *n, int cat) {
    return ct_syntax_tok(cx, n, cat, 0, n ? node_pos(n) : (Pos){ 0, 0 });
}

/* The value of an argument that is itself token syntax, or NULL when the
 * argument is syntax to capture as written. A `token` parameter receives its
 * argument unevaluated (spec/language.md §3.5), with one exception decided in
 * spec/rules.md §B.1 (2026-12-04): an argument that already has type `token`
 * -- a `quote`, or a name bound to a token value -- is passed as its value,
 * not as the syntax of the name that denotes it. Without this, `decl` of
 * `reemit(SRC)` holds the identifier `SRC`, whose `meta.children` is empty by
 * spec/lib/meta.md §5.8, and no splice can see the syntax `SRC` holds.
 *
 * The name is resolved with scope_lookup and never with a diagnostic: an
 * argument such as `decls(answer)` names something the expansion is about to
 * declare, which must stay unresolved syntax here. */
static bool fn_yields_syntax(Sema *s, HirDef *fn) {
    int c;

    if (!fn || !fn->ast || fn->ast->kind != NK_FN || !fn->ast->b)
        return true;                       /* unknown (imported): try the value */
    c = ct_rest_cat_ast(s, fn->ast->b);
    return c != CT_REST_NONE;              /* token or one of its refinements */
}

/* 1 when evaluating the argument failed with a diagnostic already reported. */
static int token_arg_value(Sema *s, CtCtx *cx, const Expansion *x, const Node *an,
                           const CtVal **out) {
    const CtVal *v = NULL;
    HirDef *d;

    *out = NULL;
    if (!an)
        return 0;
    if (an->kind == NK_QUOTE) {
        /* A quote is a token value with no category of its own: the position
         * it lands in decides (splice.c, Option B). */
        *out = ct_syntax_tok(cx, an, 0, 0, node_pos(an));
        return 0;
    }
    /* A call whose result is a token value -- meta.parse(...), meta.ident(...),
       a helper `comptime fn` returning a token or refinement -- is passed by
       its value, the same rule the interpreter applies (interp_call.c tok_arg
       evaluates HX_CALL). Without this, `meta.eval(meta.parse("2*21",...))`
       at item or const level handed eval the syntax of the parse call instead
       of the token it returns. Built unexpanded so the call reaches the
       interpreter's intrinsic/body dispatch, not the expansion driver. */
    if (an->kind == NK_CALL && an->a) {
        HirExpr *he = ct_hir_expr_unexpanded(s, x->scope, x->seq, an);

        if (he && he->kind == HX_CALL && he->a &&
            (he->a->kind == HX_DEF || he->a->kind == HX_QUAL) && he->a->def &&
            he->a->def->kind == DK_CTFN && fn_yields_syntax(s, he->a->def)) {
            if (ct_eval_expr_ct(cx, he, &v))
                return 1;
            if (v && v->k == CV_TOKEN)
                *out = v;
        }
        return 0;
    }
    if (an->kind != NK_IDENT || !x->scope)
        return 0;
    d = scope_lookup(x->scope, an->name, 0, UINT32_MAX);
    if (!d || (d->kind != DK_CONST && d->kind != DK_VAR))
        return 0;
    v = ct_lookup(cx, d);
    if (!v && d->kind == DK_CONST && ct_eval_const(s, d, &v))
        return 0;
    if (v && v->k == CV_TOKEN)
        *out = v;
    return 0;
}

static void arity(Sema *s, Expansion *x, uint32_t got, uint32_t want, bool rest, Pos at) {
    sema_diag(s, SEV_ERROR, 601, at, 0,
              "compile-time function '%s' expects %s%u argument%s, got %u",
              fn_name(s, x->fn), rest ? "at least " : "", want, want == 1 ? "" : "s", got);
}

/* True for a declaration in the compiler-provided std/meta unit. */
static bool std_meta_callee(const HirDef *callee) {
    const Module *m;
    const char *real, *rel, *tail = "/std/meta.craft";
    size_t tl = strlen(tail);

    if (!callee || !callee->unit || !(m = callee->unit->mod))
        return false;
    real = m->real ? m->real : "";
    rel = m->rel ? m->rel : "";
    if (strlen(real) >= tl && strcmp(real + strlen(real) - tl, tail) == 0)
        return true;
    if (strcmp(rel, "std/meta.craft") == 0)
        return true;
    return strlen(rel) >= tl && strcmp(rel + strlen(rel) - tl, tail) == 0;
}

/* A provided unit's parameters arrive through the interface with neither the
 * written type nor a resolved HirTy, so `param_cat` cannot see that a
 * parameter is `token`/`expr`. The registry carries no argument metadata, so
 * the small table below names the intrinsics whose parameters are syntax.
 * It is deliberately explicit: a name not listed is treated as a value. */
bool ct_intrinsic_syntax_arg(const HirDef *callee, const char *fn, uint32_t i,
                             bool rest) {
    static const struct { const char *fn; uint32_t idx; bool meta_only; } all_syntax[] = {
        { "token_kind", 0, false }, { "children", 0, false },
        { "ident_text", 0, false }, { "literal_text", 0, false },
        { "text_of", 0, false }, { "concat", 0, false },
        { "static_assert", 0, false }, { "assert", 0, false },
        /* std/meta categories: arg 0 is the token, arg 1 of `fits` is a value
         * (a Cat), so only the token position is syntax. */
        { "category", 0, false }, { "fits", 0, false },
        /* std/meta.offset_of(T, field): arg 1 is an `ident` refinement. */
        { "offset_of", 1, false },
        /* Q199 and the recoverable-failure entry point: both read the argument's
         * syntax -- `type_of` types it, `try_eval` evaluates it, `item_of`
         * resolves the item path -- so none may be handed an evaluated value. */
        { "type_of", 0, false }, { "try_eval", 0, false },
        { "item_of", 0, true },
        /* std/meta Tokens and the block helper; scoped to std/meta so a future
         * intrinsic named `push` or `block` elsewhere is not affected. */
        { "block", 0, true }, { "push", 1, true },
    };

    for (size_t k = 0; k < sizeof all_syntax / sizeof all_syntax[0]; k++)
        if (strcmp(all_syntax[k].fn, fn) == 0 &&
            (!all_syntax[k].meta_only || std_meta_callee(callee)))
            return i == all_syntax[k].idx && !rest;
    return false;
}

/* A refinement parameter whose argument the intrinsic evaluates as a value
 * (spec/lib/meta.md §5.7: to_text/to_hex/from_bytes/embed evaluate with eval;
 * concat evaluates each part). The declaration still names `expr`; the
 * boundary here is what the registered intrinsic's C code expects. */
bool ct_intrinsic_value_arg(const char *fn, uint32_t i, bool rest) {
    (void)i;
    if (!fn)
        return false;
    if (strcmp(fn, "concat") == 0)
        return true;
    if (rest)
        return false;
    return strcmp(fn, "to_text") == 0 || strcmp(fn, "to_hex") == 0 ||
           strcmp(fn, "from_bytes") == 0 || strcmp(fn, "embed") == 0 ||
           strcmp(fn, "embed_str") == 0;
}

bool ct_arg_is_syntax(Sema *s, const HirDef *fn, uint32_t i) {
    const HirDefs *ps;
    const HirDef *p;
    const char *nm;
    bool rest;
    uint32_t pi;

    if (!s || !fn || fn->kind != DK_CTFN)
        return false;
    ps = &fn->as.fn.params;
    rest = ps->n && ct_rest_is(ps->v[ps->n - 1]);
    pi = i < ps->n ? i : (rest && ps->n ? ps->n - 1 : ps->n);
    if (pi >= ps->n)
        return false;
    p = ps->v[pi];
    if (!p || p->kind != DK_PARAM)
        return false;
    nm = fn->name ? intern_str(s->in, fn->name, NULL) : NULL;
    if (ct_intrinsic_value_arg(nm, pi, rest))
        return false;
    if (!fn->as.fn.body)
        return ct_intrinsic_syntax_arg(fn, nm, pi, rest);
    return ct_param_cat(s, p) != CT_REST_NONE;
}

/* Arguments that must arrive as the syntax the caller wrote, without even the
 * token-value probe of token_arg_value: `type_of` types the expression and
 * `try_eval` evaluates it, so an argument evaluated at the boundary would
 * defeat both -- and for `try_eval` it would let a trap escape the catch it is
 * supposed to be inside. */
bool ct_intrinsic_raw_arg(const char *fn, uint32_t i) {
    return i == 0 && fn && (strcmp(fn, "type_of") == 0 ||
                            strcmp(fn, "try_eval") == 0 ||
                            strcmp(fn, "item_of") == 0);
}

/* One token per syntax argument. The call site already parsed the argument,
   so its AST node is the token body; a refinement (`expr`, `stmt`,...) only
   decides the category the splice machinery will check. */
static int bind_args(Sema *s, CtCtx *cx, Expansion *x, const Node *call,
                     const CtVal ***out, uint32_t *nout) {
    HirDefs *ps = &x->fn->as.fn.params;
    const CtVal **argv;
    uint32_t nargs = call->list.n + (x->target ? 1u : 0u), i = 0, ai = 0;
    bool rest = ps->n && ct_rest_is(ps->v[ps->n - 1]);
    uint32_t fixed = rest ? ps->n - 1 : ps->n;

    if (rest ? nargs < fixed : nargs != fixed) {
        arity(s, x, nargs, fixed, rest, at_of(x));
        return 1;
    }
    /* One slot per argument plus the rest slice itself: `argv[fixed] = slice`
       runs even when no argument remains (nargs == fixed), which is the common
       shape, so the vector needs `fixed + 1` slots then (CM-C1). The empty
       case keeps the old one-slot guarantee for a zero-parameter callee. */
    {
        size_t ncap = (size_t)nargs + (rest ? 1u : 0u);

        argv = arena_alloc(s->arena, (ncap ? ncap : 1) * sizeof *argv);
    }
    for (i = 0; i < fixed; i++, ai++) {
        HirDef *p = ps->v[i];
        bool is_target = x->target && ai >= call->list.n;
        const Node *an = is_target ? x->target
                                   : arg_node(call->list.v[ai]);
        int cat = param_cat(s, p);
        const char *fnm = x->fn->name ? intern_str(s->in, x->fn->name, NULL) : NULL;
        bool val = ct_intrinsic_value_arg(fnm, i, rest);
        bool syn = cat == CT_REST_TOKEN && !val;

        /* Probing one argument is work even when the body ignores it, so the
           boundary charges for it (see charge_expansion). */
        if (ct_step(cx, an ? node_pos(an) : at_of(x)))
            return 1;
        if (is_target) {
            argv[i] = ct_syntax_tok(cx, x->target, PC_ITEM, 0, node_pos(x->target));
            continue;
        }


        /* No AST and no type: a provided-unit intrinsic declaration. */
        if (cat == CT_REST_NONE && !p->ast && !val &&
            ct_intrinsic_syntax_arg(x->fn, fnm, i, i == ps->n - 1 && rest))
            syn = true;

        /* CM-H7: a `const n: T` parameter of a `comptime fn` is recorded as
         * DK_TPARAM by hir_fn (sema/hir_build_fn.c:86-89 gives every
         * NK_GPARAM parameter that kind, whatever its GP_* aux), so this
         * branch reads its argument as a *type* and `comptime fn m(const n: i32)` called
         * as `m(3)` reports the nonsense `E605: quote body does not parse as
         * type`. The defect is the parameter's DefKind in sema (out of this
         * batch's area: DK_CPARAM here would take the value path below and
         * bind a CV_INT, which run_ctfn and the splice scan already handle);
         * carried as a row rather than worked around here, because
         * `p->ast == NULL` cannot tell an imported type parameter from a
         * misclassified const one. */
        if (p->kind == DK_TPARAM) {
            const CtVal *tv = NULL;

            /* A type-valued expression is the type it evaluates to, not the
               syntax of its own name (`type_name(type_of(x))`). */
            if (ct_type_arg_value(cx, x->scope, call->list.v[ai], &tv))
                return 1;
            if (tv) {
                argv[i] = tv;
            } else {
                CtVal *v = ctv_new(cx, CV_TYPE);

                v->as.ty = ct_arg_hirty(s, x->scope, call->list.v[ai]);
                if (!v->as.ty)
                    return 1;
                argv[i] = v;
            }
        } else if (syn) {
            const CtVal *val = NULL;

            /* An argument that already has type token (a quote, a name bound
             * to a token value, or a call returning one) is passed by value,
             * so meta.children walks it; otherwise the argument is passed as
             * its own syntax, carrying the category it was written as. */
            if (token_arg_value(s, cx, x, an, &val))
                return 1;
            argv[i] = val ? val : tok_arg(cx, an, ct_arg_cat(an));
        } else if (cat != CT_REST_NONE && !val) {
            const Node *pn = ct_arg_node_in(s, an, cat, (int)i);

            if (!pn)
                return 1;
            argv[i] = ct_syntax_tok(cx, pn, cat, 0, node_pos(pn));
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
        const char *fnm = x->fn->name ? intern_str(s->in, x->fn->name, NULL) : NULL;
        int cat = ct_rest_cat(s, p);
        uint32_t nrem = nargs - fixed;
        CtVal *slice = ctv_new(cx, CV_SLICE);
        CtVal *elems = arena_alloc(s->arena, (nrem ? nrem : 1) * sizeof *elems);

        for (uint32_t k = 0; k < nrem; k++, ai++) {
            bool is_target = x->target && ai >= call->list.n;
            const Node *an = is_target ? x->target : arg_node(call->list.v[ai]);

            if (ct_step(cx, an ? node_pos(an) : at_of(x)))
                return 1;
            if (is_target) {
                elems[k] = *ct_syntax_tok(cx, x->target, PC_ITEM, 0, node_pos(x->target));
                continue;
            }

            if (ct_intrinsic_value_arg(fnm, k, true)) {
                const CtVal *v = NULL;
                HirExpr *he = an ? hir_expr(s, x->scope, x->seq, an) : NULL;

                if (!he || he->kind == HX_ERR || ct_eval_expr_ct(cx, he, &v))
                    return 1;
                elems[k] = *v;
            } else if (cat == CT_REST_TOKEN) {
                /* The same rule as a fixed `token` parameter two lines up in
                 * the parameter loop: an argument that already has type token
                 * -- a quote, or a name bound to a token value -- is passed by
                 * value (rules.md §B.1), and otherwise the argument is its own
                 * syntax, stamped with the category it was written as rather
                 * than the internal PC_ARGS list category. This element used
                 * to be the one place that did neither: `rest(SRC)` with
                 * `const SRC: token = quote { 1 + 2 }` bound the *identifier*
                 * (meta.children -> 0) where `fixed(SRC)` bound the quote
                 * (children -> 3). */
                const CtVal *val = NULL;

                if (token_arg_value(s, cx, x, an, &val))
                    return 1;
                elems[k] = val ? *val : *tok_arg(cx, an, ct_arg_cat(an));
            } else {
                const Node *pn = ct_arg_node_in(s, an, cat, (int)k);

                if (!pn)
                    return 1;
                elems[k] = *ct_syntax_tok(cx, pn, cat, 0, node_pos(pn));
            }
        }
        slice->as.arr.v = elems;
        slice->as.arr.n = nrem;
        argv[fixed] = slice;
    }
    *out = argv;
    *nout = ps->n;
    return 0;
}

/* interp_expr.c: the value of EXPR read with WANT as the type the position
 * expects (see ct_call_body). */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);

/* Evaluate the body and keep the bindings (parameters and locals/consts) for
   the splice scan. ct_call_body releases its frame before returning, which
   is right for a nested call but would lose `$const` splices. */
static int run_ctfn(Sema *s, CtCtx *cx, HirDef *fn, const CtVal *const *args, uint32_t n,
                    Pos call, const Node *call_node, const CtVal **out,
                    CtSpliceBind **binds, size_t *nbinds) {
    uint32_t mark = ct_bind_mark(cx);
    HirDef *saved_fn = cx->fn;
    bool saved_ret = cx->returned;
    const CtVal *saved_val = cx->ret;
    int rc = 0;

    *out = NULL;
    if (ct_frame_push(cx, fn, call, call_node))
        return 1;
    cx->fn = fn;                     /* see ct_call_body: the body is FN's */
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
            HirScope *saved_block = cx->block;

            /* see ct_call_body: the tail is in the body's frame */
            if (fn->as.fn.body->scope)
                cx->block = fn->as.fn.body->scope;
            if (ct_eval_expr_want(cx, fn->as.fn.body->tail, fn->as.fn.ret, out))
                rc = 1;
            cx->block = saved_block;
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

/* A name written in a quote means its definition-site binding (Q152). When
 * that binding is a compile-time one of the enclosing `comptime fn` -- a parameter,
 * or a `const`/local the body bound before the quote -- it has no run-time
 * existence at the call site, so the expansion must carry its value: the
 * literal identifier in the template becomes a splice of that name, and the
 * ordinary splice machinery substitutes it (with the same category checks as
 * `$name`). A name that is not bound there is left alone and resolves in the
 * definition-site scope when the result is built. */
static bool spliceable_bind(const CtSpliceBind *binds, size_t nbinds, Sym name) {
    for (size_t i = 0; i < nbinds; i++)
        if (binds[i].name == name) {
            const CtVal *v = binds[i].val;

            return v && (v->k == CV_TOKEN || v->k == CV_TYPE || v->k == CV_INT ||
                         v->k == CV_BOOL || v->k == CV_STR);
        }
    return false;
}

static void bind_idents(Node *n, const CtSpliceBind *binds, size_t nbinds) {
    const Node **kids[5];

    if (!n)
        return;
    if (n->kind == NK_IDENT && spliceable_bind(binds, nbinds, n->name)) {
        n->kind = NK_SPLICE;           /* same name, same span: a splice of it */
        return;
    }
    if (n->kind == NK_TOKTREE)
        return;                        /* a nested token run is not expression syntax */
    kids[0] = &n->a; kids[1] = &n->b; kids[2] = &n->c; kids[3] = &n->d; kids[4] = &n->e;
    for (int i = 0; i < 5; i++) {
        const Node *c = *kids[i];

        if (c)
            bind_idents((Node *)c, binds, nbinds);
    }
    for (uint32_t i = 0; i < n->list.n; i++)
        bind_idents((Node *)n->list.v[i], binds, nbinds);
    for (uint32_t i = 0; i < n->list2.n; i++)
        bind_idents((Node *)n->list2.v[i], binds, nbinds);
}

static const Node *instantiate_full(Sema *s, const Node *quote, const TokSlice *toks,
                                    int pcat, const CtSpliceBind *binds, size_t nbinds,
                                    Pos at, Span call_span, OriginId parent_org, Sym macro,
                                    const HirDef *fn, HirScope *defsite, Pos root_pos,
                                    OriginId existing_org) {
    const Node *tmpl, *out;
    CtSpliceEnv env;
    TokSlice ts;
    uint32_t tn;

    if (toks && toks->v) {
        ts = *toks;
        tn = ts.n;
        while (tn && ts.v[tn - 1].kind == TK_EOF)
            tn--;
        tmpl = tn ? ct_quote_parse_toks(s, ts.v, tn, pcat, at, -1) : NULL;
    } else {
        tmpl = ct_quote_template(s, NULL, quote, pcat, at);
    }
    if (!tmpl)
        return NULL;
    /* The template is parsed per instantiation (no cache here), so binding
       the definition-site identifiers in place cannot leak into another
       expansion of the same quote. */
    bind_idents((Node *)tmpl, binds, nbinds);
    /* The parent is the origin of the call node itself: when this call sits
       inside another macro's quote, the caller's node already carries that
       expansion's origin, so the chain user <- macro1 <- macro2 is recorded
       and sema_diag can print every frame. */
    if (existing_org) {
        env.org = existing_org;
    } else {
        env.org = ast_origin_new(s->ast, quote ? quote->span
                                               : (Span){ at.file, at.off, at.off },
                                 call_span, parent_org, macro);
        (void)hyg_new(s, env.org, (HirDef *)fn, defsite, root_pos);
    }
    env.call = at;
    env.cat = (ParseCat)pcat;
    env.in_quote = true;
    out = ct_splice_instantiate(s, tmpl, binds, nbinds, &env);
    return out;
}

/* One expansion of one quote result. The instantiated tree carries a fresh
 * origin, and that origin gets a fresh hygiene entry whose definition site is
 * the scope the quote was written in (Q152). Every node the substitution
 * stamped with the origin and whose own span lies inside the quote is
 * therefore definition-site hygienic, while a spliced node keeps the caller's
 * span and so the caller's meaning. */
static const Node *instantiate(Sema *s, Expansion *x, const CtVal *v, int pcat,
                               const CtSpliceBind *binds, size_t nbinds, Pos at) {
    const Node *quote = v->as.tok.node;
    const Node *out;
    unsigned nerr = diags_count(s->diags, SEV_ERROR);

    if (v->as.tok.binds) {
        binds = v->as.tok.binds;
        nbinds = v->as.tok.nbinds;
    }
    out = instantiate_full(s, quote, &v->as.tok.toks, pcat, binds, nbinds, at,
                           x->call ? x->call->span : (quote ? quote->span : (Span){ 0, 0, 0 }),
                           x->call ? x->call->org : 0, x->fn ? x->fn->name : 0,
                           x->fn, s->ct_defsite,
                           quote ? node_pos(quote) : at, v->as.tok.org);
    if (!out && diags_count(s->diags, SEV_ERROR) == nerr)
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' did not produce %s syntax",
                  fn_name(s, x->fn), ct_parse_cat_name(pcat));
    return out;
}

/* Instantiate a token value that carries its own captured environment (a
 * quote stored in a Tokens sequence inside a loop). Used by splice_seq.c
 * when the sequence element is finally spliced into the target grammar. */
const Node *ct_quote_instantiate_tok(Sema *s, const CtVal *tok, int pcat, Pos at) {
    const Node *quote;
    Pos root;
    Span span;

    if (!s || !tok || tok->k != CV_TOKEN)
        return NULL;
    quote = tok->as.tok.node;
    root = quote ? node_pos(quote) : tok->as.tok.pos;
    span = quote ? quote->span : (Span){ root.file, root.off, root.off };
    return instantiate_full(s, quote, &tok->as.tok.toks, pcat, tok->as.tok.binds,
                            tok->as.tok.nbinds, at, span, quote ? quote->org : 0,
                            tok->as.tok.fn ? tok->as.tok.fn->name : 0,
                            tok->as.tok.fn, tok->as.tok.scope ? tok->as.tok.scope : s->ct_defsite,
                            root, tok->as.tok.org);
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
                       x->scope, n ? n->org : 0, x->fn, at, &m))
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

    if (v->as.tok.binds) {
        binds = v->as.tok.binds;
        nbinds = v->as.tok.nbinds;
    }
    if (have <= 0 && qcat > 0)
        have = qcat;
    if (have <= 0)
        pcat = want;
    else {
        if (!ct_cat_fits(have, want)) {
            /* E310, not E605: the *call's result* is a syntax node of the
             * wrong kind for the position it stands in (Req 19.2, AC-19.2).
             * E605 stays for quote and splice categories -- a body that does
             * not parse in its declared refinement -- which is a different
             * mistake, reported by quote.c and splice_seq.c. The result-kind
             * rule therefore lives here, in the expansion driver that already
             * knows the position; a separate expand_pos.c would only
             * duplicate this branch. */
            sema_diag(s, SEV_ERROR, 310, at, 0,
                      "compile-time function '%s' returns %s but the call is in %s position",
                      fn_name(s, x->fn), ct_parse_cat_name(have), ct_parse_cat_name(want));
            return 1;
        }
        pcat = have;
    }
    /* An empty token (a `static_assert` that held) stands for nothing in a
     * statement or item position; neither category has a node to build. */
    if (!n && v->as.tok.cat <= 0 && v->as.tok.toks.n == 0) {
        if (x->pos_kind == CT_POS_STMT) {
            x->out_stmts = (HirStmts){ NULL, 0 };
            return 0;
        }
        if (x->pos_kind == CT_POS_ITEM) {
            x->out_items = (HirDefs){ NULL, 0 };
            x->out_node = NULL;
            return 0;
        }
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "compile-time function '%s' produced no expression", fn_name(s, x->fn));
        return 1;
    }
    if (is_token_tree(n)) {
        if (want == PC_ITEMS && pcat == PC_ITEM)
            pcat = PC_ITEMS;
        n = instantiate(s, x, v, pcat, binds, nbinds, at);
        if (!n)
            return 1;
    } else if (!n) {
        unsigned nerr = diags_count(s->diags, SEV_ERROR);

        n = ct_quote_parse_toks(s, v->as.tok.toks.v, v->as.tok.toks.n, pcat, at, -1);
        if (!n)
            return diags_count(s->diags, SEV_ERROR) != nerr;
    }
    /* The tree is now the one the output will hold: charge its nodes to the
       expansion tree's budget before it is built, so the build and splice cost
       of THIS expansion is accounted for even when a nested expansion inside
       it later hits the same budget (see charge_expansion). */
    if (charge_expansion(s, x->fn, at, count_nodes(n)))
        return 1;
    if (x->want_ast) {
        x->out_node = n;
        return 0;
    }
    switch ((CtPos)x->pos_kind) {
    case CT_POS_EXPR: return build_expr(s, x, n, at);
    case CT_POS_TYPE: return build_type(s, x, n, at);
    case CT_POS_STMT: return build_stmts(s, x, n, at);
    case CT_POS_ITEM: return build_items(s, x, n, at);
    }
    return 1;
}

static const CtIntrinsic *lookup_intrinsic(Sema *s, HirDef *fn) {
    return ct_intrinsic_for(fn->unit, intern_str(s->in, fn->name, NULL));
}

/* An intrinsic declaration has no body: its argument list is the call's, with
 * a rest parameter spread back to one call argument per element. */
static int call_intrinsic(CtCtx *cx, const CtIntrinsic *in, HirDef *fn,
                          const CtVal **argv, uint32_t n, Pos at, const Node *call_node,
                          const CtVal **out) {
    const HirDefs *ps = &fn->as.fn.params;
    bool rest = ps->n && ct_rest_is(ps->v[ps->n - 1]);
    const CtVal **flat = argv;
    uint32_t nf = n;
    CtCall call;
    CtVal *r;

    if (rest && n == ps->n && argv[n - 1] && argv[n - 1]->k == CV_SLICE) {
        const CtVal *slice = argv[n - 1];
        uint32_t fixed = n - 1;

        nf = fixed + (uint32_t)slice->as.arr.n;
        flat = arena_alloc(cx->sema->arena, (nf ? nf : 1) * sizeof *flat);
        for (uint32_t i = 0; i < fixed; i++)
            flat[i] = argv[i];
        for (size_t j = 0; j < slice->as.arr.n; j++)
            flat[fixed + j] = &slice->as.arr.v[j];
    }
    call.in = in;
    call.args = flat;
    call.nargs = nf;
    call.pos = at;
    call.def = fn;
    call.node = call_node;
    r = ctv_new(cx, CV_VOID);
    if (in->fn(cx, &call, r))
        return 1;
    *out = r;
    return 0;
}


/* a `comptime fn` may be called before its declaration. The pass-0
 * placeholder exists but its body is not built yet, so build it on demand --
 * `hir_fn` produces a def over the same AST and `declare` would copy it over
 * the placeholder, keeping the pointer stable (which is what resolution and
 * every earlier expansion already hold), so do the same copy here. A macro
 * that expands into a call to itself is left alone: the guard makes the
 * second attempt report "no implementation" instead of recursing. */
static const HirDef *g_building_body[64];
static int g_nbuilding_body;

static bool build_ctfn_body(Sema *s, HirDef *d) {
    HirDef *built;
    const Node *ast;
    int i;

    if (!d || d->as.fn.body || !d->ast || d->ast->kind != NK_FN)
        return false;
    for (i = 0; i < g_nbuilding_body; i++)
        if (g_building_body[i] == d)
            return false;
    if (g_nbuilding_body == 64)
        return false;
    ast = d->ast;
    g_building_body[g_nbuilding_body++] = d;
    built = hir_fn(s, d->unit ? d->unit->scope : NULL, ast);
    g_nbuilding_body--;
    if (!built || built == d || !built->as.fn.body)
        return false;
    *d = *built;
    d->ast = ast;
    return true;
}

/* The scope a `comptime fn`'s quote was written in (Q152). The interpreter records
 * the innermost body block it was in when it met the quote, which carries the
 * parameters and any `const` bound above the quote; an imported body restored
 * from an interface keeps its block, and the unit scope is the floor. */
static HirScope *defsite_scope(const Expansion *x, const CtVal *v) {
    const HirScope *sc = NULL;

    if (v && v->k == CV_TOKEN && v->as.tok.scope)
        sc = v->as.tok.scope;
    if (!sc && x->fn && x->fn->as.fn.body)
        sc = x->fn->as.fn.body->scope;
    if (!sc && x->fn && x->fn->unit)
        sc = x->fn->unit->scope;
    return (HirScope *)sc;
}

/* One expansion, with the tree's depth and fuel already bracketed by
   ct_expand_call. */
static int expand_main(Sema *s, Expansion *x) {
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

    at = at_of(x);
    want = want_cat(x->pos_kind);
    qcat = ct_declared_cat(s, x->fn);
    cx = ct_ctx_new(s, x->unit, x->scope, x->seq);
    cx->expand_org = x->call ? x->call->org : 0;
    /* The tree's budget (CM-H1): start where the enclosing expansions left
       off, so nested expansion is charged against the same budget instead of
       a fresh one. The depth bracket in ct_expand_call is the hard backstop
       for a recursive macro that somehow spends no step at all. */
    cx->steps = g_expand_steps;
    /* Already over budget when this expansion starts (a sibling of it in the
       same tree went over): the diagnostic belongs to the trail that spent the
       budget, so this one stops without a second copy of it. */
    if (cx->budget && cx->steps > cx->budget)
        return 1;
    if (bind_args(s, cx, x, x->call, &argv, &nargs))
        return 1;
    if (!x->fn->as.fn.body)
        (void)build_ctfn_body(s, x->fn);
    if (!x->fn->as.fn.body) {
        const CtIntrinsic *in = lookup_intrinsic(s, x->fn);

        if (!in) {
            sema_diag(s, SEV_ERROR, 601, at, 0,
                      "compile-time function '%s' has no implementation",
                      fn_name(s, x->fn));
            return 1;
        }
        if (call_intrinsic(cx, in, x->fn, argv, nargs, at, x->call, &v))
            return 1;
    } else if (run_ctfn(s, cx, x->fn, argv, nargs, at, x->call, &v, &binds, &nbinds)) {
        g_expand_steps = cx->steps;
        return 1;
    }
    /* What the body (or the intrinsic) spent is the tree's to keep: the
       expansions it builds below start from here (CM-H1). */
    g_expand_steps = cx->steps;
    {
    HirScope *saved_def = s->ct_defsite;

    /* Q152: expansion builds the quote's own tokens in the scope the quote
       was written in -- the innermost body block the interpreter was in, or
       the body's scope for a body restored from an interface -- and splices
       the caller's values into it. A name written inside the quote therefore
       resolves at the definition site, while a spliced value keeps the
       caller's meaning. */
    s->ct_defsite = defsite_scope(x, v);
    if (v && v->k == CV_TOKEN) {
        rc = build_token_result(s, x, v, want, qcat, binds, nbinds, at);
    } else if (v && v->k == CV_TYPE) {
        if (want != PC_TYPE) {
            /* AC-19.2: a compile-time call that yields a type in an
             * expression position is E310, naming the expected kind. A type
             * is a syntax node of the wrong kind for the position just as a
             * token result is. */
            sema_diag(s, SEV_ERROR, 310, at, 0,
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
        } else if (x->speculative &&
                   !(ct_declared_cat(s, x->fn) > 0 &&
                     (v->k == CV_STRUCT || v->k == CV_TUPLE))) {
            /* A `const` initialiser: the value is compile-time-only (a slice,
               an enum, a struct), so the compile-time evaluator owns the
               whole initialiser. Leave the call unexpanded (rc 2).
               when the callee is declared to return a token category
               (e.g. `-> expr`) and actually returned a struct/tuple via
               `meta.eval`, report E605 at the binding instead of deferring to
               an E200 on field access. */
            rc = 2;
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
    s->ct_defsite = saved_def;
    }
    return rc;
}

/* The expansion driver brackets one expansion tree (CM-H1). The depth of the
   tree is the interpreter's call-depth limit (256), and the tree's fuel is
   the compile-time budget of language.md §3.2, so a macro that expands to
   itself terminates with E600 instead of the C stack: recursion is legal
   compile-time code, but it is charged like any other. */
int ct_expand_call(Sema *s, Expansion *x) {
    bool root = g_expand_depth == 0;
    Pos at;
    int rc;

    if (!s || !x || !x->fn || x->fn->kind != DK_CTFN || !x->call)
        return 1;
    if (g_in_ctfn)
        return 1;
    at = at_of(x);
    if (g_expand_depth >= CT_EXPAND_MAX_DEPTH) {
        sema_diag(s, SEV_ERROR, 600, at, 0,
                  "compile-time expansion of '%s' nested more than %u deep: "
                  "the macro expands to a call to itself",
                  fn_name(s, x->fn), CT_EXPAND_MAX_DEPTH);
        return 1;
    }
    if (root) {
        g_expand_steps = 0;          /* a fresh budget for this tree */
        g_expand_nodes = 0;
    }
    g_expand_depth++;
    rc = expand_main(s, x);
    g_expand_depth--;
    /* Only the root level resets: a nested expansion must not restore the
     * counter it inherited, or the work of an earlier sibling -- and with it
     * the whole point of one budget per tree -- is dropped at every exit
     * (measured: a tree whose output doubles at each level charged O(depth)
     * steps instead of O(size), so `--fuel 2000` ran 30 s at depth 16). A
     * sibling top-level tree still starts fresh, which is what `root` is. */
    if (root) {
        /* Before the per-tree budget restarts, keep the work for `--stats`:
         * g_expand_steps is a budget that must start at 0 for the next tree,
         * so the running total lives separately. */
        g_expand_total += g_expand_steps;
        g_expand_steps = 0;
    }
    return rc;
}

/* Expand an attached item attribute macro. The macro's declared parameters
 * receive the attribute's explicit arguments followed by the target item as a
 * final `item` syntax token (null-before-use in the parser's own span). The
 * instantiated AST is returned in *OUT_NODE instead of being built into HIR so
 * the caller can stack attributes and apply derives to the final item. */
int ct_expand_attr_item(Sema *s, HirUnit *u, HirScope *sc, const Node *call,
                        const Node *target, const Node **out_node) {
    Expansion x;
    HirDef *callee;

    if (out_node)
        *out_node = NULL;
    if (!s || !sc || !call || call->kind != NK_CALL || !s->hooks.expand)
        return 1;
    callee = ct_ctfn_callee(s, sc, call->a);
    if (!callee || callee->kind != DK_CTFN) {
        sema_diag(s, SEV_ERROR, 601, node_pos(call), 0,
                  "an item attribute macro must be a compile-time function");
        return 1;
    }
    memset(&x, 0, sizeof x);
    x.pos_kind = CT_POS_ITEM;
    x.call = call;
    x.fn = callee;
    x.scope = sc;
    x.seq = UINT32_MAX;
    x.unit = u;
    x.target = target;
    x.want_ast = 1;
    if (s->hooks.expand(s, &x) != 0)
        return 1;
    if (out_node)
        *out_node = x.out_node;
    return 0;
}
