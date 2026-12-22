#include "harness.h"
#include "ct/token_int.h"
#include "sema/sema.h"
#include "syntax/lexer.h"

#include <string.h>

typedef struct {
    Sema *s;
    CtCtx *cx;
} Env;

static void env_open(Env *e) {
    memset(e, 0, sizeof *e);
    e->s = sema_new(NULL);
    e->cx = arena_alloc(e->s->arena, sizeof *e->cx);
    memset(e->cx, 0, sizeof *e->cx);
    e->cx->sema = e->s;
    e->cx->budget = 1000;
    e->cx->max_depth = 256;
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
            n = parse_tokens(e->s->ast, ts.v, ts.n, cat, 0, &po);
    }
    return ct_tok_new(e->cx, n, ts, cat, 0, (Pos){ f, 0 });
}

static void check_text(Env *e, CtVal *v, const char *want) {
    Sb sb = { 0 };

    ct_tok_text(&sb, e->s->ast, v);
    CHECK_EQ_STR(sb_str(&sb), want);
    sb_free(&sb);
}

static void check_child(Env *e, CtVal *v, uint32_t i, int kind, const char *text) {
    CtVal *c = ct_tok_child(e->cx, v, i);

    CHECK(c != NULL);
    if (!c)
        return;
    CHECK_EQ_INT(ct_tok_kind(c), kind);
    check_text(e, c, text);
}

int main(void) {
    Env e;

    env_open(&e);

    {
        CtVal *v = mk(&e, "a + b", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_cat(v), PC_EXPR);
        CHECK_EQ_INT(ct_tok_kind(v), CTK_EXPR);
        CHECK_EQ_INT(ct_tok_nchild(v), 3);
        check_child(&e, v, 0, CTK_IDENT, "a");
        check_child(&e, v, 1, CTK_PUNCT, "+");
        check_child(&e, v, 2, CTK_IDENT, "b");
        check_text(&e, v, "a + b");
        CHECK(ct_tok_child(e.cx, v, 3) == NULL);
    }

    {
        CtVal *v = mk(&e, "a+b", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_EXPR);
        CHECK_EQ_INT(ct_tok_nchild(v), 3);
        check_text(&e, v, "a+b");
    }

    {
        CtVal *v = mk(&e, "f(x, y)", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_EXPR);
        CHECK_EQ_INT(ct_tok_nchild(v), 2);
        check_child(&e, v, 0, CTK_IDENT, "f");
        check_child(&e, v, 1, CTK_GROUP, "(x, y)");
        CHECK_EQ_INT(ct_tok_nchild(ct_tok_child(e.cx, v, 1)), 3);
        check_text(&e, v, "f(x, y)");
    }

    {
        CtVal *v = mk(&e, "(a + b)", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_GROUP);
        CHECK_EQ_INT(ct_tok_nchild(v), 3);
        check_text(&e, v, "(a + b)");
    }

    {
        CtVal *v = mk(&e, "x", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_IDENT);
        CHECK_EQ_INT(ct_tok_lexkind(v), TK_IDENT);
        CHECK_EQ_INT(ct_tok_nchild(v), 0);
        check_text(&e, v, "x");
    }

    {
        CtVal *v = mk(&e, "42", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_LITERAL);
        check_text(&e, v, "42");
    }

    {
        CtVal *v = mk(&e, "true", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_LITERAL);
        check_text(&e, v, "true");
    }

    {
        CtVal *v = mk(&e, "fn", PC_EXPR, false);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_KEYWORD);
        check_text(&e, v, "fn");
    }

    {
        CtVal *v = mk(&e, "\"a b\"", PC_EXPR, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_LITERAL);
        check_text(&e, v, "\"a b\"");
    }

    {
        CtVal *v = mk(&e, "{ x; y; }", PC_BLOCK, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_BLOCK);
        CHECK_EQ_INT(ct_tok_nchild(v), 4);
        check_child(&e, v, 0, CTK_IDENT, "x");
        check_child(&e, v, 1, CTK_PUNCT, ";");
        check_child(&e, v, 2, CTK_IDENT, "y");
        check_child(&e, v, 3, CTK_PUNCT, ";");
        check_text(&e, v, "{ x; y; }");
    }

    {
        CtVal *v = mk(&e, "[]u8", PC_TYPE, true);

        CHECK_EQ_INT(ct_tok_kind(v), CTK_TYPE);
        CHECK_EQ_INT(ct_tok_nchild(v), 2);
        check_child(&e, v, 0, CTK_GROUP, "[]");
        check_child(&e, v, 1, CTK_IDENT, "u8");
        check_text(&e, v, "[]u8");
    }

    /* A run whose space flags were lost still separates two identifiers. */
    {
        FileId f = srcmap_add(e.s->map, "t.craft", "a b", 3);
        unsigned nerr = 0;
        TokVec tv = lex_file(e.s->ast, f, &nerr);
        Token *mutable_toks = (Token *)tv.v;

        mutable_toks[1].flags &= (uint16_t)~TF_SPACE_BEFORE;
        {
            CtVal *v = ct_tok_new(e.cx, NULL, (TokSlice){ tv.v, tv.n - 1 }, PC_EXPR, 0,
                                  (Pos){ f, 0 });

            CHECK_EQ_INT(ct_tok_nchild(v), 2);
            check_text(&e, v, "a b");
        }
    }

    /* A quote body: one token keeps its lexical kind, the expected type is
     * the category, and the children are the immediate tree elements. */
    {
        static const struct { const char *src; ParseCat cat; int kind; } qc[] = {
            { "quote { fn }",    PC_EXPR,  CTK_KEYWORD },
            { "quote { true }",  PC_EXPR,  CTK_LITERAL },
            { "quote { 42 }",    PC_EXPR,  CTK_LITERAL },
            { "quote { + }",     PC_EXPR,  CTK_PUNCT },
            { "quote { 1 + 2 }", PC_EXPR,  CTK_EXPR },
            { "quote { x; y; }", PC_STMT,  CTK_STMT },
            { "quote { { 1; } }", PC_BLOCK, CTK_BLOCK },
        };

        for (size_t i = 0; i < sizeof qc / sizeof qc[0]; i++) {
            FileId f = srcmap_add(e.s->map, "t.craft", qc[i].src, strlen(qc[i].src));
            unsigned nerr = 0;
            TokVec tv = lex_file(e.s->ast, f, &nerr);
            ParseOpts po;
            const Node *q;
            TokSlice ts = { NULL, 0 };
            CtVal *v;

            memset(&po, 0, sizeof po);
            po.splices = true;
            q = parse_tokens(e.s->ast, tv.v, tv.n, PC_EXPR, 0, &po);
            if (q && q->a && q->a->kind == NK_TOKTREE)
                ts = q->a->toks;
            v = ct_tok_new(e.cx, q, ts, qc[i].cat, 0, node_pos(q));
            CHECK_EQ_INT(ct_tok_kind(v), qc[i].kind);
        }
    }
    {
        FileId f = srcmap_add(e.s->map, "t.craft", "quote { f(1, 2) + g }", 22);
        unsigned nerr = 0;
        TokVec tv = lex_file(e.s->ast, f, &nerr);
        ParseOpts po;
        const Node *q;
        CtVal *v;

        memset(&po, 0, sizeof po);
        po.splices = true;
        q = parse_tokens(e.s->ast, tv.v, tv.n, PC_EXPR, 0, &po);
        v = ct_tok_new(e.cx, q, q->a->toks, PC_EXPR, 0, node_pos(q));
        CHECK_EQ_INT(ct_tok_nchild(v), 4);
        check_child(&e, v, 0, CTK_IDENT, "f");
        check_child(&e, v, 1, CTK_GROUP, "(1, 2)");
        CHECK_EQ_INT(ct_tok_nchild(ct_tok_child(e.cx, v, 1)), 3);
        check_child(&e, v, 2, CTK_PUNCT, "+");
        check_child(&e, v, 3, CTK_IDENT, "g");
        check_text(&e, v, "f(1, 2) + g");
    }

    /* Newlines and comments collapse to one space; text is re-emitted. */
    {
        CtVal *v = mk(&e, "1\n+\n2", PC_EXPR, true);
        CtVal *w = mk(&e, "1 /*x*/ + 2", PC_EXPR, true);

        check_text(&e, v, "1 + 2");
        check_text(&e, w, "1 + 2");
    }

    /* Two runs joined without a space are kept apart when their spellings
     * would otherwise lex as one token. */
    {
        static const struct { const char *a, *b, *want; } glue[] = {
            { "+", "=", "+ =" },
            { "-", ">", "- >" },
            { "a", "b", "a b" },
            { "1", "2", "1 2" },
            { ".", "5", ". 5" },
        };

        for (size_t i = 0; i < sizeof glue / sizeof glue[0]; i++) {
            FileId fa = srcmap_add(e.s->map, "a.craft", glue[i].a, strlen(glue[i].a));
            FileId fb = srcmap_add(e.s->map, "b.craft", glue[i].b, strlen(glue[i].b));
            unsigned ea = 0, eb = 0;
            TokVec ta = lex_file(e.s->ast, fa, &ea);
            TokVec tb = lex_file(e.s->ast, fb, &eb);
            Token toks[2];
            CtVal *v;

            toks[0] = ta.v[0];
            toks[1] = tb.v[0];
            toks[0].flags &= (uint16_t)~TF_SPACE_BEFORE;
            toks[1].flags &= (uint16_t)~TF_SPACE_BEFORE;
            v = ct_tok_new(e.cx, NULL, (TokSlice){ toks, 2 }, PC_EXPR, 0, (Pos){ fa, 0 });
            check_text(&e, v, glue[i].want);
        }
    }

    sema_free(e.s);

    TEST_MAIN_END()
}
