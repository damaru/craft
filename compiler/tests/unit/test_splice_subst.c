#include "harness.h"
#include "lexfix.h"
#include "syntax/ast_priv.h"

int main(void) {
    Fix f;
    Span sp = { 0, 0, 0 };
    Node *call, *splice1, *splice2, *bound;
    const Node **args;
    SpliceBind bind;
    OriginId org;
    const Node *out;

    fix_open(&f, "x");
    sp.file = f.file;

    bound = ast_alloc(f.ast, NK_INT, sp);
    bound->val = 7;
    bound->name = intern(f.in, "7", 1);

    call = ast_alloc(f.ast, NK_CALL, sp);
    splice1 = ast_alloc(f.ast, NK_SPLICE, sp);
    splice1->name = intern(f.in, "x", 1);
    splice2 = ast_alloc(f.ast, NK_SPLICE, sp);
    splice2->name = intern(f.in, "x", 1);
    args = arena_alloc(f.arena, 2 * sizeof *args);
    args[0] = splice1;
    args[1] = splice2;
    call->list.v = args;
    call->list.n = 2;

    bind.name = intern(f.in, "x", 1);
    bind.node = bound;
    bind.list.v = NULL;
    bind.list.n = 0;

    org = ast_origin_new(f.ast, (Span){ f.file, 0, 1 }, (Span){ f.file, 5, 6 }, 0, 0);
    out = ast_splice_subst(f.ast, call, org, &bind, 1);
    CHECK(out != NULL);
    CHECK_EQ_INT(out->kind, NK_CALL);
    CHECK_EQ_INT(out->org, org);
    CHECK_EQ_INT(out->list.n, 2);
    CHECK(out->list.v[0] == bound);
    CHECK(out->list.v[1] != bound);
    CHECK(out->list.v[1]->kind == NK_INT);
    CHECK(out->list.v[1]->val == 7);
    CHECK_EQ_INT(out->list.v[1]->org, org);
    CHECK(ast_max_id(f.ast) > out->id);

    {
        Node *unbound = ast_alloc(f.ast, NK_SPLICE, sp);
        const Node **va = arena_alloc(f.arena, sizeof *va);
        Node *list = ast_alloc(f.ast, NK_SEQ, sp);

        unbound->name = intern(f.in, "y", 1);
        va[0] = unbound;
        list->list.v = va;
        list->list.n = 1;
        out = ast_splice_subst(f.ast, list, org, &bind, 1);
        CHECK_EQ_INT(out->list.n, 1);
        CHECK_EQ_INT(out->list.v[0]->kind, NK_SPLICE);
    }

    fix_close(&f);
    TEST_MAIN_END()
}
