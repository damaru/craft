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

/* n1c: array and tuple literals, indexing and tuple fields.  The unit is
   built through resolve + typeck exactly as test_lv_view.c does, and every
   read uses an lv_* accessor. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "fn f(n: i32) -> i32 {\n"
        "    var a: [3]i32 = [1, 2, 3];\n"
        "    a[1] = n;\n"
        "    var t: (i32, i32) = (5, 6);\n"
        "    return t.1;\n"
        "}\n";
    FileId f = srcmap_add(s->map, "idx.craft", src, strlen(src));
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

static const HirStmt *find_stmt(const HirBlock *b, uint32_t kind) {
    const HirStmt *const *v;
    uint32_t n;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_stmt_kind(v[i]) == kind)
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
    const HirStmt *la, *lt, *as;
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
    la = find_let(body, tctx, "a");
    lt = find_let(body, tctx, "t");
    as = find_stmt(body, HS_ASSIGN);
    CHECK(la && lt && as);

    tcfg_host(&cfg);
    layout_model_from(&cfg, &mmod);
    a = arena_new();
    w = cw_new(a, s->map, "idx.craft", false);
    ctype_bind(w, tctx, "idx.craft");
    cw_set_model(w, &mmod);

    memset(&cx, 0, sizeof cx);
    cx.w = w;
    cx.tc = tc;
    cx.u = u;
    cx.fn = fn;
    cx.arena = a;
    cx.tctx = tctx;
    cx.model = &mmod;

    /* the array literal */
    txt = ex_index(&cx, lv_stmt_init(la));
    CHECK(txt != NULL);
    if (txt)
        CHECK_EQ_STR(txt, "((int32_t [3]){ ((int32_t)1), ((int32_t)2), ((int32_t)3) })");

    /* the index place `a[1]`, shared by read and write */
    txt = ex_index(&cx, lv_stmt_cond(as));
    CHECK(txt != NULL);
    if (txt)
        CHECK_EQ_STR(txt, "(l_a)[sc_H5indexGP3i32E(((int32_t)1), 3u, \"\", 0u, 0u)]");

    /* the tuple literal */
    txt = ex_index(&cx, lv_stmt_init(lt));
    CHECK(txt != NULL);
    if (txt)
        CHECK_EQ_STR(txt, "((sc_tuple_2_i32_i32){ .f0 = ((int32_t)5), .f1 = ((int32_t)6) })");

    /* the tuple field `t.1` */
    txt = ex_index(&cx, lv_stmt_cond(find_stmt(body, HS_RETURN)));
    CHECK(txt != NULL);
    if (txt)
        CHECK_EQ_STR(txt, "(l_t).f1");

    /* declaration form: an array cannot be initialised from an array
       expression, so the brace form is used */
    {
        Cw *w2 = cw_new(a, s->map, "idx2.craft", false);
        char *buf = NULL;
        size_t len = 0;
        FILE *f;

        ctype_bind(w2, tctx, "idx2.craft");
        cw_set_model(w2, &mmod);
        memset(&cx, 0, sizeof cx);
        cx.w = w2;
        cx.tc = tc;
        cx.u = u;
        cx.fn = fn;
        cx.arena = a;
        cx.tctx = tctx;
        cx.model = &mmod;
        CHECK(emit_agg_init(&cx, lv_stmt_init(la), CW_FUNCS));
        f = open_memstream(&buf, &len);
        cw_write(w2, f);
        fclose(f);
        CHECK(strstr(buf, "{ ((int32_t)1), ((int32_t)2), ((int32_t)3) }") != NULL);
        free(buf);
    }

    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
