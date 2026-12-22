#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct_int.h"
#include "sema/sema.h"
#include "syntax/ast_priv.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FileId add_file(Sema *s, const char *path, const char *src) {
    return srcmap_add(s->map, path, src, strlen(src));
}

static const Node *parse_cat(Sema *s, FileId f, ParseCat cat) {
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);
    ParseOpts po;

    memset(&po, 0, sizeof po);
    if (nerr)
        return NULL;
    return parse_tokens(s->ast, tv.v, tv.n - (tv.n ? 1u : 0u), cat, 0, &po);
}

static CtVal *mk_tok(Sema *s, const Node *n, ParseCat cat, FileId f, uint32_t off) {
    CtVal *v = arena_alloc(s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = CV_TOKEN;
    v->as.tok.node = n;
    v->as.tok.cat = cat;
    v->as.tok.pos = (Pos){ f, off };
    return v;
}

static Node *mk_node(Sema *s, NodeKind k, FileId f, uint32_t lo, uint32_t hi) {
    return ast_alloc(s->ast, k, (Span){ f, lo, hi });
}

static Node *mk_splice(Sema *s, FileId f, const char *name) {
    Node *n = mk_node(s, NK_SPLICE, f, 0, 1);

    n->name = intern(s->in, name, strlen(name));
    return n;
}

static const Node *run(Sema *s, const Node *tmpl, const CtSpliceBind *b, size_t nb,
                       ParseCat cat, bool in_quote) {
    CtSpliceEnv env;

    memset(&env, 0, sizeof env);
    env.cat = cat;
    env.in_quote = in_quote;
    return ct_splice_instantiate(s, tmpl, b, nb, &env);
}

static char *diag_text(Sema *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(s->diags, f, false);
    fclose(f);
    return buf;
}

static CtSpliceBind *mk_binds(Sema *s, const char *name, const CtVal *v) {
    CtSpliceBind *b = arena_alloc(s->arena, sizeof *b);

    memset(b, 0, sizeof *b);
    b->name = intern(s->in, name, strlen(name));
    b->val = v;
    return b;
}

/* Expression `$e` and type `$t` in one template; result shape and spans. */
static void test_expr_type(void) {
    Sema *s = sema_new(NULL);
    FileId qf = add_file(s, "q.craft", "const X: $t = 1 * $e;\n");
    FileId cf = add_file(s, "call.craft", "a + b");
    FileId tf = add_file(s, "ty.craft", "i32");
    const Node *expr = parse_cat(s, cf, PC_EXPR);
    const Node *ty = parse_cat(s, tf, PC_TYPE);
    CtVal *ev, *tv;
    CtSpliceBind *b;
    CtSpliceEnv env;
    Node *lit, *espl, *bin, *tspl, *tmpl;
    const Node *out, *out2;

    CHECK(expr && expr->kind == NK_BINARY);
    CHECK(ty && ty->kind == NK_PATH);
    ev = mk_tok(s, expr, PC_EXPR, cf, 0);
    tv = mk_tok(s, ty, PC_TYPE, tf, 0);

    lit = mk_node(s, NK_INT, qf, 0, 1);
    lit->name = intern(s->in, "1", 1);
    lit->val = 1;
    espl = mk_splice(s, qf, "e");
    bin = mk_node(s, NK_BINARY, qf, 0, 9);
    bin->aux = BIN_MUL;
    bin->a = lit;
    bin->b = espl;
    tspl = mk_splice(s, qf, "t");
    tmpl = mk_node(s, NK_CONST, qf, 0, 17);
    tmpl->name = intern(s->in, "X", 1);
    tmpl->a = tspl;
    tmpl->b = bin;

    memset(&env, 0, sizeof env);
    env.cat = PC_ITEM;
    env.in_quote = true;
    b = arena_alloc(s->arena, 2 * sizeof *b);
    memset(b, 0, 2 * sizeof *b);
    b[0].name = intern(s->in, "e", 1);
    b[0].val = ev;
    b[1].name = intern(s->in, "t", 1);
    b[1].val = tv;
    out = ct_splice_instantiate(s, tmpl, b, 2, &env);

    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK(out != NULL && out != tmpl);
    if (!out)
        goto done;
    CHECK_EQ_INT(out->kind, NK_CONST);
    CHECK_EQ_INT(out->id != tmpl->id, 1);
    CHECK(out->a == ty);                       /* first use is inserted as is */
    CHECK_EQ_INT(out->a->span.file, tf);       /* spliced node keeps the call-site span */
    CHECK(out->b && out->b->kind == NK_BINARY);
    CHECK(out->b->a && out->b->a->kind == NK_INT);
    CHECK_EQ_INT(out->b->a->val, 1);
    CHECK_EQ_INT(out->b->a->id != lit->id, 1); /* template child is a fresh clone */
    CHECK_EQ_INT(out->b->a->span.file, qf);    /* template-written node keeps the quote span */
    CHECK(out->b->b == expr);
    CHECK_EQ_INT(out->b->b->span.file, cf);

    /* the template itself is never mutated */
    CHECK_EQ_INT(tmpl->a->kind, NK_SPLICE);
    CHECK_EQ_INT(tmpl->b->b->kind, NK_SPLICE);

    out2 = ct_splice_instantiate(s, tmpl, b, 2, &env);
    CHECK(out2 != NULL && out2 != out);
    CHECK_EQ_INT(out2->id != out->id, 1);
    CHECK_EQ_INT(out2->b->a->id != out->b->a->id, 1); /* a second use clones the template */
    CHECK(out2->a == ty);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);

done:
    sema_free(s);
}

/* A `decl` splice in item position expands to its elements. */
static void test_item(void) {
    Sema *s = sema_new(NULL);
    FileId qf = add_file(s, "q.craft", "$d\n");
    FileId ifile = add_file(s, "items.craft", "const Y: i32 = 1;\n");
    const Node *items = parse_cat(s, ifile, PC_ITEMS);
    CtVal *dv;
    CtSpliceBind *b;
    const Node *elems[1];
    Node *seq, *spl;
    const Node *out;

    CHECK(items && items->kind == NK_SEQ && items->list.n == 1);
    dv = mk_tok(s, items, PC_ITEMS, ifile, 0);
    b = mk_binds(s, "d", dv);

    spl = mk_splice(s, qf, "d");
    seq = mk_node(s, NK_SEQ, qf, 0, 1);
    elems[0] = spl;
    seq->list = (NodeList){ elems, 1 };

    out = run(s, seq, b, 1, PC_ITEMS, true);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK(out != NULL && out->kind == NK_SEQ);
    if (out) {
        CHECK_EQ_INT(out->list.n, 1);
        CHECK(out->list.v[0] && out->list.v[0]->kind == NK_CONST);
        CHECK_EQ_INT(out->list.v[0]->span.file, ifile);
    }
    sema_free(s);
}

static void test_unbound(void) {
    Sema *s = sema_new(NULL);
    FileId qf = add_file(s, "q.craft", "$e\n");
    Node *spl = mk_splice(s, qf, "e");
    const Node *out = run(s, spl, NULL, 0, PC_EXPR, true);
    char *d = diag_text(s);

    CHECK(out == NULL);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
    CHECK(strstr(d, "E604") != NULL);
    CHECK(strstr(d, "$e") != NULL);
    free(d);
    sema_free(s);
}

static void test_wrong_category(void) {
    Sema *s = sema_new(NULL);
    FileId qf = add_file(s, "q.craft", "const X: $t = 1;\n");
    FileId cf = add_file(s, "call.craft", "a + b");
    const Node *expr = parse_cat(s, cf, PC_EXPR);
    CtVal *ev = mk_tok(s, expr, PC_EXPR, cf, 0);
    CtSpliceBind *b = mk_binds(s, "t", ev);
    Node *tspl = mk_splice(s, qf, "t");
    Node *one = mk_node(s, NK_INT, qf, 0, 1);
    Node *tmpl = mk_node(s, NK_CONST, qf, 0, 14);
    const Node *out;
    char *d;

    one->name = intern(s->in, "1", 1);
    one->val = 1;
    tmpl->name = intern(s->in, "X", 1);
    tmpl->a = tspl;
    tmpl->b = one;

    out = run(s, tmpl, b, 1, PC_ITEM, true);
    d = diag_text(s);
    CHECK(out == NULL);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
    CHECK(strstr(d, "E604") != NULL);
    CHECK(strstr(d, "$t") != NULL);
    CHECK(strstr(d, "expects a type") != NULL);
    free(d);
    sema_free(s);
}

static void test_outside_quote(void) {
    Sema *s = sema_new(NULL);
    FileId qf = add_file(s, "q.craft", "$e\n");
    FileId cf = add_file(s, "call.craft", "a + b");
    const Node *expr = parse_cat(s, cf, PC_EXPR);
    CtVal *ev = mk_tok(s, expr, PC_EXPR, cf, 0);
    CtSpliceBind *b = mk_binds(s, "e", ev);
    Node *spl = mk_splice(s, qf, "e");
    const Node *out = run(s, spl, b, 1, PC_EXPR, false);
    char *d = diag_text(s);

    CHECK(out == NULL);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
    CHECK(strstr(d, "E604") != NULL);
    CHECK(strstr(d, "outside a quote") != NULL);
    free(d);
    sema_free(s);
}

int main(void) {
    test_expr_type();
    test_item();
    test_unbound();
    test_wrong_category();
    test_outside_quote();
    TEST_MAIN_END();
}
