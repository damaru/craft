#define _POSIX_C_SOURCE 200809L
#include "harness.h"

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

/* n14: a slice index and a slice range trap through the shared runtime check
   with the source position, while an array index keeps its one chelp_index
   check (its length is a compile-time constant).  The unit is built through
   resolve + typeck exactly as test_lw_index_expr.c does. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "fn f(a: [3]i32, s: []i32, i: i32) -> i32 {\n"
        "    const x: i32 = s[i];\n"
        "    const r: []i32 = a[0..2];\n"
        "    const y: i32 = a[1];\n"
        "    return x + y;\n"
        "}\n";
    FileId f = srcmap_add(s->map, "bounds.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

static const HirDef *find_fn(const HirUnit *u, const TyCtx *tc, const char *name) {
    const HirDef *const *v;
    uint32_t n;

    v = lv_unit_items(u, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_def_kind(v[i]) == DK_FN && strcmp(lv_def_text(tc, v[i]), name) == 0)
            return v[i];
    return NULL;
}

static const HirStmt *find_let(const HirBlock *b, const TyCtx *tc, const char *name) {
    const HirStmt *const *v;
    uint32_t n;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++) {
        const HirDef *d;

        if (lv_stmt_kind(v[i]) != HS_LET)
            continue;
        d = lv_pat_def(lv_stmt_pat(v[i]));
        if (d && strcmp(lv_def_text(tc, d), name) == 0)
            return v[i];
    }
    return NULL;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    Tc *tc;
    const HirDef *fn;
    const HirBlock *body;
    const HirStmt *lx, *lr, *ly;
    Arena *a;
    Cw *w;
    LayoutModel mmod;
    TargetCfg cfg;
    EmitCx cx;
    const char *txt;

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

    fn = find_fn(u, tctx, "f");
    CHECK(fn != NULL);
    if (!fn) {
        sema_free(s);
        TEST_MAIN_END()
    }
    body = lv_fn_body(fn);
    lx = find_let(body, tctx, "x");
    lr = find_let(body, tctx, "r");
    ly = find_let(body, tctx, "y");
    CHECK(lx && lr && ly);
    if (!lx || !lr || !ly) {
        sema_free(s);
        TEST_MAIN_END()
    }

    tcfg_host(&cfg);
    layout_model_from(&cfg, &mmod);
    a = arena_new();
    w = cw_new(a, s->map, "bounds.craft", false);
    ctype_bind(w, tctx, "bounds.craft");
    cw_set_model(w, &mmod);

    memset(&cx, 0, sizeof cx);
    cx.w = w;
    cx.tc = tc;
    cx.u = u;
    cx.fn = fn;
    cx.arena = a;
    cx.tctx = tctx;
    cx.model = &mmod;

    /* slice index: the shared check, naming the access site */
    txt = ex_index(&cx, lv_stmt_init(lx));
    CHECK(txt != NULL);
    if (txt) {
        CHECK_EQ_STR(txt,
            "(p_s).ptr[sc_index_check(p_i, (p_s).len, \"bounds.craft\", 2u, 21u)]");
        CHECK(strstr(txt, "sc_index_check") != NULL);
    }

    /* slice range: one check before the slice is formed */
    txt = ex_index(&cx, lv_stmt_init(lr));
    CHECK(txt != NULL);
    if (txt) {
        CHECK_EQ_STR(txt,
            "((sc_slice_i32){ .ptr = (sc_slice_check((size_t)(((int32_t)0)), "
            "((size_t)(((int32_t)2))), 1u, (size_t)(3u), \"bounds.craft\", 3u, 23u), "
            "(p_a.d) + (size_t)(((int32_t)0))), .len = (((size_t)(((int32_t)2))) "
            "- (size_t)(((int32_t)0))) })");
        CHECK(strstr(txt, "sc_slice_check") != NULL);
    }

    /* array index: only chelp_index, whose length is already the constant 3 */
    txt = ex_index(&cx, lv_stmt_init(ly));
    CHECK(txt != NULL);
    if (txt) {
        CHECK_EQ_STR(txt,
            "(p_a.d)[sc_H5indexGP3i32E(((int32_t)1), 3u, \"\", 0u, 0u)]");
        CHECK(strstr(txt, "sc_index_check") == NULL);
        CHECK(strstr(txt, "sc_slice_check") == NULL);
    }

    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
