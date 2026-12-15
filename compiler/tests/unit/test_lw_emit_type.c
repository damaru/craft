#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include <stdio.h>
#include <stdlib.h>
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

/* n11: aggregate definitions and aggregate expressions.  Build a real typed
   unit and read it back only through lv_*; the emitted C is the assertion. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "struct Outer { inner: Inner, tag: i32 }\n"
        "struct Inner { a: i32, b: i32 }\n"
        "union Bits { i: u32, f: f32 }\n"
        "enum Shape { Dot, Circle(i32), Rect(i32, i32) }\n"
        "enum Color { Red, Green }\n"
        "struct Holder { xs: []i32, o: Outer }\n"
        "fn pair(t: (i32, i32)) -> i32 { return t.0; }\n"
        "fn mk(n: i32) -> Outer {\n"
        "    const i: Inner = Inner { a: n, b: 2 };\n"
        "    return Outer { inner: i, tag: n };\n"
        "}\n"
        "fn sel(o: Outer) -> i32 { return o.inner.a; }\n"
        "fn circ(n: i32) -> Shape { return Shape.Circle(n); }\n"
        "fn rect(n: i32) -> Shape { return Shape.Rect(n, n); }\n"
        "fn dot() -> Shape { return Shape.Dot; }\n"
        "fn red() -> Color { return Color.Red; }\n";
    FileId f = srcmap_add(s->map, "et.sc", src, strlen(src));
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

static const char *has(const char *hay, const char *needle) {
    const char *p = strstr(hay, needle);

    if (p == NULL) {
        fprintf(stderr, "%s: missing emitted text:\n  %s\n", __FILE__, needle);
        sc_fails++;
    }
    return p;
}

static void eq(const char *got, const char *want) {
    if (got == NULL) {
        fprintf(stderr, "%s: expression emission returned false, want \"%s\"\n", __FILE__, want);
        sc_fails++;
        return;
    }
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "%s: expression\n  got  %s\n  want %s\n", __FILE__, got, want);
        sc_fails++;
    }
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

/* LE-C2: every expression — including a payload value or a struct-literal
   field — is spelled by the one dispatcher, emit_text.  It returns the text,
   so the case copies it into a buffer the eq() calls below can read. */
static char ex_buf[512];

static void expr_of(EmitCx *cx, const HirExpr *e) {
    const char *s = emit_text(cx, e);

    if (!s) {
        ex_buf[0] = 0;
        eq(s, "<expr>");
        return;
    }
    snprintf(ex_buf, sizeof ex_buf, "%s", s);
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    const HirDef *const *items;
    const HirDef *outer_d, *inner_d, *bits_d, *shape_d, *color_d, *holder_d;
    const HirDef *pair_d, *mk_d, *sel_d, *circ_d, *rect_d, *dot_d, *red_d;
    const char *outer, *inner, *bits, *shape, *color;
    Arena *a;
    LayoutModel m;
    TargetCfg tcfg;
    Cw *w;
    EmitCx cx;
    char *text;
    uint32_t n = 0;

    memset(&o, 0, sizeof o);
    o.plugins = &typeck_plugin;
    o.nplugins = 1;
    s = sema_new(&o);
    (void)prelude_load(s);
    u = load(s);
    CHECK_EQ_INT(unit_process(s, u), 0);
    CHECK_EQ_INT(sema_check_unit(s, u), 0);
    CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
    tctx = tc_for_sema(s)->tctx;

    items = lv_unit_items(u, &n);
    CHECK_EQ_INT(n, 13);
    outer_d = find_item(tctx, items, n, "Outer");
    inner_d = find_item(tctx, items, n, "Inner");
    bits_d = find_item(tctx, items, n, "Bits");
    shape_d = find_item(tctx, items, n, "Shape");
    color_d = find_item(tctx, items, n, "Color");
    holder_d = find_item(tctx, items, n, "Holder");
    pair_d = find_item(tctx, items, n, "pair");
    mk_d = find_item(tctx, items, n, "mk");
    sel_d = find_item(tctx, items, n, "sel");
    circ_d = find_item(tctx, items, n, "circ");
    rect_d = find_item(tctx, items, n, "rect");
    dot_d = find_item(tctx, items, n, "dot");
    red_d = find_item(tctx, items, n, "red");
    CHECK(outer_d && inner_d && bits_d && shape_d && color_d && holder_d);
    CHECK(pair_d && mk_d && sel_d && circ_d && rect_d && dot_d && red_d);

    a = arena_new();
    tcfg_host(&tcfg);
    layout_model_from(&tcfg, &m);
    w = cw_new(a, NULL, "et.sc", false);
    ctype_bind(w, tctx, "et.sc");
    cw_set_model(w, &m);
    memset(&cx, 0, sizeof cx);
    cx.arena = a;
    cx.tc = tc_for_sema(s);         /* def_text: the spelling emit_name prefixes */
    cx.tctx = tctx;
    cx.model = &m;
    cx.w = w;
    cx.mg = mg_new(a);

    outer = ctype_adt_tag(w, lv_def_type(outer_d));
    inner = ctype_adt_tag(w, lv_def_type(inner_d));
    bits = ctype_adt_tag(w, lv_def_type(bits_d));
    shape = ctype_adt_tag(w, lv_def_type(shape_d));
    color = ctype_adt_tag(w, lv_def_type(color_d));
    CHECK(outer && inner && bits && shape && color);
    if (!(outer && inner && bits && shape && color))
        return 1;

    CHECK(emit_type_defs(&cx, u));
    text = render(w);

    /* ---- typedef shapes ---- */
    {
        char buf[256];

        snprintf(buf, sizeof buf, "typedef struct %s {\n", inner);
        has(text, buf);
        snprintf(buf, sizeof buf, "typedef struct %s {\n", outer);
        has(text, buf);
        snprintf(buf, sizeof buf, "    %s inner;\n", inner);
        has(text, buf);
        has(text, "    int32_t tag;\n");

        snprintf(buf, sizeof buf, "typedef union %s {\n", bits);
        has(text, buf);

        snprintf(buf, sizeof buf, "typedef struct %s {\n    uint8_t tag;\n    union {\n", shape);
        has(text, buf);
        snprintf(buf, sizeof buf, "        int32_t Circle;\n");
        has(text, buf);
        has(text, "        sc_tuple_2_i32_i32 Rect;\n");

        snprintf(buf, sizeof buf, "typedef enum %s {\n", color);
        has(text, buf);
        /* ISS-176: every C member carries its discriminant, even when the
           source wrote none, so C's implicit numbering is never the value. */
        snprintf(buf, sizeof buf,
                 "    %s_Red = 0,\n    %s_Green = 1\n} %s;\n",
                 color, color, color);
        has(text, buf);

        /* the slice field pulls in its deterministic typedef */
        has(text, "typedef struct { int32_t *ptr; size_t len; } sc_slice_i32;\n");
        snprintf(buf, sizeof buf, "    sc_slice_i32 xs;\n");
        has(text, buf);

        /* a forward declaration exists for every struct/union tag */
        snprintf(buf, sizeof buf, "typedef struct %s %s;\n", outer, outer);
        has(text, buf);
    }

    /* ---- dependency order: Inner is defined before Outer even though Outer
       is declared first in the source ---- */
    {
        char bi[256], bo[256];
        const char *pi, *po;

        snprintf(bi, sizeof bi, "typedef struct %s {\n", inner);
        snprintf(bo, sizeof bo, "typedef struct %s {\n", outer);
        pi = strstr(text, bi);
        po = strstr(text, bo);
        CHECK(pi && po && pi < po);
    }

    /* ---- layout assertions for Outer: sizeof 12, align 4, offsets 0 and 8 ---- */
    {
        char buf[300];

        snprintf(buf, sizeof buf, "(sizeof(%s) == 12)", outer);
        has(text, buf);
        snprintf(buf, sizeof buf, "(_Alignof(%s) == 4)", outer);
        has(text, buf);
        snprintf(buf, sizeof buf, "(offsetof(%s, inner) == 0)", outer);
        has(text, buf);
        snprintf(buf, sizeof buf, "(offsetof(%s, tag) == 8)", outer);
        has(text, buf);
        snprintf(buf, sizeof buf, "(sizeof(%s) == 8)", inner);
        has(text, buf);
        /* the payload enum is a struct: size/align are asserted */
        snprintf(buf, sizeof buf, "sizeof(%s)", shape);
        has(text, buf);
        /* the bare enum has no portable width, so no size check mentions it */
        snprintf(buf, sizeof buf, "sizeof(%s)", color);
        CHECK(strstr(text, buf) == NULL);
    }

    /* ---- struct literal ---- */
    {
        const HirBlock *b = lv_fn_body(mk_d);
        char want[400];

        expr_of(&cx, let_init(b, tctx, "i"));
        snprintf(want, sizeof want, "((%s){ .a = p_n, .b = 2 })", inner);
        eq(ex_buf, want);

        expr_of(&cx, ret_expr(mk_d));
        snprintf(want, sizeof want, "((%s){ .inner = l_i, .tag = p_n })", outer);
        eq(ex_buf, want);
    }

    /* ---- struct field access and tuple-field access ---- */
    {

        expr_of(&cx, ret_expr(sel_d));
        eq(ex_buf, "((p_o).inner).a");

        expr_of(&cx, ret_expr(pair_d));
        eq(ex_buf, "(p_t).f0");
    }

    /* ---- enum variant construction, with and without a payload ---- */
    {
        char want[500];

        expr_of(&cx, ret_expr(circ_d));
        snprintf(want, sizeof want,
                 "((%s){ .tag = (uint8_t)1, .payload = { .Circle = p_n } })",
                 shape);
        eq(ex_buf, want);

        expr_of(&cx, ret_expr(rect_d));
        snprintf(want, sizeof want,
                 "((%s){ .tag = (uint8_t)2, .payload = { .Rect = { .f0 = p_n, .f1 = p_n } } })",
                 shape);
        eq(ex_buf, want);

        expr_of(&cx, ret_expr(dot_d));
        snprintf(want, sizeof want, "((%s){ .tag = (uint8_t)0 })", shape);
        eq(ex_buf, want);

        expr_of(&cx, ret_expr(red_d));
        snprintf(want, sizeof want, "((%s)%s_Red)", color, color);
        eq(ex_buf, want);
    }

    free(text);
    sema_free(s);
    arena_free(a);
    TEST_MAIN_END()
}
