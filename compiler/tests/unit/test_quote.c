#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct_int.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Node *parse_quote(Sema *s, const char *src, FileId *file) {
    ParseOpts po;
    TokVec tv;
    unsigned nerr = 0;

    *file = srcmap_add(s->map, "t.craft", src, strlen(src));
    tv = lex_file(s->ast, *file, &nerr);
    memset(&po, 0, sizeof po);
    po.splices = true;
    return parse_tokens(s->ast, tv.v, tv.n, PC_EXPR, 0, &po);
}

static char *render(Sema *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(s->diags, f, false);
    fclose(f);
    return buf;
}

int main(void) {
    /* (a) an expression template parses and builds an HX expression. */
    {
        Sema *s = sema_new(NULL);
        FileId f;
        const Node *q = parse_quote(s, "quote { 1 + 2 }", &f);
        CtQuoteCache *cache = NULL;
        const Node *tmpl;
        HirExpr *e;

        CHECK(q && q->kind == NK_QUOTE && q->a && q->a->kind == NK_TOKTREE);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);

        tmpl = ct_quote_template(s, &cache, q, PC_EXPR, (Pos){ f, 0 });
        CHECK(tmpl != NULL);
        CHECK(tmpl && tmpl->kind == NK_BINARY);
        e = tmpl ? hir_expr(s, NULL, UINT32_MAX, tmpl) : NULL;
        CHECK(e != NULL);
        CHECK_EQ_INT(e ? e->kind : 0, HX_BINARY);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
        sema_free(s);
    }

    /* (b) the same expression template in type position is E605; a real type
     * template yields a type. */
    {
        Sema *s = sema_new(NULL);
        FileId f;
        const Node *q = parse_quote(s, "quote { 1 + 2 }", &f);
        CtQuoteCache *cache = NULL;

        CHECK(ct_quote_template(s, &cache, q, PC_TYPE, (Pos){ f, 0 }) == NULL);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
        sema_free(s);
    }
    {
        Sema *s = sema_new(NULL);
        FileId f;
        const Node *q = parse_quote(s, "quote { u32 }", &f);
        CtQuoteCache *cache = NULL;
        const Node *tmpl = ct_quote_template(s, &cache, q, PC_TYPE, (Pos){ f, 0 });

        CHECK(tmpl != NULL);
        CHECK(tmpl && tmpl->kind == NK_PATH);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
        sema_free(s);
    }

    /* (c) caching: the same (tree, category) parses once and is reused. */
    {
        Sema *s = sema_new(NULL);
        FileId f;
        const Node *q = parse_quote(s, "quote { 1 + 2 }", &f);
        CtQuoteCache *cache = NULL;
        CtQuoteCache *other = NULL;
        const Node *a = ct_quote_template(s, &cache, q, PC_EXPR, (Pos){ f, 0 });
        const Node *b = ct_quote_template(s, &cache, q, PC_EXPR, (Pos){ f, 0 });
        const Node *c = ct_quote_template(s, &other, q, PC_EXPR, (Pos){ f, 0 });

        CHECK(a != NULL && b != NULL && c != NULL);
        CHECK(a == b);                          /* cache hit */
        CHECK(a != c);                          /* a fresh cache reparses */
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
        sema_free(s);
    }

    /* (d) E605 names the expected category and the spliced position. */
    {
        Sema *s = sema_new(NULL);
        FileId f;
        const Node *q = parse_quote(s, "quote { 1 + 2 }", &f);
        CtQuoteCache *cache = NULL;
        char *text;

        CHECK(ct_quote_template(s, &cache, q, PC_TYPE, (Pos){ f, 8 }) == NULL);
        text = render(s);
        CHECK(strstr(text, "error: E605:") != NULL);
        CHECK(strstr(text, "type") != NULL);
        CHECK(strstr(text, "t.craft:1:9") != NULL);
        /* The failed (tree, category) is cached too: no second diagnostic. */
        CHECK(ct_quote_template(s, &cache, q, PC_TYPE, (Pos){ f, 8 }) == NULL);
        CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
        free(text);
        sema_free(s);
    }

    /* The shared element boundary reports the splice element index. */
    {
        Sema *s = sema_new(NULL);
        FileId f = srcmap_add(s->map, "e.craft", "1 + 2", 5);
        unsigned nerr = 0;
        TokVec tv = lex_file(s->ast, f, &nerr);
        char *text;

        CHECK(ct_quote_parse_toks(s, tv.v, tv.n - 1, PC_TYPE, (Pos){ f, 0 }, 2) == NULL);
        text = render(s);
        CHECK(strstr(text, "E605") != NULL);
        CHECK(strstr(text, "element 2") != NULL);
        free(text);
        sema_free(s);
    }

    TEST_MAIN_END()
}
