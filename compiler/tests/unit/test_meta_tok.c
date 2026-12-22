#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct.h"
#include "ct/meta_tok.h"
#include "ct/token_int.h"
#include "sema/sema.h"
#include "syntax/lexer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    Sema *s;
    CtCtx *cx;
} Env;

/* A real compile loads the prelude first, so FileId 0 is never the unit; the
 * token text renderer treats file 0 as "synthesised, no source".  Reserve it
 * here too so the spellings below come from the source map as they do live. */
static void reserve_file_zero(Env *e) {
    (void)srcmap_add(e->s->map, "<prelude>", "", 0);
}

static void env_open(Env *e) {
    memset(e, 0, sizeof *e);
    e->s = sema_new(NULL);
    e->cx = arena_alloc(e->s->arena, sizeof *e->cx);
    memset(e->cx, 0, sizeof *e->cx);
    e->cx->sema = e->s;
    e->cx->budget = 1000;
    e->cx->max_depth = 256;
    reserve_file_zero(e);
    ct_register_meta_tok();
}

static CtVal *mk(Env *e, const char *src, ParseCat cat, bool parse) {
    FileId f = srcmap_add(e->s->map, "t.craft", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv = lex_file(e->s->ast, f, &nerr);
    TokSlice ts = { tv.v, tv.n - (tv.n > 0 ? 1u : 0u) };
    const Node *n = NULL;

    if (parse) {
        ParseOpts po;

        memset(&po, 0, sizeof po);
        po.splices = true;
        if (cat == PC_FILE)
            n = parse_file(e->s->ast, f, &po);
        else
            n = parse_tokens(e->s->ast, tv.v, ts.n, cat, 0, &po);
    }
    return ct_tok_new(e->cx, n, ts, cat, 0, (Pos){ f, 0 });
}

static int run(Env *e, const char *name, const CtVal *v, CtVal *out) {
    const CtIntrinsic *in = ct_intrinsic("std/meta", name);
    const CtVal *a[1] = { v };
    CtCall call;

    memset(&call, 0, sizeof call);
    call.in = in;
    call.args = a;
    call.nargs = 1;
    call.pos = v->as.tok.pos;
    memset(out, 0, sizeof *out);
    if (!in)
        return -1;
    return in->fn(e->cx, &call, out);
}

static void check_text(Env *e, const CtVal *v, const char *want) {
    Sb sb = { 0 };

    ct_tok_text(&sb, e->s->ast, v);
    CHECK_EQ_STR(sb_str(&sb), want);
    sb_free(&sb);
}

static void check_str(CtVal *out, const char *want) {
    CHECK_EQ_INT(out->k, CV_STR);
    if (out->k != CV_STR)
        return;
    if (out->as.s.n != strlen(want) ||
        memcmp(out->as.s.p, want, out->as.s.n) != 0)
        fprintf(stderr, "got '%.*s' want '%s'\n",
                (int)out->as.s.n, out->as.s.p, want);
    CHECK_EQ_U64(out->as.s.n, strlen(want));
    CHECK(memcmp(out->as.s.p, want, out->as.s.n) == 0);
}

static char *render(Sema *s) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(s->diags, f, false);
    fclose(f);
    return buf;
}

/* token_kind returns a CV_ENUM over TokenKind; the variant index is the
 * TokenKind declaration order in std/meta.craft (Ident 0, Literal 1,
 * Keyword 2, Punct 3, Group 4, Expr 5, Stmt 6, Decl 7, Type 8, Pattern 9,
 * Block 10).  The meta unit is not loaded in this harness, so the enum's
 * declaration pointer is NULL; the variant is what is under test. */
static void check_kind(const char *src, ParseCat cat, bool parse, uint32_t want) {
    Env e;
    CtVal *v;
    CtVal out;

    env_open(&e);
    v = mk(&e, src, cat, parse);
    CHECK_EQ_INT(run(&e, "token_kind", v, &out), 0);
    CHECK_EQ_INT(out.k, CV_ENUM);
    if (out.k == CV_ENUM)
        CHECK_EQ_U64(out.as.agg.variant, want);
    CHECK_EQ_INT((int)diags_count(e.s->diags, SEV_ERROR), 0);
    sema_free(e.s);
}

static void check_wrong_ident_text(const char *src, ParseCat cat, bool parse) {
    Env e;
    CtVal *v;
    CtVal out;
    char *text;

    env_open(&e);
    v = mk(&e, src, cat, parse);
    CHECK_EQ_INT(run(&e, "ident_text", v, &out), 1);
    CHECK_EQ_INT((int)diags_count(e.s->diags, SEV_ERROR), 1);
    text = render(e.s);
    CHECK(strstr(text, "E607:") != NULL);
    free(text);
    sema_free(e.s);
}

int main(void) {
    /* token_kind: the TokenKind variant for the node (ISS-660).  Leaf
     * kinds win over the parsed refinement: 42 and 1.50 parse as Expr
     * but report Literal. */
    check_kind("x", PC_EXPR, true, 0);        /* Ident */
    check_kind("fn", PC_EXPR, false, 2);      /* Keyword */
    check_kind("42", PC_EXPR, true, 1);       /* Literal */
    check_kind("\"a b\"", PC_EXPR, true, 1);  /* Literal */
    check_kind("+", PC_EXPR, false, 3);       /* Punct */
    check_kind("1.50", PC_EXPR, true, 1);     /* Literal */
    check_kind("a + b", PC_EXPR, true, 5);    /* Expr */

    /* children of a call-like token tree: f and the group, in order. */
    {
        Env e;
        CtVal *v;
        CtVal out;

        env_open(&e);
        v = mk(&e, "f(x, y)", PC_EXPR, true);
        CHECK_EQ_INT(run(&e, "children", v, &out), 0);
        CHECK_EQ_INT(out.k, CV_SLICE);
        CHECK_EQ_U64(out.as.arr.n, 2);
        if (out.k == CV_SLICE && out.as.arr.n == 2) {
            const CtVal *c0 = &out.as.arr.v[0], *c1 = &out.as.arr.v[1];

            CHECK_EQ_INT(c0->k, CV_TOKEN);
            CHECK_EQ_INT(ct_tok_kind(c0), CTK_IDENT);
            check_text(&e, c0, "f");
            CHECK_EQ_INT(c1->k, CV_TOKEN);
            CHECK_EQ_INT(ct_tok_kind(c1), CTK_GROUP);
            check_text(&e, c1, "(x, y)");
            CHECK_EQ_INT(ct_tok_nchild(c1), 3);
        }
        CHECK_EQ_INT((int)diags_count(e.s->diags, SEV_ERROR), 0);
        sema_free(e.s);
    }

    /* children of a leaf is the empty slice. */
    {
        Env e;
        CtVal *v;
        CtVal out;

        env_open(&e);
        v = mk(&e, "x", PC_EXPR, true);
        CHECK_EQ_INT(run(&e, "children", v, &out), 0);
        CHECK_EQ_INT(out.k, CV_SLICE);
        CHECK_EQ_U64(out.as.arr.n, 0);
        sema_free(e.s);
    }

    /* ident_text on an identifier. */
    {
        Env e;
        CtVal *v;
        CtVal out;

        env_open(&e);
        v = mk(&e, "hello_world", PC_EXPR, true);
        CHECK_EQ_INT(run(&e, "ident_text", v, &out), 0);
        check_str(&out, "hello_world");
        sema_free(e.s);
    }

    /* ident_text of a keyword or a string is E607. */
    check_wrong_ident_text("fn", PC_EXPR, false);
    check_wrong_ident_text("\"a b\"", PC_EXPR, true);

    /* literal_text keeps the source spelling, including a float with its
     * trailing zero (never reformatted from 1.5). */
    {
        const struct { const char *src; const char *want; } cases[] = {
            { "42", "42" },
            { "\"a b\"", "\"a b\"" },
            { "1.50", "1.50" },
        };

        for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
            Env e;
            CtVal *v;
            CtVal out;

            env_open(&e);
            v = mk(&e, cases[i].src, PC_EXPR, true);
            CHECK_EQ_INT(run(&e, "literal_text", v, &out), 0);
            check_str(&out, cases[i].want);
            CHECK_EQ_INT((int)diags_count(e.s->diags, SEV_ERROR), 0);
            sema_free(e.s);
        }
    }

    TEST_MAIN_END()
}
