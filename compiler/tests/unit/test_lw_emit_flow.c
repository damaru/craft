#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <string.h>

#include "base/arena.h"
#include "lower/ctype.h"
#include "lower/emit.h"
#include "lower/layout.h"
#include "lower/view.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "sema/tc.h"
#include "sema/typeck.h"
#include "syntax/ast.h"
#include "syntax/parser.h"

/* n12/n13: control-flow and match emission.  The typed unit is built exactly
   as test_lv_view.c does; reading uses lv_* accessors only. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "struct P { x: i32 }\n"
        "enum E { A, B(i32) }\n"
        "fn ifelse(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    if n > 0 { s = 1; } else { s = 2; }\n"
        "    return s;\n"
        "}\n"
        "fn ifval(c: bool) -> i32 {\n"
        "    const x: i32 = if c { 1 } else { 2 };\n"
        "    return x;\n"
        "}\n"
        "fn ifchain(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    if n > 0 { s = 1; } else if n < 0 { s = 2; } else { s = 3; }\n"
        "    return s;\n"
        "}\n"
        "fn wh(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    while s < n { s = s + 1; }\n"
        "    return s;\n"
        "}\n"
        "fn cf(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    for (var i: i32 = 0; i < n; i = i + 1) { s = s + i; }\n"
        "    return s;\n"
        "}\n"
        "fn rf(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    for i in 0..n { s = s + i; }\n"
        "    return s;\n"
        "}\n"
        "fn brk(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    while s < n {\n"
        "        s = s + 1;\n"
        "        if s == 3 { break; } else { continue; }\n"
        "    }\n"
        "    return s;\n"
        "}\n"
        "fn lab(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    outer: while s < n {\n"
        "        var j: i32 = 0;\n"
        "        while j < n { j = j + 1; if j == 2 { break outer; } }\n"
        "        s = s + 1;\n"
        "    }\n"
        "    return s;\n"
        "}\n"
        "fn both(n: i32) -> void {\n"
        "    if n > 0 { return; } else { return; }\n"
        "}\n"
        "fn me(e: E) -> i32 {\n"
        "    return match e { E.A => 0, E.B(v) => v + 1 };\n"
        "}\n"
        "fn mi(n: i32) -> i32 {\n"
        "    return match n { 0..=9 => 1, _ => 2 };\n"
        "}\n"
        "fn mg(n: i32) -> i32 {\n"
        "    return match n { x if x > 0 => 1, _ => 0 };\n"
        "}\n"
        "fn mv(n: i32) -> i32 {\n"
        "    const x: i32 = match n { 0 => 10, _ => 20 };\n"
        "    return x;\n"
        "}\n"
        "fn ms(n: i32) -> i32 {\n"
        "    var s: i32 = 0;\n"
        "    match n { 0 => { s = 1; }, _ => { s = 2; } }\n"
        "    return s;\n"
        "}\n"
        "fn mp(p: P) -> i32 {\n"
        "    return match p { P { x } => x };\n"
        "}\n";
    FileId f = srcmap_add(s->map, "emit_flow.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

static char *render(Cw *w) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    cw_write(w, f);
    fclose(f);
    return buf;
}

static void has(const char *hay, const char *needle) {
    if (strstr(hay, needle) == NULL) {
        fprintf(stderr, "%s: missing \"%s\"\n--- output ---\n%s\n", __FILE__,
                needle, hay);
        sc_fails++;
    }
}

static void has_not(const char *hay, const char *needle) {
    if (strstr(hay, needle) != NULL) {
        fprintf(stderr, "%s: unexpected \"%s\"\n--- output ---\n%s\n", __FILE__,
                needle, hay);
        sc_fails++;
    }
}

static int count(const char *hay, const char *needle) {
    int n = 0;

    while ((hay = strstr(hay, needle)) != NULL) {
        n++;
        hay += strlen(needle);
    }
    return n;
}

static const HirDef *find_fn(const HirUnit *u, const TyCtx *tc,
                             const char *name) {
    const HirDef *const *v;
    uint32_t n;

    v = lv_unit_items(u, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_def_kind(v[i]) == DK_FN &&
            strcmp(lv_def_text(tc, v[i]), name) == 0)
            return v[i];
    return NULL;
}

static const HirExpr *find_expr(const HirExpr *e, uint32_t kind);

static const HirExpr *find_expr_block(const HirBlock *b, uint32_t kind) {
    const HirStmt *const *v;
    const HirExpr *e;
    uint32_t n;

    if (!b)
        return NULL;
    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirStmt *st = v[i];

        e = find_expr(lv_stmt_init(st), kind);
        if (!e)
            e = find_expr(lv_stmt_cond(st), kind);
        if (!e)
            e = find_expr_block(lv_stmt_then(st), kind);
        if (!e)
            e = find_expr_block(lv_stmt_els(st), kind);
        if (e)
            return e;
    }
    return find_expr(lv_block_tail(b), kind);
}

static const HirExpr *find_expr(const HirExpr *e, uint32_t kind) {
    const HirExpr *const *v;
    const HirArm *arms;
    const HirExpr *r;
    uint32_t n;

    if (!e)
        return NULL;
    if (lv_expr_kind(e) == kind)
        return e;
    if ((r = find_expr(lv_expr_a(e), kind)) != NULL)
        return r;
    if ((r = find_expr(lv_expr_b(e), kind)) != NULL)
        return r;
    if ((r = find_expr(lv_expr_c(e), kind)) != NULL)
        return r;
    v = lv_expr_list(e, &n);
    for (uint32_t i = 0; i < n; i++)
        if ((r = find_expr(v[i], kind)) != NULL)
            return r;
    if ((r = find_expr_block(lv_expr_block(e), kind)) != NULL)
        return r;
    arms = lv_expr_arms(e, &n);
    for (uint32_t i = 0; i < n; i++) {
        if ((r = find_expr(arms[i].guard, kind)) != NULL)
            return r;
        if ((r = find_expr(arms[i].body, kind)) != NULL)
            return r;
    }
    return NULL;
}

static const HirStmt *find_stmt(const HirBlock *b, uint32_t kind) {
    const HirStmt *const *v;
    const HirStmt *r;
    uint32_t n;

    if (!b)
        return NULL;
    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        if (lv_stmt_kind(v[i]) == kind)
            return v[i];
        if ((r = find_stmt(lv_stmt_then(v[i]), kind)) != NULL)
            return r;
        if ((r = find_stmt(lv_stmt_els(v[i]), kind)) != NULL)
            return r;
    }
    return NULL;
}

static Cw *setup(Arena *a, Sema *s, Tc *tc, LayoutModel *m,
                 const HirUnit *u, const HirDef *fn, EmitCx *cx) {
    Cw *w = cw_new(a, s->map, "emit_flow.craft", false);

    ctype_bind(w, tc->tctx, "emit_flow.craft");
    cw_set_model(w, m);
    memset(cx, 0, sizeof *cx);
    cx->w = w;
    cx->tc = tc;
    cx->u = u;
    cx->fn = fn;
    return w;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    Tc *tc;
    const HirDef *f;
    const HirExpr *e;
    const HirStmt *st;
    Arena *a;
    LayoutModel mmod;
    TargetCfg cfg;
    EmitCx cx;
    Cw *w;
    char *out;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    (void)prelude_load(s);
    u = load(s);
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    tc = tc_for_sema(s);
    tctx = tc->tctx;

    tcfg_host(&cfg);
    layout_model_from(&cfg, &mmod);
    a = arena_new();

    /* if / else, both branches assigning */
    f = find_fn(u, tctx, "ifelse");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_IF);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "if (");
    has(out, "else");
    has(out, "l_s = ");
    free(out);

    /* if as a value */
    f = find_fn(u, tctx, "ifval");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_IF);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_if(&cx, e, "t0"));
    out = render(w);
    has(out, "t0 = ");
    has(out, "if (");
    has(out, "else");
    free(out);

    /* else-if chain */
    f = find_fn(u, tctx, "ifchain");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_IF);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    CHECK(count(out, "else if (") == 1);
    CHECK(count(out, "if (") == 2);
    free(out);

    /* while */
    f = find_fn(u, tctx, "wh");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_WHILE);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "while (");
    has(out, "l_s = ");
    free(out);

    /* C-style for: init becomes a statement, no step in typed HIR */
    f = find_fn(u, tctx, "cf");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_FOR);
    CHECK(st != NULL && lv_for_init(st) != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "int32_t l_i = ");
    has(out, "for (; ");
    has(out, "l_i = ");
    has(out, "l_s = ");
    free(out);

    /* for x in 0..n */
    f = find_fn(u, tctx, "rf");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_FOR);
    CHECK(st != NULL && lv_stmt_def(st) != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "for (");
    has(out, "l_i <");
    has(out, "l_i++)");
    free(out);

    /* unlabelled break / continue */
    f = find_fn(u, tctx, "brk");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_BREAK);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "break;");
    free(out);
    st = find_stmt(lv_fn_body(f), HS_CONTINUE);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "continue;");
    free(out);

    /* labelled break: the builder links the jump to its label, and the test
       restores that link when it builds HIR by hand before emitting. */
    f = find_fn(u, tctx, "lab");
    CHECK(f != NULL);
    {
        const HirStmt *label = find_stmt(lv_fn_body(f), HS_LABEL);
        const HirStmt *brk = find_stmt(lv_fn_body(f), HS_BREAK);

        CHECK(label != NULL && brk != NULL);
        if (label && brk)
            ((HirStmt *)(void *)brk)->def =
                (HirDef *)(void *)lv_stmt_label(label);
        w = setup(a, s, tc, &mmod, u, f, &cx);
        CHECK(emit_flow_stmt(&cx, label));
        out = render(w);
        has(out, "goto l_outer;");
        has(out, "l_outer: ;");
        free(out);
    }

    /* if with both branches returning: no block-value tail marker */
    f = find_fn(u, tctx, "both");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_IF);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_flow_stmt(&cx, st));
    out = render(w);
    has(out, "return;");
    has(out, "else");
    has_not(out, "block value has no tail");
    free(out);

    /* match on an enum with a payload binding */
    f = find_fn(u, tctx, "me");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_MATCH);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_match(&cx, e, "t0"));
    out = render(w);
    has(out, "sc_m0");
    has(out, ".tag ==");
    has(out, ".payload.B");
    has(out, "l_v = ");
    has(out, "t0 = ");
    has(out, "l_m0_merge: ;");
    free(out);

    /* match on an integer: range arm and default */
    f = find_fn(u, tctx, "mi");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_MATCH);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_match(&cx, e, "t0"));
    out = render(w);
    has(out, ">= (");
    has(out, "<= (");
    has(out, "t0 = ");
    free(out);

    /* guarded arm: the guard is tested inside the chain and falls through */
    f = find_fn(u, tctx, "mg");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_MATCH);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_match(&cx, e, "t0"));
    out = render(w);
    has(out, "if (!(");
    has(out, "goto l_m0_0;");
    has(out, "t0 = ");
    free(out);

    /* match in value position */
    f = find_fn(u, tctx, "mv");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_MATCH);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_match(&cx, e, "t0"));
    out = render(w);
    has(out, "t0 = ");
    has(out, "((int32_t)10)");
    has(out, "((int32_t)20)");
    free(out);

    /* match in statement position */
    f = find_fn(u, tctx, "ms");
    CHECK(f != NULL);
    st = find_stmt(lv_fn_body(f), HS_MATCH);
    CHECK(st != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(emit_stmt(&cx, st));
    out = render(w);
    has(out, "sc_m0");
    has(out, "l_s = ");
    has(out, "((int32_t)1)");
    has(out, "((int32_t)2)");
    free(out);

    /* unsupported pattern: struct patterns are not n13 */
    f = find_fn(u, tctx, "mp");
    CHECK(f != NULL);
    e = find_expr_block(lv_fn_body(f), HX_MATCH);
    CHECK(e != NULL);
    w = setup(a, s, tc, &mmod, u, f, &cx);
    CHECK(!emit_match(&cx, e, "t0"));
    out = render(w);
    has(out, "E600-slice");
    free(out);

    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
