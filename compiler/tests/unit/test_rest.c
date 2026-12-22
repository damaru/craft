#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct_int.h"
#include "ct/rest.h"
#include "ct/token_int.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/ast_priv.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HirUnit *load(Sema *s, const char *src) {
    FileId f = srcmap_add(s->map, "u.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = (Node *)parse_file(s->ast, f, &po);
    u->scope = scope_new(s, NULL, 1);
    return u;
}

static HirDef *def(Sema *s, HirUnit *u, const char *name) {
    return scope_lookup(u->scope, intern(s->in, name, strlen(name)), 0, UINT32_MAX);
}

static CtRestArg arg(Sema *s, const char *src, uint32_t *off) {
    FileId f = srcmap_add(s->map, "a.craft", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);
    CtRestArg a;

    memset(&a, 0, sizeof a);
    a.toks.v = tv.v;
    a.toks.n = tv.n ? tv.n - 1 : 0;
    a.pos = (Pos){ f, 0 };
    (void)off;
    return a;
}

static char *diag_text(Sema *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(s->diags, f, false);
    fclose(f);
    return buf;
}

static int count_str(const char *text, const char *pat) {
    int n = 0;
    size_t pl = strlen(pat);

    for (const char *p = text; (p = strstr(p, pat)) != NULL; p += pl)
        n++;
    return n;
}

static HirExpr *tail(Sema *s, HirUnit *u, const char *name) {
    HirDef *d = def(s, u, name);

    return d && d->as.fn.body ? d->as.fn.body->tail : NULL;
}

int main(void) {
    /* Zero arguments binds an empty []expr and .len is zero. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "comptime fn count(xs: ...expr) -> usize { xs.len }\n");
        CtCtx *cx;
        HirDef *fn;
        const CtVal *sl, *v = NULL;

        ct_install(s);
        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        fn = def(s, u, "count");
        CHECK(fn && fn->kind == DK_CTFN && fn->as.fn.params.n == 1);
        cx = ct_ctx_new(s, u, u->scope, UINT32_MAX);
        sl = ct_rest_bind(cx, fn->as.fn.params.v[0], NULL, 0, (Pos){ u->file, 0 });
        CHECK(sl && sl->k == CV_SLICE && sl->as.arr.n == 0);
        CHECK_EQ_INT(ct_eval_expr_ct(cx, tail(s, u, "count"), &v), 0);
        CHECK(v && v->k == CV_INT && v->as.i == 0);
        sema_free(s);
    }

    /* Two arguments bind in order in the declared category. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "comptime fn pick(xs: ...expr) -> i32 { xs[1] }\n"
                            "comptime fn first(xs: ...expr) -> i32 { xs[0] }\n");
        CtCtx *cx;
        HirDef *fn;
        CtRestArg args[2];
        const CtVal *sl, *v = NULL;
        NodeList nl;
        Sb b = { 0 };
        uint32_t off = 0;

        ct_install(s);
        CHECK_EQ_INT(unit_process(s, u), 0);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 0);
        fn = def(s, u, "pick");
        cx = ct_ctx_new(s, u, u->scope, UINT32_MAX);
        args[0] = arg(s, "1", &off);
        args[1] = arg(s, "a + b", &off);
        sl = ct_rest_bind(cx, fn->as.fn.params.v[0], args, 2, (Pos){ u->file, 0 });
        CHECK(sl && sl->k == CV_SLICE && sl->as.arr.n == 2);
        CHECK(sl && sl->as.arr.v[0].k == CV_TOKEN && sl->as.arr.v[1].k == CV_TOKEN);
        CHECK(sl && sl->as.arr.v[0].as.tok.node &&
              sl->as.arr.v[0].as.tok.node->kind == NK_INT);
        CHECK(sl && sl->as.arr.v[1].as.tok.node &&
              sl->as.arr.v[1].as.tok.node->kind == NK_BINARY);
        CHECK_EQ_INT(ct_eval_expr_ct(cx, tail(s, u, "pick"), &v), 0);
        CHECK(v && v->k == CV_TOKEN);
        sb_init(&b);
        ct_tok_text(&b, s->ast, v);
        CHECK_EQ_STR(sb_str(&b), "a + b");
        sb_free(&b);
        CHECK(ct_rest_bind(cx, def(s, u, "first")->as.fn.params.v[0],
                           args, 2, (Pos){ u->file, 0 }) != NULL);
        CHECK_EQ_INT(ct_eval_expr_ct(cx, tail(s, u, "first"), &v), 0);
        CHECK(v && v->k == CV_TOKEN);
        sb_init(&b);
        ct_tok_text(&b, s->ast, v);
        CHECK_EQ_STR(sb_str(&b), "1");
        sb_free(&b);
        /* Sequence splice yields the bound nodes in order. */
        CHECK_EQ_INT(ct_rest_splice(s, sl, PC_ARGS, (Pos){ u->file, 0 }, &nl), 0);
        CHECK_EQ_INT(nl.n, 2);
        CHECK(nl.v[0] && nl.v[0]->kind == NK_INT);
        CHECK(nl.v[1] && nl.v[1]->kind == NK_BINARY);
        /* Zero elements splice to an empty sequence. */
        CHECK_EQ_INT(ct_rest_splice(s, NULL, PC_ARGS, (Pos){ u->file, 0 }, &nl), 0);
        CHECK_EQ_INT(nl.n, 0);
        sema_free(s);
    }

    /* A wrong-category argument is E605 naming its index. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "comptime fn bad(xs: ...type) -> i32 { 0 }\n");
        CtCtx *cx;
        HirDef *fn;
        CtRestArg args[2];
        const CtVal *sl;
        char *text;
        uint32_t off = 0;

        ct_install(s);
        CHECK_EQ_INT(unit_process(s, u), 0);
        fn = def(s, u, "bad");
        cx = ct_ctx_new(s, u, u->scope, UINT32_MAX);
        args[0] = arg(s, "i32", &off);
        args[1] = arg(s, "1 + 2", &off);
        sl = ct_rest_bind(cx, fn->as.fn.params.v[0], args, 2, (Pos){ u->file, 0 });
        text = diag_text(s);
        CHECK(sl == NULL);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);
        CHECK(strstr(text, "E605") != NULL);
        CHECK(strstr(text, "splice element 1") != NULL);
        free(text);
        sema_free(s);
    }

    /* A non-last rest parameter in a comptime fn is E117 exactly once. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "comptime fn bad(xs: ...token, y: u32) -> i32 { return 0; }\n");
        char *text;

        ct_install(s);
        (void)unit_process(s, u);
        text = diag_text(s);
        CHECK_EQ_INT(count_str(text, "E117"), 1);
        free(text);
        sema_free(s);
    }

    /* A run-time fn rest parameter is M1's E117 and is not repeated. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "fn bad(xs: ...token, y: u32) -> i32 { return 0; }\n");
        char *text;

        ct_install(s);
        (void)unit_process(s, u);
        text = diag_text(s);
        CHECK_EQ_INT(count_str(text, "E117"), 1);
        free(text);
        sema_free(s);
    }

    /* A requirement operation rest parameter is E117 exactly once. */
    {
        Sema *s = sema_new(NULL);
        HirUnit *u = load(s, "requirement R { fn op(xs: ...token); }\n");
        char *text;

        ct_install(s);
        (void)unit_process(s, u);
        text = diag_text(s);
        CHECK_EQ_INT(count_str(text, "E117"), 1);
        free(text);
        sema_free(s);
    }

    TEST_MAIN_END()
}
