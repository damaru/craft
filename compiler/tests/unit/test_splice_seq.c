#define _POSIX_C_SOURCE 200809L
#include "harness.h"

#include "ct/splice_seq.h"
#include "sema/sema.h"
#include "syntax/lexer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FileId add_file(Sema *s, const char *path, const char *src) {
    return srcmap_add(s->map, path, src, strlen(src));
}

static TokVec lex(Sema *s, FileId f) {
    unsigned nerr = 0;

    return lex_file(s->ast, f, &nerr);
}

/* A CV_TOKEN value holding the tokens of SRC, parsed or not. */
static CtVal *tok_val(Sema *s, const char *path, const char *src, int cat) {
    FileId f = add_file(s, path, src);
    TokVec tv = lex(s, f);
    CtVal *v = arena_alloc(s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = CV_TOKEN;
    v->as.tok.toks = (TokSlice){ tv.v, tv.n };
    v->as.tok.cat = cat;
    v->as.tok.pos = (Pos){ f, 0 };
    return v;
}

static CtVal *seq_val(Sema *s, const CtVal **elems, uint32_t n) {
    CtVal *v = arena_alloc(s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = CV_ARRAY;
    v->as.arr.n = n;
    if (n) {
        CtVal *a = arena_alloc(s->arena, n * sizeof *a);

        for (uint32_t i = 0; i < n; i++)
            a[i] = *elems[i];
        v->as.arr.v = a;
    }
    return v;
}

static CtSpliceBind *binds(Sema *s, const char *name, const CtVal *v) {
    CtSpliceBind *b = arena_alloc(s->arena, sizeof *b);

    memset(b, 0, sizeof *b);
    b->name = intern(s->in, name, strlen(name));
    b->val = v;
    return b;
}

static char *diag_text(Sema *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(s->diags, f, false);
    fclose(f);
    return buf;
}

/* A two-element list splice between literal call arguments. */
static void test_args_splice(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "args.craft", "a, $xs, b");
    TokVec tv = lex(s, lf);
    const CtVal *ev[2];
    CtVal *xs;
    CtSpliceBind *b;
    CtSeqResult r;

    ev[0] = tok_val(s, "x.craft", "x", PC_EXPR);
    ev[1] = tok_val(s, "y.craft", "y", PC_EXPR);
    xs = seq_val(s, ev, 2);
    b = binds(s, "xs", xs);

    r = ct_seq_comma(s, CTSEQ_ARGS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 4);
    CHECK_EQ_INT(r.drop, 0);
    CHECK_EQ_INT(r.all_spliced, 0);
    if (r.nodes.n == 4) {
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[0]->name), "a");
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[1]->name), "x");
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[2]->name), "y");
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[3]->name), "b");
    }
    sema_free(s);
}

/* The second spliced element is not an expression: E605 names its index. */
static void test_elem_category(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "args.craft", "$xs");
    TokVec tv = lex(s, lf);
    const CtVal *ev[2];
    CtVal *xs;
    CtSpliceBind *b;
    CtSeqResult r;
    char *d;

    ev[0] = tok_val(s, "x.craft", "x", PC_EXPR);
    ev[1] = tok_val(s, "bad.craft", "1 +", PC_EXPR);
    xs = seq_val(s, ev, 2);
    b = binds(s, "xs", xs);

    r = ct_seq_comma(s, CTSEQ_ARGS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    d = diag_text(s);
    CHECK(!r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
    CHECK(strstr(d, "E605") != NULL);
    CHECK(strstr(d, "element 1") != NULL);
    free(d);
    sema_free(s);
}

/* An unbound splice name is E604, not E605 (SI-010). */
static void test_unbound(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "args.craft", "$xs");
    TokVec tv = lex(s, lf);
    CtSeqResult r;
    char *d;

    r = ct_seq_comma(s, CTSEQ_ARGS, tv.v, tv.n, NULL, 0, true, (Pos){ lf, 0 });
    d = diag_text(s);
    CHECK(!r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 1);
    CHECK(strstr(d, "E604") != NULL);
    CHECK(strstr(d, "$xs") != NULL);
    free(d);
    sema_free(s);
}

/* An empty splice into the required generic parameter group drops it. */
static void test_empty_params(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "g.craft", "$gs");
    TokVec tv = lex(s, lf);
    CtVal *gs = seq_val(s, NULL, 0);
    CtSpliceBind *b = binds(s, "gs", gs);
    CtSeqResult r;

    r = ct_seq_comma(s, CTSEQ_PARAMS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 0);
    CHECK_EQ_INT(r.drop, 1);
    CHECK_EQ_INT(r.all_spliced, 1);
    sema_free(s);
}

/* `Pair($args)` with an empty splice drops the type-argument list. */
static void test_empty_type_args(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "t.craft", "$args");
    TokVec tv = lex(s, lf);
    CtVal *args = seq_val(s, NULL, 0);
    CtSpliceBind *b = binds(s, "args", args);
    CtSeqResult r;

    r = ct_seq_comma(s, CTSEQ_TYPE_ARGS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 0);
    CHECK_EQ_INT(r.drop, 1);
    sema_free(s);
}

/* A non-empty type-argument splice keeps the list. */
static void test_type_args(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "t.craft", "$args");
    TokVec tv = lex(s, lf);
    const CtVal *ev[2];
    CtVal *args;
    CtSpliceBind *b;
    CtSeqResult r;

    ev[0] = tok_val(s, "a.craft", "i32", PC_TYPE);
    ev[1] = tok_val(s, "b.craft", "u32", PC_TYPE);
    args = seq_val(s, ev, 2);
    b = binds(s, "args", args);

    r = ct_seq_comma(s, CTSEQ_TYPE_ARGS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 2);
    CHECK_EQ_INT(r.drop, 0);
    if (r.nodes.n == 2) {
        CHECK_EQ_INT(r.nodes.v[0]->kind, NK_PATH);
        CHECK_EQ_INT(r.nodes.v[1]->kind, NK_PATH);
    }
    sema_free(s);
}

/* A call-argument list may be empty: no group to drop. */
static void test_empty_args_ok(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "args.craft", "$xs");
    TokVec tv = lex(s, lf);
    CtVal *xs = seq_val(s, NULL, 0);
    CtSpliceBind *b = binds(s, "xs", xs);
    CtSeqResult r;

    r = ct_seq_comma(s, CTSEQ_ARGS, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 0);
    CHECK_EQ_INT(r.drop, 0);
    sema_free(s);
}

/* Juxtaposed statement splicing, with a literal statement in front. */
static void test_statements(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "blk.craft", "const z = 0; $ss");
    TokVec tv = lex(s, lf);
    const CtVal *ev[2];
    CtVal *ss;
    CtSpliceBind *b;
    CtSeqResult r;

    ev[0] = tok_val(s, "s1.craft", "const a = 1;", PC_STMT);
    ev[1] = tok_val(s, "s2.craft", "const b = 2;", PC_STMT);
    ss = seq_val(s, ev, 2);
    b = binds(s, "ss", ss);

    r = ct_seq_stmts(s, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 3);
    if (r.nodes.n == 3) {
        CHECK_EQ_INT(r.nodes.v[0]->kind, NK_LET);
        CHECK_EQ_INT(r.nodes.v[1]->kind, NK_LET);
        CHECK_EQ_INT(r.nodes.v[2]->kind, NK_LET);
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[1]->a->name), "a");
        CHECK_EQ_STR(node_text(s->ast, r.nodes.v[2]->a->name), "b");
    }
    sema_free(s);
}

/* Juxtaposed item splicing in a `decl` quote. */
static void test_items(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "decl.craft", "$ds");
    TokVec tv = lex(s, lf);
    const CtVal *ev[2];
    CtVal *ds;
    CtSpliceBind *b;
    CtSeqResult r;

    ev[0] = tok_val(s, "i1.craft", "const A: i32 = 1;", PC_ITEM);
    ev[1] = tok_val(s, "i2.craft", "const B: i32 = 2;", PC_ITEM);
    ds = seq_val(s, ev, 2);
    b = binds(s, "ds", ds);

    r = ct_seq_items(s, tv.v, tv.n, b, 1, true, (Pos){ lf, 0 });
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 2);
    CHECK_EQ_INT(r.all_spliced, 1);
    if (r.nodes.n == 2) {
        CHECK_EQ_INT(r.nodes.v[0]->kind, NK_CONST);
        CHECK_EQ_INT(r.nodes.v[1]->kind, NK_CONST);
    }
    sema_free(s);
}

/* A whole item that arrives as an already-parsed node with no token run is
 * already syntax: the cloned element keeps the origin it was parsed with
 * (CM-H3).  push_node_as cloned with n->org and then push_node cloned the
 * clone with 0, so the element lost its expansion stamp -- and with it the
 * hygiene and the "in expansion of" note a diagnostic inside it needs. */
static void test_item_keeps_origin(void) {
    Sema *s = sema_new(NULL);
    FileId lf = add_file(s, "decl.craft", "$d");
    FileId df = add_file(s, "def.craft", "fn a() -> i32 { return 1; }\nfn b() -> i32 { return 2; }");
    ParseOpts po;
    Node *file;
    OriginId org;
    CtVal *d;
    CtSeqResult r;

    memset(&po, 0, sizeof po);
    file = (Node *)parse_file(s->ast, df, &po);
    CHECK(file && file->kind == NK_FILE && file->list.n == 2);
    if (!file || file->list.n != 2) {
        sema_free(s);
        return;
    }
    org = ast_origin_new(s->ast, file->list.v[0]->span, file->list.v[0]->span, 0,
                         intern(s->in, "m", 1));
    file->org = org;
    for (uint32_t i = 0; i < file->list.n; i++)
        ((Node *)file->list.v[i])->org = org;
    d = arena_alloc(s->arena, sizeof *d);
    memset(d, 0, sizeof *d);
    d->k = CV_TOKEN;
    d->as.tok.node = file;              /* parsed, and no token run */
    d->as.tok.cat = PC_ITEMS;

    r = ct_seq_expand(s, CTSEQ_ITEMS, d, (Pos){ lf, 0 }, intern(s->in, "d", 1));
    CHECK(r.ok);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);
    CHECK_EQ_INT(r.nodes.n, 2);
    if (r.nodes.n == 2) {
        CHECK_EQ_U64(r.nodes.v[0]->org, org);
        CHECK_EQ_U64(r.nodes.v[1]->org, org);
    }
    sema_free(s);
}

int main(void) {
    test_args_splice();
    test_elem_category();
    test_unbound();
    test_empty_params();
    test_empty_type_args();
    test_type_args();
    test_empty_args_ok();
    test_statements();
    test_items();
    test_item_keeps_origin();
    TEST_MAIN_END()
}
