#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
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

/* n04a/n04b: scalar expression and statement emission.  The unit is built
   exactly as test_lv_view.c does; every read uses an lv_* accessor. */

static HirUnit *load(Sema *s) {
    /* ISS-194: every const of f is read by the tail expression, so the
       emitter keeps its declaration and the assertions below still see the
       expressions the consts initialise.  A const that nothing reads is a
       compile-time name only and its declaration is dropped. */
    static const char *const src =
        "fn f(n: i32) -> i32 {\n"
        "    var s: i32 = n;\n"
        "    s = s + 1;\n"
        "    const t: i8 = n as i8;\n"
        "    const d: i32 = s / 2;\n"
        "    const c: bool = s < 10 && n > 0;\n"
        "    const b: i32 = -n;\n"
        "    return s + d + (t as i32) + (c as i32) + b;\n"
        "}\n"
        "fn g(n: i32) -> i32 { n + 1 }\n"
        "fn h(n: i32) -> i32 {\n"
        "    const m: i32 = match n { 0 => 1, _ => 2 };\n"
        "    return m;\n"
        "}\n";
    FileId f = srcmap_add(s->map, "emit.craft", src, strlen(src));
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

static const HirDef *find_fn(const HirUnit *u, const TyCtx *tc, const char *name) {
    const HirDef *const *v;
    uint32_t n;

    v = lv_unit_items(u, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_def_kind(v[i]) == DK_FN &&
            strcmp(lv_def_text(tc, v[i]), name) == 0)
            return v[i];
    return NULL;
}

static const HirExpr *first_match(const HirBlock *b) {
    const HirStmt *const *v;
    uint32_t n;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirExpr *init;

        if (lv_stmt_kind(v[i]) != HS_LET)
            continue;
        init = lv_stmt_init(v[i]);
        if (init && lv_expr_kind(init) == HX_MATCH)
            return init;
    }
    return NULL;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    Tc *tc;
    const HirDef *f, *g, *h;
    const HirExpr *m;
    Arena *a;
    Cw *w;
    LayoutModel mmod;
    TargetCfg cfg;
    EmitCx cx, cx2;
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

    f = find_fn(u, tctx, "f");
    g = find_fn(u, tctx, "g");
    h = find_fn(u, tctx, "h");
    CHECK(f && g && h);
    if (!f || !g || !h) {
        sema_free(s);
        TEST_MAIN_END()
    }

    tcfg_host(&cfg);
    layout_model_from(&cfg, &mmod);
    a = arena_new();
    w = cw_new(a, s->map, "emit.craft", false);
    ctype_bind(w, tctx, "emit.craft");
    cw_set_model(w, &mmod);

    memset(&cx, 0, sizeof cx);
    cx.w = w;
    cx.tc = tc;
    cx.u = u;
    cx.fn = f;

    CHECK(emit_block(&cx, lv_fn_body(f)));
    out = render(w);

    has(out, "((int32_t)1)");                              /* literal type */
    has(out, "uint32_t)(l_s) + (uint32_t)");               /* wrapping add */
    has(out, "((l_s) / (((int32_t)2)))");                  /* constant divisor folds directly */
    has(out, "(l_s) < (");                                 /* comparison */
    has(out, " && ");                                      /* short circuit */
    has(out, "sc_H4castGP3i32P2i8E(");                     /* narrowing cast */
    has(out, "int32_t l_s = p_n;");                        /* local declaration */
    has(out, "l_s = ");                                    /* assignment */
    has(out, "return ((int32_t)");
    free(out);

    memset(&cx2, 0, sizeof cx2);
    cx2.w = w;
    cx2.tc = tc;
    cx2.u = u;
    cx2.fn = g;
    CHECK(emit_block_value(&cx2, lv_fn_body(g), "t0"));
    out = render(w);

    has(out, "t0 = ");                                     /* block tail value */
    free(out);

    m = first_match(lv_fn_body(h));
    CHECK(m != NULL);
    {
        Cw *w3 = cw_new(a, s->map, "emit2.craft", false);

        ctype_bind(w3, tctx, "emit2.craft");
        cw_set_model(w3, &mmod);
        memset(&cx2, 0, sizeof cx2);
        cx2.w = w3;
        cx2.tc = tc;
        cx2.u = u;
        cx2.fn = h;
        CHECK(m != NULL && !emit_expr(&cx2, m));
        out = render(w3);
        has(out, "E600-slice");
        free(out);
    }


    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
