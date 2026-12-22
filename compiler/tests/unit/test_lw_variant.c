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

/* n1a: enum variant construction and variant pattern tests.  A real typed
   unit is built through resolve + typeck and read back only through lv_*;
   the emitted C text is the assertion. */

static HirUnit *load(Sema *s) {
    static const char *const src =
        "enum S { A, B(i32) }\n"
        "fn va() -> S { return S.A; }\n"
        "fn vb(n: i32) -> S { return S.B(n); }\n"
        "fn f(s: S) -> i32 { return match s { S.A => 2, S.B(n) => n }; }\n"
        "fn gi(n: i32) -> i32 { return match n { 1 => 10, _ => 20 }; }\n";
    FileId f = srcmap_add(s->map, "variant.craft", src, strlen(src));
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

static const HirDef *find_enum(const HirUnit *u, const TyCtx *tc,
                               const char *name) {
    const HirDef *const *v;
    uint32_t n;

    v = lv_unit_items(u, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_def_kind(v[i]) == DK_ENUM &&
            strcmp(lv_def_text(tc, v[i]), name) == 0)
            return v[i];
    return NULL;
}

static const HirExpr *ret_expr(const HirDef *fn) {
    const HirBlock *b = lv_fn_body(fn);
    const HirStmt *const *v;
    uint32_t n = 0;

    v = lv_block_stmts(b, &n);
    for (uint32_t i = 0; i < n; i++)
        if (lv_stmt_kind(v[i]) == HS_RETURN)
            return lv_stmt_cond(v[i]);
    return lv_block_tail(b);
}

static Cw *setup(Arena *a, Sema *s, Tc *tc, LayoutModel *m,
                 const HirUnit *u, const HirDef *fn, EmitCx *cx) {
    Cw *w = cw_new(a, s->map, "variant.craft", false);

    ctype_bind(w, tc->tctx, "variant.craft");
    cw_set_model(w, m);
    memset(cx, 0, sizeof *cx);
    cx->w = w;
    cx->tc = tc;
    cx->tctx = tc->tctx;
    cx->u = u;
    cx->fn = fn;
    cx->arena = a;
    cx->model = m;
    return w;
}

int main(void) {
    SemaOpts o;
    Sema *s;
    HirUnit *u;
    TyCtx *tctx;
    Tc *tc;
    const HirDef *en, *fn;
    const Type *et;
    const char *tag;
    Arena *a;
    LayoutModel mmod;
    TargetCfg cfg;
    EmitCx cx;
    Cw *w;
    char want[400];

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

    en = find_enum(u, tctx, "S");
    CHECK(en != NULL);
    et = lv_def_type(en);
    CHECK_EQ_INT(lv_ty_kind(et), TY_ADT);

    /* the mangled tag the emitted struct and the expression must share */
    fn = find_fn(u, tctx, "va");
    CHECK(fn != NULL);
    w = setup(a, s, tc, &mmod, u, fn, &cx);
    tag = ctype_adt_tag(w, et);
    CHECK(tag != NULL && tag[0] != '\0');

    /* ---- unit variant: tag only, no payload ---- */
    {
        const char *s1 = ex_variant(&cx, ret_expr(fn));

        CHECK(s1 != NULL);
        if (s1 != NULL) {
            snprintf(want, sizeof want, "((%s){ .tag = (uint8_t)0 })", tag);
            CHECK(strcmp(s1, want) == 0);
            if (strcmp(s1, want) != 0)
                fprintf(stderr, "unit variant:\n  got  %s\n  want %s\n", s1, want);
        }
    }

    /* ---- payload variant: discriminant and union member ---- */
    fn = find_fn(u, tctx, "vb");
    CHECK(fn != NULL);
    {
        const char *s1 = ex_variant(&cx, ret_expr(fn));

        CHECK(s1 != NULL);
        if (s1 != NULL) {
            snprintf(want, sizeof want,
                     "((%s){ .tag = (uint8_t)1, .payload = { .B = p_n } })", tag);
            CHECK(strcmp(s1, want) == 0);
            if (strcmp(s1, want) != 0)
                fprintf(stderr, "payload variant:\n  got  %s\n  want %s\n", s1, want);
        }
    }

    /* ---- ex_variant claims only variant expressions ---- */
    fn = find_fn(u, tctx, "gi");
    CHECK(fn != NULL);
    CHECK(ex_variant(&cx, ret_expr(fn)) == NULL);

    /* ---- variant pattern tests by discriminant, payload bound from union ---- */
    fn = find_fn(u, tctx, "f");
    CHECK(fn != NULL);
    {
        const HirExpr *m = ret_expr(fn);

        CHECK(m != NULL && lv_expr_kind(m) == HX_MATCH);
        w = setup(a, s, tc, &mmod, u, fn, &cx);
        CHECK(emit_match(&cx, m, "t0"));
        {
            char *out = render(w);

            has(out, ".tag ==");
            has(out, "((uint8_t)0)");
            has(out, "((uint8_t)1)");
            has(out, ".payload.B");
            has(out, "l_n = ");
            has(out, "l_m0_merge: ;");
            free(out);
        }
    }

    /* ---- the i32/literal path is untouched ---- */
    fn = find_fn(u, tctx, "gi");
    CHECK(fn != NULL);
    {
        const HirExpr *m = ret_expr(fn);

        CHECK(m != NULL && lv_expr_kind(m) == HX_MATCH);
        w = setup(a, s, tc, &mmod, u, fn, &cx);
        CHECK(emit_match(&cx, m, "t0"));
        {
            char *out = render(w);

            has(out, "sc_m0");
            has(out, "((int32_t)1)");
            has(out, "t0 = ");
            free(out);
        }
    }

    arena_free(a);
    sema_free(s);
    TEST_MAIN_END()
}
