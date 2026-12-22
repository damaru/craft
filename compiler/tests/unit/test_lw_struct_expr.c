#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <string.h>

#include "lower/emit.h"
#include "lower/view.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/typeck.h"
#include "syntax/ast.h"
#include "syntax/parser.h"

/* n1b: struct/union literals and struct-field access in expression position.
   Build a real typed unit and assert the exact text ex_struct returns. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "struct P { x: i32, y: i32 }\n"
        "union U { i: i32, f: f32 }\n"
        "fn ulit() -> U { return U { i: 5 }; }\n"
        "fn part() -> P { return P { x: 1 }; }\n"
        "fn full() -> P { return P { x: 1, y: 2 }; }\n"
        "fn rd(p: P) -> i32 { return p.x; }\n"
        "fn via(q: ref P) -> i32 { return q.y; }\n"
        "fn sum(a: P) -> i32 { return a.x + a.y; }\n"
        "fn wr(v: i32) -> i32 {\n"
        "    var l: P = P { x: v, y: 3 };\n"
        "    l.x = 5;\n"
        "    return l.x;\n"
        "}\n";
    FileId f = srcmap_add(s->map, "se.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

static const HirDef *find_item(const TyCtx *tc, const HirDef *const *items, uint32_t n,
                               const char *name) {
    uint32_t i;

    for (i = 0; i < n; i++)
        if (strcmp(lv_def_text(tc, items[i]), name) == 0)
            return items[i];
    return NULL;
}

static const HirExpr *ret_expr(const HirDef *fn) {
    const HirBlock *b = lv_fn_body(fn);
    const HirStmt *const *v;
    uint32_t n = 0, i;

    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++)
        if (lv_stmt_kind(v[i]) == HS_RETURN)
            return lv_stmt_cond(v[i]);
    return lv_block_tail(b);
}

static const HirExpr *let_init(const HirBlock *b, const TyCtx *tc, const char *name) {
    const HirStmt *const *v;
    uint32_t n = 0, i;

    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++) {
        const HirDef *d;

        if (lv_stmt_kind(v[i]) != HS_LET)
            continue;
        d = lv_pat_def(lv_stmt_pat(v[i]));
        if (d && strcmp(lv_def_text(tc, d), name) == 0)
            return lv_stmt_init(v[i]);
    }
    return NULL;
}

static const HirExpr *assign_lhs(const HirDef *fn, const TyCtx *tc, const char *name) {
    const HirBlock *b = lv_fn_body(fn);
    const HirStmt *const *v;
    uint32_t n = 0, i;

    v = lv_block_stmts(b, &n);
    for (i = 0; i < n; i++) {
        const HirExpr *lhs;
        const HirDef *d;

        if (lv_stmt_kind(v[i]) != HS_ASSIGN)
            continue;
        lhs = lv_stmt_cond(v[i]);
        if (!lhs || lv_expr_kind(lhs) != HX_MEMBER)
            continue;
        d = lv_expr_def(lv_expr_a(lhs));
        if (d == NULL || strcmp(lv_def_text(tc, d), name) == 0)
            return lhs;
    }
    return NULL;
}

static const char *text_of(EmitCx *cx, const HirExpr *e) {
    return e ? ex_struct(cx, e) : NULL;
}

static void eq(const char *got, const char *want) {
    if (got == NULL) {
        fprintf(stderr, "%s: expression emission returned NULL, want \"%s\"\n", __FILE__, want);
        sc_fails++;
        return;
    }
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "%s: expression\n  got  %s\n  want %s\n", __FILE__, got, want);
        sc_fails++;
    }
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    const HirDef *const *items;
    const HirDef *p_d, *u_d, *ulit_d, *part_d, *full_d, *rd_d, *via_d, *sum_d, *wr_d;
    const char *ptag, *utag;
    Arena *a;
    LayoutModel m;
    TargetCfg tcfg;
    Cw *w;
    EmitCx cx;
    char want[400];
    Tc *tc;
    uint32_t n = 0;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    (void)prelude_load(s);
    u = load(s);
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    tc = tc_for_sema(s);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    tctx = tc->tctx;

    items = lv_unit_items(u, &n);
    CHECK_EQ_INT(n, 9);
    p_d = find_item(tctx, items, n, "P");
    u_d = find_item(tctx, items, n, "U");
    ulit_d = find_item(tctx, items, n, "ulit");
    part_d = find_item(tctx, items, n, "part");
    full_d = find_item(tctx, items, n, "full");
    rd_d = find_item(tctx, items, n, "rd");
    via_d = find_item(tctx, items, n, "via");
    sum_d = find_item(tctx, items, n, "sum");
    wr_d = find_item(tctx, items, n, "wr");
    CHECK(p_d && u_d && ulit_d && part_d && full_d && rd_d && via_d && sum_d && wr_d);
    if (!(p_d && u_d && ulit_d && part_d && full_d && rd_d && via_d && sum_d && wr_d))
        return 1;

    a = arena_new();
    tcfg_host(&tcfg);
    layout_model_from(&tcfg, &m);

    w = cw_new(a, NULL, "se.craft", false);
    ctype_bind(w, tctx, "se.craft");
    cw_set_model(w, &m);
    memset(&cx, 0, sizeof cx);
    cx.arena = a;
    cx.tc = tc;
    cx.tctx = tctx;
    cx.model = &m;
    cx.w = w;
    cx.mg = mg_new(a);

    ptag = ctype_adt_tag(w, lv_def_type(p_d));
    utag = ctype_adt_tag(w, lv_def_type(u_d));
    CHECK(ptag && utag);
    if (!(ptag && utag))
        return 1;


    snprintf(want, sizeof want, "((%s){ .x = 1, .y = 2 })", ptag);
    eq(text_of(&cx, ret_expr(full_d)), want);

    /* an omitted struct field is zero-initialised explicitly */
    snprintf(want, sizeof want, "((%s){ .x = 1, .y = 0 })", ptag);
    eq(text_of(&cx, ret_expr(part_d)), want);

    /* a union names only the supplied member */
    snprintf(want, sizeof want, "((%s){ .i = 5 })", utag);
    eq(text_of(&cx, ret_expr(ulit_d)), want);

    /* a field of a value is `.`, a field of a pointer/borrow is `->` */
    eq(text_of(&cx, ret_expr(rd_d)), "(p_p).x");
    eq(text_of(&cx, ret_expr(via_d)), "(p_q)->y");

    /* a supplied value is emitted through the C name, not the source spelling */
    snprintf(want, sizeof want, "((%s){ .x = p_v, .y = 3 })", ptag);
    eq(text_of(&cx, let_init(lv_fn_body(wr_d), tctx, "l")), want);

    /* the assignment target is a field lvalue */
    eq(text_of(&cx, assign_lhs(wr_d, tctx, "l")), "(l_l).x");

    /* anything not claimed is left to the caller */
    CHECK(text_of(&cx, ret_expr(sum_d)) == NULL);

    sema_free(s);
    arena_free(a);
    TEST_MAIN_END()
}
